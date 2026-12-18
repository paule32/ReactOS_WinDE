"""Bind a completed boot image to its source inputs; never bless stale images."""
import hashlib
import json
import os
import re
from pathlib import Path
import tempfile
from datetime import datetime, timezone

# The assembler's actual release string is the single source of truth.
# Read the source, not a second independently maintained Python constant.
_KERNEL_SOURCE = Path(__file__).resolve().parents[1] / 'src/kernel/kernel.asm'
# Accept normal stages and numbered maintenance releases, e.g. Stage 192 Fix 1.
_RELEASE_PATTERN = rb'REACTOS DE STAGE ([0-9]+)(?: FIX ([0-9]+))?'
_markers = re.findall(rb"^release160fix1[ \t]+db[ \t]+'(" + _RELEASE_PATTERN +
                      rb")',10,0[ \t]*\r?$", _KERNEL_SOURCE.read_bytes(), re.MULTILINE)
if len(_markers) != 1:
    raise ValueError(f'Expected exactly one kernel release marker in {_KERNEL_SOURCE}')
KERNEL_MARKER, _release_number, _fix_number = _markers[0]
RELEASE = 'Stage ' + _release_number.decode('ascii')
if _fix_number:
    RELEASE += ' Fix ' + _fix_number.decode('ascii')


def validate_kernel_release(kernel_image):
    # Compare complete debug strings, including the maintenance release suffix.
    found = re.findall(rb'REACTOS DE STAGE [^\r\n\x00]*(?=\n\x00)', kernel_image)
    if found != [KERNEL_MARKER]:
        actual = ', '.join(x.decode('ascii', errors='backslashreplace') for x in found) or '(none)'
        raise ValueError(f'kernel release mismatch: expected {KERNEL_MARKER.decode("ascii")}; found {actual}')


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def source_digest(root):
    root = Path(root)
    files = [(p.name, p) for p in root.glob('*.py') if not p.name.startswith('test_')]
    for folder in ('src', 'tools', 'assets', 'data', 'manifests'):
        files.extend((p.relative_to(root).as_posix(), p) for p in (root / folder).rglob('*')
                     if p.is_file() and '__pycache__' not in p.parts and p.suffix not in ('.pyc', '.pyo'))
    # Build inputs may also be supplied outside the source tree.
    for env in ('REDE_FONT_DIR', 'REDE_START_ICON_DIR'):
        value = os.environ.get(env)
        if value:
            base = Path(value)
            if not base.is_dir():
                raise ValueError(f'{env}: directory not found: {base}')
            files.extend((env + '/' + p.name, p) for p in base.iterdir()
                         if p.is_file() and (p.suffix.lower() in ('.ttf', '.ico') or p.name == 'icons.json'))
    h = hashlib.sha256()
    # The cache budget is a compile-time input, even with an unchanged tree.
    h.update(b'REDE_DISKCACHE_MIB\0'+os.environ.get('REDE_DISKCACHE_MIB','auto').encode('ascii')+b'\0')
    for name, path in sorted(files):
        h.update(name.encode('utf-8') + b'\0' + bytes.fromhex(digest(path)))
    return h.hexdigest()


def stamp_path(image):
    return Path(image).with_suffix('.build.json')


def atomic_write(path, data):
    path = Path(path)
    tmp = None
    try:
        with tempfile.NamedTemporaryFile(dir=path.parent, prefix=path.name + '.', delete=False) as f:
            tmp = Path(f.name)
            f.write(data)
        os.replace(tmp, path)
    finally:
        if tmp is not None:
            tmp.unlink(missing_ok=True)


def invalidate(image):
    stamp_path(image).unlink(missing_ok=True)


def finish(root, image, expected_source, *, rdp_accounts=0, gmp32=False):
    current = source_digest(root)
    if current != expected_source:
        raise ValueError('Build inputs changed during compilation; rebuild required')
    record = {'format': 1, 'release': RELEASE, 'image': Path(image).name,
              'rdp_accounts': rdp_accounts, 'gmp32': bool(gmp32),
              'source_sha256': current, 'image_sha256': digest(image),
              'built_utc': datetime.now(timezone.utc).isoformat()}
    atomic_write(stamp_path(image), (json.dumps(record, indent=2, sort_keys=True) + '\n').encode('ascii'))
    return record


def verify(root, image):
    image = Path(image)
    try:
        record = json.loads(stamp_path(image).read_text(encoding='ascii'))
        if (record.get('format') != 1 or record.get('release') != RELEASE
                or record.get('image') != image.name):
            raise ValueError('wrong build identity')
        if record.get('source_sha256') != source_digest(root):
            raise ValueError('source inputs changed since the boot image was built')
        if record.get('image_sha256') != digest(image):
            raise ValueError('boot image changed since compilation')
    except (OSError, ValueError, TypeError, AttributeError) as exc:
        raise ValueError(f'Stale or incomplete boot image {image.name}: {exc}. '
                         'Run build_iso.py --stage 30 --rebuild (or build.py with matching variant).') from exc
    return record
