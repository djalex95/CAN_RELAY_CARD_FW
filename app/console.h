#pragma once
#include "relay.h"

#define PROMPT "relay> "

typedef struct {
    char line[64], draft[64], history[8][64], reply[1024];
    unsigned used, cursor, count, back, escape;
    bool discard, cr;
} Console;

/* A negative byte reports a hardware or queue error. Discard through EOL. */
const char *console_feed(Console *, Relay *, int byte);
void uart_start(void);
void uart_poll(Relay *);
