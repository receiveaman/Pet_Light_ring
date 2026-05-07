/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2024/01/01
 * Description        : Main program body.
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/*
 *@Note
 *Bluetooth transparent bridge routine:
 *USART1(Tx:PD5, Rx:PD6) <-> USART2(Tx:PD2, Rx:PD3)
 *USART1 is connected to BLE module XY-MB06BA.
 *USART2 is connected to CH341/USB-UART.
 *
 *Hardware connection:
 *BLE:  PD5 -- BLE_RX, PD6 -- BLE_TX
 *UART: PD2 -- CH341_RX, PD3 -- CH341_TX
 *CTRL: PD4 -- BLE_BRTS (active low), PC1 -- BLE_RST (active low)
 *PWR : PC6 -- BLE_PWR_EN (active low)
 *
 */

#include "debug.h"


/* Global define */
/* Pin map */
#define BEEP_PORT               GPIOC
#define BEEP_PIN                GPIO_Pin_2

#define KEY_PORT                GPIOA
#define KEY_PIN                 GPIO_Pin_1

#define MOTOR_PORT              GPIOC
#define MOTOR_PIN               GPIO_Pin_7  /* high level active */

#define WS2812_PORT             GPIOC
#define WS2812_PIN              GPIO_Pin_3

#define BAT_ADC_PORT            GPIOC
#define BAT_ADC_PIN             GPIO_Pin_4
#define BAT_ADC_CHANNEL         ADC_Channel_2
#define BAT_ADC_FULL_SCALE      4095U
#define BAT_ADC_VREF_MV         3300U
#define BAT_DIV_NUM             2U
#define BAT_DIV_DEN             1U

#define CHRG_PORT               GPIOC
#define CHRG_PIN                GPIO_Pin_5

/* BEEP parameter */
#define BEEP_TONE_FREQ_HZ       2200
#define BEEP_ON_MS              260
#define BEEP_REPEAT_COUNT       3
#define BEEP_REPEAT_GAP_MS      18
#define BEEP_PWM_DUTY_PERCENT   50

#define MOTOR_OSC_HALF_PERIOD_MS 100U

/* Global Variable */
/* volatile uint16_t g_bat_adc_raw = 0; */
/* volatile uint8_t g_chrg_level = 1; */

static void BEEP_Init(void);
static void BEEP_On(void);
static void BEEP_Off(void);
static void BEEP_Once(void);
static void KEY_Init(void);
static uint8_t KEY_IsPressed(void);
static void MOTOR_Init(void);
static void MOTOR_On(void);
static void MOTOR_Off(void);
static void BLE_CTRL_Init(void);
static void BLE_PowerOn(void);
static void BLE_ResetPulse(void);
static void USART1_CFG(void);
static void USART2_CFG(void);
static void USART_NVIC_CFG(void);
static void USART1_SendString(const char *s);
static void WS2812_Init(void);
/* static void WS2812_ShowColor(uint8_t r, uint8_t g, uint8_t b); */
/* static void WS2812_SendByte(uint8_t dat); */
/* static void WS2812_SendBit1(void); */
/* static void WS2812_SendBit0(void); */
#if 0
static void BAT_ADC_Init(void);
static uint16_t BAT_ADC_ReadRaw(void);
static uint32_t BAT_ADC_RawToBatteryMv(uint16_t raw);
static void CHRG_Init(void);
static uint8_t CHRG_IsCharging(void);
#endif

void USART2_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

/* static void WS2812_DelayCycles(volatile uint16_t cycles)
{
    while(cycles--)
    {
        __NOP();
    }
} */

/*********************************************************************
 * @fn      BLE_CTRL_Init
 *
 * @brief   Initializes BLE control pins.
 *
 * @return  none
 */
static void BLE_CTRL_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_GPIOC, ENABLE);

    /* PD4 -> BRTS: low active, keep low to allow UART reception */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_ResetBits(GPIOD, GPIO_Pin_4);

    /* PC1 -> RST: active low, keep high in normal operation */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_SetBits(GPIOC, GPIO_Pin_1);

    /* PC6 -> PWR_EN: active low, default off (high) */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_SetBits(GPIOC, GPIO_Pin_6);
}

static void BLE_PowerOn(void)
{
    GPIO_ResetBits(GPIOC, GPIO_Pin_6);
    Delay_Ms(50);
}

static void BLE_ResetPulse(void)
{
    GPIO_ResetBits(GPIOC, GPIO_Pin_1);
    Delay_Ms(120);
    GPIO_SetBits(GPIOC, GPIO_Pin_1);
    Delay_Ms(120);
}

static void USART1_CFG(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_USART1, ENABLE);

    /* USART1: TX=PD5, RX=PD6 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(USART1, &USART_InitStructure);
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);
}

static void USART2_CFG(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOD | RCC_PB2Periph_USART2 | RCC_PB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_PartialRemap3_USART2, ENABLE);

    /* USART2(TX:PD2, RX:PD3) with Remap3 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;

    USART_Init(USART2, &USART_InitStructure);
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);
}

static void USART_NVIC_CFG(void)
{
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;

    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_Init(&NVIC_InitStructure);
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_Init(&NVIC_InitStructure);
}

static void USART1_SendString(const char *s)
{
    while(*s)
    {
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
        {
        }
        USART_SendData(USART1, (uint8_t)(*s));
        s++;
    }
}

static void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure = {0};
    TIM_OCInitTypeDef TIM_OCInitStructure = {0};
    uint16_t arr = 0;
    uint16_t ccp = 0;

    RCC_PB1PeriphClockCmd(RCC_PB1Periph_TIM2, ENABLE);
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC | RCC_PB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_PartialRemap2_TIM2, ENABLE);

    GPIO_InitStructure.GPIO_Pin = BEEP_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(BEEP_PORT, &GPIO_InitStructure);

    /* TIM2 CH2 remap2 PWM on PC2 */
    arr = (uint16_t)((SystemCoreClock / BEEP_TONE_FREQ_HZ) - 1U);
    ccp = (uint16_t)(((uint32_t)(arr + 1U) * BEEP_PWM_DUTY_PERCENT) / 100U);

    TIM_TimeBaseInitStructure.TIM_Period = arr;
    TIM_TimeBaseInitStructure.TIM_Prescaler = 0;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = ccp;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM2, ENABLE);
    TIM_Cmd(TIM2, ENABLE);

    BEEP_Off();
}

static void BEEP_On(void)
{
    TIM_CCxCmd(TIM2, TIM_Channel_2, TIM_CCx_Enable);
}

static void BEEP_Off(void)
{
    TIM_CCxCmd(TIM2, TIM_Channel_2, TIM_CCx_Disable);
}

static void BEEP_Once(void)
{
    uint8_t n;

    for(n = 0; n < BEEP_REPEAT_COUNT; n++)
    {
        BEEP_On();
        Delay_Ms(BEEP_ON_MS);
        BEEP_Off();

        if((n + 1U) < BEEP_REPEAT_COUNT)
        {
            Delay_Ms(BEEP_REPEAT_GAP_MS);
        }
    }
}

static void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Pin = KEY_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_PORT, &GPIO_InitStructure);
}

static uint8_t KEY_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET) ? 1U : 0U;
}

static void MOTOR_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = MOTOR_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(MOTOR_PORT, &GPIO_InitStructure);
    MOTOR_Off();
}

static void MOTOR_On(void)
{
    GPIO_SetBits(MOTOR_PORT, MOTOR_PIN); /* PC7 high level active */
}

static void MOTOR_Off(void)
{
    GPIO_ResetBits(MOTOR_PORT, MOTOR_PIN);
}

static void WS2812_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(WS2812_PORT, &GPIO_InitStructure);
    GPIO_ResetBits(WS2812_PORT, WS2812_PIN);
}

/* static void WS2812_SendBit1(void)
{
    GPIO_SetBits(WS2812_PORT, WS2812_PIN);
    WS2812_DelayCycles(34);
    GPIO_ResetBits(WS2812_PORT, WS2812_PIN);
    WS2812_DelayCycles(18);
} */

/* static void WS2812_SendBit0(void)
{
    GPIO_SetBits(WS2812_PORT, WS2812_PIN);
    WS2812_DelayCycles(14);
    GPIO_ResetBits(WS2812_PORT, WS2812_PIN);
    WS2812_DelayCycles(36);
} */

/* static void WS2812_SendByte(uint8_t dat)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        if(dat & 0x80U)
        {
            WS2812_SendBit1();
        }
        else
        {
            WS2812_SendBit0();
        }
        dat <<= 1;
    }
} */

/* static void WS2812_ShowColor(uint8_t r, uint8_t g, uint8_t b)
{
    __disable_irq();
    WS2812_SendByte(g);
    WS2812_SendByte(r);
    WS2812_SendByte(b);
    __enable_irq();
    Delay_Us(80);
} */

#if 0
static void BAT_ADC_Init(void)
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

static uint16_t BAT_ADC_ReadRaw(void)
{
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
    while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET)
    {
    }
    return ADC_GetConversionValue(ADC1);
}

static uint32_t BAT_ADC_RawToBatteryMv(uint16_t raw)
{
    uint32_t vadc_mv = ((uint32_t)raw * BAT_ADC_VREF_MV) / BAT_ADC_FULL_SCALE;
    return (vadc_mv * BAT_DIV_NUM) / BAT_DIV_DEN;
}

static void CHRG_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = CHRG_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHRG_PORT, &GPIO_InitStructure);
}

static uint8_t CHRG_IsCharging(void)
{
    return (GPIO_ReadInputDataBit(CHRG_PORT, CHRG_PIN) == Bit_RESET) ? 1U : 0U;
}
#endif

void USART2_IRQHandler(void)
{
    if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        uint8_t rx = (uint8_t)USART_ReceiveData(USART2);

        /* Local echo for PC-side verification */
        while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET)
        {
        }
        USART_SendData(USART2, rx);

        /* Forward to BLE side with timeout to avoid blocking */
        {
            uint32_t to = 100000U;
            while((USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) && (to--))
            {
            }
            if(to)
            {
                USART_SendData(USART1, rx);
            }
        }
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}

void USART1_IRQHandler(void)
{
    if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        uint8_t rx = (uint8_t)USART_ReceiveData(USART1);
        while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET)
        {
        }
        USART_SendData(USART2, rx);

        /* Echo back to BLE side: phone write -> immediate phone read-back */
        while(USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
        {
        }
        USART_SendData(USART1, rx);
        USART_ClearITPendingBit(USART1, USART_IT_RXNE);
    }
}

/*********************************************************************
 * @fn      main
 *
 * @brief   Main program.
 *
 * @return  none
 */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
#if (SDI_PRINT == SDI_PR_OPEN)
    SDI_Printf_Enable();
#else
    USART_Printf_Init(115200);
#endif
    printf("SystemClk:%d\r\n",SystemCoreClock);
    printf( "ChipID:%08x\r\n", DBGMCU_GetCHIPID() );

    BEEP_Init();
    KEY_Init();
    MOTOR_Init();
    WS2812_Init();
    /* BAT_ADC_Init(); */
    /* CHRG_Init(); */
    BLE_CTRL_Init();
    BLE_PowerOn();
    BLE_ResetPulse();
    USART1_CFG();
    USART2_CFG();
    USART_NVIC_CFG();
    BEEP_Once();
    printf("BLE bridge ready: USART1(PD5/PD6) <-> USART2(PD2/PD3)\r\n");

    while(1)
    {
        static uint8_t key_lock = 0;
        static uint8_t motor_on = 0;
        static uint8_t motor_osc_en = 0;
        static uint16_t motor_tick_ms = 0;
        static uint16_t ble_test_tick_ms = 0;
        /* static uint16_t bat_print_tick_ms = 0; */
        /* static uint16_t chrg_print_tick_ms = 0; */

        if(KEY_IsPressed())
        {
            Delay_Ms(15);
            if(KEY_IsPressed() && (key_lock == 0))
            {
                key_lock = 1;
                BEEP_Once();
                motor_osc_en ^= 1U;
                if(motor_osc_en == 0U)
                {
                    motor_on = 0U;
                    MOTOR_Off();
                }
            }
        }
        else
        {
            key_lock = 0;
        }

        if(motor_osc_en)
        {
            if(motor_tick_ms >= MOTOR_OSC_HALF_PERIOD_MS)
            {
                motor_tick_ms = 0U;
                motor_on ^= 1U;
                if(motor_on)
                {
                    MOTOR_On();
                }
                else
                {
                    MOTOR_Off();
                }
            }
        }
        else
        {
            motor_tick_ms = 0U;
        }

        Delay_Ms(10);
        /* g_bat_adc_raw = BAT_ADC_ReadRaw(); */
        /* g_chrg_level = CHRG_IsCharging(); */
        motor_tick_ms = (uint16_t)(motor_tick_ms + 10U);
        ble_test_tick_ms = (uint16_t)(ble_test_tick_ms + 10U);
        /* bat_print_tick_ms = (uint16_t)(bat_print_tick_ms + 10U); */
        /* chrg_print_tick_ms = (uint16_t)(chrg_print_tick_ms + 10U); */

        if(ble_test_tick_ms >= 1000U)
        {
            ble_test_tick_ms = 0U;
            USART1_SendString("TEST\r\n");
        }

        /* if(bat_print_tick_ms >= 1000U)
         * {
         *     uint32_t bat_mv = BAT_ADC_RawToBatteryMv(g_bat_adc_raw);
         *     bat_print_tick_ms = 0U;
         *     printf("BAT_ADC_RAW:%u, BAT:%lumV\r\n", g_bat_adc_raw, bat_mv);
         * }
         */

        /* if(chrg_print_tick_ms >= 1000U)
         * {
         *     chrg_print_tick_ms = 0U;
         *     if(g_chrg_level)
         *     {
         *         printf("CHRG:LOW, CHARGING\r\n");
         *     }
         *     else
         *     {
         *         printf("CHRG:HIGH, FULL_OR_NO_BATTERY\r\n");
         *     }
         * }
         */
    }
}
