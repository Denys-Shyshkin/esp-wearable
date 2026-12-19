#include "hr.h"
#include "drivers/i2c/i2c.h"
#include "esp_log.h"
#include "utils/moving_average.h"

#define I2C_ADDR 0x57
#define PART_ID_ADDR 0xFF
#define REV_ID_ADDR 0xFE
#define FIFO_WR_PTR_ADDR 0x04
#define FIFO_OVF_COUNTER_ADDR 0x05
#define FIFO_RD_PTR_ADDR 0x06
#define FIFO_DATA_ADDR 0x07

// FIFO_ROLLOVER_EN = 1
#define FIFO_CONFIG_VALUE 0x10
#define FIFO_CONFIG_ADDR 0x08

// SPO2_ADC_RGE  = 00  - 2048 nA full scale ADC range
// SPO2_SR       = 001 - 100 samples per sec
// LED_PW        = 11  - 411 µs pulse width with 18-bit ADC resolution
#define SPO2_CONFIG_VALUE 0x07
#define SPO2_CONFIG_ADDR 0x0A // config used for SpO2 and heart-rate modes

#define MODE_CONFIG_HR_ONLY 0x02
#define MODE_CONFIG_RESET 0x40
#define MODE_CONFIG_ADDR 0x09

// 0x10 = 16 × 0.2 mA = 3.2 mA
#define PULSE_AMPLITUDE_1_VALUE 0x10
#define PULSE_AMPLITUDE_1_ADDR 0x0C

#define HR_ALPHA 0.02f // smoothing factor
#define BEAT_THRESHOLD_UPPER 50
#define BEAT_THRESHOLD_LOWER -50
#define DETECTION_THRESHOLD 9500
#define BPM_AVERAGE_TIME_US (5 * 1000 * 1000)
#define SIGNAL_CALMING_DELAY_US (1 * 1000 * 1000)
#define SMA_WINDOW_SIZE 8
#define INTERVAL_WINDOW_SIZE 20

#define HR_SAMPLE_PERIOD_US 10000
#define HR_FIFO_DEPTH 32
#define MIN_BEAT_INTERVAL_US 300000  // 200 BPM
#define MAX_BEAT_INTERVAL_US 2000000 // 30 BPM

#define OUTLIER_TOLERANCE 0.3f // ±30%

#define MOVING_AVERAGE_INIT {.sample_buffer = {0}, .window_size = SMA_WINDOW_SIZE, .buffer_index = 0, .samples_filled = 0, .running_sum = 0}

static const char *TAG = "HR";

static bool is_first_read = true;

static uint32_t hr_combine_fifo_data(uint8_t byte0, uint8_t byte1, uint8_t byte2) {
    return ((uint32_t)(byte0 & 0x03) << 16) | ((uint32_t)byte1 << 8) | (uint32_t)byte2;
}

static esp_err_t hr_setup(i2c_master_bus_handle_t *bus, hr_sensor *hr) {
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = I2C_ADDR,
        .scl_speed_hz = 100000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(*bus, &dev_cfg, &hr->i2c_dev));

    uint8_t part_id;
    esp_err_t part_id_error = i2c_read_regs(hr->i2c_dev, PART_ID_ADDR, &part_id, 1);
    ESP_LOGI(TAG, "Part ID: 0x%02X", part_id);
    if (part_id_error != ESP_OK) {
        return part_id_error;
    }

    uint8_t rev_id;
    esp_err_t rev_id_error = i2c_read_regs(hr->i2c_dev, REV_ID_ADDR, &rev_id, 1);
    ESP_LOGI(TAG, "Revision ID: 0x%02X", rev_id);
    if (rev_id_error != ESP_OK) {
        return rev_id_error;
    }

    return ESP_OK;
}

static esp_err_t hr_reset(hr_sensor *hr) {
    esp_err_t reset_error = i2c_write_single_reg(hr->i2c_dev, MODE_CONFIG_ADDR, MODE_CONFIG_RESET);
    if (reset_error != ESP_OK) {
        return reset_error;
    }

    return ESP_OK;
}

static esp_err_t hr_controls_config(hr_sensor *hr) {
    return i2c_write_single_reg(hr->i2c_dev, SPO2_CONFIG_ADDR, SPO2_CONFIG_VALUE);
}

static esp_err_t hr_mode_config(hr_sensor *hr) {
    uint8_t mode_config;
    esp_err_t mode_read_error = i2c_read_regs(hr->i2c_dev, MODE_CONFIG_ADDR, &mode_config, 1);
    if (mode_read_error != ESP_OK) {
        return mode_read_error;
    }

    mode_config |= MODE_CONFIG_HR_ONLY;
    esp_err_t mode_write_error = i2c_write_single_reg(hr->i2c_dev, MODE_CONFIG_ADDR, mode_config);
    if (mode_write_error != ESP_OK) {
        return mode_write_error;
    }

    return ESP_OK;
}

static esp_err_t hr_pulse_amplitude(hr_sensor *hr) {
    uint8_t pulse_amplitude;
    esp_err_t pa_read_error = i2c_read_regs(hr->i2c_dev, PULSE_AMPLITUDE_1_ADDR, &pulse_amplitude, 1);
    if (pa_read_error != ESP_OK) {
        return pa_read_error;
    }

    pulse_amplitude |= PULSE_AMPLITUDE_1_VALUE;
    esp_err_t pa_write_error = i2c_write_single_reg(hr->i2c_dev, PULSE_AMPLITUDE_1_ADDR, pulse_amplitude);
    if (pa_write_error != ESP_OK) {
        return pa_write_error;
    }

    return ESP_OK;
}

static esp_err_t hr_fifo_config(hr_sensor *hr) {
    uint8_t fifo_config;
    esp_err_t fifo_config_read_error = i2c_read_regs(hr->i2c_dev, FIFO_CONFIG_ADDR, &fifo_config, 1);
    if (fifo_config_read_error != ESP_OK) {
        return fifo_config_read_error;
    }

    fifo_config |= FIFO_CONFIG_VALUE;
    esp_err_t fifo_config_write_error = i2c_write_single_reg(hr->i2c_dev, FIFO_CONFIG_ADDR, fifo_config);
    if (fifo_config_write_error != ESP_OK) {
        return fifo_config_write_error;
    }

    return ESP_OK;
}

esp_err_t hr_init(i2c_master_bus_handle_t *bus, hr_sensor *hr) {
    esp_err_t setup_error = hr_setup(bus, hr);
    if (setup_error != ESP_OK) {
        return setup_error;
    }

    esp_err_t reset_error = hr_reset(hr);
    if (reset_error != ESP_OK) {
        return reset_error;
    }

    esp_err_t controls_config_error = hr_controls_config(hr);
    if (controls_config_error != ESP_OK) {
        return controls_config_error;
    }

    esp_err_t mode_config_error = hr_mode_config(hr);
    if (mode_config_error != ESP_OK) {
        return mode_config_error;
    }

    esp_err_t amplitude_error = hr_pulse_amplitude(hr);
    if (amplitude_error != ESP_OK) {
        return amplitude_error;
    }

    esp_err_t fifo_error = hr_fifo_config(hr);
    if (fifo_error != ESP_OK) {
        return fifo_error;
    }

    return ESP_OK;
}

esp_err_t hr_read_raw(hr_sensor *hr, bool *is_available, int *raw) {
    *is_available = false;

    uint8_t wr_ptr;
    esp_err_t wr_ptr_error = i2c_read_regs(hr->i2c_dev, FIFO_WR_PTR_ADDR, &wr_ptr, 1);
    if (wr_ptr_error != ESP_OK) {
        return wr_ptr_error;
    }

    uint8_t rd_ptr;
    esp_err_t rd_ptr_error = i2c_read_regs(hr->i2c_dev, FIFO_RD_PTR_ADDR, &rd_ptr, 1);
    if (rd_ptr_error != ESP_OK) {
        return rd_ptr_error;
    }

    if (wr_ptr == rd_ptr) {
        return ESP_OK;
    }

    uint8_t fifo_data[3];
    esp_err_t data_error = i2c_read_regs(hr->i2c_dev, FIFO_DATA_ADDR, fifo_data, 3);
    if (data_error != ESP_OK) {
        return data_error;
    }

    *raw = hr_combine_fifo_data(fifo_data[0], fifo_data[1], fifo_data[2]);
    *is_available = true;

    return ESP_OK;
}

static int64_t hr_filter_data(uint32_t *raw) {
    static float dc_estimate;

    float sample = (float)*raw;

    if (is_first_read) {
        is_first_read = false;
        dc_estimate = sample;
    }

    dc_estimate = dc_estimate + HR_ALPHA * (sample - dc_estimate);

    return sample - dc_estimate;
}

static uint32_t hr_interval_to_bpm(int64_t *interval_time) {
    return 60 * 1000 * 1000 / *interval_time;
}

static uint32_t hr_drop_outlier_interval(const uint32_t *intervals, uint8_t qty) {
    uint32_t sorted[INTERVAL_WINDOW_SIZE];
    for (uint8_t i = 0; i < qty; i++) {
        sorted[i] = intervals[i];
    }

    for (uint8_t i = 1; i < qty; i++) {
        uint32_t key = sorted[i];
        int8_t j = i - 1;
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }

    uint32_t median = sorted[qty / 2];
    uint32_t tolerance = median * OUTLIER_TOLERANCE;

    // Average only intervals close to the median
    uint64_t sum = 0;
    uint8_t kept = 0;
    for (uint8_t i = 0; i < qty; i++) {
        if (sorted[i] >= median - tolerance && sorted[i] <= median + tolerance) {
            sum += sorted[i];
            kept++;
        }
    }

    return sum / kept;
}

esp_err_t hr_read_bpm(hr_sensor *hr, bool *is_measuring, uint32_t *bpm) {
    static int64_t touch_detected_time = 0;
    static bool rising_state = false;
    static int64_t last_beat_time = 0;
    static int64_t last_bpm_record = 0;
    static bool buffer_full = false;
    static uint32_t interval_buffer[INTERVAL_WINDOW_SIZE] = {0};
    static uint8_t buffer_index = 0;
    static moving_average_t hr_ma = MOVING_AVERAGE_INIT;
    static int64_t sample_time = 0;

    for (int sample_idx = 0; sample_idx < HR_FIFO_DEPTH; sample_idx++) {
        bool is_available;
        int raw;

        esp_err_t raw_error = hr_read_raw(hr, &is_available, &raw);
        if (raw_error != ESP_OK) {
            return raw_error;
        }

        if (!is_available) {
            break;
        }

        sample_time += HR_SAMPLE_PERIOD_US;
        int64_t now = sample_time;

        if (raw > DETECTION_THRESHOLD) {
            *is_measuring = true;

            if (touch_detected_time == 0) {
                touch_detected_time = now;
            }
            uint32_t smooth = moving_average(&hr_ma, raw);
            int64_t filtered = hr_filter_data(&smooth);

            if (now - touch_detected_time >= SIGNAL_CALMING_DELAY_US) {
                if (rising_state && filtered > BEAT_THRESHOLD_UPPER) {
                    rising_state = false;

                    if (last_beat_time != 0) {
                        int64_t interval = now - last_beat_time;
                        if (interval >= MIN_BEAT_INTERVAL_US && interval <= MAX_BEAT_INTERVAL_US) {
                            interval_buffer[buffer_index] = interval;

                            buffer_index++;

                            if (buffer_index >= INTERVAL_WINDOW_SIZE) {
                                buffer_index = 0;
                                buffer_full = true;
                            }
                        }
                    }

                    last_beat_time = now;
                } else if (!rising_state && filtered < BEAT_THRESHOLD_LOWER) {
                    rising_state = true;
                }

                if (now - last_bpm_record >= BPM_AVERAGE_TIME_US) {
                    uint8_t intervals_qty = buffer_full ? INTERVAL_WINDOW_SIZE : (buffer_index > 1 ? buffer_index - 1 : 0);

                    if (intervals_qty > 0) {
                        int64_t avg_interval_time = hr_drop_outlier_interval(interval_buffer, intervals_qty);
                        *bpm = hr_interval_to_bpm(&avg_interval_time);

                        ESP_LOGI(TAG, "BPM: %ld | intervals: %d", *bpm, intervals_qty);
                    }

                    last_bpm_record = now;
                }
            }
        } else {
            *is_measuring = false;

            touch_detected_time = 0;
            buffer_index = 0;
            last_beat_time = 0;
            buffer_full = false;

            is_first_read = true;
            hr_ma = (moving_average_t)MOVING_AVERAGE_INIT;
            rising_state = false;

            for (int i = 0; i < INTERVAL_WINDOW_SIZE; i++) {
                interval_buffer[i] = 0;
            }
        }
    }

    return ESP_OK;
}

bool hr_sensor_init(i2c_master_bus_handle_t *bus, hr_sensor *hr) {
    esp_err_t hr_init_error = hr_init(bus, hr);

    if (hr_init_error != ESP_OK) {
        ESP_LOGI(TAG, "HR initialization failed: %s", esp_err_to_name(hr_init_error));
        return false;
    }

    return true;
}