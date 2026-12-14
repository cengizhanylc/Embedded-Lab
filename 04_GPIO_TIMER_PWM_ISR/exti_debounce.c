#include "stm32f4xx.h"

/* ============================================================================
   LAB 4.1: EXTI Kesmesi ve Yazılımsal Debounce
   ============================================================================ */

volatile uint32_t g_systick_counter = 0;

void SysTick_Handler(void) {
    g_systick_counter++;
}

uint32_t get_millis(void) {
    return g_systick_counter;
}

// ISR: EXTI15_10 Kesme Servis Rutini
void EXTI15_10_IRQHandler(void) {
    // 1. Kesmenin EXTI13 hattından gelip gelmediğini doğrula
    if (EXTI->PR & EXTI_PR_PR13) {
        
        // 2. Pending bit (Kesme Bayrağını) temizle (1 yazarak temizlenir!)
        EXTI->PR = EXTI_PR_PR13;

        static uint32_t last_interrupt_time = 0;
        uint32_t current_time = get_millis();

        // 3. Yazılımsal Debounce Kontrolü (50 ms eşik değeri)
        if ((current_time - last_interrupt_time) > 50U) {
            last_interrupt_time = current_time;
            
            // PA5 LED Durumunu Değiştir (Toggle)
            GPIOA->ODR ^= (1U << 5);
        }
    }
}

void EXTI13_Init(void) {
    // 1. Clock Aktifleştirme (GPIOA, GPIOC, SYSCFG)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    // 2. PA5 Output (LED)
    GPIOA->MODER &= ~(3U << (5 * 2));
    GPIOA->MODER |=  (1U << (5 * 2));

    // 3. PC13 Input (Buton)
    GPIOC->MODER &= ~(3U << (13 * 2));

    // 4. SYSCFG Yönlendirmesi: EXTI13 -> GPIOC
    SYSCFG->EXTICR[3] &= ~(0xFU << 4);
    SYSCFG->EXTICR[3] |=  (0x2U << 4);

    // 5. EXTI Tetikleme ve Maskeleme
    EXTI->FTSR |= EXTI_FTSR_TR13; // Düşen Kenar
    EXTI->IMR  |= EXTI_IMR_MR13;  // Maskeyi Kaldır

    // 6. NVIC Yapılandırması
    NVIC_SetPriority(EXTI15_10_IRQn, 2);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

int main(void) {
    // SysTick $1\text{ ms}$ tick konfigürasyonu ($84\text{ MHz}$ için $84.000$ adımlık sayma)
    SysTick_Config(84000U);
    EXTI13_Init();

    while (1) {
        // CPU ana döngüde tamamen serbesttir (Non-blocking)
        __NOP();
    }
}