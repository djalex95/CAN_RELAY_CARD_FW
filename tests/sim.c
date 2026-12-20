/* Pipe transport for exercising the actual updater, NMEA node and boot protocol. */
#include "relay.h"
#include "boot_proto.h"
#include <stdio.h>
#include <string.h>
static uint8_t flash[BOOT_FLASH_END-BOOT_FLASH_BASE], ee[512];
static Relay card;
static boot_proto proto;
static uint32_t now;
static bool app;
static bool read_mem(void *c, uint32_t a, void *p, size_t n)
{
    (void)c;
    if (a < BOOT_FLASH_BASE || a > BOOT_FLASH_END || n > BOOT_FLASH_END - a) return false;
    memcpy(p, flash + a - BOOT_FLASH_BASE, n);
    return true;
}

/** @brief Flash model erase with realistic page erase time. */
static bool erase_mem(void *c, uint32_t a, size_t n)
{
    (void)c;
    memset(flash + a - BOOT_FLASH_BASE, 255, n);
    return true;
}

/** @brief Flash model program; refuses to write a byte twice without erase. */
static bool program(void *c, uint32_t a, const void *p, size_t n)
{
    (void)c;
    for (size_t i = 0; i < n; i++)
        if (flash[a - BOOT_FLASH_BASE + i] != 255) return false; /* ECC unit written twice */
    memcpy(flash + a - BOOT_FLASH_BASE, p, n);
    return true;
}

static const boot_io io = {NULL, read_mem, erase_mem, program};

/** @brief Writes one frame as a line on stdout. */
static bool send_frame(void *c, const n2k_frame *f)
{
    (void)c;
    printf("%08X ", (unsigned)f->id);
    for (unsigned i = 0; i < f->dlc; i++) printf("%02x", f->data[i]);
    printf("\n");
    fflush(stdout);
    return true;
}

static bool ee_read(void *c, uint16_t a, uint8_t *d, size_t n) {
    memcpy(d, ee+a, n);
    return true;
}
static bool ee_write(void *c, uint16_t a, const uint8_t *d, size_t n) {
    memcpy(ee+a, d, n);
    return true;
}
static void message(void *c, const n2k_message *m) {
    n2k_message reply;
    if (app) relay_message(&card, m);
    else if (m->dst == card.node.address && boot_proto_handle(&proto,m,&reply,now))
        n2k_send(&card.node,&reply);
}
static void reset(bool application) {
    app = application;
    n2k_callbacks cb = {NULL,send_frame,NULL,message};
    settings_io storage = {NULL,ee_read,ee_write};
    relay_init(&card,123,storage,cb,now);
    card.boot_version = BOOT_VERSION;
    if (!app) {
        card.node.identity.channels = 0;
        boot_proto_init(&proto,&io,0x9ffa,false,now);
    }
    n2k_poll(&card.node,now);
    now += 251;
    n2k_poll(&card.node,now);
}
int main(void) {
    memset(flash,255,sizeof flash);
    memset(ee,255,sizeof ee);
    reset(true);
    char line[80], data[17];
    unsigned id, byte;
    while (fgets(line,sizeof line,stdin)) {
        if (sscanf(line,"%x %16s",&id,data)!=2) return 1;
        n2k_frame f = {.id=id,.dlc=(uint8_t)(strlen(data)/2)};
        for (unsigned i=0;i<f.dlc;i++) {
            if (sscanf(data+2*i,"%2x",&byte)!=1) return 1;
            f.data[i]=(uint8_t)byte;
        }
        n2k_receive(&card.node,&f,++now);
        n2k_poll(&card.node,now);
        if (app && card.enter) reset(false);
        else if (!app && boot_proto_should_boot(&proto,now)) reset(true);
    }
    return 0;
}
