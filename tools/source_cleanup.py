"""Reversible cleanup. Unknown sources and user disk images are never removed."""
import argparse
import hashlib
import json
from datetime import datetime
from pathlib import Path
import shutil
try:
    from .source_audit import audit, ROOT
except ImportError:
    from source_audit import audit, ROOT

def backup(root, paths, prefix):
    root=Path(root).resolve();paths=sorted(set(paths))
    if not paths:return None
    for name in paths:
        p=root/name
        if p.is_symlink() or not p.is_file() or not p.resolve().is_relative_to(root):raise ValueError(f'Unsafe cleanup path: {name}')
    target=root/(prefix+datetime.now().strftime('%Y%m%d-%H%M%S-%f'));target.mkdir()
    records=[]
    for name in paths:
        src=root/name;dest=target/name;dest.parent.mkdir(parents=True,exist_ok=True)
        records.append({'path':name,'sha256':hashlib.sha256(src.read_bytes()).hexdigest()})
    (target/'backup-index.json').write_text(json.dumps(records,indent=2),encoding='utf-8')
    moved=[]
    try:
        for name in paths:
            shutil.move(str(root/name),str(target/name));moved.append(name)
    except BaseException:
        for name in reversed(moved):shutil.move(str(target/name),str(root/name))
        raise
    return target

def unused(root=ROOT, apply=False):
    root=Path(root).resolve();data=audit(root);paths=data['categories']['Unused']
    return paths,backup(root,paths,'source-backup-') if apply else None

# Only known outputs; no wildcard *.img or *.iso, no registry, FAT images,
# personal fonts, ROMs, or arbitrary contents of dist/.
GENERATED_DIRS=('native','shell54','shell-kernel54','userland-boot','userland-probe','bootcodec223','ping-build','kmods','textui','userland','userapps')
GENERATED_SUFFIXES={'.o','.obj','.elf','.map','.lib','.exp','.bin','.pak','.kmod','.sys','.exe','.dll','.drv','.ld','.h','.inc'}
ROOT_OUTPUTS=('boot.bin','loader.bin','kernel.bin','kernel.pak','kernel.map','native.pak','native.map','pe_demo.bin','wdm_demo.bin','ntdll20.bin','kernel3220.bin','hello20.bin','win32_demo.bin')

def clean_build(root=ROOT,apply=False):
    root=Path(root).resolve();paths=[name for name in ROOT_OUTPUTS if (root/name).is_file()]
    if (root/'dist/ping.exe').is_file():paths.append('dist/ping.exe')
    for folder in GENERATED_DIRS:
        directory=root/'dist'/folder
        if not directory.is_dir() or directory.is_symlink():continue
        paths.extend(p.relative_to(root).as_posix() for p in directory.rglob('*') if p.is_file() and not p.is_symlink() and p.suffix.lower() in GENERATED_SUFFIXES)
    # Build stamps must be invalidated if intermediate results are removed.
    if paths:
        paths.extend(p.relative_to(root).as_posix() for p in root.glob('reactos-de-stage*.build.json') if p.is_file())
    return sorted(set(paths)),backup(root,paths,'build-backup-') if apply else None

def restore(root, directory):
    root=Path(root).resolve();directory=Path(directory).resolve()
    if directory.parent!=root or not directory.name.startswith(('source-backup-','build-backup-')):raise ValueError('Not a local backup directory')
    rows=json.loads((directory/'backup-index.json').read_text(encoding='utf-8'))
    for row in rows:
        name=row['path'];src=directory/name;dest=root/name
        if not src.resolve().is_relative_to(directory) or not dest.resolve().is_relative_to(root) or dest.exists() or dest.is_symlink() or src.is_symlink() or hashlib.sha256(src.read_bytes()).hexdigest()!=row['sha256']:raise ValueError(f'Unsafe restore or collision: {name}')
    for row in rows:
        dest=root/row['path'];dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(directory/row['path'],dest)
    return len(rows)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--apply',action='store_true');p.add_argument('--build',action='store_true');p.add_argument('--restore',type=Path);a=p.parse_args()
    if a.restore:print(f'Restored {restore(ROOT,a.restore)} files');return
    paths,where=(clean_build if a.build else unused)(ROOT,a.apply)
    print('\n'.join(paths) or 'No eligible files.');print(f'{len(paths)} files; '+(f'backup: {where}' if where else 'preview / nothing moved'))
if __name__=='__main__':main()
