#include "pedometer.h"

esp_err_t pedometer_read_steps(imu_sensor *imu, uint32_t *steps) {
    return imu_read_steps(imu, steps);
}