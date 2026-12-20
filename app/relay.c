#include "relay.h"
#include "boot_shared.h"
#define KEY_START 3u
#ifdef RELAY_COIL_BENCH
#define APP_TEXT "0.1.3-bench"
#define APP_VERSION 0x103u
#elif defined(RELAY_UART)
#define APP_TEXT "0.1.6-dev"
#define APP_VERSION 0x106u
#else
#define APP_TEXT "0.1.6"
#define APP_VERSION 0x106u
#endif
#include "n2k_persistence.h"
#include <string.h>
#include <stdio.h>

bool relay_init(Relay *r, uint32_t serial, settings_io io, n2k_callbacks cb, uint32_t now)
{
    memset(r, 0, sizeof *r);
    for (unsigned i=0; i<4; i++) r->keys[i].changed = now;
    n2k_identity id = {
        .proprietary=true, .manufacturer=2042, .product_code=2002, .unique_number=serial & 0x1fffff,
        .device_class=30, .device_function=140, .industry=4, .channels=4,
        .heartbeat_ms=60000, .report_ms=1000, .load_equivalency=1,
        .model="CAN Relay", .model_version="0.21", .software=APP_TEXT
    };
    snprintf(id.serial, sizeof id.serial, "%08lX", (unsigned long)serial);
    n2k_settings s = {.address=41, .bank_instance=1};
    snprintf(s.description1, sizeof s.description1, "CAN-Relay-%s", id.serial);
    store_result status = settings_open(&r->store, io);
    if (status == STORE_OK) {
        settings_value v;
        status = settings_get(&r->store, SETTINGS_KEY_N2K, &v);
        n2k_settings loaded;
        if (status == STORE_OK && n2k_settings_decode(&loaded, v.schema, v.data, v.length))
            s = loaded;
        else if (status != STORE_NOT_FOUND)
            status = STORE_CORRUPT;
    }
    r->storage_error = status != STORE_OK && status != STORE_EMPTY && status != STORE_NOT_FOUND;
    if (!n2k_init(&r->node, &id, &s, &cb, now)) return false;
    settings_value start;
    if (!r->storage_error && settings_get(&r->store, KEY_START, &start) == STORE_OK) {
        if (start.schema != 1 || start.length != 1 || start.data[0] > 16) {
            r->storage_error = true;
        } else if (start.data[0]) {
            r->restore = true;
            r->persisted = r->pending = start.data[0];
            for (unsigned i=0; i<4; i++)
                if ((r->pending-1u) & (1u<<i)) n2k_set_output(&r->node, i, true, 100);
        }
    }
    return true;
}

void relay_keys(Relay *r, unsigned pressed, uint32_t now)
{
    for (unsigned i=0; i<4; i++) {
        Button *b = &r->keys[i];
        bool down = (pressed & (1u << i)) != 0;
        if (down != b->raw) {
            b->raw = down;
            b->changed = now;
        }
        if (now - b->changed < 30u) continue;
        /* Require a stable release even for a key held during reset. */
        if (!down) b->armed = true;
        if (down && !b->stable && b->armed)
            n2k_set_output(&r->node, i, !r->node.on[i], 100);
        b->stable = down;
    }
}

/* Zero means start off. Values 1..16 encode restore plus the four output bits. */
static uint8_t state(const Relay *r)
{
    if (!r->restore) return 0;
    uint8_t value = 1;
    for (unsigned i=0; i<4; i++) if (r->node.on[i]) value += 1u<<i;
    return value;
}

static bool store_start(Relay *r)
{
    if (r->storage_error) return false;
    uint8_t value = state(r);
    settings_value v = {.key=KEY_START, .schema=1, .length=1, .data={value}};
    if (settings_put(&r->store, &v) != STORE_OK) {
        r->storage_error = true;
        return false;
    }
    r->pending = r->persisted = value;
    return true;
}

bool relay_set_start(Relay *r, bool restore)
{
#ifdef RELAY_COIL_BENCH
    if (restore) return false;
#endif
    bool before = r->restore;
    r->restore = restore;
    if (store_start(r)) return true;
    r->restore = before;
    return false;
}

static void put32(uint8_t *p, uint32_t value)
{
    for (unsigned i=0; i<4; i++) p[i] = (uint8_t)(value >> (8*i));
}

void relay_message(Relay *r, const n2k_message *m)
{
    n2k_node *n = &r->node;
    if (n->state != N2K_READY || m->src > N2K_MAX_ADDRESS || m->dst != n->address ||
        m->len < 6 || m->data[0] != 0xfa || m->data[1] != 0x9f) return;
    uint8_t op = m->data[3];
    n2k_message out = {.priority=6, .dst=m->src, .pgn=m->pgn, .len=8};
    memcpy(out.data, m->data, 6);
    out.data[3] |= BOOT_REPLY;
    if (m->pgn == BOOT_PGN_DATA && m->data[2] == 1 && (op == 10 || op == 11)) {
        bool ok = op == 10 && m->len == 6;
        if (op == 11 && m->len == 7 && m->data[6] <= 1) {
            ok = relay_set_start(r, !m->data[6]);
        }
        out.data[6] = ok ? 0 : 1;
        out.data[7] = !r->restore;
    } else if (m->pgn == BOOT_PGN_CONTROL && m->len == 8 && m->data[2] == BOOT_SCHEMA) {
        out.data[5] = BOOT_RES_OK;
        out.data[6] = BOOT_MODE_APP;
        if (op == BOOT_OP_INFO) {
            out.pgn = BOOT_PGN_DATA;
            out.len = 26;
            out.data[7] = BOOT_HW_FLAGS | 1;
            put32(out.data+8, r->boot_version);
            put32(out.data+12, APP_VERSION);
            put32(out.data+16, r->image_length);
            put32(out.data+20, UINT32_MAX);
            out.data[24] = 128;
        } else if (op == BOOT_OP_ENTER && !memcmp(m->data+5, "UPD", 3)) {
            if (r->restore && state(r) != r->persisted && !store_start(r))
                out.data[5] = BOOT_RES_IO;
            else r->enter = true;
            out.data[7] = 255;
        } else return;
    } else return;
    n2k_send(n, &out);
}

void relay_save(Relay *r, uint32_t now)
{
    uint8_t value = state(r);
    if (value != r->pending) {
        r->pending = value;
        r->state_changed = now;
    }
    if (value != r->persisted && now - r->state_changed >= 2000u)
        store_start(r);
    if (r->storage_error || !r->node.settings_dirty) return;
    if (r->revision != r->node.revision) {
        r->revision = r->node.revision;
        r->changed = now;
    }
    if (now - r->changed < 10000u) return;
    settings_value v = {.key=SETTINGS_KEY_N2K, .schema=N2K_SETTINGS_SCHEMA,
                        .length=N2K_SETTINGS_ENCODED_SIZE};
    uint32_t rev;
    if (!n2k_persist_snapshot(&r->node, v.data, sizeof v.data, &rev)) return;
    if (settings_put(&r->store, &v) == STORE_OK)
        n2k_settings_saved(&r->node, rev);
    else
        r->storage_error = true;
}
