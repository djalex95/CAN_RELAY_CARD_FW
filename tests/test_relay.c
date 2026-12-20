#include "relay.h"
#include <string.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { puts(#x); return 1; } } while (0)
static uint8_t eeprom[512];
static unsigned mask, writes, status;
static bool fail;
static bool read_bytes(void *c, uint16_t a, uint8_t *d, size_t n) {
    if (fail || a+n > sizeof eeprom) return false;
    memcpy(d, eeprom+a, n);
    return true;
}
static bool write_bytes(void *c, uint16_t a, const uint8_t *d, size_t n) {
    if (fail || a+n > sizeof eeprom) return false;
    memcpy(eeprom+a, d, n);
    writes++;
    return true;
}
static bool send_frame(void *c, const n2k_frame *f) {
    n2k_message m;
    n2k_decode_id(f->id, &m);
    if (m.pgn == N2K_PGN_SWITCH_STATUS && f->data[0] == 1) status = f->data[1];
    return true;
}
static bool output(void *c, uint8_t ch, bool on, uint8_t duty) {
    if (ch >= 4 || duty != 100) return false;
    mask = (mask & ~(1u<<ch)) | ((unsigned)on<<ch);
    return true;
}
/* A held button toggles once. A brief release must not re-arm it.
 * Exercise the same SW1..4 sequence observed on PGN 127501. */
static int test_buttons(void) {
    Relay r;
    settings_io io = {0, read_bytes, write_bytes};
    n2k_callbacks cb = {0, send_frame, output};
    CHECK(relay_init(&r, 123, io, cb, 0));
    n2k_poll(&r.node, 0);
    n2k_poll(&r.node, 250);
    relay_keys(&r, 0, 250);
    for (unsigned i=0; i<4; ++i) {
        uint32_t t = 500 + i*3000;
        unsigned bit = 1u << i;
        relay_keys(&r, bit, t);
        relay_keys(&r, bit, t+29);
        CHECK(mask == 0);
        relay_keys(&r, bit, t+30);
        n2k_poll(&r.node, t+30);
        CHECK(mask == bit && status == (1u << (2*i)));
        relay_keys(&r, bit, t+2000);
        relay_keys(&r, 0, t+2001);
        relay_keys(&r, bit, t+2020);
        relay_keys(&r, bit, t+2050);
        CHECK(mask == bit);
        relay_keys(&r, 0, t+2060);
        relay_keys(&r, 0, t+2090);
        relay_keys(&r, bit, t+2200);
        relay_keys(&r, bit, t+2230);
        n2k_poll(&r.node, t+2230);
        CHECK(mask == 0 && status == 0);
        relay_keys(&r, 0, t+2300);
        relay_keys(&r, 0, t+2330);
    }
    return 0;
}
int main(void) {
    memset(eeprom, 255, sizeof eeprom);
    CHECK(test_buttons() == 0);
    Relay r;
    settings_io io = {0, read_bytes, write_bytes};
    n2k_callbacks cb = {0, send_frame, output};
    CHECK(relay_init(&r, 123, io, cb, 0) && !r.storage_error);
    relay_keys(&r, 15, 0);
    relay_keys(&r, 15, 50);
    CHECK(mask == 0);
    relay_keys(&r, 0, 60);
    relay_keys(&r, 0, 90);
    relay_keys(&r, 9, 91);
    relay_keys(&r, 0, 95);
    relay_keys(&r, 9, 100);
    relay_keys(&r, 9, 129);
    CHECK(mask == 0);
    relay_keys(&r, 9, 130);
    relay_keys(&r, 9, 300);
    CHECK(mask == 9);
    n2k_poll(&r.node, 300);
    n2k_poll(&r.node, 550);
    CHECK(r.node.state == N2K_READY);
    n2k_frame f = {n2k_can_id(N2K_PGN_SWITCH_CONTROL,3,80,255),8,
                   {0,0xd4,255,255,255,255,255,255}};
    n2k_receive(&r.node, &f, 600);
    CHECK(mask == 9);
    f.data[0] = 1;
    f.dlc = 7;
    n2k_receive(&r.node, &f, 601);
    CHECK(mask == 9);
    f.dlc = 8;
    n2k_receive(&r.node, &f, 602);
    CHECK(mask == 14 && !n2k_set_output(&r.node, 0, true, 50));
    n2k_poll(&r.node, 1600);
    CHECK(status == 0x54);
    n2k_settings s = r.node.settings;
    s.device_instance = 7;
    CHECK(n2k_configure(&r.node, &s));
    n2k_poll(&r.node, 1700);
    n2k_poll(&r.node, 1950);
    relay_save(&r, 2000);
    relay_save(&r, 11999);
    CHECK(!writes);
    relay_save(&r, 12000);
    CHECK(writes && !r.storage_error);
    n2k_message start = {.pgn=126720, .src=80, .dst=r.node.address, .len=7,
                         .data={0xfa,0x9f,1,11,0,42,0}};
    relay_message(&r, &start);
    CHECK(r.restore);
    CHECK(n2k_set_output(&r.node, 0, true, 100));
    relay_save(&r, 12500);
    relay_save(&r, 14500);
    mask = 0;
    CHECK(relay_init(&r, 123, io, cb, 0) && r.restore && mask == 15);
    n2k_poll(&r.node, 0);
    n2k_poll(&r.node, 250);
    start.data[6] = 1;
    relay_message(&r, &start);
    CHECK(!r.restore && mask == 15);
    CHECK(n2k_set_output(&r.node, 0, false, 100));
    n2k_message enter = {.pgn=61184, .src=80, .dst=255, .len=8,
                         .data={0xfa,0x9f,2,2,7,'U','P','D'}};
    relay_message(&r, &enter);
    CHECK(!r.enter);
    enter.dst = r.node.address;
    relay_message(&r, &enter);
    CHECK(r.enter);
    n2k_restart_claim(&r.node);
    CHECK(mask == 14);
    mask = 0;
    CHECK(relay_init(&r, 123, io, cb, UINT32_MAX-60));
    CHECK(r.node.settings.device_instance == 7 && !r.node.on[1]);
    relay_keys(&r, 0, UINT32_MAX-25);
    relay_keys(&r, 4, UINT32_MAX-10);
    relay_keys(&r, 4, 20);
    CHECK(mask == 4);
    fail = true;
    CHECK(relay_init(&r, 123, io, cb, 0) && r.storage_error);
    CHECK(r.node.settings.device_instance == 0);
    return 0;
}
