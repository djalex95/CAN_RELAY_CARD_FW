#include "console.h"
#include <stdio.h>
#include <string.h>

static const char help[] =
    "stat | on N | off N | toggle N | off all | help (N=1..4)\r\n";

static const char *execute(Console *c, Relay *r)
{
    char *s = c->line;
    n2k_node *n = &r->node;
    if (!strcmp(s,"help") || !strcmp(s,"?")) return help;
    if (!strcmp(s,"off all")) {
        bool ok = true;
        for (unsigned i=0; i<4; i++)
            if (!n2k_set_output(n,i,false,100)) ok = false;
        if (!ok) return "ERR output\r\n";
    } else if (strcmp(s,"stat")) {
        char *arg = strchr(s,' ');
        if (!arg || arg[1]<'1' || arg[1]>'4' || arg[2]) return help;
        unsigned i = arg[1]-'1';
        *arg = 0;
        bool on;
        if (!strcmp(s,"toggle")) on = !n->on[i];
        else if (!strcmp(s,"on")) on = true;
        else if (!strcmp(s,"off")) on = false;
        else return help;
        if (!n2k_set_output(n,i,on,100)) return "ERR output\r\n";
    }
    snprintf(c->reply,sizeof c->reply,
             "OK K1=%u K2=%u K3=%u K4=%u start=%s EEPROM=%s N2K=%u addr=%u\r\n",
             (unsigned)n->on[0],(unsigned)n->on[1],(unsigned)n->on[2],(unsigned)n->on[3],
             r->restore ? "last" : "off", r->storage_error ? "error" : "ok",
             (unsigned)n->state,(unsigned)n->address);
    return c->reply;
}

const char *console_feed(Console *c, Relay *r, int byte)
{
    if (byte=='\r' || byte=='\n') {
        c->line[c->used] = 0;
        c->used = 0;
        if (c->discard) {
            c->discard = false;
            return "ERR input - repeat command\r\n";
        }
        return c->line[0] ? execute(c,r) : NULL;
    }
    if (byte<32 || byte>126 || c->used >= sizeof c->line-1)
        c->discard = true;
    else if (!c->discard)
        c->line[c->used++] = (char)byte;
    return NULL;
}
