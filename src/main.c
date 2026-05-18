
#include "stm32f103xb.h"
#include "common.h"
#include "spi.h"
#include "clock.h"
#include "screen.h"
#include "encoder.h"

uint8_t values[VALUES_SIZE + 1];
char valuesChanged[VALUES_SIZE + 1];
uint8_t names[NAMES_SIZE];
uint8_t numNames = 0;
uint8_t numValues = 0;
char newNames = 0;

void valuesInit(void)
{
    values[0] = (uint8_t)ACK;
    for (int i = 1; i < VALUES_SIZE + 1; i++)
    {
        values[i] = 7;
    }
    for(int i = 0; i < NAMES_SIZE; i++)
    {
        names[i] = 0;
    }
    for (int i = 0; i < VALUES_SIZE + 1; i++)
    {
        valuesChanged[i] = 0;
    }
}


void DisableJTAG(void)
{
    // Enable AFIO clock (needed to remap pins)
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;
    
    // Disable JTAG, keep SWD enabled
    // This frees up PB3, PB4, and PA15
    AFIO->MAPR |= AFIO_MAPR_SWJ_CFG_JTAGDISABLE;
}


int main()
{
	SystemClock_72MHz();
	SysTick_Init();
    valuesInit();
    DisableJTAG();
    SPI1_Slave_Init();
    Encoders_Init();
    TIM2_OneShot_Init();
    ScreenInit();
    while(1)
	{
        newNames = checkPiConnection();
        updateScreen();
        updateValues();
		//Delay_ms(50);
	}
}
