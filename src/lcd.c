#include "stm32f103xb.h"
#include "lcd.h"

// Delay functions (assuming you have these from your existing code)
extern void Delay_ms(uint32_t ms);

void Delay_us(uint32_t us)
{
    // Approximate delay for 72MHz
    us *= 12;  // Tuned for 72MHz clock
    while(us--)
    {
        __NOP();
    }
}

void LCD_GPIO_Init(void)
{
    // Enable GPIOB clock
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    
    // Configure PB0 (RS) and PB1 (E) as output push-pull, 50MHz
    GPIOB->CRL &= ~(GPIO_CRL_CNF0 | GPIO_CRL_MODE0);
    GPIOB->CRL |= GPIO_CRL_MODE0;  // 50MHz output
    
    GPIOB->CRL &= ~(GPIO_CRL_CNF1 | GPIO_CRL_MODE1);
    GPIOB->CRL |= GPIO_CRL_MODE1;
    
    // Configure PB3-PB6 as output push-pull, 50MHz
    GPIOB->CRL &= ~(GPIO_CRL_CNF3 | GPIO_CRL_MODE3);
    GPIOB->CRL |= GPIO_CRL_MODE3;
    
    GPIOB->CRL &= ~(GPIO_CRL_CNF4 | GPIO_CRL_MODE4);
    GPIOB->CRL |= GPIO_CRL_MODE4;
    
    GPIOB->CRL &= ~(GPIO_CRL_CNF5 | GPIO_CRL_MODE5);
    GPIOB->CRL |= GPIO_CRL_MODE5;
    
    GPIOB->CRL &= ~(GPIO_CRL_CNF6 | GPIO_CRL_MODE6);
    GPIOB->CRL |= GPIO_CRL_MODE6;
    
    // Initialize all pins low
    LCD_RS_LOW();
    LCD_E_LOW();
    GPIOB->BRR = (0x0F << LCD_D4_PIN);
}

void LCD_EnablePulse(void)
{
    LCD_E_HIGH();
    Delay_us(1);
    LCD_E_LOW();
    Delay_us(50);  // Command execution time
}

void LCD_SendNibble(uint8_t nibble)
{
    // Clear D4-D7
    GPIOB->BRR = (0x0F << LCD_D4_PIN);
    
    // Set D4-D7 according to nibble
    uint32_t data = 0;
    if(nibble & 0x01) data |= (1 << LCD_D4_PIN);
    if(nibble & 0x02) data |= (1 << LCD_D5_PIN);
    if(nibble & 0x04) data |= (1 << LCD_D6_PIN);
    if(nibble & 0x08) data |= (1 << LCD_D7_PIN);
    
    GPIOB->BSRR = data;
    
    LCD_EnablePulse();
}

void LCD_SendByte(uint8_t data, uint8_t rs)
{
    // Set RS pin
    if(rs)
        LCD_RS_HIGH();
    else
        LCD_RS_LOW();
    
    // Send high nibble
    LCD_SendNibble(data >> 4);
    
    // Send low nibble
    LCD_SendNibble(data & 0x0F);
}

void LCD_Command(uint8_t cmd)
{
    LCD_SendByte(cmd, 0);  // RS = 0 for command
    
    if(cmd == LCD_CLEAR || cmd == LCD_HOME)
    {
        Delay_ms(2);  // These commands take longer
    }
}

void LCD_Data(uint8_t data)
{
    LCD_SendByte(data, 1);  // RS = 1 for data
}

void LCD_Init(void)
{
    LCD_GPIO_Init();
    
    Delay_ms(50);  // Wait for LCD to power up
    
    // Initialize in 4-bit mode (special sequence)
    LCD_RS_LOW();
    
    // Send 0x03 three times (8-bit mode initialization)
    LCD_SendNibble(0x03);
    Delay_ms(5);
    
    LCD_SendNibble(0x03);
    Delay_us(150);
    
    LCD_SendNibble(0x03);
    Delay_us(150);
    
    // Switch to 4-bit mode
    LCD_SendNibble(0x02);
    Delay_us(150);
    
    // Function set: 4-bit mode, 2 lines, 5x8 font
    LCD_Command(LCD_FUNCTION_SET);
    
    // Display off
    LCD_Command(LCD_DISPLAY_OFF);
    
    // Clear display
    LCD_Command(LCD_CLEAR);
    
    // Entry mode set
    LCD_Command(LCD_ENTRY_MODE);
    
    // Display on
    LCD_Command(LCD_DISPLAY_ON);
}

void LCD_Clear(void)
{
    LCD_Command(LCD_CLEAR);
}

void LCD_SetCursor(uint8_t row, uint8_t col)
{
    uint8_t address;
    
    if(row == 0)
        address = 0x00 + col;  // First row starts at 0x00
    else
        address = 0x40 + col;  // Second row starts at 0x40
    
    LCD_Command(LCD_SET_CURSOR | address);
}

void LCD_Print(const char *str)
{
    while(*str)
    {
        LCD_Data(*str++);
    }
}

void LCD_PrintRange(const char *str, int range)
{
    while(range--)
    {   
        if(*str == 0)
        {
            str++;
            LCD_Data(' ');
        }
        else
        {
            LCD_Data(*str++);
        }
    }
}

void LCD_PrintChar(char c)
{
    LCD_Data(c);
}

void LCD_PrintNumber(int32_t num)
{
    char buffer[12];
    int i = 0;
    uint8_t isNegative = 0;
    
    if(num == 0)
    {
        LCD_Data('0');
        return;
    }
    
    if(num < 0)
    {
        isNegative = 1;
        num = -num;
    }
    
    while(num > 0)
    {
        buffer[i++] = (num % 10) + '0';
        num /= 10;
    }
    
    if(isNegative)
        LCD_Data('-');
    
    while(i > 0)
    {
        LCD_Data(buffer[--i]);
    }
}

/*
// Custom character (8 custom characters available, 0-7)
void LCD_CreateCustomChar(uint8_t location, uint8_t charmap[8])
{
    location &= 0x07;  // Only 8 locations (0-7)
    LCD_Command(0x40 | (location << 3));
    
    for(uint8_t i = 0; i < 8; i++)
    {
        LCD_Data(charmap[i]);
    }
    
    LCD_Command(LCD_SET_CURSOR);  // Return to DDRAM
}

void LCD_DisplayCustomChar(uint8_t location)
{
    LCD_Data(location & 0x07);
}
*/