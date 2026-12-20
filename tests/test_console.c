#include "console.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { puts(#x); return 1; } } while (0)
static unsigned mask, writes;
static bool output(void *ctx,uint8_t i,bool on,uint8_t duty)
{
    if (i>=4 || duty!=100) return false;
    mask = (mask & ~(1u<<i)) | ((unsigned)on<<i);
    writes++;
    return true;
}
static uint8_t eeprom[512];
static bool fail;
static bool read_bytes(void *c, uint16_t a, uint8_t *d, size_t n) {
    if (fail || a+n > sizeof eeprom) return false;
    memcpy(d, eeprom+a, n);
    return true;
}
static bool write_bytes(void *c, uint16_t a, const uint8_t *d, size_t n) {
    if (fail || a+n > sizeof eeprom) return false;
    memcpy(eeprom+a, d, n);
    return true;
}
static bool send_frame(void *ctx, const n2k_frame *frame) { return true; }
static Relay card;
static Console console;
static const char *line(const char *text)
{
    const char *answer = NULL;
    while (*text) {
        const char *s = console_feed(&console,&card,*text++);
        if (s) answer = s;
    }
    return answer ? answer : "";
}

int main(void)
{
    memset(eeprom,255,sizeof eeprom);
    settings_io io = {0,read_bytes,write_bytes};
    n2k_callbacks cb = {0,send_frame,output};
    CHECK(relay_init(&card,123,io,cb,0));
    CHECK(strstr(line("stat\r\n"),"K1=0 K2=0 K3=0 K4=0"));
    CHECK(!writes);
    CHECK(strstr(line("on 1\r\n"),"K1=1") && mask==1 && writes==1);
    CHECK(card.node.switch_pending);
    CHECK(strstr(line("toggle 1\n"),"K1=0") && !mask);
    line("on 2\ron 3\ron 4\r");
    CHECK(mask==14);
    line("off 3\n");
    CHECK(mask==10);
    line("off all\n");
    CHECK(!mask);
    unsigned before=writes;
    line("on 0\ron 5\ron 11\ron 1x\ron 2 \ron all\r");
    line("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxon 2\r");
    line("on ");
    console_feed(&console,&card,-1);
    CHECK(strstr(line("3\r"),"ERR input") && writes==before);
    CHECK(strstr(line("toggle 4\r\n"),"K4=1") && mask==8);
    CHECK(strstr(line("off all\r"),"K4=0") && !mask);
    before=writes;
    CHECK(!strcmp(line("o"),"o"));
    line("n 2\003\rch 4 on\025stat\r");
    line("on 1\033[Z\ron 1\033[\rch 1 on extra\r");
    for (unsigned i=0;i<70;i++) line("x");
    CHECK(strstr(line("\025on 1\r"),"ERR input") && writes==before);
    CHECK(strstr(line("CH 1 oX\177n\r\n"),"K1=1") && writes==before+1);
    line("ch 1 ff\033[D\033[Do\033[C\033[F\r");
    CHECK(!mask);
    before=writes;
    line("sta\033[A\033[B");
    CHECK(!strcmp(console.line,"sta") && writes==before);
    CHECK(strstr(line("t\r"),"relay> "));
    line("ch 2 on\r\033[A\001\033[C\033[C\033[C\033[3~3\005\r");
    CHECK(mask==6);
    CHECK(strstr(line("ver\t\r"),"CAN Relay"));
    CHECK(strstr(line("can\r"),"bank=1"));
    CHECK(strstr(line("start last\r"),"start=last"));
    mask=0;
    CHECK(relay_init(&card,123,io,cb,0) && mask==6);
    line("off all\rstart off\r");
    CHECK(!mask && !card.restore);
    fail=true;
    CHECK(strstr(line("start last\r"),"ERR EEPROM") && !card.restore);
    line("stat\rstat\r\r");
    CHECK(console.count==8 && strcmp(console.history[6],"stat"));
    CHECK(strstr(line("history\r"),"8  history"));
    return 0;
}
