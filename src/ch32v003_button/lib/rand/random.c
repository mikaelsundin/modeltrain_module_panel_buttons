#include "random.h"
#include <ch32v00x.h>
#include <ch32v00x_adc.h>

static uint32_t rand_state;

void rand_init(void) {
    ADC_InitTypeDef ADC_InitStructure = {0};
    uint32_t seed = 0;

    // Enable ADC Clock 
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    // Configure ADC
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_Cmd(ADC1, ENABLE);

    // 3. Calibration
    ADC_ResetCalibration(ADC1);
    while(ADC_GetResetCalibrationStatus(ADC1)){};
    ADC_StartCalibration(ADC1);
    while(ADC_GetCalibrationStatus(ADC1)){};

 
    // 4. Harvest 32 bits of noise, ignore first 32 samples
    for (int i = 0; i < 64; i++) {
        ADC_RegularChannelConfig(ADC1, ADC_Channel_Vrefint, 1, ADC_SampleTime_15Cycles);
        ADC_SoftwareStartConvCmd(ADC1, ENABLE);

        while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

        // Shift in the noisy LSB
        seed = (seed << 1) | (ADC_GetConversionValue(ADC1) & 0x01);
    }

    //Use Chip ID also.
    uint32_t *uid = (uint32_t *)0x1FFFF7E8; // Address of Unique ID
    seed ^= uid[0] ^ uid[1];


    //Ensure seed is not 0 (Xorshift requirement)
    if(seed == 0){
        seed = 0xDEADBEEF;
    }

    //Init the counter
    rand_state = seed;


    // 6. De-initialize ADC to save power and cleanup
    ADC_Cmd(ADC1, DISABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, DISABLE);
}


/**
 * @Get Next Random number
 * Xorshift32 Algorithm
 * Efficient, period of 2^32 - 1, and very fast on RISC-V.
 */
uint32_t rand_next(void) {
    uint32_t x = rand_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rand_state = x;


    return x;
}


uint32_t rand_next_limited(uint32_t min, uint32_t max) {
    if (min >= max) return min;
    
    uint32_t range = max - min + 1;
    return (rand_next() % range) + min;
}
