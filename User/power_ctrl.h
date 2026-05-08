#ifndef POWER_CTRL_H
#define POWER_CTRL_H

#include "debug.h"

void POWER_Init(void);
void POWER_5V_On(void);
void POWER_5V_Off(void);
void POWER_3V3_On(void);
void POWER_3V3_Off(void);
void POWER_AllOn(void);
void POWER_AllOff(void);

#endif /* POWER_CTRL_H */
