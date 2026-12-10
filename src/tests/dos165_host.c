/* Exercise DIR masks through the actual GUI CMD entry point. Reuse the
 * Stage 164 mock FAT32/ISO syscall fixtures without changing that test. */
#define main stage164_main
#include "dos164_host.c"
#undef main
static void clear_history(void)
{
    state.start = state.count = state.scroll = 0;
}
static void finish_dir(void)
{
    unsigned ticks = 0;
    while (view.panel.available)
    {
        assert(ticks++ < 16);
        req(5, 0, 0);
    }
}
int main(void)
{
    char parent[CON_LINE], mask[CON_LINE];
    assert(match_mask165("*.*", "FONTS"));
    assert(match_mask165("fonts.*", "FONTS"));
    assert(match_mask165("*.ttf", "Consolas.ttf"));
    assert(match_mask165("file?.txt", "FILE1.TXT"));
    assert(!match_mask165("file?.txt", "FILE12.TXT"));
    assert(!match_mask165("file?.txt", "FILE.TXT"));
    assert(!match_mask165("*.ttf", "HELLO.TXT"));
    assert(match_mask165("*a*b?*.TXT", "xxAxxB1.TXT"));
    assert(match_mask165("*", "FONTS"));
    assert(!match_mask165("X*.*", "FONTS"));
    assert(split_mask165("D:\\WIN32\\*.TTF", parent, mask) && !strcmp(parent, "D:\\WIN32\\") &&
           !strcmp(mask, "*.TTF"));
    assert(split_mask165("D:*.txt", parent, mask) && !strcmp(parent, "D:") &&
           !strcmp(mask, "*.txt"));
    assert(!split_mask165("D:\\WIN*\\*.TXT", parent, mask));
    assert(!split_mask165("D:\\WIN*\\", parent, mask));
    req(0, 0, 0);
    req(1, 90, 40);
    /* FAT32: skip nonmatches without ending the job or incrementing count. */
    command("DIR b?ta.*");
    assert(view.panel.available && !fat_lists);
    req(5, 0, 0);
    assert(fat_lists == 1 && view.panel.available && dos_job164.count == 0 &&
           !contains("ALPHA.TXT"));
    req(5, 0, 0);
    assert(dos_job164.count == 1 && contains("BETA.TXT"));
    finish_dir();
    assert(contains("1 entries"));
    clear_history();
    command("DIR C:\\*.TTF");
    finish_dir();
    assert(contains("0 entries") && !contains("ALPHA.TXT") && !contains("BETA.TXT"));
    clear_history();
    command("DIR C:\\WIN32\\A*.TXT");
    assert(!strcmp(dos_job164.path, "WIN32      "));
    finish_dir();
    assert(contains("ALPHA.TXT") && !contains("BETA.TXT"));
    /* ISO: prefix D: works from C: and keeps both current directories. */
    clear_history();
    command("DIR D:\\WIN32\\*.txt");
    assert(dos_drive164 == 'C' && view.panel.available);
    req(5, 0, 0);
    assert(dos_job164.count == 0 && view.panel.available && !contains("FONTS"));
    req(5, 0, 0);
    assert(dos_job164.count == 1 && contains("HELLO.TXT"));
    finish_dir();
    assert(contains("1 entries") && contains("C:\\>"));
    clear_history();
    command("D:");
    command("CD WIN32");
    command("DIR *.*");
    finish_dir();
    assert(contains("FONTS") && contains("HELLO.TXT") && contains("2 entries"));
    clear_history();
    command("DIR D:HEL?O.TXT");
    finish_dir();
    assert(contains("HELLO.TXT") && !contains("FONTS"));
    clear_history();
    command("DIR D:\\WIN*\\*.TXT");
    assert(!view.panel.available && contains("Wildcards allowed only"));
    command("TYPE *.TXT");
    assert(!view.panel.available && contains("Wildcards supported only"));
    command("DIR *.TXT");
    req(3, 3, 0);
    assert(!view.panel.available && contains("^C"));
    return 0;
}
