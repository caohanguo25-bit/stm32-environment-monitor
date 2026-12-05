#include "delay.h"
#include "stm32f10x.h"
#include "stm32f10x_rcc.h"

void DelayMs(unsigned int milliseconds)
{
    RCC_ClocksTypeDef clocks;
    const u32 enable = 1UL << 0;
    const u32 use_core_clock = 1UL << 2;
    const u32 count_flag = 1UL << 16;

    if (milliseconds == 0U)
        return;

    RCC_GetClocksFreq(&clocks);
    SysTick->LOAD = clocks.HCLK_Frequency / 1000U - 1U;
    SysTick->VAL = 0;
    SysTick->CTRL = use_core_clock | enable;
    while (milliseconds > 0U)
    {
        while ((SysTick->CTRL & count_flag) == 0U)
        {
        }
        --milliseconds;
    }
    SysTick->CTRL = 0;
}
