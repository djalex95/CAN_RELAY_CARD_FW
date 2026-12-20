#pragma once
#include "relay.h"

typedef struct {
    char line[32], reply[192];
    unsigned used;
    bool discard;
} Console;

/* A negative byte reports a hardware or queue error. Discard through EOL. */
const char *console_feed(Console *, Relay *, int byte);
void uart_start(void);
void uart_poll(Relay *);
