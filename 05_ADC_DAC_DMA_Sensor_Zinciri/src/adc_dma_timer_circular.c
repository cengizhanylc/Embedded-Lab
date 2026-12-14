#include "stm32f4xx.h"
#include <stdint.h>
#include "signal_processing.h"

/*
 * LAB 5.2 - STM32F401RE
 * PA0 / ADC1_IN0; TIM2 update -> TRGO -> ADC1; ADC1 -> DMA2 S0 / CH0.
 * Clock assumptions: SYSCLK 84 MHz, APB1 prescaler 2, TIM2 clock 84 MHz,
 * APB2 84 MHz, ADC prescaler /4 -> ADCCLK 21 MHz.
 * Build together with signal_processing.c.
 */
#define ADC_BUFFER_LENGTH 128U
#define ADC_BLOCK_LENGTH  (ADC_BUFFER_LENGTH / 2U)

#define DMA_FEIF0 (1U << 0U)
#define DMA_DMEIF0 (1U << 2U)
#define DMA_TEIF0 (1U << 3U)
#define DMA_HTIF0 (1U << 4U)
#define DMA_TCIF0 (1U << 5U)
#define DMA_CLEAR_ALL (DMA_FEIF0 | DMA_DMEIF0 | DMA_TEIF0 | DMA_HTIF0 | DMA_TCIF0)
#define BLOCK_FIRST  (1U << 0U)
#define BLOCK_SECOND (1U << 1U)

static volatile uint16_t g_adc_buffer[ADC_BUFFER_LENGTH];
static volatile uint32_t g_dma_ready_blocks = 0U;
static volatile uint32_t g_dma_processing_blocks = 0U;
volatile uint32_t g_dma_block_overrun_count = 0U;
volatile uint32_t g_dma_error = 0U;

static void GPIO_ADC_Input_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    GPIOA->MODER &= ~(3U << 0U);
    GPIOA->MODER |=  (3U << 0U); /* PA0 analog. */
    GPIOA->PUPDR &= ~(3U << 0U);
}

static void DMA2_Stream0_ADC_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    DMA2_Stream0->CR &= ~(1U << 0U);
    while ((DMA2_Stream0->CR & (1U << 0U)) != 0U) { /* Wait disabled. */ }

    DMA2->LIFCR = DMA_CLEAR_ALL;
    DMA2_Stream0->PAR = (uint32_t)(uintptr_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)(uintptr_t)g_adc_buffer;
    DMA2_Stream0->NDTR = ADC_BUFFER_LENGTH;

    /* CHSEL=0, PL=high, MSIZE=16-bit, PSIZE=16-bit, MINC, CIRC,
       TEIE, HTIE, TCIE. DIR=00 (peripheral-to-memory). */
    DMA2_Stream0->CR = (2U << 16U) |
                       (1U << 13U) |
                       (1U << 11U) |
                       (1U << 10U) |
                       (1U << 8U)  |
                       (1U << 4U)  |
                       (1U << 3U)  |
                       (1U << 2U);
    /* Direct mode (DMDIS=0); FEIE is bit 7 of FCR, not CR. */
    DMA2_Stream0->FCR = (1U << 7U);

    NVIC_SetPriority(DMA2_Stream0_IRQn, 2U);
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);
    DMA2_Stream0->CR |= (1U << 0U);
}

static void ADC1_Channel0_DMA_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    ADC->CCR &= ~(3U << 16U);
    ADC->CCR |=  (1U << 16U); /* ADCCLK = PCLK2 / 4. */

    ADC1->CR1 = 0U;
    ADC1->CR2 = 0U;
    ADC1->SQR1 = 0U; /* One conversion. */
    ADC1->SQR2 = 0U;
    ADC1->SQR3 = 0U; /* Channel 0. */

    ADC1->SMPR2 &= ~(7U << 0U);
    ADC1->SMPR2 |=  (4U << 0U); /* 84-cycle sample time. */

    /* CR2 DMA=1 (bit 8), DDS=1 (bit 9), EXTSEL=0110 (TIM2_TRGO),
       EXTEN=01 (rising edge). */
    ADC1->CR2 = (1U << 8U) | (1U << 9U) | (6U << 24U) | (1U << 28U);
    ADC1->CR2 |= (1U << 0U); /* ADON. */
    for (volatile uint32_t i = 0U; i < 1000U; ++i) { __NOP(); }
}

static void TIM2_1kHz_TRGO_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->CR1 = 0U;
    TIM2->PSC = 84U - 1U;       /* 84 MHz / 84 = 1 MHz. */
    TIM2->ARR = 1000U - 1U;     /* 1 MHz / 1000 = 1 kHz. */
    TIM2->CR2 &= ~(7U << 4U);
    TIM2->CR2 |=  (2U << 4U);   /* MMS=010: update event is TRGO. */
    TIM2->EGR = (1U << 0U);     /* Load PSC/ARR. */
    TIM2->SR = 0U;
}

void DMA2_Stream0_IRQHandler(void)
{
    const uint32_t status = DMA2->LISR;

    if ((status & DMA_HTIF0) != 0U)
    {
        DMA2->LIFCR = DMA_HTIF0;
        /* The second half is being reused now; any unconsumed/active second
           half is stale and must not be processed as a stable block. */
        if (((g_dma_ready_blocks | g_dma_processing_blocks) & BLOCK_SECOND) != 0U)
        {
            g_dma_block_overrun_count++;
            g_dma_ready_blocks &= ~BLOCK_SECOND;
        }
        g_dma_ready_blocks |= BLOCK_FIRST;
    }

    if ((status & DMA_TCIF0) != 0U)
    {
        DMA2->LIFCR = DMA_TCIF0;
        /* DMA is about to reuse the first half. A pending/active first-half
           consumer has missed its deadline. */
        if (((g_dma_ready_blocks | g_dma_processing_blocks) & BLOCK_FIRST) != 0U)
        {
            g_dma_block_overrun_count++;
            g_dma_ready_blocks &= ~BLOCK_FIRST;
        }
        g_dma_ready_blocks |= BLOCK_SECOND;
    }

    if ((status & (DMA_TEIF0 | DMA_DMEIF0 | DMA_FEIF0)) != 0U)
    {
        DMA2->LIFCR = DMA_CLEAR_ALL;
        g_dma_error = 1U;
    }
}

int main(void)
{
    GPIO_ADC_Input_Init();
    DMA2_Stream0_ADC_Init();
    /* Configure TIM2 (including its software UG event) before arming ADC. */
    TIM2_1kHz_TRGO_Init();
    ADC1_Channel0_DMA_Init();

    /* Start sampling after the complete chain has been configured. */
    TIM2->CR1 |= (1U << 0U);

    while (1)
    {
        uint32_t ready_blocks;
        const uint32_t primask = __get_PRIMASK();
        __disable_irq();
        ready_blocks = g_dma_ready_blocks;
        g_dma_ready_blocks = 0U;
        g_dma_processing_blocks |= ready_blocks;
        __set_PRIMASK(primask);

        if ((ready_blocks & BLOCK_FIRST) != 0U)
            Signal_ProcessBlock(&g_adc_buffer[0], ADC_BLOCK_LENGTH);

        if ((ready_blocks & BLOCK_SECOND) != 0U)
            Signal_ProcessBlock(&g_adc_buffer[ADC_BLOCK_LENGTH], ADC_BLOCK_LENGTH);

        if (ready_blocks != 0U)
        {
            const uint32_t previous_primask = __get_PRIMASK();
            __disable_irq();
            g_dma_processing_blocks &= ~ready_blocks;
            __set_PRIMASK(previous_primask);
        }

        if (g_dma_error != 0U)
        {
            /* Inspect DMA registers in debugger; recovery is application-specific. */
            __NOP();
        }
    }
}
