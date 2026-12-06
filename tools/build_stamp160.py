"""Bind a completed boot image to its source inputs; never bless stale images."""
import hashlib
import json
import os
from pathlib import Path
import tempfile
from datetime import datetime, timezone

RELEASE = 'Stage 167'
KERNEL_MARKER = b'REACTOS DE STAGE 167'


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def source_digest(root):
    root = Path(root)
    files = [(p.name, p) for p in root.glob('*.py') if not p.name.startswith('test_')]
    for folder in ('src', 'tools', 'assets', 'data'):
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


def finish(root, image, expected_source):
    current = source_digest(root)
    if current != expected_source:
        raise ValueError('Build inputs changed during compilation; rebuild required')
    record = {'format': 1, 'release': RELEASE, 'image': Path(image).name,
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
