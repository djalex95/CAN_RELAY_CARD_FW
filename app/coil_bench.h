#pragma once
#include "relay.h"

/* Standalone, unloaded K1 coil test. Never armed by a normal switch command. */
bool coil_begin(Relay *card, unsigned duty);
void coil_cancel(void);
void coil_poll(Relay *card);
void coil_report(char *out, size_t size);
