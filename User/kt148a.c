#include "kt148a.h"

#define KT148A_DATA_PORT    GPIOD
#define KT148A_DATA_PIN     GPIO_Pin_2
#define KT148A_BUSY_PORT    GPIOD
#define KT148A_BUSY_PIN     GPIO_Pin_3

#define KT148A_DATA_H()     GPIO_SetBits(KT148A_DATA_PORT, KT148A_DATA_PIN)
#define KT148A_DATA_L()     GPIO_ResetBits(KT148A_DATA_PORT, KT148A_DATA_PIN)

void KT148A_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD, ENABLE);

    GPIO_InitStructure.GPIO_Pin = KT148A_DATA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(KT148A_DATA_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KT148A_BUSY_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KT148A_BUSY_PORT, &GPIO_InitStructure);

    KT148A_DATA_H();
}

static void KT148A_SendByte(uint8_t data)
{
    uint8_t i;
    uint8_t pd3_val;

    pd3_val = (uint8_t)GPIO_ReadInputDataBit(KT148A_BUSY_PORT, KT148A_BUSY_PIN);
    printf("[KT148A] SendByte(0x%02X) START, PD3=%u\r\n", data, pd3_val);

    KT148A_DATA_L();
    Delay_Ms(5);

    for (i = 0; i < 8; i++)
    {
        if (data & 0x01)
        {
            KT148A_DATA_H();
            Delay_Us(600);
            KT148A_DATA_L();
            Delay_Us(200);
        }
        else
        {
            KT148A_DATA_H();
            Delay_Us(200);
            KT148A_DATA_L();
            Delay_Us(600);
        }
        data >>= 1;
    }

    KT148A_DATA_H();
    Delay_Ms(50);

    pd3_val = (uint8_t)GPIO_ReadInputDataBit(KT148A_BUSY_PORT, KT148A_BUSY_PIN);
    printf("[KT148A] SendByte END, PD3=%u\r\n", pd3_val);
}

void KT148A_Play(uint8_t track)
{
    KT148A_SendByte(track);
}

void KT148A_Stop(void)
{
    KT148A_SendByte(0xFE);
}

uint8_t KT148A_IsBusy(void)
{
    return (GPIO_ReadInputDataBit(KT148A_BUSY_PORT, KT148A_BUSY_PIN) == Bit_RESET) ? 1U : 0U;
}
