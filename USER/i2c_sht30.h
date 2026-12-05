#ifndef SHT30_I2C_DEMO_H
#define SHT30_I2C_DEMO_H

#include "stm32f10x.h"

/* Send the single-shot command. Return 1 on success, 0 on failure. */
int SHT30_StartMeasurement(void);

/* After a successful command, wait for conversion and read six bytes. */
int SHT30_ReadRaw(u8 raw[6]);

/* Return 1 after both CRCs pass. Outputs are in 0.01 C and 0.01 %RH. */
int SHT30_Decode(const u8 raw[6], long *temperature, unsigned long *humidity);

#endif
