"""Sequential build/boot matrix with persistent logs and a JSON report."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent


def matrix(stages):
    for stage in stages:
        yield stage, '', None
        if stage >= 3:
            yield stage, 'fault', None
        if stage >= 5:
            yield stage, 'pagefault', None
        if stage == 8:
            for kind in (12, 16, 32):
                yield stage, '', kind


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--stages', nargs='+', type=int, choices=range(1,31), default=list(range(1,31)))
    p.add_argument('--host-only', action='store_true')
    p.add_argument('--qemu', default='qemu-system-i386')
    p.add_argument('--timeout', type=float, default=45)
    p.add_argument('--output', type=Path, default=ROOT/'dist'/'regression')
    a = p.parse_args()
    if a.timeout <= 0: p.error('timeout must be positive')
    out = a.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    report = {'results': [], 'missing_tools': [], 'guest_requested': not a.host_only}
    def save():
        (out/'report.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf-8')
    def run(name, args, timeout=180):
        start = time.monotonic()
        print(name, flush=True)
        with (out/(name+'.log')).open('wb') as log:
            try:
                code = subprocess.run(args, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, timeout=timeout).returncode
            except (OSError, subprocess.TimeoutExpired) as exc:
                log.write(str(exc).encode()); code = -1
        report['results'].append({'name':name,'returncode':code,'seconds':round(time.monotonic()-start,2)})
        save()
        return code == 0
    py = sys.executable
    ok = run('host', [py,'-m','unittest','discover','-s','tests','-t','.','-v'])
    if not a.host_only:
        report['missing_tools'] = [x for x in ('nasm','xorriso',a.qemu) if not shutil.which(x)]
        save()
        if report['missing_tools']:
            report['passed'] = False
            save()
            print('Missing tools:', ', '.join(report['missing_tools']), file=sys.stderr)
            return 2
        if 8 in a.stages:
            ok = run('fat-fixtures',[py,'make_fat.py']) and ok
        built = set()
        for stage, variant, kind in matrix(dict.fromkeys(a.stages)):
            name = f'stage{stage}' + ('-'+variant if variant else '')
            flags = ['--test-'+variant] if variant else []
            if kind is None:
                if not run(name+'-build',[py,'build.py','--stage',str(stage),*flags]):
                    ok=False; continue
                if not run(name+'-iso',[py,'build_iso.py','--stage',str(stage),*flags]):
                    ok=False; continue
                built.add(name)
            iso = ROOT/'dist'/f'reactos-de-{name}.iso'
            if kind is not None and (name not in built or not iso.is_file()):
                ok=False; continue
            opts = ['--expect-'+variant] if variant else []
            if kind: opts += ['--disk',str(ROOT/'dist'/f'fat{kind}.img'),'--fat-kind',str(kind)]
            ok = run(name+('-fat'+str(kind) if kind else '')+'-boot',[py,'tests/test_boot.py',str(iso),'--stage',str(stage),'--qemu',a.qemu,'--timeout',str(a.timeout),'--log-dir',str(out/'guest'),*opts],timeout=2*a.timeout+100) and ok
        if 30 in a.stages and 'stage30' in built:
            ok = run('stage30-no-nic',[py,'tests/test_boot.py',str(ROOT/'dist/reactos-de-stage30.iso'),'--stage','30','--no-network','--qemu',a.qemu,'--timeout',str(a.timeout),'--log-dir',str(out/'guest-no-nic')],timeout=2*a.timeout+30) and ok
            ok = run('stage30-amiga-png',[py,'tests/test_boot.py',str(ROOT/'dist/reactos-de-stage30.iso'),'--stage','30','--amiga-png','--qemu',a.qemu,'--timeout',str(a.timeout),'--log-dir',str(out/'guest-amiga')],timeout=a.timeout+30) and ok
            ok = run('stage30-c64-rom',[py,'tests/test_boot.py',str(ROOT/'dist/reactos-de-stage30.iso'),'--stage','30','--c64-rom','--qemu',a.qemu,'--timeout',str(a.timeout),'--log-dir',str(out/'guest-c64')],timeout=a.timeout+30) and ok
            ok = run('stage30-amiga-usb-mouse',[py,'tests/test_boot.py',str(ROOT/'dist/reactos-de-stage30.iso'),'--stage','30','--amiga-usb-mouse','--qemu',a.qemu,'--timeout',str(a.timeout),'--log-dir',str(out/'guest-amiga-usb')],timeout=a.timeout+30) and ok
    report['passed'] = ok
    save()
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
