"""Read the ABI of the ring-3 boot modules from the producer's header."""
from pathlib import Path
import re
import struct

_HEADER = Path(__file__).resolve().parents[1] / 'src/include/boot_api50.h'
_DEFINITIONS = {
    key: int(value, 0)
    for key, value in re.findall(
        r'^#define (REDE_BOOT_[A-Z_]+) (0x[0-9a-fA-F]+|[0-9]+)$',
        _HEADER.read_text(encoding='ascii'),
        re.MULTILINE,
    )
}
SHELL_BOOT_API_VERSION = _DEFINITIONS['REDE_BOOT_SHELL_VERSION']
SHELL_BOOT_API_ALIGNMENT = 32
SHELL_BOOT_API_SIGNATURE = struct.pack(
    '<II', _DEFINITIONS['REDE_BOOT_API_MAGIC'], SHELL_BOOT_API_VERSION
)
_PROBE_BOOT_API_SIGNATURE = struct.pack(
    '<II', _DEFINITIONS['REDE_BOOT_API_MAGIC'], _DEFINITIONS['REDE_BOOT_PROBE_VERSION']
)
_SHELL_BOOT_API_ENTRIES = struct.Struct(f"<{_DEFINITIONS['REDE_BOOT_SHELL_ENTRIES']}I")
_PROBE_BOOT_API_ENTRIES = struct.Struct(f"<{_DEFINITIONS['REDE_BOOT_PROBE_ENTRIES']}I")
_SHELL_RDP_PROFILE = struct.Struct('<4sI')


def shell_rdp_accounts(module):
    """Read the exact RDP account count after the validated SHELL32 API table."""
    at = len(SHELL_BOOT_API_SIGNATURE) + _SHELL_BOOT_API_ENTRIES.size
    if len(module) < at + _SHELL_RDP_PROFILE.size:
        raise ValueError('truncated SHELL32 RDP build profile')
    magic, accounts = _SHELL_RDP_PROFILE.unpack_from(module, at)
    if magic != b'RDP1' or not 0 <= accounts <= 16:
        raise ValueError('invalid SHELL32 RDP build profile')
    return accounts


def validate_boot_api(module, base, *, shell):
    """Check that the header and its entry points match the linked payload."""
    signature = SHELL_BOOT_API_SIGNATURE if shell else _PROBE_BOOT_API_SIGNATURE
    entries = _SHELL_BOOT_API_ENTRIES if shell else _PROBE_BOOT_API_ENTRIES
    header_size = len(signature) + entries.size
    if len(module) < header_size:
        raise ValueError(f'ring-3 boot module at {base:#x} is truncated '
                         f'({len(module)} bytes, need at least {header_size})')
    observed = bytes(module[:len(signature)])
    if observed != signature:
        raise ValueError(f'invalid ring-3 boot module header at {base:#x}: '
                         f'expected {signature.hex(" ")}, found {observed.hex(" ")}')
    end = base + len(module)
    for index, address in enumerate(entries.unpack_from(module, len(signature))):
        if not base + header_size <= address < end:
            raise ValueError(f'ring-3 boot module entry {index} points outside '
                             f'the module at {address:#x}')
