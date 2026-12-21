#pragma once

#include <stdbool.h>
#include <time.h>

bool time_sync(void);
bool time_sync_update(void);
void time_get(struct tm *timeinfo);