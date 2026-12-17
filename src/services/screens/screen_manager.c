#include "screen_manager.h"
#include "config/config.h"
#include "drivers/display/display.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "heart_screen.h"
#include "startup_screen.h"
#include "time_screen.h"
#include "weather_screen.h"
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

enum Screen screen_number = STARTUP;
static enum Screen last_screen_number = STARTUP;

const uint8_t MAX_SCREENS_QTY = TOTAL_COUNT - 1;

void go_screen_up() {
    if (screen_number >= MAX_SCREENS_QTY) {
        screen_number = 1;
    } else {
        screen_number++;
    }
}

void go_screen_down() {
    if (screen_number <= 1) {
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

void screen_light_sleep(uint64_t sleep_time) {
    esp_sleep_enable_timer_wakeup(sleep_time);
    esp_light_sleep_start();

    uint32_t wakeup_causes = esp_sleep_get_wakeup_causes();
    uint32_t now = esp_timer_get_time();

    if (wakeup_causes & (1UL << ESP_SLEEP_WAKEUP_GPIO)) {
        if (gpio_get_level(PIN_BUTTON_UP) == 0) {
            if (is_display_inactive || is_display_sleep) {
                display_wakeup();
            } else {
                if (now - last_button_interaction >= BUTTON_DEBOUNCE_US) {
                    go_screen_up();
                }
            }

            last_button_interaction = now;
        }

        if (gpio_get_level(PIN_BUTTON_DOWN) == 0) {
            if (is_display_inactive || is_display_sleep) {
                display_wakeup();
            } else {
                if (now - last_button_interaction >= BUTTON_INTERACTION_TIMEOUT_US) {
                    go_screen_down();
                }
            }

            last_button_interaction = now;
        }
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