#pragma once

#include <stdbool.h>

extern volatile bool battery_is_charging;

void battery_charge_pin_init(void);
float battery_read_voltage(void);