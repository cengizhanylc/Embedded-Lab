#include "stm32f4xx.h"

/* ============================================================================
   LAB 4.4: Input Capture Modunda Periyot ve Frekans Ölçümü (TIM3 CH1 / PA6)
   ============================================================================ */

volatile uint32_t g_measured_period_us = 0;
volatile uint32_t g_measured_frequency_hz = 0;

void TIM3_IRQHandler(void) {
    if (TIM3->SR & TIM_SR_CC1IF) { // Capture 1 Event
        static uint32_t last_capture = 0;
        uint32_t current_capture = TIM3->CCR1;

        if (current_capture >= last_capture) {
            g_measured_period_us = current_capture - last_capture;
        } else {
            // Overlow durumu hesabı (16-bit ARR için)
            g_measured_period_us = (0xFFFFU - last_capture) + current_capture + 1U;
        }

        if (g_measured_period_us > 0) {
            g_measured_frequency_hz = 1000000U / g_measured_period_us;
        }

        last_capture = current_capture;
    }
}

void TIM3_InputCapture_Init(void) {
    // 1. Clock Enable (GPIOA, TIM3)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // 2. PA6 -> AF2 (TIM3_CH1)
    GPIOA->MODER  &= ~(3U << (6 * 2));
    GPIOA->MODER  |=  (2U << (6 * 2));
    GPIOA->AFR[0] &= ~(0xFU << (6 * 4));
    GPIOA->AFR[0] |=  (0x2U << (6 * 4)); // AF2

    // 3. Prescaler: $84\text{ MHz} / 84 = 1\text{ MHz}$ ($1\text{ tick} = 1\text{ }\mu\text{s}$)
    TIM3->PSC = 84U - 1U;
    TIM3->ARR = 0xFFFFU; // Maksimum 16-bit aralık

    // 4. Input Capture Konfigürasyonu (CCMR1)
    TIM3->CCMR1 &= ~(0x3U << 0);
    TIM3->CCMR1 |=  (0x1U << 0); // CC1S = 01 (Channel 1 Input)

    // 5. Yükselen Kenar Yakalama (CCER)
    TIM3->CCER &= ~(TIM_CCER_CC1P | TIM_CCER_CC1NP); // Rising Edge

    // 6. Capture Interrupt Enable
    TIM3->DIER |= TIM_DIER_CC1IE;

    // 7. NVIC Ayarları
    NVIC_SetPriority(TIM3_IRQn, 1);
    NVIC_EnableIRQ(TIM3_IRQn);

    // 8. Sayacı Başlat
    TIM3->CR1 |= TIM_CR1_CEN;
}

int main(void) {
    TIM3_InputCapture_Init();

    while (1) {
        // Canlı periyot ve frekans verileri ISR içinde güncellenir
        __NOP();
    }
}