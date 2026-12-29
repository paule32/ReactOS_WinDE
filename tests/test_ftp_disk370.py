"""Check the FTP worker and real ATA PIO code against a simulated disk."""
import _repo  # Set up project imports for direct test execution.
import errno
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

# The normal test links the production IA-32 switch. Linux hosts with the
# 32-bit execution ABI disabled can run the same C and PIO fixture in AMD64.
ENTRY32 = """
.text
.globl _start
_start:
    andl $-16, %esp
    call main
    movl %eax, %ebx
    movl $1, %eax
    int $0x80
"""
ENTRY64 = """
.text
.globl _start
_start:
    andq $-16, %rsp
    call main
    movl %eax, %edi
    movl $60, %eax
    syscall

.globl ul_ftp_switch370
ul_ftp_switch370:
    push %rbp
    push %rbx
    push %r12
    push %r13
    push %r14
    push %r15
    movq %rsp, (%rdi)
    movq %rsi, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbx
    pop %rbp
    ret
"""


@unittest.skipUnless(platform.system() == "Linux" and platform.machine() in ("x86_64", "i686")
                     and shutil.which("gcc") and shutil.which("ld"), "Linux x86 toolchain required")
class FTPDisk370(unittest.TestCase):
    def test_suspend_resume_disk_fence_and_publish(self):
        def build(entry, exe, entry_code, *extra):
            entry.write_text(entry_code + '.section .note.GNU-stack,"",@progbits\n')
            subprocess.run(
                ["gcc", *extra, "-Os", "-ffreestanding", "-fno-builtin",
                 "-ffunction-sections", "-fdata-sections", "-fno-stack-protector",
                 "-fno-pie", "-no-pie", "-nostdlib", "-Wl,--gc-sections",
                 "-Wall", "-Wextra", "-Werror", "-DREDE_FREESTANDING", "-DREDE_KMOD91",
                 "-DREDE_TEXTUI_MODULE", "-DREDE_FTP_DISK_HOST", "-DREDE_ATA_HOST_TEST",
                 str(entry), "src/tests/ftp_disk370_host.c", "src/native/ata_pio.c",
                 "-o", str(exe)], cwd=ROOT, check=True,
            )

        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / "ftp-disk"
            entry = Path(work) / "entry.S"
            build(entry, exe, ENTRY32, "-m32", "-march=i386", "src/kernel/userland/context.S")
            try:
                subprocess.run([str(exe)], check=True, timeout=5)
            except OSError as exc:
                if exc.errno != errno.ENOEXEC or platform.machine() != "x86_64":
                    raise
                build(entry, exe, ENTRY64)
                subprocess.run([str(exe)], check=True, timeout=5)
