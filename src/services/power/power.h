#pragma once

#include "drivers/button/button.h"

void power_handle_buttons(button *btn_up, button *btn_down);
void power_display_mode_update(void);
bool power_is_display_off(void);
void power_light_sleep_init(void);
void power_light_sleep(button *btn_up, button *btn_down, bool is_allowed);