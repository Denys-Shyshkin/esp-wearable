#include "bpm.h"
#include "esp_log.h"
#include "utils/moving_average.h"

#define HR_ALPHA 0.02f // smoothing factor
#define BEAT_THRESHOLD_UPPER 50
#define BEAT_THRESHOLD_LOWER -50
#define DETECTION_THRESHOLD 9500
#define BPM_AVERAGE_TIME_US (5 * 1000 * 1000)
#define SIGNAL_CALMING_DELAY_US (1 * 1000 * 1000)
#define SMA_WINDOW_SIZE 8
#define INTERVAL_WINDOW_SIZE 20

#define MIN_BEAT_INTERVAL_US 300000  // 200 BPM
#define MAX_BEAT_INTERVAL_US 2000000 // 30 BPM

#define OUTLIER_TOLERANCE 0.3f // ±30%

#define MOVING_AVERAGE_INIT {.sample_buffer = {0}, .window_size = SMA_WINDOW_SIZE, .buffer_index = 0, .samples_filled = 0, .running_sum = 0}

static const char *TAG = "BPM";

static bool is_first_read = true;

static int64_t bpm_filter_data(uint32_t *raw) {
    static float dc_estimate;

    float sample = (float)*raw;

    if (is_first_read) {
        is_first_read = false;
        dc_estimate = sample;
    }

    dc_estimate = dc_estimate + HR_ALPHA * (sample - dc_estimate);

    return sample - dc_estimate;
}

static uint32_t bpm_convert_interval(int64_t *interval_time) {
    return 60 * 1000 * 1000 / *interval_time;
}

static uint32_t bpm_drop_outlier_interval(const uint32_t *intervals, uint8_t qty) {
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

esp_err_t bpm_read(hr_sensor *hr, bool *is_measuring, uint32_t *bpm) {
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
            int64_t filtered = bpm_filter_data(&smooth);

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
                        int64_t avg_interval_time = bpm_drop_outlier_interval(interval_buffer, intervals_qty);
                        *bpm = bpm_convert_interval(&avg_interval_time);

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