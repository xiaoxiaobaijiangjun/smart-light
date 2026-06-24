#include "lcd1602_i2c.h"
#include "delay.h"

#if LCD_MAP_ALT == 0
  #define LCD_BL   0x08
  #define LCD_EN   0x04
  #define LCD_RS   0x01
  #define LCD_DAT  (nibble & 0xF0)
#else
  #define LCD_BL   0x80
  #define LCD_EN   0x40
  #define LCD_RS   0x10
  #define LCD_DAT  ((nibble >> 4) & 0x0F)
#endif

static int I2C_WaitSR1(uint32_t mask)
{
    uint32_t t = 50000;
    while (t--) {
        if (I2C1->SR1 & mask) return 1;
        if (I2C1->SR1 & I2C_SR1_AF) { I2C1->SR1 &= ~I2C_SR1_AF; break; }
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}

static uint8_t lcdFoundAddr = 0;

static void I2C_WriteByte(uint8_t data)
{
    uint32_t t;
    if (!lcdFoundAddr) return;
    t = 50000;
    while ((I2C1->SR2 & I2C_SR2_BUSY) && t--);
    if (!t) return;

    I2C1->CR1 |= I2C_CR1_START;
    if (!I2C_WaitSR1(I2C_SR1_SB)) return;

    I2C1->DR = (lcdFoundAddr << 1);
    if (!I2C_WaitSR1(I2C_SR1_ADDR)) return;
    (void)I2C1->SR2;

    if (!I2C_WaitSR1(I2C_SR1_TXE)) return;
    I2C1->DR = data;
    if (!I2C_WaitSR1(I2C_SR1_TXE)) return;
    I2C_WaitSR1(I2C_SR1_BTF);
    I2C1->CR1 |= I2C_CR1_STOP;
}

static int I2C_ProbeAddr(uint8_t addr)
{
    uint32_t t;
    I2C1->CR1 |= I2C_CR1_START;
    t = 50000; while (!(I2C1->SR1 & I2C_SR1_SB) && t--);
    if (!t) { I2C1->CR1 |= I2C_CR1_STOP; return 0; }
    I2C1->DR = (addr << 1);
    t = 20000; while (!(I2C1->SR1 & I2C_SR1_ADDR) && !(I2C1->SR1 & I2C_SR1_AF) && t--);
    if (I2C1->SR1 & I2C_SR1_ADDR) { (void)I2C1->SR2; I2C1->CR1 |= I2C_CR1_STOP; return 1; }
    if (I2C1->SR1 & I2C_SR1_AF) I2C1->SR1 &= ~I2C_SR1_AF;
    I2C1->CR1 |= I2C_CR1_STOP;
    return 0;
}

static int LCD_FindAddr(void)
{
    I2C1->CR1 |= I2C_CR1_SWRST; I2C1->CR1 &= ~I2C_CR1_SWRST;
    I2C1->CR2 = 42; I2C1->CCR = 210; I2C1->TRISE = 43; I2C1->CR1 |= I2C_CR1_PE;
    for (lcdFoundAddr = 0x20; lcdFoundAddr <= 0x27; lcdFoundAddr++)
        if (I2C_ProbeAddr(lcdFoundAddr)) return 1;
    for (lcdFoundAddr = 0x38; lcdFoundAddr <= 0x3F; lcdFoundAddr++)
        if (I2C_ProbeAddr(lcdFoundAddr)) return 1;
    lcdFoundAddr = 0;
    return 0;
}

static void LCD_Write4Bits(uint8_t nibble, uint8_t rs)
{
    uint8_t byte = LCD_DAT | LCD_BL | rs;
    I2C_WriteByte(byte | LCD_EN);
    Delay_us(1);
    I2C_WriteByte(byte);
}

static void LCD_WriteByte(uint8_t data, uint8_t rs)
{
    LCD_Write4Bits(data & 0xF0, rs);
    LCD_Write4Bits((data << 4) & 0xF0, rs);
}

void LCD_SendCmd(uint8_t cmd)
{
    LCD_WriteByte(cmd, 0);
}

void LCD_SendData(uint8_t data)
{
    LCD_WriteByte(data, LCD_RS);
}

uint8_t LCD_GetAddr(void) { return lcdFoundAddr; }

void LCD_Init(void)
{
    if (!LCD_FindAddr()) return;
    Delay_ms(50);
    LCD_Write4Bits(0x30, 0); Delay_ms(5);
    LCD_Write4Bits(0x30, 0); Delay_us(150);
    LCD_Write4Bits(0x30, 0); Delay_us(100);
    LCD_Write4Bits(0x20, 0); Delay_us(100);
    LCD_WriteByte(0x28, 0); Delay_us(100);
    LCD_WriteByte(0x0C, 0); Delay_us(100);
    LCD_WriteByte(0x06, 0); Delay_us(100);
    LCD_WriteByte(0x01, 0); Delay_ms(2);
}

void LCD_Clear(void)
{
    LCD_WriteByte(0x01, 0);
    Delay_ms(2);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t addr = row ? (0x40 + col) : (0x00 + col);
    LCD_WriteByte(0x80 | addr, 0);
    Delay_us(100);
}

void LCD_Print(const char *str)
{
    while (*str) LCD_SendData(*str++);
}
