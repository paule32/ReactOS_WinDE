/* Register-level ATA PIO model. Exercises the real ata_pio.c functions.
   No privileged I/O or QEMU dependency. ERR remains set until a new command. */
#include "../native/native.h"
#include <assert.h>
#include <string.h>
static u8 status = 0x40, cmd, fail_cmd;
static unsigned count, commands, flushes, selects, busy_polls, next_flush_busy, next_read_busy;
static u8 busy_end = 0x40, next_read_end = 0x48;
static u8 sector[4096], sectors, multiple;
static unsigned words;
void out8(u16 port, u8 value)
{
    if (port == 0x1f6)
    {
        assert(!(status & 0x88));
        assert(value & 0x10);
        selects++;
        return;
    }
    if (port == 0x1f2)
        sectors = value;
    if (port != 0x1f7)
        return;
    assert(!(status & 0x88));
    cmd = value;
    count = 0;
    commands++;
    if (cmd == fail_cmd)
    {
        fail_cmd = 0;
        status = 0x41;
        return;
    }
    if (cmd == 0xe7)
    {
        busy_end = 0x40;
        busy_polls = next_flush_busy;
        next_flush_busy = 0;
        status = busy_polls ? 0x80 : 0x40;
        flushes++;
        return;
    }
    words = 256;
    if (cmd == 0xc4 || cmd == 0xc5)
    {
        assert(sectors > 1 && sectors <= multiple && sectors <= 8);
        words *= sectors;
    }
    else
        assert(cmd == 0x20 || cmd == 0x30 || cmd == 0xec);
    status = 0x48;
    if (cmd == 0x20 && next_read_busy)
    {
        busy_polls = next_read_busy;
        next_read_busy = 0;
        busy_end = next_read_end;
        next_read_end = 0x48;
        status = 0x80;
    }
}
u8 in8(u16 port)
{
    if (port == 0x1f1)
        return 4;
    assert(port == 0x1f7 || port == 0x3f6);
    if (busy_polls && !--busy_polls)
        status = busy_end;
    return status;
}
void out16(u16 port, u16 value)
{
    assert(port == 0x1f0 && (cmd == 0x30 || cmd == 0xc5) && status == 0x48 && count < words);
    sector[2 * count] = (u8)value;
    sector[2 * count + 1] = (u8)(value >> 8);
    if (++count == words)
        status = 0x40;
}
u16 in16(u16 port)
{
    assert(port == 0x1f0 && status == 0x48 && count < words);
    u16 v = 0;
    if (cmd == 0xec)
    {
        if (count == 47)
            v = 16;
        if (count == 59)
            v = 256 | multiple;
        if (count == 49)
            v = 512;
        if (count == 60)
            v = 4096;
    }
    else
    {
        assert(cmd == 0x20 || cmd == 0xc4);
        v = (u16)(sector[count * 2] | (u16)sector[count * 2 + 1] << 8);
    }
    if (++count == words)
        status = 0x40;
    return v;
}
int main(void)
{
    ata_disk d = {0x1f0, 0x3f6, 1, 1, 0};
    u8 data[512], back[512];
    memset(data, 0x69, sizeof data);
    assert(ata_pio_identify(&d) == 0 && d.sectors == 4096);
    fail_cmd = 0x30;
    assert(ata_pio_write(&d, 10, data) < 0 && status == 0x41 && flushes == 0);
    const ata_diagnostic *diag = ata_pio_diagnostic();
    assert(diag->command == 0x30 && diag->lba == 10 && diag->status == 0x41 && diag->error == 4 &&
           diag->reason == 3);
    assert(ata_pio_write(&d, 10, data) == 0 && flushes == 1);
    assert(!memcmp(data, sector, sizeof data));
    fail_cmd = 0xe7;
    assert(ata_pio_write(&d, 10, data) < 0 && status == 0x41 && flushes == 1);
    assert(diag->command == 0xe7 && diag->lba == 10 && diag->reason == 3);
    assert(ata_pio_write(&d, 10, data) == 0 && flushes == 2);
    fail_cmd = 0x20;
    assert(ata_pio_read(&d, 10, back) < 0 && status == 0x41);
    assert(ata_pio_read(&d, 10, back) == 0 && !memcmp(data, back, sizeof data));
    next_read_busy = 1500000;
    assert(ata_pio_read(&d, 10, back) == 0 && !memcmp(data, back, sizeof data));
    unsigned rbefore = commands;
    /* The original read times out, then reaches a safe idle state. */
    next_read_busy = 16000005u;
    next_read_end = 0x40;
    assert(ata_pio_read(&d, 10, back) == 0 && commands == rbefore + 2 &&
           !memcmp(data, back, sizeof data));
    /* A still-busy command must not be overwritten. */
    rbefore = commands;
    next_read_busy = 16000100u;
    assert(ata_pio_read(&d, 10, back) < 0 && commands == rbefore + 1 && diag->reason == 4);
    busy_polls = 0;
    status = 0x40; /* reset simulated hardware between tests */
    next_flush_busy = 1100000;
    assert(ata_pio_write(&d, 10, data) == 0 && flushes == 3);
    /* An unlinked data run has one barrier at its final sector. */
    assert(ata_stage250(&d, 10, data) == 0 && flushes == 3);
    assert(ata_stage250(&d, 11, data) == 0 && flushes == 3);
    assert(ata_pio_write(&d, 12, data) == 0 && flushes == 4);
    unsigned before = commands, before_select = selects;
    status = 0x80;
    assert(ata_pio_write(&d, 10, data) < 0 && commands == before && selects == before_select);
    status = 0x48;
    assert(ata_pio_write(&d, 10, data) < 0 && commands == before && selects == before_select);
    status = 0x60;
    assert(ata_pio_write(&d, 10, data) < 0 && commands == before);
    status = 0x40;
    d.writable = 0;
    assert(ata_pio_write(&d, 10, data) < 0 && commands == before);
    d.writable = 1;
    assert(ata_pio_write(&d, 4096, data) < 0 && commands == before);
    u8 page[4096], result[4096];
    for (unsigned i = 0; i < sizeof page; i++)
        page[i] = (u8)(i ^ (i >> 9));
    /* Without an active MULTIPLE mode, eight PIO writes and one flush. */
    assert(!ata_batch253(&d, 12, page, 8, ATA_COMMIT253));
    assert(commands == before + 9 && flushes == 5);
    multiple = 16;
    assert(!ata_pio_identify(&d));
    before = commands;
    assert(!ata_batch253(&d, 11, page, 8, ATA_STAGE253));
    assert(cmd == 0xc5 && commands == before + 1 && flushes == 5);
    assert(!ata_batch253(&d, 11, result, 8, ATA_READ253));
    assert(cmd == 0xc4 && commands == before + 2 && !memcmp(page, result, 4096));
    assert(!ata_batch253(&d, 4093, page, 3, ATA_COMMIT253));
    assert(commands == before + 4 && flushes == 6);
    before = commands;
    assert(ata_batch253(&d, 4093, page, 4, ATA_COMMIT253));
    assert(ata_batch253(&d, 12, page, 9, ATA_READ253));
    assert(ata_batch253(&d, 12, page, 0, ATA_READ253));
    d.writable = 0;
    assert(ata_batch253(&d, 12, page, 8, ATA_COMMIT253));
    d.writable = 1;
    assert(commands == before);
    fail_cmd = 0xc5;
    assert(ata_batch253(&d, 12, page, 8, ATA_COMMIT253) && commands == before + 1);
    fail_cmd = 0xe7;
    assert(ata_batch253(&d, 12, page, 8, ATA_COMMIT253) && commands == before + 3);
    fail_cmd = 0xc4;
    assert(ata_batch253(&d, 12, page, 8, ATA_READ253) && commands == before + 4);
    return 0;
}
