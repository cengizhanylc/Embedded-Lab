#ifndef MCP4921_SPI_DAC_H
#define MCP4921_SPI_DAC_H

#include <stdint.h>

/* External 12-bit MCP4921 DAC: PA4=CS, PA5=SCK, PA7=SDI.
 * Connect LDAC low for immediate output update (confirm datasheet wiring).
 * VDD, VREF and common ground must follow the DAC datasheet.
 */
void MCP4921_SPI1_Init(void);
void MCP4921_Write12(uint16_t code);

#endif
