"""Explicit, checked compiler inputs. No directory wildcard selects a translation unit."""
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

def group(root, manifest, name):
    root = Path(root).resolve()
    data = json.loads((root/'manifests'/f'{manifest}.json').read_text(encoding='utf-8'))
    if data.get('format') != 1: raise ValueError(f'Unsupported manifest: {manifest}')
    values = data['groups'][name]
    if len({v.casefold() for v in values}) != len(values): raise ValueError(f'Duplicate source in {manifest}/{name}')
    result=[]
    for value in values:
        p=root/value
        if Path(value).is_absolute() or '\\' in value or not p.resolve().is_relative_to(root) or p.resolve().relative_to(root).as_posix()!=value or not p.is_file() or p.is_symlink():
            raise ValueError(f'Missing or unsafe source: {value}')
        result.append(p)
    return result

def native_sources(root, stage):
    out=group(root,'native','base')
    if stage>=30:
        for name in ('stage30','network','image','retro'):out+=group(root,'native',name)
        for name in ('network','usb_native','audio'):out+=group(root,'drivers',name)
    return sorted(out)

def supervisor_sources(root, shell, usb=False):
    core=group(root,'kernel','boot_core')
    opt=group(root,'kernel','shell' if shell else 'probe')
    out=core+opt[:1]+group(root,'kernel','context')+group(root,'kernel','common')+opt[1:]
    if usb:
        if not shell:raise ValueError('USB storage requires shell mode')
        out+=group(root,'drivers','usb_supervisor')
    return out

def shell_sources(root):
    return set(p for m in ('userland','dbase','reactos_gui','amiga') for p in group(root,m,'pe32'))
