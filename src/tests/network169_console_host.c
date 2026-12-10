/* Exercise the exact graphical CMD PE model, including its secret input. */
#define main old_ping160_main
#include "ping160_console_host.c"
#undef main
static void prompt_reply(const char *text, const char *prompt, unsigned status)
{
    size_t n = strlen(text);
    assert(n <= APP70_OUT);
    memcpy(w.lines, text, n);
    strcpy(w.status, prompt);
    req(4, (unsigned)n, status);
}
int main(void)
{
    req(0, 0, 0);
    req(1, 80, 40);
    command("ipconfig /all");
    assert(w.mode == 3 && w.selected == 1 && !strcmp(w.status, "/all"));
    prompt_reply("IPv4: 10.0.2.15\n", "", APP70_DONE);
    assert(!w.mode && !w.available && contains("IPv4: 10.0.2.15"));
    command("D:\\WIN32\\APPS\\NET\\IPCONFIG.EXE /displaydns");
    assert(w.mode == 3 && w.selected == 1);
    prompt_reply("DNS cache is empty.\n", "", APP70_DONE);
    command("ftp 10.0.2.2 2121");
    assert(w.mode == 3 && w.selected == 2 && !strcmp(w.status, "10.0.2.2 2121"));
    prompt_reply("220 Welcome\n", "ftp> ", APP70_PROMPT);
    assert(w.available && contains("ftp> "));
    req(3, 'u', 0);
    req(3, 's', 0);
    prompt_reply("", "ftp> ", APP70_PROMPT);
    assert(contains("ftp> us"));
    for (const char *p = "er test"; *p; p++)
        req(3, (unsigned char)*p, 0);
    req(3, 13, 0);
    assert(w.mode == 5 && !strcmp(w.status, "user test"));
    prompt_reply("331 Password required\n", "Password: ", APP70_SECRET);
    for (const char *p = "secret123"; *p; p++)
        req(3, (unsigned char)*p, 0);
    assert(contains("Password: *********") && !contains("secret123"));
    req(3, 8, 0);
    req(3, '4', 0);
    assert(contains("Password: *********"));
    req(3, 13, 0);
    assert(w.mode == 5 && !strcmp(w.status, "secret124"));
    assert(!contains("secret124"));
    prompt_reply("230 Login OK\n", "ftp> ", APP70_PROMPT);
    assert(!contains("secret124") && !contains("secret123"));
    for (unsigned i = 0; i < CON_HISTORY; i++)
        assert(!strstr(state.history[i], "secret124"));
    for (unsigned i = 0; i < CON_COMMANDS; i++)
        assert(!strstr(state.commands[i], "secret124"));
    for (unsigned i = 0; i < sizeof net_input169; i++)
        assert(!net_input169[i]);
    command("ls");
    assert(w.mode == 5 && !strcmp(w.status, "ls"));
    prompt_reply("test.", "", APP70_RUNNING);
    prompt_reply("txt\n", "ftp> ", APP70_PROMPT);
    assert(contains("test.txt"));
    command("quit");
    assert(w.mode == 5 && !strcmp(w.status, "quit"));
    prompt_reply("221 Bye\n", "", APP70_DONE);
    assert(!w.available && contains("C:\\>"));
    command("FTP.EXE host");
    assert(w.mode == 3 && w.selected == 2);
    prompt_reply("", "", APP70_RUNNING);
    req(3, 3, 0);
    assert(w.mode == 4);
    prompt_reply("", "", APP70_DONE);
    assert(!w.available);
    command("ping 127.0.0.1");
    assert(w.mode == 3 && w.selected == 0);
    prompt_reply("Reply\n", "", APP70_DONE);
    assert(contains("Reply"));
    return 0;
}
