#ifndef REDE_REGISTRY_REG378_H
#define REDE_REGISTRY_REG378_H

#include "registry214.h"
#include "../userland/win32/registry160.h"

#define REG378_PATH (REG160_KEYS*32u)
#define REG378_LINE (REG378_PATH+448u)
static const char reg378_header[]="Windows Registry Editor Version 5.00";
static const char reg378_hex[]="0123456789ABCDEF";

typedef struct {
    const u8 *bytes;
    unsigned size, offset, wide, line;
} reg378_reader;

static inline char *reg378_spaces(char *p)
{
    while (*p==' ' || *p=='\t') ++p;
    return p;
}

static inline int reg378_digit(unsigned ch)
{
    if (ch>='0' && ch<='9') return (int)(ch-'0');
    if (ch>='A' && ch<='F') return (int)(ch-'A'+10);
    if (ch>='a' && ch<='f') return (int)(ch-'a'+10);
    return -1;
}

static inline char *reg378_prefix(char *p, const char *prefix)
{
    while (*prefix)
    {
        unsigned ch=(unsigned char)*p++;
        if (ch>='A' && ch<='Z') ch+='a'-'A';
        if (ch!=(unsigned char)*prefix++) return 0;
    }
    return p;
}

static inline int reg378_next(reg378_reader *r)
{
    if (r->offset==r->size) return -1;
    unsigned ch=r->bytes[r->offset++];
    if (r->wide)
    {
        if (r->offset==r->size || r->bytes[r->offset++]!=0) return -2;
    }
    return ch && ch<128 ? (int)ch : -2;
}

/* Return a physical line without CR or LF. The same reader supports LF,
 * CRLF and CR files and leaves the next character untouched. */
static inline int reg378_line(reg378_reader *r, char *out, unsigned cap)
{
    unsigned n=0;
    if (r->offset==r->size) return -1;
    ++r->line;
    for (;;)
    {
        int ch=reg378_next(r);
        if (ch==-2) return -2;
        if (ch<0 || ch=='\n') break;
        if (ch=='\r')
        {
            unsigned next=r->offset;
            if (reg378_next(r)!='\n') r->offset=next;
            break;
        }
        if (n+1>=cap) return -3;
        out[n++]=(char)ch;
    }
    while (n && (out[n-1]==' ' || out[n-1]=='\t')) --n;
    out[n]=0;
    return (int)n;
}

static inline char *reg378_quoted(char *p, u8 *out, unsigned cap, unsigned *n)
{
    if (*p++!='"') return 0;
    unsigned used=0;
    while (*p && *p!='"')
    {
        unsigned ch=(unsigned char)*p++;
        if (ch=='\\')
        {
            ch=(unsigned char)*p++;
            if (ch!='\\' && ch!='"') return 0;
        }
        if (ch<32 || ch>126 || used+1>=cap) return 0;
        out[used++]=(u8)ch;
    }
    if (*p!='"') return 0;
    out[used]=0;
    *n=used+1;
    return p+1;
}

typedef struct {
    char name[32];
    unsigned type, length, remove;
    u8 data[64];
} reg378_value;

static inline unsigned reg378_hex_data(char *p, reg378_value *v, unsigned modern)
{
    unsigned wide=modern && (v->type==1 || v->type==7);
    unsigned n=0;
    p=reg378_spaces(p);
    if (*p && *p!=';') for (;;)
    {
        int hi=reg378_digit((unsigned char)*p);
        if (hi<0) return REG378_SYNTAX;
        int lo=reg378_digit((unsigned char)*++p);
        if (lo<0 || n>=64u*(wide+1)) return REG378_SYNTAX;
        ++p;
        unsigned byte=(unsigned)(hi*16+lo);
        if (!wide || !(n&1)) v->data[n>>wide]=(u8)byte;
        else if (byte) return REG378_ENCODING;
        ++n;
        p=reg378_spaces(p);
        if (*p!=',') break;
        p=reg378_spaces(p+1);
    }
    v->length=n>>wide;
    if ((*p && *p!=';') || (wide && (n&1)) ||
        (v->type==1 && (!v->length || v->data[v->length-1])) ||
        (v->type==4 && v->length!=4) ||
        (v->type==7 && (v->length<2 || v->data[v->length-1] || v->data[v->length-2])))
        return REG378_SYNTAX;
    return REG378_OK;
}

static inline unsigned reg378_value_line(char *p, reg378_value *v, unsigned modern)
{
    unsigned n;
    v->name[0]=0;
    v->length=v->type=v->remove=0;
    if (*p=='@') ++p;
    else
    {
        p=reg378_quoted(p,(u8 *)v->name,sizeof v->name,&n);
        if (!p || (v->name[0] && !reg214_name((const u8 *)v->name))) return REG378_SYNTAX;
    }
    if (*reg378_spaces(p)!='=') return REG378_SYNTAX;
    p=reg378_spaces(reg378_spaces(p)+1);
    if (*p=='-')
    {
        v->remove=1;
        p=reg378_spaces(p+1);
    }
    else if (*p=='"')
    {
        v->type=1;
        p=reg378_quoted(p,v->data,sizeof v->data,&v->length);
        if (!p) return REG378_SYNTAX;
        p=reg378_spaces(p);
    }
    else
    {
        char *data=reg378_prefix(p,"dword:");
        if (data)
        {
            v->type=4;
            u32 number=0;
            data=reg378_spaces(data);
            int digit;
            unsigned count=0;
            while ((digit=reg378_digit((unsigned char)*data))>=0)
            {
                if (++count>8) return REG378_SYNTAX;
                number=(number<<4)|(unsigned)digit;
                ++data;
            }
            if (!count) return REG378_SYNTAX;
            reg214_put(v->data,number);
            v->length=4;
            p=reg378_spaces(data);
        }
        else
        {
            data=reg378_prefix(p,"hex:");
            if (data) v->type=3;
            else
            {
                data=reg378_prefix(p,"hex(");
                if (!data || !*data || data[1]!=')' || data[2]!=':') return REG378_SYNTAX;
                v->type=(unsigned)(*data-'0');
                if (v->type!=1 && v->type!=3 && v->type!=4 && v->type!=7)
                    return REG378_SYNTAX;
                data+=3;
            }
            return reg378_hex_data(data,v,modern);
        }
    }
    return *p && *p!=';' ? REG378_SYNTAX : REG378_OK;
}

typedef struct {
    void *context;
    unsigned (*section)(void *,char *,int);
    unsigned (*value)(void *,const reg378_value *);
} reg378_sink;

/* Returns a status in the low byte, with a physical line number on error. */
static inline unsigned reg378_parse(const u8 *bytes, unsigned size, const reg378_sink *sink)
{
    if (!size || size>REG378_LIMIT) return REG378_SYNTAX;
    reg378_reader r={.bytes=bytes,.size=size};
    if (size>=2 && bytes[0]==0xff && bytes[1]==0xfe) { r.wide=1; r.offset=2; }
    else if (size>=3 && bytes[0]==0xef && bytes[1]==0xbb && bytes[2]==0xbf) r.offset=3;
    char line[REG378_LINE];
    int n=reg378_line(&r,line,sizeof line);
    if (n<0) return (1u<<8)|(n==-2 ? REG378_ENCODING : REG378_SYNTAX);
    char *header=reg378_spaces(line);
    unsigned modern=reg214_eq(header,reg378_header);
    if (!modern && !reg214_eq(header,"REGEDIT4")) return (1u<<8)|REG378_SYNTAX;
    int section_open=0;
    while ((n=reg378_line(&r,line,sizeof line))!=-1)
    {
        unsigned first=r.line;
        if (n<0) return (first<<8)|(n==-2 ? REG378_ENCODING : REG378_SYNTAX);
        char *p=reg378_spaces(line);
        if (!*p || *p==';' || *p=='#') continue;
        unsigned rc=REG378_SYNTAX;
        if (*p=='[')
        {
            if (n<2 || line[n-1]!=']') return (first<<8)|REG378_SYNTAX;
            line[n-1]=0;
            ++p;
            int remove=*p=='-';
            if (remove) ++p;
            rc=sink->section(sink->context,p,remove);
            section_open=!remove;
        }
        else if (section_open)
        {
            /* Only hex data may span lines. Keep complete tokens when
               removing the backslash and the following indentation. */
            if (n && line[n-1]=='\\' && (*p=='"' || *p=='@'))
            {
                char *equals=p;
                if (*equals=='"')
                {
                    u8 name[32]; unsigned length;
                    equals=reg378_quoted(equals,name,sizeof name,&length);
                }
                else ++equals;
                if (!equals || *reg378_spaces(equals)!='=' ||
                    !reg378_prefix(reg378_spaces(reg378_spaces(equals)+1),"hex"))
                    return (first<<8)|REG378_SYNTAX;
                while (n && line[n-1]=='\\')
                {
                    unsigned at=(unsigned)n-1;
                    int extra=reg378_line(&r,line+at,sizeof line-at);
                    if (extra<0) return (first<<8)|(extra==-2 ? REG378_ENCODING : REG378_SYNTAX);
                    n=(int)at+extra;
                }
            }
            reg378_value v;
            rc=reg378_value_line(p,&v,modern);
            if (!rc) rc=sink->value(sink->context,&v);
        }
        if (rc) return (first<<8)|rc;
    }
    return REG378_OK;
}

typedef struct {
    u8 *bytes;
    unsigned cap, used;
    int failed;
} reg378_writer;

static inline void reg378_put(reg378_writer *w, unsigned ch)
{
    if (w->cap-w->used<2) { w->failed=1; return; }
    w->bytes[w->used++]=(u8)ch;
    w->bytes[w->used++]=(u8)(ch>>8);
}

static inline void reg378_text(reg378_writer *w, const char *s)
{
    while (*s) reg378_put(w,(unsigned char)*s++);
}

static inline void reg378_quote(reg378_writer *w, const char *s)
{
    reg378_put(w,'"');
    while (*s)
    {
        if (*s=='"' || *s=='\\') reg378_put(w,'\\');
        reg378_put(w,(unsigned char)*s++);
    }
    reg378_put(w,'"');
}

static inline void reg378_byte(reg378_writer *w, unsigned ch)
{
    reg378_put(w,reg378_hex[ch>>4]);
    reg378_put(w,reg378_hex[ch&15]);
}

static inline void reg378_emit_value(reg378_writer *w, const reg160_value *v)
{
    if (!v->name[0]) reg378_put(w,'@');
    else reg378_quote(w,v->name);
    reg378_put(w,'=');
    if (v->type==1)
    {
        unsigned i=0;
        while (i+1<v->length && v->data[i]>=32 && v->data[i]<=126) ++i;
        if (i+1==v->length)
        {
            reg378_quote(w,(const char *)v->data);
            reg378_text(w,"\r\n");
            return;
        }
    }
    if (v->type==4)
    {
        reg378_text(w,"dword:");
        for (unsigned i=4; i; --i) reg378_byte(w,v->data[i-1]);
    }
    else
    {
        unsigned wide=v->type==1 || v->type==7;
        reg378_text(w,v->type==1 ? "hex(1):" : v->type==7 ? "hex(7):" : "hex:");
        for (unsigned i=0; i<v->length; ++i)
        {
            if (i) reg378_put(w,',');
            reg378_byte(w,v->data[i]);
            if (wide) reg378_text(w,",00");
        }
    }
    reg378_text(w,"\r\n");
}

static inline void reg378_key_path(reg378_writer *w, const reg160_key *keys, unsigned key)
{
    unsigned ids[REG160_KEYS], count=0;
    while (key>1)
    {
        if (key>REG160_KEYS || !keys[key-1].parent || keys[key-1].parent>=key)
        {
            w->failed=1;
            return;
        }
        ids[count++]=key;
        key=keys[key-1].parent;
    }
    if (!count) reg378_put(w,'\\');
    while (count)
    {
        reg378_text(w,keys[ids[--count]-1].name);
        if (count) reg378_put(w,'\\');
    }
}

static inline unsigned reg378_export(const registry160_wire *view, unsigned key,
                                      u8 *out, unsigned capacity, unsigned *omitted)
{
    if (!key || key>REG160_KEYS || !view->keys[key-1].parent) return 0;
    uint32_t mask=reg377_tree((const u8 *)view->keys,key);
    reg378_writer w={out,capacity,0,0};
    *omitted=0;
    reg378_put(&w,0xfeff);
    reg378_text(&w,reg378_header);
    reg378_text(&w,"\r\n");
    for (unsigned id=key; id<=REG160_KEYS; ++id)
    {
        if (!reg377_contains(mask,id)) continue;
        if (id==1)
        {
            unsigned i=0;
            while (i<REG160_VALUES && view->values[i].key!=1) ++i;
            if (i==REG160_VALUES) continue;
        }
        reg378_text(&w,"\r\n[");
        reg378_key_path(&w,view->keys,id);
        reg378_text(&w,"]\r\n");
        for (unsigned i=0; i<REG160_VALUES; ++i)
        {
            const reg160_value *v=&view->values[i];
            if (v->key!=id) continue;
            if (reg214_eq(v->name,"PrintToken")) { ++*omitted; continue; }
            if ((v->name[0] && !reg214_name((const u8 *)v->name)) ||
                v->length>64 || (!v->length && v->type!=3) ||
                (v->type!=1 && v->type!=3 && v->type!=4 && v->type!=7) ||
                (v->type==1 && v->data[v->length-1]) ||
                (v->type==4 && v->length!=4) ||
                (v->type==7 && (v->length<2 || v->data[v->length-1] || v->data[v->length-2])))
                return 0;
            reg378_emit_value(&w,v);
        }
    }
    return w.failed ? 0 : w.used;
}
#endif
