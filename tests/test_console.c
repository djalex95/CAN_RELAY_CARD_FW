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
    card.node.identity.channels = 4;
    card.node.callbacks.output = output;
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
    return 0;
}
