#ifndef WS2812_H
#define WS2812_H

#include "debug.h"

void WS2812_Init(void);
void WS2812_ShowColor(uint8_t r, uint8_t g, uint8_t b);
void WS2812_Show2Colors(uint8_t r0, uint8_t g0, uint8_t b0,
                         uint8_t r1, uint8_t g1, uint8_t b1);
void WS2812_ShowColorByIndex(uint8_t color_index);
uint8_t WS2812_GetColorCount(void);

#endif /* WS2812_H */
