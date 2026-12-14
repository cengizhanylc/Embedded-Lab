#include "stm32f4xx.h"

/* ============================================================================
   LAB 4.3: Hardware PWM Üretimi (TIM1 CH1 / PA8)
   ============================================================================ */

void TIM1_PWM_Init(void) {
    // 1. Clocks: GPIOA ve TIM1 Enable
    RCC->AHB1ENR  |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR  |= RCC_APB2ENR_TIM1EN;

    // 2. PA8 -> Alternate Function Mode (AF1 - TIM1_CH1)
    GPIOA->MODER   &= ~(3U << (8 * 2));
    GPIOA->MODER   |=  (2U << (8 * 2));
    GPIOA->AFR[1]  &= ~(0xFU << 0);
    GPIOA->AFR[1]  |=  (0x1U << 0); // AF1

    // 3. Time Base Yapılandırması (1 kHz PWM Frekansı)
    // $f_{\text{PWM}} = \frac{84.000.000}{84 \times 1000} = 1000\text{ Hz}$
    TIM1->PSC = 84U - 1U;
    TIM1->ARR = 1000U - 1U;

    // 4. PWM Mode 1 Konfigürasyonu (CCMR1)
    TIM1->CCMR1 &= ~(0x7U << 4);
    TIM1->CCMR1 |=  (0x6U << 4); // OC1M = 110 (PWM Mode 1)
    TIM1->CCMR1 |=  TIM_CCMR1_OC1PE; // Preload Enable

    // 5. Çıkış Sinyalini Aktif Et (CCER)
    TIM1->CCER |= TIM_CCER_CC1E;

    // 6. Advanced Timer için Main Output Enable (MOE)
    TIM1->BDTR |= TIM_BDTR_MOE;

    // 7. Sayacı Başlat
    TIM1->CR1 |= TIM_CR1_CEN;
}

void PWM_Set_DutyCycle(uint16_t duty_percent) {
    if (duty_percent > 100U) duty_percent = 100U;
    
    // $\text{CCR} = \frac{\text{Duty} \times (\text{ARR} + 1)}{100}$
    TIM1->CCR1 = (duty_percent * 1000U) / 100U;
}

int main(void) {
    TIM1_PWM_Init();

    // %25 Duty Cycle Ayarla
    PWM_Set_DutyCycle(25);

    while (1) {
        // Ana döngüde duty cycle dinamik olarak değiştirilebilir
        __NOP();
    }
}