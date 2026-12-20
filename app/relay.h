#pragma once
#include "n2k.h"
#include "settings_store.h"

typedef struct {
    bool raw, stable, armed;
    uint32_t changed;
} Button;

typedef struct {
    n2k_node node;
    Button keys[4];
    settings_store store;
    bool storage_error, restore, enter;
    uint8_t persisted;
    uint32_t state_changed, image_length;
    uint8_t pending;
    uint32_t revision, changed, boot_version;
} Relay;

bool relay_init(Relay *, uint32_t serial, settings_io, n2k_callbacks, uint32_t now);
bool relay_set_start(Relay *, bool restore);
void relay_message(Relay *, const n2k_message *);
void relay_keys(Relay *, unsigned pressed, uint32_t now);
void relay_save(Relay *, uint32_t now);
