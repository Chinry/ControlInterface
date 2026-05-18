#include "stm32f103xb.h"
#include "common.h"

#define SPI_BUFFER_SIZE 128
volatile uint8_t spi_rx_buffer[SPI_BUFFER_SIZE];
volatile uint8_t spi_tx_buffer[SPI_BUFFER_SIZE];
volatile uint8_t spi_rx_index = 0;
volatile uint8_t spi_tx_index = 0;
volatile uint8_t spi_data_ready = 0;
volatile uint8_t spi_tx_size = 0;
extern uint8_t values[VALUES_SIZE + 1];
extern uint8_t names[NAMES_SIZE]; 
extern uint8_t numNames;
extern uint8_t numValues;

uint8_t length = 0;
uint8_t rcvData[SPI_BUFFER_SIZE];
uint8_t leftOffAt = 0;

void SPI1_Slave_Init(void)
{
    // Enable clocks
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;   // GPIOA
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;   // SPI1
    
    // Configure SPI1 pins
    // PA4 (NSS)  - Input floating (slave mode)
    // PA5 (SCK)  - Input floating
    // PA6 (MISO) - Alternate function push-pull (output from slave)
    // PA7 (MOSI) - Input floating
    
    GPIOA->CRL &= ~(GPIO_CRL_CNF4 | GPIO_CRL_MODE4);   // PA4 NSS
    GPIOA->CRL |= GPIO_CRL_CNF4_0;                      // Input floating
    
    GPIOA->CRL &= ~(GPIO_CRL_CNF5 | GPIO_CRL_MODE5);   // PA5 SCK
    GPIOA->CRL |= GPIO_CRL_CNF5_0;                      // Input floating
    
    GPIOA->CRL &= ~(GPIO_CRL_CNF6 | GPIO_CRL_MODE6);   // PA6 MISO
    GPIOA->CRL |= GPIO_CRL_CNF6_1 | GPIO_CRL_MODE6;    // Alt func push-pull, 50MHz
    
    GPIOA->CRL &= ~(GPIO_CRL_CNF7 | GPIO_CRL_MODE7);   // PA7 MOSI
    GPIOA->CRL |= GPIO_CRL_CNF7_0;                      // Input floating
    
    // Configure SPI1 as slave
    SPI1->CR1 = 0;  // Clear all settings
    
    // SPI Configuration:
    // - Slave mode (MSTR = 0)
    // - CPOL = 0, CPHA = 0 (Mode 0)
    // - 8-bit data frame
    // - MSB first
    // - Software slave management disabled (use hardware NSS)
    
    SPI1->CR1 &= ~SPI_CR1_MSTR;         // Slave mode
    SPI1->CR1 &= ~SPI_CR1_CPOL;         // Clock polarity low when idle
    SPI1->CR1 &= ~SPI_CR1_CPHA;         // First clock transition is first data capture
    SPI1->CR1 &= ~SPI_CR1_DFF;          // 8-bit data frame
    SPI1->CR1 &= ~SPI_CR1_LSBFIRST;     // MSB first
    SPI1->CR1 &= ~SPI_CR1_SSM;          // Hardware NSS management
    SPI1->CR2 |= SPI_CR2_SSOE;          // SS output enable (for slave)
    
    // Enable RXNE interrupt
    SPI1->CR2 |= SPI_CR2_RXNEIE;
    
    // Enable SPI1 interrupt in NVIC
    NVIC->ISER[SPI1_IRQn >> 5] = (1 << (SPI1_IRQn & 0x1F));
    NVIC->IP[SPI1_IRQn] = (2 << 4);  // Priority 2
    
    // Enable SPI
    SPI1->CR1 |= SPI_CR1_SPE;

}

void SPI1_IRQHandlerFunc(void)
{
    // Receive interrupt
    if(SPI1->SR & SPI_SR_RXNE)
    {
        uint8_t received = SPI1->DR;  // Reading DR clears RXNE flag
        
        if(spi_rx_index < SPI_BUFFER_SIZE)
        {
            spi_rx_buffer[spi_rx_index++] = received;
        }
        
        // Send response data
        if(spi_tx_index < spi_tx_size)
        {
            SPI1->DR = spi_tx_buffer[spi_tx_index++];
        }
        else
        {
            SPI1->DR = 0x00;  // Send dummy byte if no data
        }
    }
    
    // Check for errors
    if(SPI1->SR & SPI_SR_OVR)  // Overrun error
    {
        volatile uint8_t dummy = SPI1->DR;  // Clear OVR flag
        dummy = SPI1->SR;
        (void)dummy;
    }
}

// Prepare data to send to Raspberry Pi
void SPI_PrepareTxData(volatile uint8_t *data, uint8_t length)
{
    spi_tx_size = length;
    spi_tx_index = 0;
    for(uint8_t i = 0; i < length && i < SPI_BUFFER_SIZE; i++)
    {
        spi_tx_buffer[i] = data[i];
    }
}

// Check if data received from Raspberry Pi
uint8_t SPI_DataAvailable(void)
{
    return spi_rx_index > 0 && (GPIOA->IDR & GPIO_IDR_IDR4);
}

// Get received data
void SPI_GetRxData(uint8_t *data, uint8_t *length)
{
    *length = spi_rx_index;
    for(uint8_t i = 0; i < spi_rx_index; i++)
    {
        data[i] = spi_rx_buffer[i];
    }
    spi_rx_index = 0;  // Reset buffer
}

int readDefaultValues(uint8_t **pos)
{
    if((rcvData + length) - *pos < numValues + 1)
    {
        return 1;
    }
    (*pos)++;
    for (int i = 1; i < numValues + 1; i++)
    {
        values[i] = **pos;
        (*pos)++;
    }
    return 0;
}

int readNames(uint8_t **pos)
{
    if((rcvData + length) - *pos < 2)
    {
        return 1;
    }
    (*pos)++;
    numNames = **pos;
    (*pos)++;
    if((rcvData + length) - *pos < numNames)
    {
        (*pos) -= 2;
        return 1;
    }
    numValues = (numNames / 16) - 1;
    for (int i = 0; i < numNames; i++)
    {
        names[i] = **pos;
        (*pos)++;
    }
    return 0;
}

void sendValues(void)
{
    SPI_PrepareTxData(values, VALUES_SIZE + 1);
}


char checkPiConnection(void)
{
    char newNames = 0;
    if (SPI_DataAvailable())
    {
        SPI_GetRxData(rcvData + leftOffAt, &length);
        length += leftOffAt;
        uint8_t *pos = rcvData;
        char quit = 0;
        leftOffAt = 0;
        while(pos < rcvData + length && !quit)
        {
            enum Header header = (enum Header)*pos;
            
            switch(header)
            {
            case DEFAULT:
                quit = readDefaultValues(&pos);
                break;
            case NAMES:
                quit = readNames(&pos);
                newNames = newNames || !quit;
                break;
            case VALUES:
                pos++;
                sendValues();
                break;
            default:
                pos++;
                break;
            }
            if(quit)
            {
                uint8_t counter = 0;
                uint8_t *copyAddr = pos;
                while(copyAddr < rcvData + length)
                {
                    rcvData[counter] = *copyAddr;
                    counter++;
                    copyAddr++;
                }
                leftOffAt = counter;
            }
        }
    }
    return newNames;
}