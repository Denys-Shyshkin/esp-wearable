#pragma once

#include <stdint.h>

#define LCD_H_RES 240
#define LCD_V_RES 240

void display_init(void);
void display_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void display_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
bool display_validate_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
void display_clip_rect(uint16_t x, uint16_t y, uint16_t *width, uint16_t *height);
void display_clear(void);
void display_brightness_percentage(uint8_t brightness);
void display_set_sleep(bool sleep);
void display_draw_buffer(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint16_t *buffer);