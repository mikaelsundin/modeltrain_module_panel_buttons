#include <ch32v00x.h>
#include "led.h"

/// @brief Initilize the LED
/// @param  
void led_init(void){
    uint16_t arr=255; //0.255
    uint16_t psc=7; //8000000/(256*(7+1)) =  3.9khz

    GPIO_InitTypeDef GPIO_InitStructure = {0};
    TIM_OCInitTypeDef TIM_OCInitStructure = {0};
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};

    // Enable Clocks
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // SET PARTIAL REMAPPING (01)
    GPIO_PinRemapConfig(GPIO_PartialRemap1_TIM2, ENABLE);

    // Configure PC1 and PC2
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    // 4. Timer Base
    TIM_TimeBaseInitStructure.TIM_Period = arr;
    TIM_TimeBaseInitStructure.TIM_Prescaler = psc;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    // 5. PWM Configuration
    // Inverted
    // Off default.
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low; 
    TIM_OCInitStructure.TIM_Pulse = 0; 

    //PC2 = OC2
    //PC1 = OC4
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC4Init(TIM2, &TIM_OCInitStructure);

    //Start TIM2.
    TIM_Cmd(TIM2, ENABLE);
}

/// @brief Set LED pwm value
/// @param led 
/// @param value 
void led_write(uint8_t led, uint8_t value){
    //Map the led output to correct pin.
    if(led == 0){
        TIM_SetCompare2(TIM2, value);
    }else if(led == 1){
        TIM_SetCompare4(TIM2, value);
    }
}





