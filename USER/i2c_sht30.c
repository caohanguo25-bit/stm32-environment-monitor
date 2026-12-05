#include "i2c_sht30.h"
#include "delay.h"
#include "i2c_bus.h"
#include "stm32f10x_i2c.h"

#define SHT30_ADDRESS 0x44U

int SHT30_StartMeasurement(void)
{
    static const u8 command[] = {0x24, 0x00};

    return I2C1_BusWrite(SHT30_ADDRESS, command, sizeof(command));
}

int SHT30_ReadRaw(u8 raw[6])
{
    unsigned int index;
    u32 interrupt_state;

    DelayMs(20);
    /* The previous read disabled ACK to NACK its final byte. */
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    if (!I2C1_BusStart(SHT30_ADDRESS, I2C_Direction_Receiver))
        return 0;

    for (index = 0; index < 3; ++index)
    {
        if (!I2C1_BusWaitFlag(I2C_FLAG_BTF, SET))
        {
            I2C1_BusStop();
            return 0;
        }
        raw[index] = I2C_ReceiveData(I2C1);
    }

    /* STM32F1: prepare the final NACK while three bytes remain. */
    if (!I2C1_BusWaitFlag(I2C_FLAG_BTF, SET))
    {
        I2C1_BusStop();
        return 0;
    }
    I2C_AcknowledgeConfig(I2C1, DISABLE);
    interrupt_state = __get_PRIMASK();
    __disable_irq();
    raw[3] = I2C_ReceiveData(I2C1);
    I2C_GenerateSTOP(I2C1, ENABLE);
    raw[4] = I2C_ReceiveData(I2C1);
    __set_PRIMASK(interrupt_state);

    if (!I2C1_BusWaitFlag(I2C_FLAG_RXNE, SET))
        return 0;
    raw[5] = I2C_ReceiveData(I2C1);
    return 1;
}

static u8 SHT30_Crc8(const u8 data[2])
{
    u8 crc = 0xFFU;
    unsigned int index;
    unsigned int bit;

    for (index = 0; index < 2; ++index)
    {
        crc ^= data[index];
        for (bit = 0; bit < 8; ++bit)
        {
            if ((crc & 0x80U) != 0U)
                crc = (u8)((crc << 1) ^ 0x31U);
            else
                crc = (u8)(crc << 1);
        }
    }
    return crc;
}

int SHT30_Decode(const u8 raw[6], long *temperature, unsigned long *humidity)
{
    unsigned long raw_temperature;
    unsigned long raw_humidity;

    if (SHT30_Crc8(raw) != raw[2] || SHT30_Crc8(raw + 3) != raw[5])
        return 0;

    raw_temperature = ((unsigned long)raw[0] << 8) | raw[1];
    raw_humidity = ((unsigned long)raw[3] << 8) | raw[4];

    /* Round the scaled result to the nearest hundredth. */
    *temperature = (long)((17500UL * raw_temperature + 32767UL) / 65535UL) - 4500L;
    *humidity = (10000UL * raw_humidity + 32767UL) / 65535UL;
    return 1;
}
