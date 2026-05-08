#include "chrg_detect.h"

#define CHRG_PORT   GPIOC
#define CHRG_PIN    GPIO_Pin_3

void CHRG_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = CHRG_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(CHRG_PORT, &GPIO_InitStructure);
}

uint8_t CHRG_IsCharging(void)
{
    return (GPIO_ReadInputDataBit(CHRG_PORT, CHRG_PIN) == Bit_RESET) ? 1U : 0U;
}
