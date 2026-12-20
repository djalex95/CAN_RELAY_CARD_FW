#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t last_tx;
    bool confirmed;
} Heartbeat;

static inline void heartbeat_update(Heartbeat *hb, uint32_t now, bool healthy, bool sent)
{
    if (!healthy) hb->confirmed = false;
    else if (sent) {
        hb->last_tx = now;
        hb->confirmed = true;
    } else if (now - hb->last_tx >= 3000u) hb->confirmed = false;
}

/* Same rhythm as the CAN LED Dimmer. */
static inline bool heartbeat_on(const Heartbeat *hb, uint32_t now, bool ready)
{
    return ready && hb->confirmed ? now % 1000u < 800u : now % 2000u < 100u;
}
