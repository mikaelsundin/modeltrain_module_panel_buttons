#ifndef EVENTS_H
#define EVENTS_H

#define EVENT_MASK      0x3Fu

typedef enum 
{
    //System-EVENTS
    EVENT_SYS_STARTUP = 0x00,

    // Button 0 (0x10-0x1F)
    EVENT_BUTTON0_DOWN         = 0x10,
    EVENT_BUTTON0_UP           = 0x11,
    EVENT_BUTTON0_LONG_PRESS   = 0x12,
    EVENT_BUTTON0_DOUBLE_CLICK = 0x13,

    // Button 1 (0x20-0x2F)
    EVENT_BUTTON1_DOWN         = 0x20,
    EVENT_BUTTON1_UP           = 0x21,
    EVENT_BUTTON1_LONG_PRESS   = 0x22,
    EVENT_BUTTON1_DOUBLE_CLICK = 0x23,
}Event_t;



#endif