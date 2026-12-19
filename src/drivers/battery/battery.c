#include "battery.h"
#include "config/config.h"
#include "driver/gpio.h"
#include "drivers/adc/adc.h"

#define MAX_BAT_VOLTAGE 4.2f
#define MIN_BAT_VOLTAGE 3.0f
#define DIVIDER_RESISTOR_TOP_KOHM 3.3f
#define DIVIDER_RESISTOR_BOTTOM_KOHM 6.8f
#define DIVIDER_RATIO ((DIVIDER_RESISTOR_TOP_KOHM + DIVIDER_RESISTOR_BOTTOM_KOHM) / DIVIDER_RESISTOR_BOTTOM_KOHM)

volatile bool battery_is_charging = false;

static void IRAM_ATTR gpio_isr_handler(void *arg) {
    battery_is_charging = gpio_get_level(PIN_CHARGE) == 1;
}

void battery_charge_pin_init() {
    gpio_config_t io_config = {
        .pin_bit_mask = 1ULL << PIN_CHARGE,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_config));

    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_CHARGE, gpio_isr_handler, NULL);

    battery_is_charging = gpio_get_level(PIN_CHARGE) == 1;
}

void battery_read_percentage(uint8_t *percentage) {
    int voltage_mv = 0;
    adc_read_cali_voltage(PIN_BAT, &voltage_mv);

    float bat_voltage = voltage_mv / 1000.0f * DIVIDER_RATIO;
    float bat_percentage = (bat_voltage - MIN_BAT_VOLTAGE) / (MAX_BAT_VOLTAGE - MIN_BAT_VOLTAGE) * 100.0f;

    if (bat_percentage > 95.0f) {
        *percentage = 100;
    } else if (bat_percentage < 5.0f) {
        *percentage = 5;
    } else {
        *percentage = ((uint8_t)bat_percentage / 5) * 5;
    }
}