/* Register-level ATA PIO model. Exercises the real ata_pio.c functions.
   No privileged I/O or QEMU dependency. ERR remains set until a new command. */
#include "../native/native.h"
#include <assert.h>
#include <string.h>
static u8 status = 0x40, cmd, fail_cmd;
static unsigned count, commands, flushes, selects, busy_polls, next_flush_busy, next_read_busy;
static u8 busy_end = 0x40, next_read_end = 0x48;
static u8 sector[ATA_BATCH295*512], sectors, multiple;
/* Opt-in address-aware backing image for the Project 295 extent tests.
   Earlier tests intentionally use the single-command buffer. */
static u8 image295[4096][512];
static unsigned lba295, mapped295, reads295, writes295;
static unsigned words, phase_polls, fail_phase;
void out8(u16 port, u8 value)
{
    if (port == 0x1f6)
    {
        assert(!(status & 0x88));
        assert(value & 0x10);
        lba295=(lba295&0xffffffu)|((unsigned)(value&15)<<24);
        selects++;
        return;
    }
    if (port == 0x1f2) sectors = value;
    if(port>=0x1f3 && port<=0x1f5){
        unsigned shift=(port-0x1f3)*8u;
        lba295=(lba295&~(255u<<shift))|((unsigned)value<<shift);
    }
    if (port != 0x1f7)
        return;
    assert(!(status & 0x88));
    cmd = value;
    count = 0;
    commands++;
    if(cmd==0x20 || cmd==0xc4)reads295++;
    if(cmd==0x30 || cmd==0xc5)writes295++;
    if(mapped295 && (cmd==0x20 || cmd==0xc4 || cmd==0x30 || cmd==0xc5))
        assert(lba295<4096 && sectors<=4096-lba295);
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
    phase_polls = 0;
    if (cmd == 0xc4 || cmd == 0xc5)
    {
        assert(sectors > 1 && sectors <= multiple && sectors <= ATA_BATCH295);
        words *= sectors;
    }
    else
    {
        assert(cmd == 0x20 || cmd == 0x30 || cmd == 0xec);
        if (cmd != 0xec)
            words *= sectors;
    }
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
    if (phase_polls && !--phase_polls)
    {
        status = fail_phase && count / 256 == fail_phase ? 0x41 : 0x48;
        if (status == 0x41) fail_phase = 0;
    }
    return status;
}
void out16(u16 port, u16 value)
{
    assert(port == 0x1f0 && (cmd == 0x30 || cmd == 0xc5) && status == 0x48 && count < words);
    u8 *target=mapped295?&image295[lba295+count/256][(count%256)*2]:sector+2*count;
    target[0]=(u8)value;target[1]=(u8)(value>>8);
    if (++count == words)
        status = 0x40;
    else if ((cmd == 0x20 || cmd == 0x30) && count % 256 == 0)
    {
        status = 0x80;
        phase_polls = 6;
    }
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
        u8 *source=mapped295?&image295[lba295+count/256][(count%256)*2]:sector+2*count;
        v=(u16)(source[0]|(u16)source[1]<<8);
    }
    if (++count == words)
        status = 0x40;
    else if ((cmd == 0x20 || cmd == 0x30) && count % 256 == 0)
    {
        status = 0x80;
        phase_polls = 6;
    }
    return v;
}
static unsigned cursor_calls;
static void cursor_probe(void) { cursor_calls++; }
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
    ata_set_cursor_yield(cursor_probe);
    assert(ata_pio_write(&d, 10, data) == 0 && flushes == 3);
    assert(cursor_calls > 8000);
    ata_set_cursor_yield(0);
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
    /* Without MULTIPLE mode: one command, eight DRQ phases, one flush. */
    assert(!ata_batch253(&d, 12, page, 8, ATA_COMMIT253));
    assert(commands == before + 2 && flushes == 5);
    assert(!ata_batch253(&d, 12, result, 8, ATA_READ253));
    assert(commands == before + 3 && !memcmp(page, result, sizeof page));
    before = commands;
    fail_phase = 3;
    assert(ata_batch253(&d, 12, page, 8, ATA_COMMIT253) && commands == before + 1 && flushes == 5);
    fail_phase = 2;
    assert(ata_batch253(&d, 12, result, 8, ATA_READ253) && commands == before + 2 && flushes == 5);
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
    assert(ata_batch253(&d, 12, page, ATA_BATCH295+1, ATA_READ253));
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
#ifdef REDE_FAT_ATA_TEST
    /* Actual supervisor FAT transfer path, not just the ATA entry point. */
    multiple = 0;
    assert(!ata_pio_identify(&d));
    fat32 fs = {&d, ata_pio_read, ata_pio_write, 4096, 1, 16, 500, 2, 4, 8, 2};
    fatfile file = {&fs, 3, 4096, 0, 0, 0, 0, 0};
    u32 done;
    before = commands;
    unsigned old_flushes = flushes;
    assert(!fat_write(&file, page, sizeof page, &done) && done == sizeof page);
    assert(commands == before + 2 && flushes == old_flushes + 1);
    assert(!fat_seek(&file, 0));
    assert(!fat_read(&file, result, sizeof result, &done) && done == sizeof result);
    assert(commands == before + 3 && !memcmp(page, result, sizeof page));
#endif
    return 0;
}
