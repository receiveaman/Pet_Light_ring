#include "battery_adc.h"

#define BAT_ADC_PORT            GPIOC
#define BAT_ADC_PIN             GPIO_Pin_4
#define BAT_ADC_CHANNEL         ADC_Channel_2
#define BAT_ADC_FULL_SCALE      4095U
#define BAT_ADC_VREF_MV         3300U
#define BAT_DIV_NUM             2U
#define BAT_DIV_DEN             1U

void BAT_ADC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    ADC_InitTypeDef ADC_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC | RCC_PB2Periph_ADC1, ENABLE);
    RCC_ADCCLKConfig(RCC_PCLK2_Div8);

    GPIO_InitStructure.GPIO_Pin = BAT_ADC_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(BAT_ADC_PORT, &GPIO_InitStructure);

    ADC_DeInit(ADC1);
    ADC_StructInit(&ADC_InitStructure);
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;
    ADC_Init(ADC1, &ADC_InitStructure);

    ADC_RegularChannelConfig(ADC1, BAT_ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);
    ADC_Cmd(ADC1, ENABLE);
}

uint16_t BAT_ADC_ReadRaw(void)
{
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET)
    {
    }
    return ADC_GetConversionValue(ADC1);
}

uint32_t BAT_ADC_RawToBatteryMv(uint16_t raw)
{
    uint32_t vadc_mv = ((uint32_t)raw * BAT_ADC_VREF_MV) / BAT_ADC_FULL_SCALE;
    return (vadc_mv * BAT_DIV_NUM) / BAT_DIV_DEN;
}
