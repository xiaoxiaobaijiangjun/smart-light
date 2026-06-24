#ifndef __LCD1602_I2C_H
#define __LCD1602_I2C_H

#include "stm32f4xx.h"

// 0: P0=RS,P1=RW,P2=E,P3=BL,P4=D4,P5=D5,P6=D6,P7=D7 (标准)
// 1: P0=D4,P1=D5,P2=D6,P3=D7,P4=RS,P5=RW,P6=E,P7=BL (备选)
#define LCD_MAP_ALT  0

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
uint8_t LCD_GetAddr(void);

#endif
