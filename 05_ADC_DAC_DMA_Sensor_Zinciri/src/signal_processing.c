#include "signal_processing.h"

#define ADC_MAX_CODE 4095U
#define Q15_ONE      32768
#define HISTOGRAM_BINS 16U

volatile uint32_t g_histogram[HISTOGRAM_BINS] = {0U};
volatile uint32_t g_last_mean_raw = 0U;
volatile uint32_t g_last_min_raw = ADC_MAX_CODE;
volatile uint32_t g_last_max_raw = 0U;
volatile uint16_t g_last_filtered_raw = 0U;
volatile uint32_t g_last_voltage_mv = 0U;
volatile int32_t g_tmp36_temperature_mC = 0;

/* Defaults only: measure actual VDDA/VREF+ and calibrate for precision work. */
volatile int32_t g_adc_offset_counts = 0;
volatile int32_t g_adc_gain_q15 = Q15_ONE;
volatile uint32_t g_adc_reference_mv = 3300U;

static int32_t g_filter_q8 = 0;
static uint8_t g_filter_initialized = 0U;

static uint16_t ADC_ApplyCalibration(uint32_t raw_code)
{
    const int32_t centered = (int32_t)raw_code - g_adc_offset_counts;
    int32_t calibrated = (centered * g_adc_gain_q15) / Q15_ONE;

    if (calibrated < 0) calibrated = 0;
    if (calibrated > (int32_t)ADC_MAX_CODE) calibrated = (int32_t)ADC_MAX_CODE;
    return (uint16_t)calibrated;
}

void Signal_ProcessBlock(const volatile uint16_t *samples, uint32_t count)
{
    uint32_t sum = 0U;
    uint32_t minimum = ADC_MAX_CODE;
    uint32_t maximum = 0U;

    if ((samples == 0) || (count == 0U)) return;

    for (uint32_t i = 0U; i < count; ++i)
    {
        const uint16_t sample = samples[i] & 0x0FFFU;
        const uint32_t bin = ((uint32_t)sample >> 8U) & 0x0FU;
        sum += sample;
        g_histogram[bin]++;
        if (sample < minimum) minimum = sample;
        if (sample > maximum) maximum = sample;
    }

    const uint32_t mean_raw = sum / count;
    const uint16_t calibrated_mean = ADC_ApplyCalibration(mean_raw);

    /* First-order IIR low-pass filter, alpha = 1/8, Q8 internal state. */
    const int32_t target_q8 = (int32_t)calibrated_mean * 256;
    if (g_filter_initialized == 0U)
    {
        g_filter_q8 = target_q8;
        g_filter_initialized = 1U;
    }
    else
    {
        g_filter_q8 += (target_q8 - g_filter_q8) / 8;
    }

    const uint16_t filtered_code = (uint16_t)(g_filter_q8 / 256);
    g_last_mean_raw = mean_raw;
    g_last_min_raw = minimum;
    g_last_max_raw = maximum;
    g_last_filtered_raw = filtered_code;

    /* Endpoint scaling; use measured reference voltage in real measurements. */
    g_last_voltage_mv = ((uint32_t)filtered_code * g_adc_reference_mv) / ADC_MAX_CODE;

    /* TMP36 example only: 500 mV at 0 C, slope 10 mV/C. */
    g_tmp36_temperature_mC = ((int32_t)g_last_voltage_mv - 500) * 100;
}
