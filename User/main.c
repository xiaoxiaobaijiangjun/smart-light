#include "stm32f4xx.h"
#include "stm32f4xx_conf.h"
#include "delay.h"
#include "lcd1602_i2c.h"

volatile uint8_t manualMode = 0;
volatile uint8_t ledOn = 0;
char buffer[32];

static void numToStr(uint32_t val, char *buf)
{
    char tmp[12];
    int i = 0, j = 0;
    if (val == 0) { buf[0] = '0'; buf[1] = 0; return; }
    while (val) { tmp[i++] = (val % 10) + '0'; val /= 10; }
    while (i) buf[j++] = tmp[--i];
    buf[j] = 0;
}

void SystemClock_Config(void)
{
    RCC_HSICmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);

    RCC_PLLConfig(RCC_PLLSource_HSI, 8, 168, 2, 7);
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    FLASH->ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    RCC_HCLKConfig(RCC_SYSCLK_Div1);
    RCC_PCLK1Config(RCC_HCLK_Div4);
    RCC_PCLK2Config(RCC_HCLK_Div2);
}

void GPIO_Setup(void)
{
    GPIO_InitTypeDef g;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB |
                           RCC_AHB1Periph_GPIOE, ENABLE);

    GPIO_StructInit(&g);
    g.GPIO_Mode = GPIO_Mode_AIN;
    g.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOA, &g);

    g.GPIO_Mode = GPIO_Mode_IN;
    g.GPIO_PuPd = GPIO_PuPd_UP;
    g.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_Init(GPIOA, &g);

    g.GPIO_Mode = GPIO_Mode_AF;
    g.GPIO_Speed = GPIO_Speed_100MHz;
    g.GPIO_OType = GPIO_OType_PP;
    g.GPIO_PuPd = GPIO_PuPd_NOPULL;
    g.GPIO_Pin = GPIO_Pin_9;
    GPIO_Init(GPIOE, &g);
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);

    g.GPIO_Mode = GPIO_Mode_AF;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_OType = GPIO_OType_OD;
    g.GPIO_PuPd = GPIO_PuPd_UP;
    g.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_Init(GPIOB, &g);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource6, GPIO_AF_I2C1);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource7, GPIO_AF_I2C1);

    g.GPIO_Mode = GPIO_Mode_AF;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_OType = GPIO_OType_PP;
    g.GPIO_PuPd = GPIO_PuPd_NOPULL;
    g.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_Init(GPIOA, &g);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);
}

void EXTI_Setup(void)
{
    EXTI_InitTypeDef e;
    NVIC_InitTypeDef n;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource6);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOA, EXTI_PinSource7);

    EXTI_StructInit(&e);
    e.EXTI_Line = EXTI_Line6 | EXTI_Line7;
    e.EXTI_Mode = EXTI_Mode_Interrupt;
    e.EXTI_Trigger = EXTI_Trigger_Rising;
    e.EXTI_LineCmd = ENABLE;
    EXTI_Init(&e);

    n.NVIC_IRQChannel = EXTI9_5_IRQn;
    n.NVIC_IRQChannelPreemptionPriority = 0;
    n.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&n);
}

void ADC_Setup(void)
{
    ADC_InitTypeDef a;
    ADC_CommonInitTypeDef c;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);

    ADC_CommonStructInit(&c);
    c.ADC_Prescaler = ADC_Prescaler_Div4;
    c.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInit(&c);

    ADC_StructInit(&a);
    a.ADC_Resolution = ADC_Resolution_12b;
    a.ADC_ScanConvMode = DISABLE;
    a.ADC_ContinuousConvMode = DISABLE;
    a.ADC_DataAlign = ADC_DataAlign_Right;
    a.ADC_NbrOfConversion = 1;
    ADC_Init(ADC1, &a);

    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_480Cycles);
    ADC_Cmd(ADC1, ENABLE);
}

uint32_t ADC_Read(void)
{
    ADC_SoftwareStartConv(ADC1);
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
    return ADC_GetConversionValue(ADC1);
}

void PWM_Setup(void)
{
    TIM_TimeBaseInitTypeDef t;
    TIM_OCInitTypeDef o;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseStructInit(&t);
    t.TIM_Prescaler = 83;
    t.TIM_CounterMode = TIM_CounterMode_Up;
    t.TIM_Period = 99;
    t.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM1, &t);

    TIM_OCStructInit(&o);
    o.TIM_OCMode = TIM_OCMode_PWM1;
    o.TIM_Pulse = 0;
    o.TIM_OCPolarity = TIM_OCPolarity_High;
    o.TIM_OutputState = ENABLE;
    TIM_OC1Init(TIM1, &o);

    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}

void USART2_Setup(void)
{
    USART_InitTypeDef u;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    USART_StructInit(&u);
    u.USART_BaudRate = 115200;
    u.USART_WordLength = USART_WordLength_8b;
    u.USART_StopBits = USART_StopBits_1;
    u.USART_Parity = USART_Parity_No;
    u.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART2, &u);
    USART_Cmd(USART2, ENABLE);
}

void USART2_Send(const char *str)
{
    while (*str) {
        while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, *str++);
    }
}

void I2C1_Setup(void)
{
    I2C_InitTypeDef i;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    I2C_StructInit(&i);
    i.I2C_ClockSpeed = 100000;
    i.I2C_Mode = I2C_Mode_I2C;
    i.I2C_DutyCycle = I2C_DutyCycle_2;
    i.I2C_OwnAddress1 = 0;
    i.I2C_Ack = I2C_Ack_Disable;
    i.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &i);
    I2C_Cmd(I2C1, ENABLE);
}

void EXTI9_5_IRQHandler(void)
{
    GPIO_InitTypeDef g;

    if (EXTI_GetITStatus(EXTI_Line6)) {
        EXTI_ClearITPendingBit(EXTI_Line6);
        manualMode ^= 1;
        if (manualMode) {
            TIM_Cmd(TIM1, DISABLE);
            TIM_CtrlPWMOutputs(TIM1, DISABLE);
            GPIO_StructInit(&g);
            g.GPIO_Mode = GPIO_Mode_OUT;
            g.GPIO_Speed = GPIO_Speed_50MHz;
            g.GPIO_OType = GPIO_OType_PP;
            g.GPIO_PuPd = GPIO_PuPd_NOPULL;
            g.GPIO_Pin = GPIO_Pin_9;
            GPIO_Init(GPIOE, &g);
            GPIO_ResetBits(GPIOE, GPIO_Pin_9);
            USART2_Send("Manual mode\r\n");
        } else {
            GPIO_StructInit(&g);
            g.GPIO_Mode = GPIO_Mode_AF;
            g.GPIO_Speed = GPIO_Speed_100MHz;
            g.GPIO_OType = GPIO_OType_PP;
            g.GPIO_PuPd = GPIO_PuPd_NOPULL;
            g.GPIO_Pin = GPIO_Pin_9;
            GPIO_Init(GPIOE, &g);
            GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);
            TIM_CtrlPWMOutputs(TIM1, ENABLE);
            TIM_Cmd(TIM1, ENABLE);
            USART2_Send("Auto mode\r\n");
        }
        ledOn = 0;
    }
    if (EXTI_GetITStatus(EXTI_Line7)) {
        EXTI_ClearITPendingBit(EXTI_Line7);
        if (manualMode) {
            ledOn ^= 1;
            if (ledOn) GPIO_SetBits(GPIOE, GPIO_Pin_9);
            else GPIO_ResetBits(GPIOE, GPIO_Pin_9);
        }
    }
}

int main(void)
{
    SystemClock_Config();
    Delay_Init();
    GPIO_Setup();
    EXTI_Setup();
    ADC_Setup();
    PWM_Setup();
    USART2_Setup();
    I2C1_Setup();
    LCD_Init();

    USART2_Send("LCD Addr:0x");
    {
        uint8_t a = LCD_GetAddr();
        char h[3] = {0};
        h[0] = (a >> 4) <= 9 ? (a >> 4) + '0' : (a >> 4) - 10 + 'A';
        h[1] = (a & 0xF) <= 9 ? (a & 0xF) + '0' : (a & 0xF) - 10 + 'A';
        USART2_Send(h);
    }
    USART2_Send("\r\n");

    USART2_Send("Smart Light Started\r\n");
    LCD_Clear();
    LCD_SetCursor(0, 0);
    LCD_Print("Smart Light");
    LCD_SetCursor(1, 0);
    LCD_Print("System Ready");

    while (1)
    {
        if (!manualMode)
        {
            uint32_t adcVal = ADC_Read();
            uint8_t duty;
            if (adcVal < 100)         duty = 100;
            else if (adcVal < 500)    duty = 80;
            else if (adcVal < 1500)   duty = 50;
            else if (adcVal < 3000)   duty = 20;
            else                      duty = 0;

            TIM_SetCompare1(TIM1, duty);

            USART2_Send("ADC:");
            numToStr(adcVal, buffer);
            USART2_Send(buffer);
            USART2_Send(" LED:");
            numToStr(duty, buffer);
            USART2_Send(buffer);
            USART2_Send("%\r\n");

            LCD_SetCursor(0, 0);
            LCD_Print("ADC:");
            numToStr(adcVal, buffer);
            LCD_Print(buffer);
            LCD_Print("    ");

            LCD_SetCursor(1, 0);
            LCD_Print("LED:");
            numToStr(duty, buffer);
            LCD_Print(buffer);
            LCD_Print("%    ");
        }
        Delay_ms(500);
    }
}
