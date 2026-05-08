#include "power_ctrl.h"

#define PWR_5V_PORT     GPIOA
#define PWR_5V_PIN      GPIO_Pin_2
#define PWR_3V3_PORT    GPIOC
#define PWR_3V3_PIN     GPIO_Pin_0

void POWER_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = PWR_5V_PIN;
    GPIO_Init(PWR_5V_PORT, &GPIO_InitStructure);
    GPIO_SetBits(PWR_5V_PORT, PWR_5V_PIN);

    GPIO_InitStructure.GPIO_Pin = PWR_3V3_PIN;
    GPIO_Init(PWR_3V3_PORT, &GPIO_InitStructure);
    GPIO_SetBits(PWR_3V3_PORT, PWR_3V3_PIN);
}

void POWER_5V_On(void)
{
    GPIO_ResetBits(PWR_5V_PORT, PWR_5V_PIN);
}

void POWER_5V_Off(void)
{
    GPIO_SetBits(PWR_5V_PORT, PWR_5V_PIN);
}

void POWER_3V3_On(void)
{
    GPIO_ResetBits(PWR_3V3_PORT, PWR_3V3_PIN);
}

void POWER_3V3_Off(void)
{
    GPIO_SetBits(PWR_3V3_PORT, PWR_3V3_PIN);
}

void POWER_AllOn(void)
{
    POWER_5V_On();
    Delay_Ms(100);
    POWER_3V3_On();
}

void POWER_AllOff(void)
{
    POWER_5V_Off();
    POWER_3V3_Off();
}
