#include "stm32f4xx.h"
#include <stdint.h>

/*
 * LAB 5.4A - PWM as an approximate DAC.
 * STM32F401RE has no internal DAC. PA8 / TIM1_CH1 generates a 20 kHz PWM
 * carrier. TIM2 updates a 32-point sine LUT at 1 ksample/s (31.25 Hz output).
 * An external RC low-pass attenuates the carrier; result is not a true DAC.
 * Assumptions: TIM1 and TIM2 timer clocks = 84 MHz.
 */
#define PWM_PERIOD_TICKS 4200U
#define LUT_LENGTH 32U

static const uint16_t g_sine_lut[LUT_LENGTH] = {
    2048U,2448U,2831U,3185U,3495U,3750U,3939U,4055U,
    4095U,4055U,3939U,3750U,3495U,3185U,2831U,2448U,
    2048U,1647U,1264U, 910U, 600U, 345U, 156U,  40U,
       0U,  40U, 156U, 345U, 600U, 910U,1264U,1647U
};
static volatile uint32_t g_lut_index = 0U;

void TIM2_IRQHandler(void)
{
    if ((TIM2->SR & (1U << 0U)) != 0U)
    {
        TIM2->SR &= ~(1U << 0U);
        const uint32_t sample = g_sine_lut[g_lut_index];
        TIM1->CCR1 = (sample * (PWM_PERIOD_TICKS - 1U)) / 4095U;
        g_lut_index++;
        if (g_lut_index >= LUT_LENGTH) g_lut_index = 0U;
    }
}

static void TIM1_PWM_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    /* PA8 -> AF1 (TIM1_CH1). */
    GPIOA->MODER &= ~(3U << (8U * 2U));
    GPIOA->MODER |=  (2U << (8U * 2U));
    GPIOA->AFR[1] &= ~(0xFU << 0U);
    GPIOA->AFR[1] |=  (1U << 0U);
    GPIOA->OSPEEDR |= (3U << (8U * 2U));

    TIM1->CR1 = 0U;
    TIM1->PSC = 0U;
    TIM1->ARR = PWM_PERIOD_TICKS - 1U;
    TIM1->CCR1 = 0U;
    TIM1->CCMR1 &= ~(7U << 4U);
    TIM1->CCMR1 |=  (6U << 4U); /* PWM mode 1. */
    TIM1->CCMR1 |=  (1U << 3U); /* OC1 preload. */
    TIM1->CCER |= (1U << 0U);   /* CC1 output enable. */
    TIM1->BDTR |= (1U << 15U);  /* Main output enable. */
    TIM1->EGR = (1U << 0U);
    TIM1->CR1 |= (1U << 7U);    /* ARR preload. */
    TIM1->CR1 |= (1U << 0U);
}

static void TIM2_SampleClock_Init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->CR1 = 0U;
    TIM2->PSC = 84U - 1U;       /* 1 MHz counter tick. */
    TIM2->ARR = 1000U - 1U;     /* 1 kHz update. */
    TIM2->DIER |= (1U << 0U);   /* Update interrupt enable. */
    TIM2->EGR = (1U << 0U);
    TIM2->SR = 0U;
    NVIC_SetPriority(TIM2_IRQn, 3U);
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 |= (1U << 0U);
}

int main(void)
{
    TIM1_PWM_Init();
    TIM2_SampleClock_Init();
    while (1) __WFI();
}
