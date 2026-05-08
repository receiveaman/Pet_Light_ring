#include "soft_i2c.h"

#define HW_I2C_TIMEOUT  5000

static uint8_t I2C_WaitStart(void)
{
    uint32_t t = HW_I2C_TIMEOUT;
    I2C_GenerateSTART(I2C1, ENABLE);
    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_MODE_SELECT))
    {
        if (--t == 0) return 1;
    }
    return 0;
}

static uint8_t I2C_WaitAddrTx(uint8_t addr)
{
    uint32_t t = HW_I2C_TIMEOUT;
    I2C_Send7bitAddress(I2C1, addr, I2C_Direction_Transmitter);
    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
    {
        if (--t == 0) return 1;
    }
    return 0;
}

static uint8_t I2C_WaitAddrRx(uint8_t addr)
{
    uint32_t t = HW_I2C_TIMEOUT;
    I2C_Send7bitAddress(I2C1, addr, I2C_Direction_Receiver);
    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED))
    {
        if (--t == 0) return 1;
    }
    return 0;
}

static uint8_t I2C_WaitTx(void)
{
    uint32_t t = HW_I2C_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
    {
        if (--t == 0) return 1;
    }
    return 0;
}

static uint8_t I2C_WaitRx(void)
{
    uint32_t t = HW_I2C_TIMEOUT;
    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_BYTE_RECEIVED))
    {
        if (--t == 0) return 1;
    }
    return 0;
}

void I2C_Bus_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    I2C_InitTypeDef I2C_InitStruct = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC | RCC_PB2Periph_AFIO, ENABLE);
    RCC_PB1PeriphClockCmd(RCC_PB1Periph_I2C1, ENABLE);

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2;
    GPIO_Init(GPIOC, &GPIO_InitStruct);

    I2C_InitStruct.I2C_ClockSpeed = 100000;
    I2C_InitStruct.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStruct.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStruct.I2C_OwnAddress1 = 0x00;
    I2C_InitStruct.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &I2C_InitStruct);

    I2C_Cmd(I2C1, ENABLE);
}

uint8_t I2C_Bus_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t data)
{
    if (I2C_WaitStart()) goto fail;
    if (I2C_WaitAddrTx(dev_addr << 1)) goto fail;

    I2C_SendData(I2C1, reg);
    if (I2C_WaitTx()) goto fail;

    I2C_SendData(I2C1, data);
    if (I2C_WaitTx()) goto fail;

    I2C_GenerateSTOP(I2C1, ENABLE);
    return 0;

fail:
    I2C_GenerateSTOP(I2C1, ENABLE);
    return 1;
}

uint8_t I2C_Bus_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    if (I2C_WaitStart()) goto fail;
    if (I2C_WaitAddrTx(dev_addr << 1)) goto fail;

    I2C_SendData(I2C1, reg);
    if (I2C_WaitTx()) goto fail;

    if (I2C_WaitStart()) goto fail;
    if (I2C_WaitAddrRx(dev_addr << 1)) goto fail;

    for (i = 0; i < len; i++)
    {
        if (i == len - 1)
        {
            I2C_AcknowledgeConfig(I2C1, DISABLE);
            I2C_GenerateSTOP(I2C1, ENABLE);
        }
        if (I2C_WaitRx()) goto fail;
        buf[i] = I2C_ReceiveData(I2C1);
    }

    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return 0;

fail:
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    I2C_GenerateSTOP(I2C1, ENABLE);
    return 1;
}

uint8_t I2C_Bus_CheckAddr(uint8_t addr)
{
    uint32_t t = HW_I2C_TIMEOUT;

    I2C_AcknowledgeConfig(I2C1, DISABLE);

    if (I2C_WaitStart()) goto not_found;
    I2C_Send7bitAddress(I2C1, addr << 1, I2C_Direction_Transmitter);

    while (!I2C_CheckEvent(I2C1, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
    {
        if (I2C1->STAR1 & (I2C_FLAG_AF & 0xFFFF))
        {
            I2C1->STAR1 &= ~(I2C_FLAG_AF & 0xFFFF);
            I2C_GenerateSTOP(I2C1, ENABLE);
            I2C_AcknowledgeConfig(I2C1, ENABLE);
            return 1;
        }
        if (--t == 0) goto not_found;
    }

    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    (void)I2C1->STAR1;
    (void)I2C1->STAR2;
    return 0;

not_found:
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return 1;
}
