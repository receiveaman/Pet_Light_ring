#ifndef SOFT_I2C_H
#define SOFT_I2C_H

#include "debug.h"

void I2C_Bus_Init(void);
uint8_t I2C_Bus_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t data);
uint8_t I2C_Bus_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *buf, uint8_t len);
uint8_t I2C_Bus_CheckAddr(uint8_t addr);

#endif
