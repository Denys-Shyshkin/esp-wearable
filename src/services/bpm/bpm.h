#pragma once

#include "drivers/hr/hr.h"
#include <stdbool.h>
#include <stdint.h>

esp_err_t bpm_read(hr_sensor *hr, bool *is_measuring, uint32_t *bpm);