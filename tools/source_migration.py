"""Detect old source names left behind by a Stage 132 overlay installation.

Dry run by default. Explicit --apply moves old files to a backup outside src.
No file is overwritten or deleted. New paths must already exist.
"""
from pathlib import Path
import argparse
import datetime
import json
import shutil

ROOT = Path(__file__).resolve().parents[1]


def renamed_sources(root):
    root = Path(root)
    mapping = json.loads((root / 'docs/STAGE132_RENAMES.json').read_text(encoding='utf-8'))
    return [(root / old, root / new) for old, new in sorted(mapping.items())
            if (root / old).exists() or (root / old).is_symlink()]


def require_clean_sources(root):
    old = renamed_sources(root)
    if old:
        details = '\n'.join(f'  {a.relative_to(root)} -> {b.relative_to(root)}' for a, b in old)
        raise SystemExit(f'ERROR: {len(old)} obsolete source paths from an overlay install:\n{details}\n'
                         'Use a fresh extraction or run python tools/source_migration.py (preview),\n'
                         'then python tools/source_migration.py --apply to back up old files.')


def migrate(root, apply=False):
    root = Path(root).resolve()
    pairs = renamed_sources(root)
    if not pairs:
        print('No obsolete source paths found.')
        return None
    for old, new in pairs:
        print(f'{old.relative_to(root)} -> {new.relative_to(root)}')
    if not apply:
        print(f'{len(pairs)} obsolete paths; preview only. Use --apply to back them up.')
        return None
    for old, new in pairs:
        if (not old.is_file() or old.is_symlink() or not new.is_file()
                or new.is_symlink() or not old.resolve().is_relative_to(root / 'src')
                or not new.resolve().is_relative_to(root / 'src')):
            raise SystemExit(f'Unsafe or missing replacement: {old} -> {new}; nothing moved.')
    backup = root / ('source-backup-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f'))
    backup.mkdir(exist_ok=False)
    for old, _ in pairs:
        target = backup / old.relative_to(root)
        target.parent.mkdir(parents=True, exist_ok=True)
        if target.exists():
            raise SystemExit(f'Backup already exists: {target}')
        shutil.move(str(old), str(target))
    print(f'Backed up {len(pairs)} old files in {backup}')
    return backup


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--apply', action='store_true', help='Move obsolete files to a backup directory')
    args = parser.parse_args()
    migrate(ROOT, args.apply)
