#include "delay.h"

static volatile uint32_t msTicks;

void SysTick_Handler(void)
{
    if (msTicks) msTicks--;
}

void Delay_Init(void)
{
    SystemCoreClockUpdate();
    SysTick_Config(SystemCoreClock / 1000);
}

void Delay_ms(uint32_t ms)
{
    msTicks = ms;
    while (msTicks);
}

void Delay_us(uint32_t us)
{
    us *= (SystemCoreClock / 4000000);
    while (us--) { __NOP(); }
}
