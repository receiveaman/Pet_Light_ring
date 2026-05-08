#ifndef BATTERY_ADC_H
#define BATTERY_ADC_H

#include "debug.h"

void BAT_ADC_Init(void);
uint16_t BAT_ADC_ReadRaw(void);
uint32_t BAT_ADC_RawToBatteryMv(uint16_t raw);

#endif /* BATTERY_ADC_H */
