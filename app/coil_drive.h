#pragma once
#include <stdint.h>
#include <stdbool.h>

bool coil_drive_init(void);
bool coil_drive_service(uint32_t now);
bool coil_drive_set(unsigned channel, bool on);
void coil_drive_stop(void);
