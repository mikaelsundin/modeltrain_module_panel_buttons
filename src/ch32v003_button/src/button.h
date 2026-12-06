#ifndef _BUTTON_H
#define _BUTTON_H

#include <stdint.h>





// Event Types
typedef enum {
    BUTTON_NONE = 0,
    BUTTON_DOWN,
    BUTTON_UP
} ButtonEvent;

void button_init(void);
void Button_Tick(void); 
ButtonEvent Button_GetEvent(uint8_t index);



#endif