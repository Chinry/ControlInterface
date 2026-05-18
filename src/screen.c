#include "common.h"
#include "stm32f103xb.h"
#include "screen.h"
#include "lcd.h"


extern uint8_t values[];
extern char valuesChanged[];
extern uint8_t names[];
extern uint8_t numNames;
extern char newNames;

uint8_t valueThatChanged = 0;

void TIM2_OneShot_Init(void)
{
    // Enable TIM2 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    
    // Configure timer for one-shot mode
    TIM2->CR1 = 0;  // Clear all settings
    TIM2->CR1 |= TIM_CR1_OPM;  // One Pulse Mode (stops after update event)
    
    // Configure prescaler and auto-reload for desired delay
    // Example: 1 second delay at 72MHz
    // Timer clock = 72MHz / 2 = 36MHz (APB1 is /2)
    TIM2->PSC = 36000 - 1;  // Prescaler: 36MHz / 36000 = 1kHz
    TIM2->ARR = 1000 - 1;   // Auto-reload: 1kHz / 1000 = 1Hz (1 second)
    
    // Enable update interrupt
    TIM2->DIER |= TIM_DIER_UIE;
    
    // Enable TIM2 interrupt in NVIC
    NVIC->ISER[TIM2_IRQn >> 5] = (1 << (TIM2_IRQn & 0x1F));
    NVIC->IP[TIM2_IRQn] = (3 << 4);  // Priority 3
    
    // Don't start timer yet - will be started manually
}

void TIM2_Start_OneShot(uint32_t delay_ms)
{
    // Stop timer if running
    TIM2->CR1 &= ~TIM_CR1_CEN;
    
    // Clear counter
    TIM2->CNT = 0;
    
    // Set new delay
    TIM2->ARR = delay_ms - 1;
    
    // Clear update flag
    TIM2->SR &= ~TIM_SR_UIF;
    
    // Start timer (will stop automatically after timeout)
    TIM2->CR1 |= TIM_CR1_CEN;
}

void displayName(void)
{
    LCD_Clear();
    LCD_SetCursor(0,0);
    LCD_PrintRange((char*)names, 16);
}

void TIM2_IRQHandlerFunc(void)
{
    if(TIM2->SR & TIM_SR_UIF)  // Check update interrupt flag
    {
        TIM2->SR &= ~TIM_SR_UIF;  // Clear flag
        
        // Timer has fired - do your action here
        displayName();
        valueThatChanged = 0;
        
        // Timer is now stopped automatically (one-pulse mode)
    }
}



void displayChangedValue(int i)
{
    if(valueThatChanged != i)
    {
        LCD_Clear();
        LCD_SetCursor(0,0);
        LCD_PrintRange((char *)names + (16 * i), 16);
        valueThatChanged = i;
    }
    LCD_SetCursor(1,0);
    LCD_PrintNumber(values[i]);
    LCD_PrintChar(' ');
    TIM2_Start_OneShot(4000);
}

void updateScreen(void)
{
    if(newNames)
    {
        newNames = 0;
        displayName();
    }
    for(int i = 1; i < VALUES_SIZE + 1; i++)
    {
        if(valuesChanged[i])
        {
            displayChangedValue(i);
            valuesChanged[i] = 0;
        }
    }
}

void ScreenInit(void)
{
    LCD_Init();
}

