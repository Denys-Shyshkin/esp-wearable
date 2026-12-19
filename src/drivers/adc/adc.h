#pragma once

#include "esp_adc/adc_oneshot.h"

void adc_init(adc_channel_t chan);
void adc_read_cali_voltage(adc_channel_t chan, int *voltage_mv);