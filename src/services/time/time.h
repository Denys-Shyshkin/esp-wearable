#pragma once

#include <time.h>

bool time_sync(void);
void time_sync_update(void);
void time_get(struct tm *timeinfo);