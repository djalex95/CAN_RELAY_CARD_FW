#include "console.h"
#ifdef RELAY_COIL_BENCH
#include "coil_bench.h"
#endif
#include <stdio.h>
#include <string.h>

static const char help[] =
#ifdef RELAY_COIL_BENCH
    "coil [100|90|80|75|70|65|60|55|50|45|40|35] K1 unloaded only, 5.2s | start last disabled\r\n"
#endif
    "stat | status | can | version | start [off|last] (persistent)\r\n"
    "ch N on|off|toggle | on N | off N | toggle N | off all (N=1..4)\r\n"
    "history | clear | help | ?    Arrows, Tab, Ctrl-A/E/U/C\r\n";

static void execute(Console *c, Relay *r, char *out, size_t size)
{
    n2k_node *n = &r->node;
    char *s = c->line;
    for (char *p=s; *p; ++p)
        if (*p>='A' && *p<='Z') *p += 'a'-'A';
#ifdef RELAY_COIL_BENCH
    if (!strcmp(s,"coil")) {
        coil_report(out,size);
        return;
    }
    if (!strncmp(s,"coil ",5)) {
        const char *arg = s+5;
        unsigned duty;
        if (!strcmp(arg,"100")) duty = 100;
        else if (strlen(arg)==2 && arg[0]>='0' && arg[0]<='9' && arg[1]>='0' && arg[1]<='9')
            duty = (unsigned)((arg[0]-'0')*10 + arg[1]-'0');
        else goto invalid;
        snprintf(out,size,"%s\r\n",coil_begin(r,duty) ? "K1 test started" : "ERR check off/start/EEPROM");
        return;
    }
    if (!strcmp(s,"start last")) {
        snprintf(out,size,"ERR disabled on bench\r\n");
        return;
    }
#endif
    if (!strcmp(s,"help") || !strcmp(s,"?")) {
        snprintf(out,size,"%s",help);
        return;
    }
    if (!strcmp(s,"history")) {
        for (unsigned i=0; i<c->count; i++) {
            int len = snprintf(out,size,"%u  %s\r\n",i+1,c->history[i]);
            if (len<0 || (size_t)len>=size) break;
            out += len;
            size -= len;
        }
        return;
    }
    if (!strcmp(s,"clear")) {
        snprintf(out,size,"\033[2J\033[H");
        return;
    }
    if (!strcmp(s,"version")) {
        snprintf(out,size,"CAN Relay %s rev %s SN %s\r\n",n->identity.software,
                 n->identity.model_version,n->identity.serial);
        return;
    }
    if (!strcmp(s,"can")) {
        snprintf(out,size,"N2K=%u addr=%u bank=%u conflicts=%lu malformed=%lu "
                 "rx_timeouts=%lu tx_full=%lu\r\n",(unsigned)n->state,
                 (unsigned)n->address,(unsigned)n->settings.bank_instance,
                 (unsigned long)n->stats.conflicts,(unsigned long)n->stats.malformed,
                 (unsigned long)n->stats.rx_timeouts,(unsigned long)n->stats.tx_full);
        return;
    }
    if (!strcmp(s,"start last") || !strcmp(s,"start off")) {
        if (!relay_set_start(r,s[6]=='l')) {
            snprintf(out,size,"ERR EEPROM\r\n");
            return;
        }
    } else if (!strcmp(s,"off all")) {
        bool ok = true;
        for (unsigned i=0; i<4; i++)
            if (!n2k_set_output(n,i,false,100)) ok = false;
        if (!ok) goto failed;
    } else if (strcmp(s,"stat") && strcmp(s,"status") && strcmp(s,"start")) {
        char channel;
        if (!strncmp(s,"ch ",3) && s[3] && s[4]==' ') {
            channel = s[3];
            s += 5;
        } else {
            char *arg = strchr(s,' ');
            if (!arg || !arg[1] || arg[2]) goto invalid;
            channel = arg[1];
            *arg = 0;
        }
        if (channel<'1' || channel>'4') goto invalid;
        unsigned i = channel-'1';
        bool on;
        if (!strcmp(s,"toggle")) on = !n->on[i];
        else if (!strcmp(s,"on")) on = true;
        else if (!strcmp(s,"off")) on = false;
        else goto invalid;
        if (!n2k_set_output(n,i,on,100)) goto failed;
    }
    snprintf(out,size,"OK K1=%u K2=%u K3=%u K4=%u start=%s EEPROM=%s N2K=%u addr=%u\r\n",
             (unsigned)n->on[0],(unsigned)n->on[1],(unsigned)n->on[2],(unsigned)n->on[3],
             r->restore ? "last" : "off", r->storage_error ? "error" : "ok",
             (unsigned)n->state,(unsigned)n->address);
    return;
invalid:
    snprintf(out,size,"ERR command - try help\r\n");
    return;
failed:
    snprintf(out,size,"ERR output\r\n");
}

static const char *draw(Console *c)
{
    int len = snprintf(c->reply,sizeof c->reply,"\r\033[K" PROMPT "%s",c->line);
    if (c->cursor<c->used && len>0 && (size_t)len<sizeof c->reply)
        snprintf(c->reply+len,sizeof c->reply-len,"\033[%uD",c->used-c->cursor);
    return c->reply;
}

static const char *replace_line(Console *c, const char *s)
{
    strcpy(c->line,s);
    c->cursor = c->used = strlen(s);
    return draw(c);
}

static const char *complete(Console *c)
{
    static const char *const words[] = {"stat","status","can","version","start",
        "ch","on","off","toggle","history","clear","help"};
    const char *match = NULL;
    if (c->cursor!=c->used) return "\a";
    for (unsigned i=0; i<sizeof words/sizeof words[0]; i++) {
        if (strncmp(c->line,words[i],c->used)) continue;
        if (match) {
            snprintf(c->reply,sizeof c->reply,"\r\n%s" PROMPT "%s",help,c->line);
            return c->reply;
        }
        match = words[i];
    }
    return match ? replace_line(c,match) : "\a";
}

static const char *erase(Console *c)
{
    if (c->cursor==c->used) return NULL;
    memmove(c->line+c->cursor,c->line+c->cursor+1,c->used-c->cursor);
    c->used--;
    return draw(c);
}

static const char *special(Console *c, int byte)
{
    unsigned state = c->escape;
    c->escape = 0;
    if (state==1 && (byte=='[' || byte=='O')) c->escape = 2;
    else if (state==2 && (byte=='1' || byte=='3' || byte=='4')) c->escape = byte;
    else if (state=='3' && byte=='~') return erase(c);
    else if ((state=='1' && byte=='~') || (state==2 && byte=='H')) c->cursor = 0;
    else if ((state=='4' && byte=='~') || (state==2 && byte=='F')) c->cursor = c->used;
    else if (state==2 && byte=='D') {
        if (c->cursor) c->cursor--;
    } else if (state==2 && byte=='C') {
        if (c->cursor<c->used) c->cursor++;
    } else if (state==2 && (byte=='A' || byte=='B')) {
        if (byte=='A') {
            if (c->back==c->count) return NULL;
            if (!c->back) strcpy(c->draft,c->line);
            c->back++;
        } else {
            if (!c->back) return NULL;
            c->back--;
        }
        return replace_line(c,c->back ? c->history[c->count-c->back] : c->draft);
    } else c->discard = true;
    return c->escape || c->discard ? NULL : draw(c);
}

const char *console_feed(Console *c, Relay *r, int byte)
{
    bool cr = c->cr;
    c->cr = byte=='\r';
    if (cr && byte=='\n') return NULL;
    if (byte=='\r' || byte=='\n' || byte==3) {
        strcpy(c->reply,"\r\n");
        if (byte==3) strcpy(c->reply,"^C\r\n");
        else if (c->discard || c->escape) strcat(c->reply,"ERR input - repeat command\r\n");
        else if (c->used) {
            if (!c->count || strcmp(c->history[c->count-1],c->line)) {
                if (c->count==8) {
                    memmove(c->history,c->history+1,7*sizeof c->history[0]);
                    c->count--;
                }
                strcpy(c->history[c->count++],c->line);
            }
            execute(c,r,c->reply+2,sizeof c->reply-2-sizeof PROMPT);
        }
        c->used = c->cursor = c->escape = c->back = 0;
        c->line[0] = 0;
        c->discard = false;
        return strcat(c->reply,PROMPT);
    }
    if (c->discard) return NULL;
    if (c->escape) return special(c,byte);
    switch (byte) {
    case 27: c->escape = 1; return NULL;
    case 1: c->cursor = 0; return draw(c);
    case 5: c->cursor = c->used; return draw(c);
    case 21: c->back = 0; return replace_line(c,"");
    case 9: return complete(c);
    case 8: case 127:
        if (!c->cursor) return NULL;
        c->cursor--;
        return erase(c);
    }
    if (byte<32 || byte>126 || c->used>=sizeof c->line-1) {
        c->discard = true;
        return NULL;
    }
    memmove(c->line+c->cursor+1,c->line+c->cursor,c->used-c->cursor+1);
    c->line[c->cursor++] = (char)byte;
    if (++c->used!=c->cursor) return draw(c);
    c->reply[0] = (char)byte;
    c->reply[1] = 0;
    return c->reply;
}
