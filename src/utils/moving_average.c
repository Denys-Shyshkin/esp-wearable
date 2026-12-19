#include "moving_average.h"

uint32_t moving_average(moving_average_t *ma, int raw) {
    if (ma->window_size > MAX_WINDOW_SIZE || ma->window_size == 0) {
        return raw;
    }

    ma->running_sum -= ma->sample_buffer[ma->buffer_index];
    ma->sample_buffer[ma->buffer_index] = raw;
    ma->running_sum += raw;

    ma->buffer_index++;
    if (ma->buffer_index >= ma->window_size) {
        ma->buffer_index = 0;
    }

    if (ma->samples_filled < ma->window_size) {
        ma->samples_filled++;
    }

    return ma->running_sum / ma->samples_filled;
}