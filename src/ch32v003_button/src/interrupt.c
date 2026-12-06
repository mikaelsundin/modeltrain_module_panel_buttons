#include <ch32v00x.h>
#include "delay.h"
#include "button.h"


// The Interrupt Handler (must match name in startup file)
void SysTick_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void SysTick_Handler(void) {
    //Function handling systick.
    delay_sys_tick_isr();

    Button_Tick();
}

