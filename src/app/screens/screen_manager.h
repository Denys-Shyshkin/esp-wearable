#pragma once

#include "drivers/button/button.h"
#include "drivers/hr/hr.h"
#include "drivers/imu/imu.h"
#include <stdint.h>

enum Screen_Event {
    ENTER,
    UPDATE,
};

enum Screen {
    STARTUP,
    TIME,
    WEATHER,
    HEART,
    TOTAL_COUNT,
};

extern enum Screen screen_number;
extern const uint8_t MAX_SCREENS_QTY;

void go_screen_up(void);
void go_screen_down(void);
void screen_change(button *btn_up, button *btn_down, bool func_status[]);
void screen_manager(imu_sensor *imu, hr_sensor *hr, bool func_status[]);
bool screen_sleep_allowed(void);