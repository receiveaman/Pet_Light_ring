#include "ble_power.h"

#define BLE_PWR_PORT                GPIOC
#define BLE_PWR_PIN                 GPIO_Pin_6
#define BLE_RST_PORT                GPIOD
#define BLE_RST_PIN                 GPIO_Pin_0
#define BLE_BRTS_PORT               GPIOD
#define BLE_BRTS_PIN                GPIO_Pin_4

static void BLE_CTRL_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_GPIOC, ENABLE);

    GPIO_InitStructure.GPIO_Pin = BLE_BRTS_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(BLE_BRTS_PORT, &GPIO_InitStructure);
    GPIO_ResetBits(BLE_BRTS_PORT, BLE_BRTS_PIN);

    GPIO_InitStructure.GPIO_Pin = BLE_RST_PIN;
    GPIO_Init(BLE_RST_PORT, &GPIO_InitStructure);
    GPIO_SetBits(BLE_RST_PORT, BLE_RST_PIN);

    GPIO_InitStructure.GPIO_Pin = BLE_PWR_PIN;
    GPIO_Init(BLE_PWR_PORT, &GPIO_InitStructure);
    GPIO_SetBits(BLE_PWR_PORT, BLE_PWR_PIN);
}

static void BLE_PowerOn(void)
{
    GPIO_ResetBits(BLE_PWR_PORT, BLE_PWR_PIN);
    Delay_Ms(50);
}

static void BLE_ResetPulse(void)
{
    GPIO_ResetBits(BLE_RST_PORT, BLE_RST_PIN);
    Delay_Ms(120);
    GPIO_SetBits(BLE_RST_PORT, BLE_RST_PIN);
    Delay_Ms(120);
}

void BLE_PowerInitSequence(void)
{
    BLE_CTRL_Init();
    BLE_PowerOn();
    BLE_ResetPulse();
}
