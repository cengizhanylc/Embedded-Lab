#include "stm32f4xx.h"

/* ============================================================================
   LAB 4.2: Hardware Timer (TIM2) ile Deterministik Zamanlama
   ============================================================================ */

volatile uint32_t g_system_ms = 0;

// TIM2 Update ISR
void TIM2_IRQHandler(void) {
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF; // Bayrağı temizle
        g_system_ms++;
    }
}

void TIM2_1ms_Init(void) {
    // 1. TIM2 Clock Enable (APB1 Bus)
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // 2. Prescaler: $84\text{ MHz} / 84 = 1\text{ MHz}$ ($1\text{ tick} = 1\text{ }\mu\text{s}$)
    TIM2->PSC = 84U - 1U;

    // 3. Auto-Reload: $1000\text{ tick} = 1000\text{ }\mu\text{s} = 1\text{ ms}$
    TIM2->ARR = 1000U - 1U;

    // 4. Update Interrupt Enable
    TIM2->DIER |= TIM_DIER_UIE;

    // 5. NVIC Ayarları
    NVIC_SetPriority(TIM2_IRQn, 1);
    NVIC_EnableIRQ(TIM2_IRQn);

    // 6. Sayacı Başlat
    TIM2->CR1 |= TIM_CR1_CEN;
}

uint32_t millis(void) {
    return g_system_ms;
}

int main(void) {
    // PA5 LED Çıkışı
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    GPIOA->MODER |= (1U << (5 * 2));

    TIM2_1ms_Init();

    uint32_t last_task_time = 0;

    while (1) {
        // Non-blocking 500 ms Görev Zamanlayıcı
        if ((millis() - last_task_time) >= 500U) {
            last_task_time = millis();
            GPIOA->ODR ^= (1U << 5); // LED Toggle
        }
    }
}
