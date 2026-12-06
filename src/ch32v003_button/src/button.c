#include <ch32v00x.h>
#include "button.h"

#define NUM_BUTTONS    2
#define DEBOUNCE_TICKS (35 / 4) // Based on 4-tick divider in Tick function

typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
    
    // Internal Debounce State
    uint16_t timer;          
    uint8_t  lastRaw;        
    uint8_t  debouncedState; 

    // Event Counters (Incremented in Tick/ISR context)
    volatile uint32_t downCount;
    volatile uint32_t upCount;

    // Consumer Tracking (Used in GetEvent context)
    uint32_t lastDownRead;
    uint32_t lastUpRead;
    uint8_t  nextExpected; // 0 = Waiting for Down, 1 = Waiting for Up
} Button_t;

// Initialize buttons on PC4 and PA2 as per your original configuration
static Button_t buttons[NUM_BUTTONS] = {
    {GPIOC, GPIO_Pin_4, 0, 1, 0, 0, 0, 0, 0, 0},
    {GPIOA, GPIO_Pin_2, 0, 1, 0, 0, 0, 0, 0, 0}
};

/**
 * Configures GPIO pins for Input with Pull-Up.
 * Enables clocks for Port A and Port C.
 */
void button_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    // Enable peripheral clocks
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC, ENABLE);
    
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        GPIO_InitStructure.GPIO_Pin = buttons[i].pin;
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
        GPIO_Init(buttons[i].port, &GPIO_InitStructure);
    }
}

/**
 * Handles debouncing and state transition counting.
 * Should be called frequently (e.g., in a 1ms SysTick).
 */
void Button_Tick(void) {
    static uint8_t button_ticks = 0;

    // Process every 4th call to match your timing strategy (4ms interval if 1ms SysTick)
    if((button_ticks++ & 0x3) != 0) {
        return;
    }

    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        // Read raw state (Inverted: 1 = Pressed/Low, 0 = Released/High)
        uint8_t raw = !GPIO_ReadInputDataBit(buttons[i].port, buttons[i].pin);

        if (raw != buttons[i].lastRaw) {
            // State is unstable, reset the debounce timer
            buttons[i].timer = 0;
        } else {
            // State is stable, increment timer until it hits the threshold
            if (buttons[i].timer < DEBOUNCE_TICKS) {
                buttons[i].timer++;
                
                if (buttons[i].timer == DEBOUNCE_TICKS) {
                    // Threshold reached: Check if the stable state has changed
                    if (raw != buttons[i].debouncedState) {
                        buttons[i].debouncedState = raw;
                        
                        if (raw == 1) {
                            buttons[i].downCount++;
                        } else {
                            buttons[i].upCount++;
                        }
                    }
                }
            }
        }
        buttons[i].lastRaw = raw;
    }
}

/**
 * Retrieves the next pending event for a button.
 * Guarantees a DOWN event is followed by an UP event for the same button.
 */
ButtonEvent Button_GetEvent(uint8_t index) {
    if (index >= NUM_BUTTONS) {
        return BUTTON_NONE;
    }

    Button_t *b = &buttons[index];

    // Case 0: We are looking for the next "Pressed" transition
    if (b->nextExpected == 0) {
        if (b->downCount != b->lastDownRead) {
            b->lastDownRead++;
            b->nextExpected = 1; // Lock to finding the matching release next
            return BUTTON_DOWN;
        }
    } 
    // Case 1: We are looking for the "Released" transition to complete the pair
    else {
        if (b->upCount != b->lastUpRead) {
            b->lastUpRead++;
            b->nextExpected = 0; // Return to looking for a new press
            return BUTTON_UP;
        }
    }
    
    return BUTTON_NONE;
}
