#include <stdint.h>
#include <stdbool.h>

#include <ch32v00x.h>
#include "random.h"
#include "led.h"
#include "delay.h"
#include "button.h"

#include "events.h"
#include "crc7.h"


//LNET
#include <lnet_mac.h>
#include <lnet_phy.h>

//Configration
#include "config.h"

void setup(void);
void on_receive(uint8_t rx, uint8_t isbreak);

uint8_t bus_id=0;
uint8_t fw_id=0;

void Systick_Init(){
    // 8MHz / 1000 = 8000 ticks per reload
    // SysTick is a 32-bit down counter on CH32V
    SysTick->SR = 0;
    SysTick->CMP = (SystemCoreClock / 1000) - 1;
    SysTick->CNT = 0;
    SysTick->CTLR = 0x0F; // Enable, Use HCLK, Interrupt, Auto-reload

    NVIC_EnableIRQ(SysTick_IRQn);
}

void setup(void){
    //NOTE:  rand_init will use ADC to generate seed.
    rand_init();
    
    //Enable clocks
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOD, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB1Periph_TIM2, ENABLE);

    //PA1, PA2 availabel as GPIO
    GPIO_PinRemapConfig(GPIO_Remap_PA1_2, DISABLE);
    
    //UART Remap PD5, PD6
    GPIO_PinRemapConfig(GPIO_PartialRemap2_USART1, ENABLE);

    Systick_Init();
}

//LNET MAc Functions
static const lnet_mac_interface_t  lnet_mac_intf = {
    .get_rand = rand_next,      //Random function.
    .get_time_us = micros,      //Current time in microseconds.
    .on_receive = on_receive    //Received byte.
};

void SendEvent(Event_t tEvent)
{
    uint8_t msg[3] = {0};
    uint8_t u8Event = ((uint8_t)tEvent & EVENT_MASK);

    //Create Event packet
    msg[0] = 0x80u + 0x40u + u8Event;
    msg[1] = bus_id & 0x7Fu;
    msg[2] = crc7_calculate(msg, 2);
    
    lnet_mac_send_pkt(msg, 3);
}

//current led brighness, default to 255.
uint8_t led_brightness=0;

/**
 * @brief Process incomming command.
 */
void process_cmd(uint8_t cmd, uint8_t* buffer, uint8_t len)
{
    //LED write
    if(cmd == 0x00u && bus_id <= len)
    {
        uint8_t arg = buffer[bus_id];

        uint8_t pwm0 = (arg & 0x01u) ? led_brightness : 0x00u;
        uint8_t pwm1 = (arg & 0x02u) ? led_brightness : 0x00u;
        
        led_write(0, pwm0);
        led_write(1, pwm1);
    }

    //LED Green brightness
    if(cmd == 0x01u && fw_id == 0){
        led_brightness = buffer[0]<<1u;
    }

    //LED Red brightness
    if(cmd == 0x02u && fw_id == 1){
        led_brightness = buffer[0]<<1u;
    }
}

//incomming buffer.
#define RX_MAX_LEN      96u

static uint8_t rx_buf[RX_MAX_LEN];
static uint8_t rx_index = 0;
static uint8_t rx_length = 0;
static bool rx_receiving = false;

/**
 * @brief process incomming bytes.
 */
void on_receive(uint8_t rx, uint8_t isbreak)
{
    // A break will abort current receive - collision
    if(isbreak){
        rx_receiving = 0;
    }

    // Check Header FLAG 
    if (rx & 0x80)
    {
        bool is_event = rx & 0x40;

        //Ignore events
        if(is_event){
            rx_receiving = 0;
            return;
        }

        rx_buf[0] = rx;
        rx_index = 1;
        rx_receiving = 1;
        return;
    }

    if (!rx_receiving)
        return;

    // Length byte
    if (rx_index == 1)
    {
        rx_length = rx;
        rx_buf[rx_index++] = rx;
        return;
    }

    // Check for overflow.
    if(rx_index >= (RX_MAX_LEN-1u)){
        rx_receiving = 0;
        return;
    }

    // Push to buffer
    rx_buf[rx_index++] = rx;

    // Complete packet received? 
    if (rx_index == (uint16_t)(rx_length + 3))
    {
        uint8_t crc_rx = rx_buf[rx_index - 1];
        uint8_t crc_calc = crc7_calculate(rx_buf, rx_index - 1);

        //Ensure correct crc7
        if (crc_rx == crc_calc)
        {
            uint8_t cmd = rx_buf[0] & 0x3F;
            process_cmd(cmd, &rx_buf[2], rx_length);
        }

        rx_receiving = 0;
    }

}


/**
 * @brief Handle button events.
 */
void button_task()
{
    ButtonEvent ev0 = Button_GetEvent(0);
    ButtonEvent ev1 = Button_GetEvent(1);

    if(ev0 == BUTTON_DOWN)
    {
        SendEvent(EVENT_BUTTON0_DOWN);
    }
    if(ev0 == BUTTON_UP)
    {
        SendEvent(EVENT_BUTTON0_UP);
    }

    if(ev1 == BUTTON_DOWN)
    {
        SendEvent(EVENT_BUTTON1_DOWN);
    }
    if(ev1 == BUTTON_UP)
    {
        SendEvent(EVENT_BUTTON1_UP);
    }
}


/**
 * @brief Main function
 */
int main()
{
    setup();
    delay_init();
    led_init();
    button_init();

    bus_id = node_get_bus_id();
    fw_id = node_get_fw_id();

    //Default brightness based on fw_id
    //FW RED(1), other green.
    led_brightness = (fw_id==1) ? 32 : 16;

    //Init lnet interface
    const lnet_phy_interface_t* lnet_phy_intf = lnet_phy_get_interface();
    lnet_mac_init(lnet_phy_intf, &lnet_mac_intf);

    while (1)
    {
        lnet_mac_task();
        button_task();
    }
}


