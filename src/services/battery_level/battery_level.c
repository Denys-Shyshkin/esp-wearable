#include "battery_level.h"
#include "drivers/battery/battery.h"

#define MAX_BAT_VOLTAGE 4.2f
#define MIN_BAT_VOLTAGE 3.0f

void battery_level_read(uint8_t *percentage) {
    float bat_voltage = battery_read_voltage();
    float bat_percentage = (bat_voltage - MIN_BAT_VOLTAGE) / (MAX_BAT_VOLTAGE - MIN_BAT_VOLTAGE) * 100.0f;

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