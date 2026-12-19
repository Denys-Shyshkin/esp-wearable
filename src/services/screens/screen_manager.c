#include "screen_manager.h"
#include "config/config.h"
#include "drivers/display/display.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "heart_screen.h"
#include "startup_screen.h"
#include "time_screen.h"
#include "weather_screen.h"

#define SCREEN_SLEEP_TIMEOUT_US (1 * 1000 * 1000)

enum Screen screen_number = STARTUP;
static enum Screen last_screen_number = STARTUP;

const uint8_t MAX_SCREENS_QTY = TOTAL_COUNT - 1;

void go_screen_up() {
    if (screen_number >= MAX_SCREENS_QTY) {
        screen_number = TIME;
    } else {
        screen_number++;
    }
}

void go_screen_down() {
    if (screen_number <= TIME) {
        screen_number = MAX_SCREENS_QTY;
    } else {
        screen_number--;
    }
}

void screen_change(button *btn_up, button *btn_down, bool func_status[]) {
    if (btn_up->is_btn_pressed) {
        btn_up->is_btn_pressed = 0;

        go_screen_up();
    }

    if (btn_down->is_btn_pressed) {
        btn_down->is_btn_pressed = 0;

        if (screen_number == STARTUP) {
            bool has_fails = false;
            for (int i = 0; i < FUNC_TOTAL_COUNT; i++) {
                if (!func_status[i]) {
                    has_fails = true;
                }
            }

            if (has_fails) {
                esp_restart();
            }
        } else {
            go_screen_down();
        }
    }
}

void screen_light_sleep() {
    if (screen_number == TIME || screen_number == WEATHER) {
        esp_sleep_enable_timer_wakeup(SCREEN_SLEEP_TIMEOUT_US);
        esp_light_sleep_start();
    }
}

void screen_manager(imu_sensor *imu, hr_sensor *hr, bool func_status[]) {
    enum Screen_Event event = UPDATE;

    if (screen_number != last_screen_number) {
        event = ENTER;
        last_screen_number = screen_number;
    }

    switch (screen_number) {
    case STARTUP:
        startup_screen(event, func_status);
        break;

    case TIME:
        time_screen(event, imu, func_status);
        break;

    case WEATHER:
        weather_screen(event, func_status);
        break;

    case HEART:
        heart_screen(event, hr, func_status);
        break;

    case TOTAL_COUNT:
        break;
    }
}