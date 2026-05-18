#include "stm32f103xb.h"
#include "encoder.h"
#include "common.h"

extern uint8_t numValues;
extern uint8_t values[];
extern char valuesChanged[];

// Encoder structure
typedef struct {
    uint16_t clk_pin_mask;
    uint8_t clk_pin_num;
    uint16_t dt_pin_mask;
    volatile int32_t count;
    uint8_t last_clk_state;
} Encoder_t;

// Define 5 encoders - all on Port B, pins 7 and above
Encoder_t encoders[5];

void Encoders_Init(void)
{
    // Enable clocks
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    
    // ===== Encoder 0: PB7 (CLK), PB8 (DT) - uses EXTI7 =====
    encoders[0].clk_pin_mask = GPIO_IDR_IDR7;
    encoders[0].clk_pin_num = 7;
    encoders[0].dt_pin_mask = GPIO_IDR_IDR8;
    encoders[0].count = 0;
    
    // ===== Encoder 1: PB9 (CLK), PB10 (DT) - uses EXTI9 =====
    encoders[1].clk_pin_mask = GPIO_IDR_IDR9;
    encoders[1].clk_pin_num = 9;
    encoders[1].dt_pin_mask = GPIO_IDR_IDR10;
    encoders[1].count = 0;
    
    // ===== Encoder 2: PB11 (CLK), PB12 (DT) - uses EXTI11 =====
    encoders[2].clk_pin_mask = GPIO_IDR_IDR11;
    encoders[2].clk_pin_num = 11;
    encoders[2].dt_pin_mask = GPIO_IDR_IDR12;
    encoders[2].count = 0;
    
    // ===== Encoder 3: PB13 (CLK), PB14 (DT) - uses EXTI13 =====
    encoders[3].clk_pin_mask = GPIO_IDR_IDR13;
    encoders[3].clk_pin_num = 13;
    encoders[3].dt_pin_mask = GPIO_IDR_IDR14;
    encoders[3].count = 0;
    
    // ===== Encoder 4: PB15 (CLK), PA15 (DT) - uses EXTI15 =====
    // Note: We need to use PA15 for the last DT pin since PB only goes to 15
    // Alternative: use polling or fewer encoders
    encoders[4].clk_pin_mask = GPIO_IDR_IDR15;
    encoders[4].clk_pin_num = 15;
    encoders[4].dt_pin_mask = GPIO_IDR_IDR15;  // Will read from GPIOA for this one
    encoders[4].count = 0;
    
    // Configure PB7 as input with pull-up
    GPIOB->CRL &= ~GPIO_CRL_MODE7;
    GPIOB->CRL &= ~GPIO_CRL_CNF7;
    GPIOB->CRL |= GPIO_CRL_CNF7_1;
    GPIOB->ODR |= GPIO_ODR_ODR7;
    
    // Configure PB8-PB15 as inputs with pull-up
    GPIOB->CRH &= ~(GPIO_CRH_MODE8 | GPIO_CRH_MODE9 | GPIO_CRH_MODE10 | GPIO_CRH_MODE11 |
                    GPIO_CRH_MODE12 | GPIO_CRH_MODE13 | GPIO_CRH_MODE14 | GPIO_CRH_MODE15);
    GPIOB->CRH &= ~(GPIO_CRH_CNF8 | GPIO_CRH_CNF9 | GPIO_CRH_CNF10 | GPIO_CRH_CNF11 |
                    GPIO_CRH_CNF12 | GPIO_CRH_CNF13 | GPIO_CRH_CNF14 | GPIO_CRH_CNF15);
    GPIOB->CRH |= (GPIO_CRH_CNF8_1 | GPIO_CRH_CNF9_1 | GPIO_CRH_CNF10_1 | GPIO_CRH_CNF11_1 |
                   GPIO_CRH_CNF12_1 | GPIO_CRH_CNF13_1 | GPIO_CRH_CNF14_1 | GPIO_CRH_CNF15_1);
    GPIOB->ODR |= (GPIO_ODR_ODR8 | GPIO_ODR_ODR9 | GPIO_ODR_ODR10 | GPIO_ODR_ODR11 |
                   GPIO_ODR_ODR12 | GPIO_ODR_ODR13 | GPIO_ODR_ODR14 | GPIO_ODR_ODR15);
    
    // Configure PA15 as input with pull-up (for encoder 4 DT pin)
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
    GPIOA->CRH &= ~GPIO_CRH_MODE15;
    GPIOA->CRH &= ~GPIO_CRH_CNF15;
    GPIOA->CRH |= GPIO_CRH_CNF15_1;
    GPIOA->ODR |= GPIO_ODR_ODR15;
    
    // Configure EXTI lines - all from Port B
    // EXTI7 -> PB7
    AFIO->EXTICR[1] &= ~AFIO_EXTICR2_EXTI7;
    AFIO->EXTICR[1] |= AFIO_EXTICR2_EXTI7_PB;
    
    // EXTI9 -> PB9
    AFIO->EXTICR[2] &= ~AFIO_EXTICR3_EXTI9;
    AFIO->EXTICR[2] |= AFIO_EXTICR3_EXTI9_PB;
    
    // EXTI11 -> PB11
    AFIO->EXTICR[2] &= ~AFIO_EXTICR3_EXTI11;
    AFIO->EXTICR[2] |= AFIO_EXTICR3_EXTI11_PB;
    
    // EXTI13 -> PB13
    AFIO->EXTICR[3] &= ~AFIO_EXTICR4_EXTI13;
    AFIO->EXTICR[3] |= AFIO_EXTICR4_EXTI13_PB;
    
    // EXTI15 -> PB15
    AFIO->EXTICR[3] &= ~AFIO_EXTICR4_EXTI15;
    AFIO->EXTICR[3] |= AFIO_EXTICR4_EXTI15_PB;
    
    // Enable interrupts on both edges for all encoder CLK pins
    EXTI->IMR |= EXTI_IMR_MR7 | EXTI_IMR_MR9 | EXTI_IMR_MR11 | 
                 EXTI_IMR_MR13 | EXTI_IMR_MR15;
    
    EXTI->RTSR |= EXTI_RTSR_TR7 | EXTI_RTSR_TR9 | EXTI_RTSR_TR11 | 
                  EXTI_RTSR_TR13 | EXTI_RTSR_TR15;
    
    EXTI->FTSR |= EXTI_FTSR_TR7 | EXTI_FTSR_TR9 | EXTI_FTSR_TR11 | 
                  EXTI_FTSR_TR13 | EXTI_FTSR_TR15;
    
    // Read initial states
    for(int i = 0; i < 4; i++)
    {
        encoders[i].last_clk_state = (GPIOB->IDR & encoders[i].clk_pin_mask) ? 1 : 0;
    }
    // Encoder 4 uses PA15 for DT
    encoders[4].last_clk_state = (GPIOB->IDR & encoders[4].clk_pin_mask) ? 1 : 0;
    
    // Enable NVIC interrupts
    // EXTI9_5 handles EXTI7 and EXTI9 (encoders 0, 1)
    NVIC->ISER[EXTI9_5_IRQn >> 5] = (1 << (EXTI9_5_IRQn & 0x1F));
    NVIC->IP[EXTI9_5_IRQn] = (2 << 4);  // Priority 2
    
    // EXTI15_10 handles EXTI11, EXTI13, EXTI15 (encoders 2, 3, 4)
    NVIC->ISER[EXTI15_10_IRQn >> 5] = (1 << (EXTI15_10_IRQn & 0x1F));
    NVIC->IP[EXTI15_10_IRQn] = (2 << 4);  // Priority 2
}

// Process encoder in interrupt (encoders 0-3 use only Port B)
static inline void Process_Encoder(Encoder_t *enc)
{
    uint8_t clk_state = (GPIOB->IDR & enc->clk_pin_mask) ? 1 : 0;
    uint8_t dt_state = (GPIOB->IDR & enc->dt_pin_mask) ? 1 : 0;
    
    // Detect edge direction
    if(clk_state != enc->last_clk_state)
    {
        if(clk_state == 1)  // Rising edge
        {
            if(dt_state == 0)
                enc->count++;  // Clockwise
            else
                enc->count--;  // Counter-clockwise
        }
        else  // Falling edge
        {
            if(dt_state == 1)
                enc->count++;  // Clockwise
            else
                enc->count--;  // Counter-clockwise
        }
        
        enc->last_clk_state = clk_state;
    }
}

// Process encoder 4 (uses PA15 for DT)
static inline void Process_Encoder4(Encoder_t *enc)
{
    uint8_t clk_state = (GPIOB->IDR & enc->clk_pin_mask) ? 1 : 0;
    uint8_t dt_state = (GPIOA->IDR & GPIO_IDR_IDR15) ? 1 : 0;  // Read from PA15
    
    // Detect edge direction
    if(clk_state != enc->last_clk_state)
    {
        if(clk_state == 1)  // Rising edge
        {
            if(dt_state == 0)
                enc->count++;  // Clockwise
            else
                enc->count--;  // Counter-clockwise
        }
        else  // Falling edge
        {
            if(dt_state == 1)
                enc->count++;  // Clockwise
            else
                enc->count--;  // Counter-clockwise
        }
        
        enc->last_clk_state = clk_state;
    }
}

// Shared interrupt handler for EXTI5-9 (Encoders 0, 1)
void EXTI9_5_IRQHandlerFunc(void)
{
    // Check which EXTI line triggered
    uint32_t pr = EXTI->PR;
    
    if(pr & EXTI_PR_PR7)  // Encoder 0 (PB7)
    {
        Process_Encoder(&encoders[0]);
        EXTI->PR = EXTI_PR_PR7;  // Clear flag
    }
    
    if(pr & EXTI_PR_PR9)  // Encoder 1 (PB9)
    {
        Process_Encoder(&encoders[1]);
        EXTI->PR = EXTI_PR_PR9;
    }
}

// Shared interrupt handler for EXTI10-15 (Encoders 2, 3, 4)
void EXTI15_10_IRQHandlerFunc(void)
{
    uint32_t pr = EXTI->PR;
    
    if(pr & EXTI_PR_PR11)  // Encoder 2 (PB11)
    {
        Process_Encoder(&encoders[2]);
        EXTI->PR = EXTI_PR_PR11;
    }
    
    if(pr & EXTI_PR_PR13)  // Encoder 3 (PB13)
    {
        Process_Encoder(&encoders[3]);
        EXTI->PR = EXTI_PR_PR13;
    }
    
    if(pr & EXTI_PR_PR15)  // Encoder 4 (PB15)
    {
        Process_Encoder4(&encoders[4]);  // Special handling for PA15 DT pin
        EXTI->PR = EXTI_PR_PR15;
    }
}

// Get encoder count
int32_t Encoder_GetCount(uint8_t encoder_num)
{
    if(encoder_num >= 5) return 0;
    return encoders[encoder_num].count;
}

// Reset encoder count
void Encoder_Reset(uint8_t encoder_num)
{
    if(encoder_num >= 5) return;
    encoders[encoder_num].count = 0;
}

// Reset all encoders
void Encoders_ResetAll(void)
{
    for(int i = 0; i < 5; i++)
    {
        encoders[i].count = 0;
    }
}

// Get all encoder counts at once
void Encoders_GetAllCounts(int32_t *counts)
{
    for(int i = 0; i < 5; i++)
    {
        counts[i] = encoders[i].count;
    }
}

void updateValues(void)
{
    int32_t counts[VALUES_SIZE];
    Encoders_GetAllCounts(counts);
    for(int i = 0; i < numValues; i++)
    {
        if(counts[i] != 0)
        {
            int valueSelect = i + 1;
            int32_t newValue = (int32_t)values[valueSelect] + counts[i];
            if(newValue > 255)
            {
                values[valueSelect] = 255;
            }
            else if (newValue < 0)
            {
                values[valueSelect] = 0;
            }
            else
            {
                values[valueSelect] = newValue;
            }
            valuesChanged[valueSelect] = 1;
        }

    }
    Encoders_ResetAll();
}