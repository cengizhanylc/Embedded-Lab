#include "stm32f4xx.h"
#include <stdint.h>

/*
 * LAB 5.1 - ADC1 Channel 0 / PA0, single conversion, software trigger.
 * Clock assumptions: PCLK2 = 84 MHz, ADC prescaler = /4, ADCCLK = 21 MHz.
 * Build as a standalone example; do not link with another main().
 */
volatile uint16_t g_adc_raw = 0U;

static void ADC1_PA0_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* PA0: analog mode, no pull-up/down. */
    GPIOA->MODER &= ~(3U << 0U);
    GPIOA->MODER |=  (3U << 0U);
    GPIOA->PUPDR &= ~(3U << 0U);

    /* ADCPRE = 01: PCLK2 / 4. */
    ADC->CCR &= ~(3U << 16U);
    ADC->CCR |=  (1U << 16U);

    ADC1->CR1 = 0U;       /* 12-bit, scan disabled. */
    ADC1->CR2 = 0U;
    ADC1->SQR1 = 0U;      /* One regular conversion. */
    ADC1->SQR2 = 0U;
    ADC1->SQR3 = 0U;      /* SQ1 = channel 0. */

    /* Channel 0 sample time = 84 ADC cycles (SMP0 = 100). */
    ADC1->SMPR2 &= ~(7U << 0U);
    ADC1->SMPR2 |=  (4U << 0U);

    ADC1->SR = 0U;
    ADC1->CR2 |= (1U << 0U); /* ADON. */
    for (volatile uint32_t i = 0U; i < 1000U; ++i) { __NOP(); }
}

int main(void)
{
    ADC1_PA0_Init();
    while (1)
    {
        ADC1->CR2 |= (1U << 30U); /* SWSTART. */
        while ((ADC1->SR & (1U << 1U)) == 0U) { /* Wait for EOC. */ }
        g_adc_raw = (uint16_t)(ADC1->DR & 0x0FFFU);
        /* Reading ADC1->DR clears the regular-group EOC condition. */
    }
}
