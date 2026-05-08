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

#include "debug.h"
#include "app_config.h"
#include "battery_adc.h"
#include "ble_power.h"
#include "key_input.h"
#include "uart_bridge.h"
#include "ws2812.h"
#include "chrg_detect.h"
#include "power_ctrl.h"
#include "soft_i2c.h"
#include "kt148a.h"


static void APP_RuntimeInit(void)
{
    WS2812_Init();

#if (WS2812_SELFTEST_MODE == 0U)
    KEY_Init();
    //BLE_PowerInitSequence();
    //UART_BridgeInit();
    // BAT_ADC_Init();
    // BAT_ADC_RawToBatteryMv
    //WS2812_ShowColorByIndex(0U);
    printf("BLE bridge ready: USART1(PD5) <-> USART2(PD2/PD3)\r\n");
#else
    WS2812_ShowColor(WS2812_SELFTEST_R,
                     WS2812_SELFTEST_G,
                     WS2812_SELFTEST_B);
    printf("WS2812 self-test active on PC7, color=(R:%u G:%u B:%u)\r\n",
           (unsigned int)WS2812_SELFTEST_R,
           (unsigned int)WS2812_SELFTEST_G,
           (unsigned int)WS2812_SELFTEST_B);
#endif
}

static void APP_RunNormalMode(void)
{
    static uint8_t key_lock = 0U;
    // static uint8_t color_index = 0U;
    // static uint16_t key_event_count = 0U;

    if(KEY_IsPressed())
    {
        Delay_Ms(15);
        if(KEY_IsPressed() && (key_lock == 0U))
        {
            // key_lock = 1U;
            // color_index++;
            // if(color_index >= WS2812_GetColorCount())
            // {
            //     color_index = 0U;
            // }

            // WS2812_ShowColorByIndex(color_index);
            // key_event_count++;
            // printf("KEY event:%u color_index:%u\r\n",
            //        key_event_count,
            //        color_index);
            printf("KEY event\r\n");
        }
    }
    else
    {
        key_lock = 0U;
    }

    Delay_Ms(10);
    UART_BridgeTick10ms();
}

static void APP_RunSelfTestMode(void)
{
    WS2812_ShowColor(WS2812_SELFTEST_R,
                     WS2812_SELFTEST_G,
                     WS2812_SELFTEST_B);
    printf("SELFTEST heartbeat\r\n");
    Delay_Ms(1000U);
}



int main(void)
{
     
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    POWER_Init();
    Delay_Init();
    POWER_AllOn();
    BAT_ADC_Init();
    CHRG_Init();
    KEY_Init();
    KT148A_Init();
    WS2812_Init();
    Delay_Ms(100);

    WS2812_Show2Colors(0x80U, 0x00U, 0x00U, 0x00U, 0x00U, 0x80U);
    
    printf("SystemClk111:%d\r\n", SystemCoreClock);
    printf("ChipID:%08x\r\n", DBGMCU_GetCHIPID());
    printf("WS2812_SELFTEST_MODE:%u\r\n", (unsigned int)WS2812_SELFTEST_MODE);
    printf("PA2(5V_EN)=%u\r\n", (uint8_t)GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2));
    printf("PD2(DATA) =%u\r\n", (uint8_t)GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2));
    printf("PD3(BUSY) =%u\r\n", (uint8_t)GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_3));

    printf("Before Play, PD3(busy)=%u\r\n", KT148A_IsBusy());
    KT148A_Play(0x01);
    printf("After  Play, PD3(busy)=%u\r\n", KT148A_IsBusy());
    {
        uint32_t timeout = 0;
        while (KT148A_IsBusy())
        {
            Delay_Ms(10);
            timeout++;
            if (timeout >= 300)
            {
                printf("[KT148A] TIMEOUT waiting busy! PD3 still low after %lu ms\r\n", timeout * 10);
                break;
            }
        }
    }
    printf("After  Wait, PD3(busy)=%u\r\n", KT148A_IsBusy());
    KT148A_Stop();



    //APP_RuntimeInit();

    I2C_Bus_Init();
    printf("I2C bus scanning...\r\n");
    {
        uint8_t addr;
        uint8_t found = 0;
        for (addr = 1; addr < 127; addr++)
        {
            if (I2C_Bus_CheckAddr(addr) == 0)
            {
                printf("  Found device at 0x%02X\r\n", addr);
                found++;
            }
        }
        if (found == 0)
            printf("  No I2C device found\r\n");
        else
            printf("  Total: %u device(s)\r\n", found);
    }

    while(1)
    {
// #if (WS2812_SELFTEST_MODE == 0U)
//         APP_RunNormalMode();
// #else
//         APP_RunSelfTestMode();
// #endif
        Key_test();
    }
}
