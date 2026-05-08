#include "key_input.h"
#include "battery_adc.h"
#include "chrg_detect.h"
#include "kt148a.h"
#define KEY_PORT GPIOA
#define KEY_PIN  GPIO_Pin_1

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA, ENABLE);
    GPIO_InitStructure.GPIO_Pin = KEY_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_PORT, &GPIO_InitStructure);
}

uint8_t KEY_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET) ? 1U : 0U;
}
uint16_t tmp =0;
// void Key_test(void)
// {
   
//    if(KEY_IsPressed()==1)
//     {
//         Delay_Ms(100);
//         if(KEY_IsPressed()==1)
//         {
//             Delay_Ms(100);
             
//             tmp = BAT_ADC_ReadRaw();
//             BAT_ADC_RawToBatteryMv(tmp);
//             printf("%d\r\n",tmp);
//             Delay_Ms(10);
//             printf("KEY down\r\n");
//         }
       
//     }
// }
// void Key_test(void)
// {
//    if(KEY_IsPressed()==1)
//     {
//         Delay_Ms(100);
//         if(KEY_IsPressed()==1)
//         {
//             Delay_Ms(100);
//             tmp = CHRG_IsCharging();
//             printf("KEY down\r\n");
//             if(CHRG_IsCharging()==1) printf("full or no Bat \r\n");
//             else printf("charging\r\n");
           
//         }
//     }
// }

void Key_test(void)
{
   if(KEY_IsPressed()==1)
    {
        Delay_Ms(100);
        if(KEY_IsPressed()==1)
        {
            tmp++;
            Delay_Ms(100);
            KT148A_Play(0x01+tmp);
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
        }
    }
}


