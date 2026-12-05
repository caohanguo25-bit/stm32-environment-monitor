#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "stm32f10x.h"

void I2C1_BusInit(void);
int I2C1_BusStart(u8 address, u8 direction);
int I2C1_BusWaitFlag(u32 flag, FlagStatus expected);
void I2C1_BusStop(void);
int I2C1_BusWrite(u8 address, const u8 *data, unsigned int length);

#endif
