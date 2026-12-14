#include "stm32f4xx.h"
#include "mcp4921_spi_dac.h"

/* Optional external DAC driver. No main() is defined in this file.
 * SPI1 mode 0, MSB first, 8-bit transfers, APB2 clock 84 MHz / 16 = 5.25 MHz.
 */
#define MCP4921_CS_PIN 4U
#define SPI_SR_RXNE (1U << 0U)
#define SPI_SR_TXE  (1U << 1U)
#define SPI_SR_BSY  (1U << 7U)

static void SPI1_WriteByte(uint8_t value)
{
    while ((SPI1->SR & SPI_SR_TXE) == 0U) { /* Wait for TXE. */ }
    *(__IO uint8_t *)&SPI1->DR = value;
    while ((SPI1->SR & SPI_SR_RXNE) == 0U) { /* Wait for received byte. */ }
    (void)*(__IO uint8_t *)&SPI1->DR; /* Drain RX to clear RXNE. */
}

void MCP4921_SPI1_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    /* PA4 = software-controlled CS output. */
    GPIOA->MODER &= ~(3U << (MCP4921_CS_PIN * 2U));
    GPIOA->MODER |=  (1U << (MCP4921_CS_PIN * 2U));

    /* PA5 = SPI1_SCK AF5, PA7 = SPI1_MOSI AF5. */
    GPIOA->MODER &= ~((3U << (5U * 2U)) | (3U << (7U * 2U)));
    GPIOA->MODER |=  ((2U << (5U * 2U)) | (2U << (7U * 2U)));
    GPIOA->AFR[0] &= ~((0xFU << (5U * 4U)) | (0xFU << (7U * 4U)));
    GPIOA->AFR[0] |=  ((5U << (5U * 4U)) | (5U << (7U * 4U)));
    GPIOA->OSPEEDR |= (3U << (5U * 2U)) | (3U << (7U * 2U));
    GPIOA->BSRR = (1U << MCP4921_CS_PIN); /* CS idle high. */

    SPI1->CR1 = 0U;
    SPI1->CR2 = 0U;
    /* MSTR=1, BR=011 (/16), SSM=1, SSI=1; CPOL/CPHA=0, MSB-first. */
    SPI1->CR1 = (1U << 2U) | (3U << 3U) | (1U << 8U) | (1U << 9U);
    SPI1->CR1 |= (1U << 6U); /* SPI enable. */
}

void MCP4921_Write12(uint16_t code)
{
    if (code > 4095U) code = 4095U;

    /* A/B=0, BUF=0, GA=1 (1x), SHDN=1 (active), followed by 12-bit data. */
    const uint16_t frame = (uint16_t)(0x3000U | (code & 0x0FFFU));
    while ((SPI1->SR & SPI_SR_BSY) != 0U) { /* Wait for bus idle. */ }

    GPIOA->BSRR = (1U << (MCP4921_CS_PIN + 16U)); /* CS low. */
    SPI1_WriteByte((uint8_t)(frame >> 8U));
    SPI1_WriteByte((uint8_t)(frame & 0xFFU));
    while ((SPI1->SR & SPI_SR_BSY) != 0U) { /* Wait for last clock edge. */ }
    GPIOA->BSRR = (1U << MCP4921_CS_PIN); /* CS high. */
}
