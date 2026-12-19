#include "adc.h"
#include "driver/gpio.h"
#include "esp_adc/adc_cali_scheme.h"
#include "utils/moving_average.h"

#define SMA_WINDOW_SIZE 50

adc_oneshot_unit_handle_t adc_handle;
adc_cali_handle_t adc_cali_handle;

void adc_init(adc_channel_t chan) {
    adc_oneshot_unit_init_cfg_t init_cfg = {.unit_id = ADC_UNIT_1};

    adc_oneshot_new_unit(&init_cfg, &adc_handle);

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };

    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_handle, chan, &chan_cfg));

    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = ADC_UNIT_1,
        .chan = chan,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cali_cfg, &adc_cali_handle));
}

void adc_read_cali_voltage(adc_channel_t chan, int *voltage_mv) {
    int raw;
    static int last_read_voltage = 0;
    static moving_average_t adc_ma = {
        .sample_buffer = {0},
        .window_size = SMA_WINDOW_SIZE,
        .buffer_index = 0,
        .samples_filled = 0,
        .running_sum = 0,
    };

    esp_err_t read_err = adc_oneshot_read(adc_handle, chan, &raw);
    if (read_err != ESP_OK) {
        *voltage_mv = last_read_voltage;
        return;
    }

    int averaging = moving_average(&adc_ma, raw);

    int voltage = 0;
    esp_err_t cali_err = adc_cali_raw_to_voltage(adc_cali_handle, averaging, &voltage);
    if (cali_err != ESP_OK) {
        *voltage_mv = last_read_voltage;
        return;
    }

    *voltage_mv = voltage;
    last_read_voltage = voltage;
}