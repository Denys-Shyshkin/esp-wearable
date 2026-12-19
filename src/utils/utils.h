#pragma once

#include <stdint.h>

#define MAX_WINDOW_SIZE 100

typedef struct {
    uint32_t sample_buffer[MAX_WINDOW_SIZE];
    uint8_t window_size;
    uint8_t buffer_index;
    uint8_t samples_filled;
    uint32_t running_sum;
} moving_average;

uint32_t utils_moving_average(moving_average *ma, int raw);