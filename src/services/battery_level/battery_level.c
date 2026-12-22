#include "battery_level.h"
#include "drivers/battery/battery.h"

#define POINTS_QY 10

// LiPo 4.2 battery lookup table
static const float lipo_voltage[POINTS_QY] = {3.30f, 3.50f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
static const uint8_t lipo_percent[POINTS_QY] = {0, 5, 10, 20, 30, 40, 60, 75, 90, 100};

static float battery_level_from_voltage(float voltage) {
    if (voltage <= lipo_voltage[0]) {
        return 0.0f;
    }

    if (voltage >= lipo_voltage[POINTS_QY - 1]) {
        return 100.0f;
    }

    for (uint8_t i = 1; i < POINTS_QY; i++) {
        if (voltage < lipo_voltage[i]) {
            return lipo_percent[i - 1];
        }
    }

    return 100.0f;
}

void battery_level_read(uint8_t *percentage) {
    float bat_percentage = battery_level_from_voltage(battery_read_voltage());

    if (bat_percentage > 95.0f) {
        *percentage = 100;
    } else if (bat_percentage < 5.0f) {
        *percentage = 5;
    } else {
        *percentage = ((uint8_t)bat_percentage / 5) * 5;
    }
}

bool battery_level_is_charging(void) {
    return battery_is_charging;
}