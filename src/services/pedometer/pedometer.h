#pragma once

#include "drivers/imu/imu.h"
#include <stdint.h>

esp_err_t pedometer_read_steps(imu_sensor *imu, uint32_t *steps);