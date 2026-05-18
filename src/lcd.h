#pragma once
#include <stdint.h>  
// LCD Pin definitions
#define LCD_RS_PIN    0  // PB0
#define LCD_E_PIN     1  // PB1
#define LCD_D4_PIN    3  // PB3
#define LCD_D5_PIN    4  // PB4
#define LCD_D6_PIN    5  // PB5
#define LCD_D7_PIN    6  // PB6

// LCD Commands
#define LCD_CLEAR           0x01
#define LCD_HOME            0x02
#define LCD_ENTRY_MODE      0x06  // Increment cursor, no shift
#define LCD_DISPLAY_ON      0x0C  // Display on, cursor off, blink off
#define LCD_DISPLAY_OFF     0x08
#define LCD_CURSOR_ON       0x0E  // Display on, cursor on, blink off
#define LCD_CURSOR_BLINK    0x0F  // Display on, cursor on, blink on
#define LCD_FUNCTION_SET    0x28  // 4-bit mode, 2 lines, 5x8 dots
#define LCD_SET_CURSOR      0x80  // Set DDRAM address

// GPIO Control Macros
#define LCD_RS_HIGH()   (GPIOB->BSRR = (1 << LCD_RS_PIN))
#define LCD_RS_LOW()    (GPIOB->BRR = (1 << LCD_RS_PIN))
#define LCD_E_HIGH()    (GPIOB->BSRR = (1 << LCD_E_PIN))
#define LCD_E_LOW()     (GPIOB->BRR = (1 << LCD_E_PIN))

// Delay functions (assuming you have these from your existing code)

void Delay_us(uint32_t us);

void LCD_GPIO_Init(void);

void LCD_EnablePulse(void);

void LCD_SendNibble(uint8_t nibble);

void LCD_SendByte(uint8_t data, uint8_t rs);

void LCD_Command(uint8_t cmd);

void LCD_Data(uint8_t data);

void LCD_Init(void);

void LCD_Clear(void);

void LCD_SetCursor(uint8_t row, uint8_t col);

void LCD_Print(const char *str);

void LCD_PrintChar(char c);

void LCD_PrintNumber(int32_t num);

void LCD_PrintRange(const char *str, int range);