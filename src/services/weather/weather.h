#pragma once

#include <stdbool.h>

typedef struct {
    int temperature;
    float wind_speed;
    int pressure;
    int humidity;
    char icon[8];
} weather_data;

extern weather_data weather;

bool parse_weather(void);
bool weather_update(void);