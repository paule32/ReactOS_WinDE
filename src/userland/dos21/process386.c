#include "../shell32/abi.h"

static void print(const char *text)
{
    REDE_DOS21_REGS call = {.eax = 0x0900, .edx = (uint32_t)(uintptr_t)text};
    (void)RedeDosInt21(&call);
}

void process_entry(void)
{
#if defined(REDE_DOS_CHILD8)
    print("RET8: terminating via INT 21h, AX=4C10h.\r\n$");
    __asm__ volatile("int $0x21; ud2" : : "a"(0x4c10u) : "memory", "cc");
#elif defined(REDE_DOS_CHILD386)
    print("RET386: child ran.\r\n$");
    ExitProcess(0x12345678);
#else
    uint32_t code;
    if (!StartProcess("D:/DBASE/RET386.EXE", &code)) {
        print("PROC386: StartProcess failed.\r\n$");
        ExitProcess(GetLastError());
        return;
    }
    if (code != 0x12345678) {
        print("PROC386: incorrect child exit code.\r\n$");
        ExitProcess(1);
        return;
    }
    print("PROC386: received child exit code 0x12345678.\r\n$");
    REDE_DOS21_REGS exec = {
        .eax = 0x4b00,
        .edx = (uint32_t)(uintptr_t)"D:/DBASE/RET8.EXE"
    };
    if (!RedeDosInt21(&exec) || exec.eax != 0x00000010u) {
        print("PROC386: classic DOS exit test failed.\r\n$");
        ExitProcess(1);
        return;
    }
    print("PROC386: classic DOS exit returned EAX=00000010h.\r\n$");
    ExitProcess(0);
#endif
}
