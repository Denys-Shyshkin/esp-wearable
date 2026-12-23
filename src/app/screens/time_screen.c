#include "app/app_status.h"
#include "drivers/display/display.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "screen_manager.h"
#include "services/battery_level/battery_level.h"
#include "services/graphics/graphics.h"
#include "services/graphics/icons.h"
#include "services/pedometer/pedometer.h"
#include "services/time/time.h"

// static const char *TAG = "TIME SCREEN";

#define BAT_PERCENTAGE_UPDATE_INTERVAL_US (1 * 60 * 1000 * 1000)

static void draw_bat_percentage(enum Screen_Event event) {
    static uint8_t displayed_percentage;
    static int64_t last_update = 0;
    static bool charging_state_displayed = false;

    uint8_t percentage;
    battery_level_read(&percentage);

    int64_t now = esp_timer_get_time();

    if ((((displayed_percentage > percentage && !battery_level_is_charging()) || (displayed_percentage < percentage && battery_level_is_charging())) &&
         now - last_update >= BAT_PERCENTAGE_UPDATE_INTERVAL_US) ||
        event == ENTER) {
        gfx_fill_rect(98, 10, 70, 15, COLOR_BACKGROUND); // clear percentage
        char percentage_buffer[10];
        snprintf(percentage_buffer, sizeof(percentage_buffer), "%d%%", percentage);
        gfx_draw_text(98, 10, percentage_buffer, COLOR_PRIMARY, 2);

        displayed_percentage = percentage;
        last_update = now;
    }

    if (charging_state_displayed != battery_level_is_charging() || event == ENTER) {
        if (battery_level_is_charging()) {
            gfx_draw_icon(60, 0, charging, COLOR_SUCCESS, 1);
        } else {
            gfx_fill_rect(60, 0, 30, 40, COLOR_BACKGROUND);
        }

        charging_state_displayed = battery_level_is_charging();
    }
}

static void draw_seconds(enum Screen_Event event, struct tm *timeinfo) {
    static uint8_t displayed_seconds;

    if (displayed_seconds != timeinfo->tm_sec || event == ENTER) {
        gfx_fill_rect(210, 70, 30, 15, COLOR_BACKGROUND); // clear seconds
        char sec_buff[3];
        strftime(sec_buff, sizeof(sec_buff), "%S", timeinfo);
        gfx_draw_text(210, 70, sec_buff, COLOR_PRIMARY, 2);

        displayed_seconds = timeinfo->tm_sec;
    }
}

static void draw_hours_minutes(enum Screen_Event event, struct tm *timeinfo) {
    static uint8_t displayed_minutes;
    static uint8_t displayed_hours;

    if (displayed_minutes != timeinfo->tm_min || event == ENTER) {
        gfx_fill_rect(135, 90, 105, 50, COLOR_BACKGROUND); // clear mins
        char mins_buff[6];
        strftime(mins_buff, sizeof(mins_buff), "%M", timeinfo);
        gfx_draw_text(135, 90, mins_buff, COLOR_PRIMARY, 7);

        displayed_minutes = timeinfo->tm_min;
    }

    if (displayed_hours != timeinfo->tm_hour || event == ENTER) {
        gfx_fill_rect(0, 90, 105, 50, COLOR_BACKGROUND); // clear hours
        char hour_buff[6];
        strftime(hour_buff, sizeof(hour_buff), "%H", timeinfo);
        gfx_draw_text(0, 90, hour_buff, COLOR_PRIMARY, 7);

        displayed_hours = timeinfo->tm_hour;
    }
}

static void draw_date(enum Screen_Event event, struct tm *timeinfo) {
    static uint8_t displayed_date;

    if (displayed_date != timeinfo->tm_mday || event == ENTER) {
        gfx_fill_rect(0, 60, 200, 30, COLOR_BACKGROUND); // clear date
        char date_buff[20];
        strftime(date_buff, sizeof(date_buff), "%a, %b %d", timeinfo);
        gfx_draw_text(0, 70, date_buff, COLOR_SECONDARY, 2);

        displayed_date = timeinfo->tm_mday;
    }
}

static void draw_sync_status(enum Screen_Event event, bool is_synced) {
    static bool displayed_is_synced = false;

    if (displayed_is_synced != is_synced || event == ENTER) {
        gfx_fill_rect(50, 150, 144, 8, COLOR_BACKGROUND);

        if (!is_synced) {
            const char *not_synced = "Time is not synced";
            gfx_draw_text(50, 150, not_synced, COLOR_ERROR, 1);
        }

        displayed_is_synced = is_synced;
    }
}

static uint8_t get_steps_count_position(uint32_t steps) {
    if (steps > 9999)
        return 80;
    else if (steps > 999)
        return 90;
    else if (steps > 99)
        return 95;
    else if (steps > 9)
        return 105;
    else
        return 115;
}

static void draw_steps_count(enum Screen_Event event, imu_sensor *imu) {
    static uint32_t displayed_steps = 0;

    uint32_t steps_count = displayed_steps;
    esp_err_t err = pedometer_read_steps(imu, &steps_count);
    if (err != ESP_OK) {
        return;
    }

    if (displayed_steps != steps_count || event == ENTER) {
        gfx_fill_rect(70, 225, 100, 30, COLOR_BACKGROUND); // clear steps
        char steps_buff[6];
        snprintf(steps_buff, sizeof(steps_buff), "%ld", steps_count);
        gfx_draw_text(get_steps_count_position(steps_count), 215, steps_buff, COLOR_PRIMARY, 2);

        displayed_steps = steps_count;
    }
}

void time_screen(enum Screen_Event event, imu_sensor *imu, bool func_status[]) {
    struct tm timeinfo;
    time_get(&timeinfo);

    if (event == ENTER) {
        display_clear();

        const char *time_separator = ":";
        gfx_draw_text(103, 95, time_separator, COLOR_PRIMARY, 5);

        if (!func_status[IMU_SENSOR]) {
            const char *not_found = "Sensor not found";
            gfx_draw_text(50, 225, not_found, COLOR_ERROR, 1);
        }
    }

    draw_bat_percentage(event);

    draw_seconds(event, &timeinfo);
    draw_hours_minutes(event, &timeinfo);
    draw_date(event, &timeinfo);
    draw_sync_status(event, func_status[TIME_SYNC]);

    if (func_status[IMU_SENSOR]) {
        draw_steps_count(event, imu);
    }
}