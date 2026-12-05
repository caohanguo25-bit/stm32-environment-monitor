#include "i2c_bus.h"
#include "stm32f10x_i2c.h"

#define I2C_WAIT_LIMIT 100000UL

void I2C1_BusInit(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef i2c;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
    gpio.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    gpio.GPIO_Mode = GPIO_Mode_AF_OD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOB, &gpio);

    I2C_StructInit(&i2c);
    i2c.I2C_ClockSpeed = 100000;
    i2c.I2C_Ack = I2C_Ack_Enable;
    I2C_Init(I2C1, &i2c);
    I2C_Cmd(I2C1, ENABLE);
}

int I2C1_BusWaitFlag(u32 flag, FlagStatus expected)
{
    unsigned long remaining;

    for (remaining = I2C_WAIT_LIMIT; remaining > 0; --remaining)
    {
        if (I2C_GetFlagStatus(I2C1, I2C_FLAG_AF) == SET)
            return 0;
        if (I2C_GetFlagStatus(I2C1, flag) == expected)
            return 1;
    }
    return 0;
}

void I2C1_BusStop(void)
{
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_ClearFlag(I2C1, I2C_FLAG_AF);
}

int I2C1_BusStart(u8 address, u8 direction)
{
    if (!I2C1_BusWaitFlag(I2C_FLAG_BUSY, RESET))
        return 0;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (I2C1_BusWaitFlag(I2C_FLAG_SB, SET))
    {
        I2C_Send7bitAddress(I2C1, (u8)(address << 1), direction);
        if (I2C1_BusWaitFlag(I2C_FLAG_ADDR, SET))
        {
            /* SR1 was read by WaitFlag. Reading SR2 clears ADDR. */
            (void)I2C1->SR2;
            return 1;
        }
    }
    I2C1_BusStop();
    return 0;
}

int I2C1_BusWrite(u8 address, const u8 *data, unsigned int length)
{
    unsigned int index;

    if (length == 0 || !I2C1_BusStart(address, I2C_Direction_Transmitter))
        return 0;

    for (index = 0; index < length; ++index)
    {
        I2C_SendData(I2C1, data[index]);
        if (!I2C1_BusWaitFlag(I2C_FLAG_BTF, SET))
        {
            I2C1_BusStop();
            return 0;
        }
    }
    I2C1_BusStop();
    return 1;
}
