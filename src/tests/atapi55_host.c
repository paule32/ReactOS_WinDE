#include "atapi.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static ul8 status = 0x40, reason = 3, cmd[16], data[ISO_BATCH295*ISO_BLOCK];
static unsigned count, pos, packet_bytes, packet_size = 12, commands, senses, capacity_calls,
                                          phase_size, phase_pos, kind;
static int badphase, oversize, absent, transient;
static unsigned delayed_read, busy_polls;
void out8(ul16 port, ul8 v)
{
    if (port == 0x177)
    {
        commands++;
        if (v == 0xa1)
        {
            status = 0x48;
            kind = 1;
            pos = 0;
        }
        else if (v == 0xa0)
        {
            status = 0x48;
            reason = 1;
            kind = 2;
            packet_bytes = 0;
        }
        else if (v == 0x08)
        {
            status = 0x40;
            reason = 3;
            kind = 0;
        }
        else
            assert(0);
    }
    else if (port == 0x176)
        assert(v == 0xa0);
    else if (port == 0x376)
        assert(v == 2);
}
ul8 in8(ul16 port)
{
    if (absent)
        return 255;
    if (port == 0x376 || port == 0x177)
    {
        if (busy_polls)
        {
            busy_polls--;
            return 0x80;
        }
        return status;
    }
    if (port == 0x172)
        return reason;
    if (port == 0x174)
        return (ul8)phase_size;
    if (port == 0x175)
        return (ul8)(phase_size >> 8);
    return 0;
}
static void start_data(unsigned n, unsigned split)
{
    count = n;
    pos = phase_pos = 0;
    phase_size = split;
    status = 0x48;
    reason = 2;
    kind = 3;
}
void out16(ul16 port, ul16 value)
{
    assert(port == 0x170 && kind == 2 && packet_bytes < packet_size);
    cmd[packet_bytes++] = (ul8)value;
    cmd[packet_bytes++] = (ul8)(value >> 8);
    if (packet_bytes < packet_size)
        return;
    if (cmd[0] == 0x25)
    {
        if (!capacity_calls++)
        {
            status = 0x41;
            reason = 3;
            kind = 0;
            return;
        }
        memset(data, 0, 8);
        data[3] = 99;
        data[6] = 8;
        start_data(8, 8);
    }
    else if (cmd[0] == 3)
    {
        senses++;
        assert(cmd[4] == 18);
        memset(data, 0, 18);
        start_data(18, 18);
    }
    else if (cmd[0] == 0xa8)
    {
        if (transient)
        {
            transient--;
            status = 0x41;
            reason = 3;
            kind = 0;
            return;
        }
        assert(!cmd[2] && !cmd[3] && !cmd[4] && cmd[5] == 42 && cmd[9]>=1 && cmd[9]<=ISO_BATCH295);
        for (unsigned i = 0; i < cmd[9]*ISO_BLOCK; i++)
            data[i] = (ul8)(i * 17u + 9u);
        start_data(cmd[9]*ISO_BLOCK, 1024);
        busy_polls = delayed_read;
        delayed_read = 0;
        if (badphase)
            reason = 1;
        if (oversize)
            phase_size = 2049;
    }
    else
        assert(0);
}
ul16 in16(ul16 port)
{
    assert(port == 0x170);
    if (kind == 1)
    {
        ul16 w = pos == 0 ? (ul16)(0x85c0 | (packet_size == 16)) : 0;
        if (++pos == 256)
        {
            status = 0x40;
            reason = 3;
            kind = 0;
        }
        return w;
    }
    assert(kind == 3 && pos < count && phase_pos < phase_size);
    ul16 w = (ul16)(data[pos] | (ul16)data[pos + 1] << 8);
    pos += 2;
    phase_pos += 2;
    if (pos == count)
    {
        status = 0x40;
        reason = 3;
        kind = 0;
    }
    else if (phase_pos == phase_size)
    {
        phase_pos = 0;
        phase_size = count - pos;
    }
    return w;
}
static void reset(void)
{
    status = 0x40;
    reason = 3;
    kind = 0;
    absent = badphase = oversize = 0;
    capacity_calls = senses = 0;
}
int main(void)
{
    atapi55 d = {0x170, 0x376, 0, 0, 0};
    ul8 b[2048];
    assert(atapi_probe55(&d) && d.blocks == 100 && d.packet_size == 12 && senses == 1);
    assert(!atapi_read55(&d, 42, b));
    for (unsigned i = 0; i < sizeof b; i++)
        assert(b[i] == (ul8)(i * 17u + 9u));
    transient = 1;
    assert(!atapi_read55(&d, 42, b));
    delayed_read = 2500000;
    assert(!atapi_read55(&d, 42, b));
    static ul8 big[ISO_BATCH295*ISO_BLOCK];
    unsigned n=commands;
    atapi_stats295 prev=atapi_snapshot295();
    assert(!atapi_read295(&d,42,big,ISO_BATCH295) && commands==n+1);
    for(unsigned i=0;i<sizeof big;i++)assert(big[i]==(ul8)(i*17u+9u));
    atapi_stats295 now=atapi_snapshot295();
    assert(now.reads-prev.reads==1 && now.blocks-prev.blocks==ISO_BATCH295);
    n=commands;
    assert(atapi_read295(&d,90,big,ISO_BATCH295)<0 && commands==n);
    assert(atapi_read295(&d,42,big,ISO_BATCH295+1)<0 && commands==n);
    assert(atapi_read55(&d, 100, b) < 0 && commands == n);
    status = 0x80;
    assert(atapi_read55(&d, 42, b) < 0 && commands == n);
    reset();
    badphase = 1;
    assert(atapi_read55(&d, 42, b) < 0);
    reset();
    oversize = 1;
    assert(atapi_read55(&d, 42, b) < 0);
    reset();
    absent = 1;
    assert(!atapi_probe55(&d) && !d.blocks);
    reset();
    packet_size = 16;
    assert(atapi_probe55(&d) && d.packet_size == 16 && !atapi_read55(&d, 42, b));
    puts("ATAPI identify/capacity/unit-attention/split-read/bounds/errors/timeout OK");
    return 0;
}
