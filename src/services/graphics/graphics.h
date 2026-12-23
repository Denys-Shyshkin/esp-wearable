#pragma once

#include <stdint.h>

#define WHITE_COLOR 0xFFFF
#define BLACK_COLOR 0x0000
#define RED_COLOR 0xF800
#define GREEN_COLOR 0x07E0
#define BLUE_COLOR 0x001F
#define YELLOW_COLOR 0xFFE0
#define LIGHT_GREY_COLOR 0xC618
#define SEA_GREEN_COLOR 0x4574

#define COLOR_BACKGROUND BLACK_COLOR
#define COLOR_PRIMARY LIGHT_GREY_COLOR
#define COLOR_SECONDARY SEA_GREEN_COLOR
#define COLOR_SUCCESS GREEN_COLOR
#define COLOR_ERROR RED_COLOR

typedef struct {
    int16_t x;
    int16_t y;
    const uint32_t *icon;
    uint16_t color;
    uint8_t scale;
} animation_frame;

void gfx_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void gfx_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void gfx_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void gfx_clear(void);
void gfx_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void gfx_draw_base_char(int16_t x, int16_t y, char c, uint16_t color, uint8_t scale);
void gfx_draw_text(int16_t x, int16_t y, const char *text, uint16_t color, uint8_t scale);
void gfx_draw_spec_char(int16_t x, int16_t y, const uint8_t special_char[], uint16_t color, uint8_t scale);
void gfx_draw_icon(int16_t x, int16_t y, const uint32_t *icon, uint16_t color, uint8_t scale);
void gfx_draw_alignment_lines(void);
void gfx_animation(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const animation_frame frames[], uint8_t frames_qty, int64_t frames_delay);