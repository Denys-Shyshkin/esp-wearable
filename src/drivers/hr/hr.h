#pragma once

#include "driver/i2c_master.h"

#define HR_SAMPLE_PERIOD_US 10000 // 100 samples per sec
#define HR_FIFO_DEPTH 32

typedef struct {
    i2c_master_dev_handle_t i2c_dev;
} hr_sensor;

esp_err_t hr_init(i2c_master_bus_handle_t *bus, hr_sensor *hr);
esp_err_t hr_read_raw(hr_sensor *hr, bool *is_available, int *raw);
bool hr_sensor_init(i2c_master_bus_handle_t *bus, hr_sensor *hr);