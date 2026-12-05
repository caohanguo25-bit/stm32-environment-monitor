#include "adc.h"
#include "delay.h"
#include "i2c_bus.h"
#include "i2c_sht30.h"
#include "led.h"
#include "oled.h"
#include "usart1.h"
#include <stdio.h>

/* The measured AO voltage rises when the light sensor is covered. */
#define DARK_ALARM_ON_MV 2600UL
#define DARK_ALARM_OFF_MV 2300UL
#define ADC_REFERENCE_MV 3300UL
#define ADC_RESOLUTION 4096UL

extern __IO u16 ADC_ConvertedValue;

static const char *ReadTemperatureHumidity(char *temperature_text, char *humidity_text)
{
    u8 raw[6];
    long temperature;
    unsigned long humidity;
    unsigned long temperature_magnitude;

    if (!SHT30_StartMeasurement())
        return "SHT30=CMD_FAIL";
    if (!SHT30_ReadRaw(raw))
        return "SHT30=READ_FAIL";
    if (!SHT30_Decode(raw, &temperature, &humidity))
        return "SHT30=CRC_FAIL";

    temperature_magnitude = (unsigned long)
        (temperature < 0 ? -temperature : temperature);
    sprintf(temperature_text, "TEMP=%s%lu.%02lu C",
            temperature < 0 ? "-" : "",
            temperature_magnitude / 100UL, temperature_magnitude % 100UL);
    sprintf(humidity_text, "RH=%lu.%02lu %%RH",
            humidity / 100UL, humidity % 100UL);
    return 0;
}

int main(void)
{
    unsigned long sample_number = 0;
    unsigned long light_mv;
    int alarm_active = 0;
    int oled_ready = 0;
    char temperature_text[21];
    char humidity_text[21];
    char light_text[21];
    const char *alarm_text;
    const char *sensor_error;

    SystemInit();
    USART1_Config();
    LED_GPIO_Config();
    ADC1_Init();
    I2C1_BusInit();
    DelayMs(50);

    printf("\r\nEnvironment monitor\r\n");
    while (1)
    {
        light_mv = ADC_REFERENCE_MV * ADC_ConvertedValue / ADC_RESOLUTION;
        if (light_mv >= DARK_ALARM_ON_MV)
            alarm_active = 1;
        else if (light_mv <= DARK_ALARM_OFF_MV)
            alarm_active = 0;
        LED1(alarm_active ? ON : OFF);

        alarm_text = alarm_active ? "ALARM" : "NORMAL";
        sprintf(light_text, "LIGHT=%lu mV", light_mv);
        sensor_error = ReadTemperatureHumidity(temperature_text, humidity_text);
        printf("SEQ=%lu | %s | %s | ", sample_number++, light_text, alarm_text);
        if (sensor_error)
            printf("%s", sensor_error);
        else
            printf("%s | %s", temperature_text, humidity_text);

        if (!oled_ready)
            oled_ready = OLED_Init();
        if (oled_ready)
        {
            oled_ready = OLED_WriteLine(0, sensor_error ? "SHT30 FAIL" : temperature_text) &&
                         OLED_WriteLine(1, sensor_error ? "" : humidity_text) &&
                         OLED_WriteLine(2, light_text) &&
                         OLED_WriteLine(3, alarm_text);
        }
        if (!oled_ready)
            printf(" | OLED=FAIL");
        printf("\r\n");
        DelayMs(1000);
    }
}
