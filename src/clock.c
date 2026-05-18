#include "stm32f103xb.h"
#include "clock.h"

volatile uint32_t msTicks = 0;

void SystemClock_72MHz(void)
{
    // Enable HSE (High Speed External oscillator)
    RCC->CR |= RCC_CR_HSEON;
    
    // Wait until HSE is ready
    while(!(RCC->CR & RCC_CR_HSERDY));
    
    // Enable Prefetch Buffer and set Flash latency (2 wait states for 72MHz)
    FLASH->ACR |= FLASH_ACR_PRFTBE;
    FLASH->ACR &= ~FLASH_ACR_LATENCY;
    FLASH->ACR |= FLASH_ACR_LATENCY_2;  // 2 wait states for 48MHz < SYSCLK ≤ 72MHz
    
    // Configure PLL: HSE as source, multiply by 9 (8MHz * 9 = 72MHz)
    RCC->CFGR &= ~RCC_CFGR_PLLSRC;      // Clear PLL source
    RCC->CFGR |= 0x10;   // PLL source = HSE
    
    RCC->CFGR &= ~RCC_CFGR_PLLXTPRE;    // HSE not divided
    
    RCC->CFGR &= ~RCC_CFGR_PLLMULL;     // Clear PLL multiplier
    RCC->CFGR |= RCC_CFGR_PLLMULL9;     // PLL multiplier = 9
    
    // Configure bus clocks
    RCC->CFGR &= ~RCC_CFGR_HPRE;        // AHB prescaler = 1 (72MHz)
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
    
    RCC->CFGR &= ~RCC_CFGR_PPRE1;       // APB1 prescaler = 2 (36MHz, max is 36MHz)
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;
    
    RCC->CFGR &= ~RCC_CFGR_PPRE2;       // APB2 prescaler = 1 (72MHz)
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
    
    // Enable PLL
    RCC->CR |= RCC_CR_PLLON;
    
    // Wait until PLL is ready
    while(!(RCC->CR & RCC_CR_PLLRDY));
    
    // Select PLL as system clock source
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    
    // Wait until PLL is used as system clock
    while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
    
    // Disable HSI (internal oscillator) to save power (optional)
    RCC->CR &= ~RCC_CR_HSION;
    
    // Update SystemCoreClock variable
    SystemCoreClock = 72000000;
}

void SysTick_HandlerFunc(void)
{
    msTicks++;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = msTicks;
    while((msTicks - start) < ms);
}

void SysTick_Init(void)
{
    // Configure SysTick for 1ms interrupts
    SysTick->LOAD = (SystemCoreClock / 1000) - 1;  // 72000 - 1 for 1ms
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |   // Use processor clock
                    SysTick_CTRL_TICKINT_Msk |     // Enable interrupt
                    SysTick_CTRL_ENABLE_Msk;       // Enable SysTick
}