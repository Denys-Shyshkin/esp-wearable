#pragma once

#include <stdbool.h>
#include <stdint.h>

void battery_level_read(uint8_t *percentage);
bool battery_level_is_charging(void);