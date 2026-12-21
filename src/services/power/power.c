#include "power.h"
#include "config.h"
#include "drivers/display/display.h"
#include "esp_sleep.h"
#include "esp_timer.h"

#define DISPLAY_DIM_TIMEOUT_US (1LL * 60 * 1000 * 1000)
#define DISPLAY_OFF_TIMEOUT_US (5LL * 60 * 1000 * 1000)
#define LIGHT_SLEEP_DURATION_US (1LL * 1000 * 1000)
#define BUTTON_INTERACTION_TIMEOUT_US 100000

typedef enum {
    DISPLAY_STATE_ON,
    DISPLAY_STATE_DIMMED,
    DISPLAY_STATE_OFF,
} display_state;

static display_state state = DISPLAY_STATE_ON;
static int64_t last_activity = 0;

static void clear_presses(button *btn_up, button *btn_down) {
    btn_up->is_btn_pressed = false;
    btn_down->is_btn_pressed = false;
}

void power_handle_buttons(button *btn_up, button *btn_down) {
    if (!btn_up->is_btn_pressed && !btn_down->is_btn_pressed) {
        return;
    }

    int64_t now = esp_timer_get_time();

    if (state != DISPLAY_STATE_ON) {
        display_set_sleep(false);
        display_brightness_percentage(100);

        state = DISPLAY_STATE_ON;
        clear_presses(btn_up, btn_down);
    } else if (now - last_activity < BUTTON_INTERACTION_TIMEOUT_US) {
        clear_presses(btn_up, btn_down);
    }

    last_activity = now;
}

void power_display_mode_update(void) {
    int64_t now = esp_timer_get_time();

#ifdef DISPLAY_INACTIVE_MODE_ON
    if (now - last_activity >= DISPLAY_DIM_TIMEOUT_US && state == DISPLAY_STATE_ON) {
        display_brightness_percentage(50);
        state = DISPLAY_STATE_DIMMED;
    }
#endif

#ifdef DISPLAY_SLEEP_MODE_ON
    if (now - last_activity >= DISPLAY_OFF_TIMEOUT_US && state != DISPLAY_STATE_OFF) {
        display_set_sleep(true);
        display_brightness_percentage(0);
        state = DISPLAY_STATE_OFF;
    }
#endif
}

bool power_is_display_off(void) {
    return state == DISPLAY_STATE_OFF;
}

void power_light_sleep_init(void) {
    esp_sleep_enable_gpio_wakeup();
    gpio_wakeup_enable(PIN_BUTTON_UP, GPIO_INTR_LOW_LEVEL);
    gpio_wakeup_enable(PIN_BUTTON_DOWN, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PIN_BUTTON_UP, ESP_GPIO_WAKEUP_GPIO_LOW);
    esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PIN_BUTTON_DOWN, ESP_GPIO_WAKEUP_GPIO_LOW);
}

void power_light_sleep(button *btn_up, button *btn_down, bool is_allowed) {
#ifdef MCU_LIGHT_SLEEP_MODE_ON
    if (is_allowed && buttons_idle(btn_up, btn_down)) {
        esp_sleep_enable_timer_wakeup(LIGHT_SLEEP_DURATION_US);
        esp_light_sleep_start();
    }
#endif
}