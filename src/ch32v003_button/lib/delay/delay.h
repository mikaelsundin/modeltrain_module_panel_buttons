#ifndef _DELAY_H
#define _DELAY_H

#include <stdint.h>

void delay_init(void);
void delay_sys_tick_isr(void);

//Get timing
uint32_t millis(void);
uint32_t micros(void);

//Blocking delay
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif