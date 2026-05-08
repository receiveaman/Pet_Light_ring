#ifndef KT148A_H
#define KT148A_H

#include "debug.h"

void KT148A_Init(void);
void KT148A_Play(uint8_t track);
void KT148A_Stop(void);
uint8_t KT148A_IsBusy(void);

#endif
