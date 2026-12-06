#include "ch32v00x.h"
#include "delay.h"

//SYSTICK = CLK / (1<<value) 
#define SYSTICK_DIVIDER (0x03)

//Number of milliseconds elapsed.
volatile uint32_t delay_ticks_ms = 0;

/// @brief Init Delay.
/// @param  
void delay_init(void) {
    SysTick->CTLR = 0;
    SysTick->SR = 0;
    SysTick->CNT = 0;
    SysTick->CMP = 1000 - 1;
    SysTick->CTLR = SYSTICK_DIVIDER; 
    NVIC_EnableIRQ(SysTick_IRQn);
}

/// @brief Called from interrupt.
/// @param  
void delay_sys_tick_isr(void) {
    SysTick->SR = 0; // Clear interrupt flag

    // The "Catch-up" loop makes this robust against long execution times
    while ((int32_t)(SysTick->CNT - SysTick->CMP) >= 0) {
        SysTick->CMP += 1000; 
        delay_ticks_ms++;           
    }
}


/// @brief Arduino compatible millis
/// @param  
/// @return 
uint32_t millis(void) {
    return delay_ticks_ms;
}

/// @brief Arduino compatible micros
/// @param  
/// @return 
uint32_t micros(void) {
    // Read directly from the 32-bit hardware register
    // This is naturally atomic on a 32-bit CPU
    return SysTick->CNT;
}

/// @brief Arduino compatible millisec delay 
/// @param ms 
void delay_ms(uint32_t ms) {
    uint32_t start = millis();
    while (millis() - start < ms) {
        __WFI(); // Wake on every 1ms SysTick interrupt
    }
}

/// @brief Arduino compatible microsec delay
/// @param us 
void delay_us(uint32_t us) {
    uint32_t start_cnt = SysTick->CNT;

    if (us == 0){
        return;
    }

    // Unsigned math handles the 32-bit wrap-around perfectly
    while ((SysTick->CNT - start_cnt) < us){

    };
}
