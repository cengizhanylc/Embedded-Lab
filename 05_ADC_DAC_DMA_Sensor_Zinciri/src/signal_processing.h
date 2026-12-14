#ifndef SIGNAL_PROCESSING_H
#define SIGNAL_PROCESSING_H

#include <stdint.h>

/* The samples pointer refers directly to a completed half of the DMA buffer. */
void Signal_ProcessBlock(const volatile uint16_t *samples, uint32_t count);

extern volatile uint32_t g_histogram[16];
extern volatile uint32_t g_last_mean_raw;
extern volatile uint32_t g_last_min_raw;
extern volatile uint32_t g_last_max_raw;
extern volatile uint16_t g_last_filtered_raw;
extern volatile uint32_t g_last_voltage_mv;
extern volatile int32_t g_tmp36_temperature_mC;

/* Set these from measured reference points, not by guesswork. */
extern volatile int32_t g_adc_offset_counts;
extern volatile int32_t g_adc_gain_q15;
extern volatile uint32_t g_adc_reference_mv;

#endif
