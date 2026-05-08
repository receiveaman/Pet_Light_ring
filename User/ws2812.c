#include "ws2812.h"

#define WS2812_PORT                 GPIOC
#define WS2812_PIN                  GPIO_Pin_7
#define WS2812_TIMER                TIM1
#define WS2812_DMA_CHANNEL          DMA1_Channel3
#define WS2812_DMA_TC_FLAG          DMA1_FLAG_TC3
#define WS2812_TIM_DMA_SOURCE       TIM_DMA_CC2
#define WS2812_BIT_RATE_HZ          800000U
#define WS2812_DUTY0_PERCENT        30U
#define WS2812_DUTY1_PERCENT        58U
#define WS2812_RESET_SLOTS          64U
#define WS2812_BITS_PER_LED         24U
#define WS2812_LED_COUNT            2U

#define WS2812_BUFFER_SIZE          (WS2812_BITS_PER_LED * WS2812_LED_COUNT + WS2812_RESET_SLOTS)

typedef struct
{
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ws2812_color_t;

static const ws2812_color_t g_ws2812_colors[] =
{
    {0x80U, 0x00U, 0x00U},
    {0x00U, 0x80U, 0x00U},
    {0x00U, 0x00U, 0x80U},
    {0x80U, 0x80U, 0x00U},
    {0x80U, 0x80U, 0x80U},
    {0x00U, 0x00U, 0x00U},
};

static uint16_t g_ws2812_dma_buffer[WS2812_BUFFER_SIZE];
static uint16_t g_ws2812_pwm_period;
static uint16_t g_ws2812_duty_0;
static uint16_t g_ws2812_duty_1;

static void WS2812_Timing_Init(void)
{
    uint32_t ticks_per_bit;
    uint32_t duty0;
    uint32_t duty1;

    /* Prefer fixed known-good timing for common clocks. */
    if(SystemCoreClock >= 47000000U)
    {
        g_ws2812_pwm_period = 59U; /* 48MHz -> 1.25us */
        g_ws2812_duty_0 = 18U;     /* ~0.375us */
        g_ws2812_duty_1 = 34U;     /* ~0.708us */
        return;
    }

    if(SystemCoreClock >= 23000000U)
    {
        g_ws2812_pwm_period = 29U; /* 24MHz -> 1.25us */
        g_ws2812_duty_0 = 9U;      /* ~0.375us */
        g_ws2812_duty_1 = 17U;     /* ~0.708us */
        return;
    }

    ticks_per_bit = (SystemCoreClock + (WS2812_BIT_RATE_HZ / 2U)) / WS2812_BIT_RATE_HZ;
    if(ticks_per_bit < 2U)
    {
        ticks_per_bit = 2U;
    }

    g_ws2812_pwm_period = (uint16_t)(ticks_per_bit - 1U);

    duty0 = (ticks_per_bit * WS2812_DUTY0_PERCENT + 50U) / 100U;
    duty1 = (ticks_per_bit * WS2812_DUTY1_PERCENT + 50U) / 100U;
    if(duty0 < 1U)
    {
        duty0 = 1U;
    }
    if(duty1 >= ticks_per_bit)
    {
        duty1 = ticks_per_bit - 1U;
    }

    g_ws2812_duty_0 = (uint16_t)duty0;
    g_ws2812_duty_1 = (uint16_t)duty1;
}

static void WS2812_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOC | RCC_PB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_PartialRemap2_TIM1, ENABLE);
    GPIO_InitStructure.GPIO_Pin = WS2812_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(WS2812_PORT, &GPIO_InitStructure);
}

static void WS2812_TIM_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure = {0};
    TIM_OCInitTypeDef TIM_OCInitStructure = {0};

    RCC_PB2PeriphClockCmd(RCC_PB2Periph_TIM1, ENABLE);

    TIM_TimeBaseStructure.TIM_Prescaler = 0U;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period = g_ws2812_pwm_period;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0U;
    TIM_TimeBaseInit(WS2812_TIMER, &TIM_TimeBaseStructure);

    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Disable;
    TIM_OCInitStructure.TIM_Pulse = 0U;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Reset;
    TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCIdleState_Reset;
    TIM_OC2Init(WS2812_TIMER, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(WS2812_TIMER, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(WS2812_TIMER, ENABLE);
    TIM_CtrlPWMOutputs(WS2812_TIMER, ENABLE);
    TIM_Cmd(WS2812_TIMER, ENABLE);
}

static void WS2812_DMA_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure = {0};

    RCC_HBPeriphClockCmd(RCC_HBPeriph_DMA1, ENABLE);

    DMA_DeInit(WS2812_DMA_CHANNEL);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&WS2812_TIMER->CH2CVR;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)g_ws2812_dma_buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = WS2812_BUFFER_SIZE;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(WS2812_DMA_CHANNEL, &DMA_InitStructure);
}

static void WS2812_EncodeByte(uint8_t data, uint16_t *buffer)
{
    uint8_t bit_index;

    for(bit_index = 0U; bit_index < 8U; bit_index++)
    {
        buffer[bit_index] = ((data & 0x80U) != 0U) ? g_ws2812_duty_1 : g_ws2812_duty_0;
        data <<= 1;
    }
}

static void WS2812_PrepareFrame(uint8_t r0, uint8_t g0, uint8_t b0,
                                uint8_t r1, uint8_t g1, uint8_t b1)
{
    uint16_t offset;
    uint8_t i;

    offset = 0U;
    WS2812_EncodeByte(g0, &g_ws2812_dma_buffer[offset]);
    WS2812_EncodeByte(r0, &g_ws2812_dma_buffer[offset + 8U]);
    WS2812_EncodeByte(b0, &g_ws2812_dma_buffer[offset + 16U]);

    offset = WS2812_BITS_PER_LED;
    WS2812_EncodeByte(g1, &g_ws2812_dma_buffer[offset]);
    WS2812_EncodeByte(r1, &g_ws2812_dma_buffer[offset + 8U]);
    WS2812_EncodeByte(b1, &g_ws2812_dma_buffer[offset + 16U]);

    for(i = WS2812_BITS_PER_LED * WS2812_LED_COUNT; i < WS2812_BUFFER_SIZE; i++)
    {
        g_ws2812_dma_buffer[i] = 0U;
    }
}

void WS2812_Init(void)
{
    WS2812_Timing_Init();
    WS2812_GPIO_Init();
    WS2812_TIM_Init();
    WS2812_DMA_Init();

    WS2812_TIMER->CH2CVR = 0U;
    Delay_Us(60U);
}

void WS2812_ShowColor(uint8_t r, uint8_t g, uint8_t b)
{
    WS2812_PrepareFrame(r, g, b, r, g, b);

    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    DMA_ClearFlag(WS2812_DMA_TC_FLAG);
    DMA_SetCurrDataCounter(WS2812_DMA_CHANNEL, WS2812_BUFFER_SIZE);
    WS2812_DMA_CHANNEL->MADDR = (uint32_t)g_ws2812_dma_buffer;
    WS2812_TIMER->CH2CVR = 0U;

    TIM_DMACmd(WS2812_TIMER, WS2812_TIM_DMA_SOURCE, ENABLE);
    DMA_Cmd(WS2812_DMA_CHANNEL, ENABLE);

    while(DMA_GetFlagStatus(WS2812_DMA_TC_FLAG) == RESET)
    {
    }

    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    TIM_DMACmd(WS2812_TIMER, WS2812_TIM_DMA_SOURCE, DISABLE);
    DMA_ClearFlag(WS2812_DMA_TC_FLAG);
    WS2812_TIMER->CH2CVR = 0U;
    Delay_Us(80U);
}

void WS2812_Show2Colors(uint8_t r0, uint8_t g0, uint8_t b0,
                         uint8_t r1, uint8_t g1, uint8_t b1)
{
    WS2812_PrepareFrame(r0, g0, b0, r1, g1, b1);

    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    DMA_ClearFlag(WS2812_DMA_TC_FLAG);
    DMA_SetCurrDataCounter(WS2812_DMA_CHANNEL, WS2812_BUFFER_SIZE);
    WS2812_DMA_CHANNEL->MADDR = (uint32_t)g_ws2812_dma_buffer;
    WS2812_TIMER->CH2CVR = 0U;

    TIM_DMACmd(WS2812_TIMER, WS2812_TIM_DMA_SOURCE, ENABLE);
    DMA_Cmd(WS2812_DMA_CHANNEL, ENABLE);

    while(DMA_GetFlagStatus(WS2812_DMA_TC_FLAG) == RESET)
    {
    }

    DMA_Cmd(WS2812_DMA_CHANNEL, DISABLE);
    TIM_DMACmd(WS2812_TIMER, WS2812_TIM_DMA_SOURCE, DISABLE);
    DMA_ClearFlag(WS2812_DMA_TC_FLAG);
    WS2812_TIMER->CH2CVR = 0U;
    Delay_Us(80U);
}

void WS2812_ShowColorByIndex(uint8_t color_index)
{
    if(color_index >= WS2812_GetColorCount())
    {
        color_index = 0U;
    }

    WS2812_ShowColor(g_ws2812_colors[color_index].r,
                     g_ws2812_colors[color_index].g,
                     g_ws2812_colors[color_index].b);
}

uint8_t WS2812_GetColorCount(void)
{
    return (uint8_t)(sizeof(g_ws2812_colors) / sizeof(g_ws2812_colors[0]));
}
