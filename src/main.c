#include "app/app_status.h"
#include "app/screens/screen_manager.h"
#include "app/screens/startup_screen.h"
#include "config.h"
#include "driver/i2c_master.h"
#include "drivers/adc/adc.h"
#include "drivers/battery/battery.h"
#include "drivers/button/button.h"
#include "drivers/display/display.h"
#include "drivers/hr/hr.h"
#include "drivers/i2c/i2c.h"
#include "drivers/imu/imu.h"
#include "drivers/wifi/wifi.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "services/graphics/graphics.h"
#include "services/power/power.h"
#include "services/time/time.h"
#include "services/weather/weather.h"

#define INIT_STATUSES_QTY 2
#define SUPERLOOP_DELAY 10

// static const char *TAG = "MAIN";

typedef struct {
    const char *text;
    uint16_t color;
} init_status;

init_status const fail_status = {.text = "FAIL", .color = COLOR_ERROR};
init_status const ok_status = {.text = "OK", .color = COLOR_SUCCESS};

init_status init_statuses[INIT_STATUSES_QTY] = {fail_status, ok_status};

bool func_status[FUNC_TOTAL_COUNT] = {false};

i2c_master_bus_handle_t i2c_bus_0;
imu_sensor imu;
hr_sensor hr;

button btn_up = DEFAULT_BUTTON;
button btn_down = DEFAULT_BUTTON;

static void main_functionality_setup(void) {
    startup_screen(ENTER, func_status);

    const char *wifi_connection = "Wi-Fi...........";
    gfx_draw_text(40, 80, wifi_connection, COLOR_PRIMARY, 1);
    func_status[WIFI] = wifi_on();
    gfx_draw_text(170, 80, init_statuses[func_status[WIFI]].text, init_statuses[func_status[WIFI]].color, 1);

    const char *time_synced = "Time synced.....";
    gfx_draw_text(40, 100, time_synced, COLOR_PRIMARY, 1);
    func_status[TIME_SYNC] = time_sync();
    gfx_draw_text(170, 100, init_statuses[func_status[TIME_SYNC]].text, init_statuses[func_status[TIME_SYNC]].color, 1);

    const char *weather_updated = "Weather update..";
    gfx_draw_text(40, 120, weather_updated, COLOR_PRIMARY, 1);
    func_status[WEATHER_UPDATE] = weather_update();
    gfx_draw_text(170, 120, init_statuses[func_status[WEATHER_UPDATE]].text, init_statuses[func_status[WEATHER_UPDATE]].color, 1);

    const char *mui_init = "IMU init........";
    gfx_draw_text(40, 140, mui_init, COLOR_PRIMARY, 1);
    func_status[IMU_SENSOR] = imu_sensor_init(&i2c_bus_0, &imu);
    gfx_draw_text(170, 140, init_statuses[func_status[IMU_SENSOR]].text, init_statuses[func_status[IMU_SENSOR]].color, 1);

    const char *hr_sensor = "HR sensor.......";
    gfx_draw_text(40, 160, hr_sensor, COLOR_PRIMARY, 1);
    func_status[HR_SENSOR] = hr_sensor_init(&i2c_bus_0, &hr);
    gfx_draw_text(170, 160, init_statuses[func_status[HR_SENSOR]].text, init_statuses[func_status[HR_SENSOR]].color, 1);
}

void app_main(void) {
    display_init();
    i2c_bus_init(&i2c_bus_0);
    adc_init(PIN_BAT);
    buttons_init(&btn_up, &btn_down);
    wifi_init_sta();

    main_functionality_setup();

    power_light_sleep_init();

    battery_charge_pin_init();

    while (1) {
        if (weather_update()) {
            func_status[WEATHER_UPDATE] = true;
        }

        if (time_sync_update()) {
            func_status[TIME_SYNC] = true;
        }

        buttons_reading(&btn_up, &btn_down);
        power_handle_buttons(&btn_up, &btn_down);
        screen_change(&btn_up, &btn_down, func_status);
        screen_manager(&imu, &hr, func_status);

        power_display_mode_update();
        power_light_sleep(&btn_up, &btn_down, screen_sleep_allowed());

        vTaskDelay(pdMS_TO_TICKS(SUPERLOOP_DELAY));
    }
}