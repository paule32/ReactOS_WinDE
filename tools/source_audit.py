"""Source audit and reports for ReactOS DE; analysis never imports project programs."""
import argparse
import html
import json
from collections import Counter
from pathlib import Path
try:
    from .source_dependencies import inventory, graph, closure
    from .source_manifest import group, native_sources, supervisor_sources, shell_sources
except ImportError:
    from source_dependencies import inventory, graph, closure
    from source_manifest import group, native_sources, supervisor_sources, shell_sources
ROOT=Path(__file__).resolve().parents[1]
CATEGORIES=('Active','Optional','Test','Host Tool','Legacy','Unused','Unknown')
OPTIONS=('All',*CATEGORIES,'Dependencies')

# Build roots for the selected profile. The include graph over-approximates
# conditional compilation; actual executed commands are in build-report.html.
def profile_roots(root, options):
    get=lambda m,g:[p.relative_to(root).as_posix() for p in group(root,m,g)]
    stage=int(options.get('stage',30)); legacy=options.get('legacy_textui',False)
    shell=stage==30 and not any(options.get(x,False) for x in ('legacy_textui','userland_test','test_fault','test_pagefault'))
    roots={'build.py','boot_layout.py','tools/build_stamp160.py','tools/source_manifest.py','tools/source_migration.py'}
    roots.update(get('bootloader','boot'));roots.update(get('bootloader','stage1' if stage==1 else 'loader'))
    if stage>=2:roots.update(get('bootloader','kernel'))
    for s,g in ((9,'fixtures9'),(14,'fixtures14'),(20,'fixtures20')):
        if stage>=s:roots.update(get('bootloader',g))
    if 16<=stage<20:roots.update(get('bootloader','fixtures19' if stage>=19 else 'fixtures16'))
    if stage>=29 or options.get('native'):
        if stage>=28:roots.update(p.relative_to(root).as_posix() for p in native_sources(root,stage));roots.add('tools/build_native.py')
    if stage==30:
        roots.update(('tools/build_start_icons155.py','tools/pack_kernel.py','tools/build_ping.py'));roots.update(get('modules','ping'))
        if shell:
            roots.update(p.relative_to(root).as_posix() for p in shell_sources(root));roots.update(('tools/build_shell54.py','tools/build_help.py','tools/pe_toolchain52.py'))
            if options.get('gmp',True):roots.update(('tools/build_gmp32.py','src/userland/gmp32/gmp32.asm','src/userland/gmp32/gmp32.def','src/userland/gmp32/gmp.h'))
            for g in ('peloader','subsystems','audio','rtl8139'):roots.update(get('modules',g))
            roots.update('tools/'+n+'.py' for n in ('build_peloader91','build_subsystems91','build_audio189','build_driver105','build_reloc_kmod91','kmod_manifest91','net_manifest70','shell_bundle54'))
        else:roots.update(get('dbase','legacy_textui'));roots.update(('tools/build_textui.py','tools/build_help.py'))
        if shell or options.get('userland_test'):
            roots.update(p.relative_to(root).as_posix() for p in supervisor_sources(root,shell,options.get('usb_boot',False) or options.get('usb_storage',False)));roots.add('tools/build_boot_userland50.py')
        if options.get('userland_test'):roots.update(get('tests','probe'));roots.add('tools/build_probe50.py')
        if options.get('pack_kernel','lzss')!='lzss' or options.get('pack_native','none')!='none':roots.update(get('bootloader','codec'));roots.add('tools/build_bootcodec223.py')
        if options.get('pack_pe'):roots.add('tools/pack_pe120.py')
        if options.get('iso_only'):roots.add('tools/iso_manifest55.py')
    return roots

def audit(root=ROOT, options=None):
    root=Path(root).resolve();options=dict(options or {});files=inventory(root)
    edges,missing,ambiguous=graph(root,files)
    errors=[];manifest_sources=set()
    for path in sorted((root/'manifests').glob('*.json')):
        if path.name=='inventory.json':continue
        try:
            data=json.loads(path.read_text(encoding='utf-8'))
            for name in data['groups']:
                manifest_sources.update(p.relative_to(root).as_posix() for p in group(root,path.stem,name))
        except (ValueError,KeyError,OSError) as exc:errors.append(str(exc))
    registered=set(json.loads((root/'manifests/inventory.json').read_text(encoding='utf-8'))['sources'])
    # Python import discovery alone would pull every conditional branch into the
    # default build. Keep profile-specific build scripts out unless selected.
    roots=profile_roots(root,options)
    optional_roots=manifest_sources|{'build_iso.py','build_usb.py'}|{p for p in files if p.startswith('tools/build_')}
    analysis_only={'tools/source_audit.py','tools/source_cleanup.py','tools/source_dependencies.py','tools/analyse.py','build_iso.py','build_usb.py','regression.py'}
    conditional={'tools/pack_pe120.py','tools/iso_manifest55.py'}
    active_edges={p:[q for q in v if q in roots or (q not in analysis_only and q not in conditional and not q.startswith(('tests/','src/tests/')) and (not q.startswith('tools/build_') or q=='tools/build_report227.py'))] for p,v in edges.items()}
    active=closure(active_edges,roots)
    tests={p for p in files if p.startswith(('tests/','src/tests/')) or p=='regression.py'}
    test_deps=closure(edges,tests)
    optional=closure({p:[q for q in v if q not in analysis_only and not q.startswith(('tests/','src/tests/'))] for p,v in edges.items()},optional_roots)
    host_roots={p for p in files if p.startswith('tools/') and p.endswith('.py') and not p.startswith('tools/build_')}
    host_roots.update(analysis_only-{'build_iso.py','build_usb.py','regression.py'})
    host_roots.difference_update(conditional|{'tools/net_manifest70.py','tools/shell_bundle54.py','tools/kmod_manifest91.py','tools/pe_toolchain52.py','tools/source_migration.py','tools/source_manifest.py','tools/pack_kernel.py','tools/desktop_assets156.py','tools/desktop_resources157.py'})
    host=closure(edges,host_roots)
    legacy_roots={p for p in files if p.startswith('src/reference/') or 'legacy' in Path(p).name.lower()}
    legacy=closure(edges,legacy_roots)
    # Only documented rename aliases with no incoming reference and an identical
    # replacement are eligible for automatic backup. Unknown != unused.
    mapping=json.loads((root/'docs/STAGE132_RENAMES.json').read_text(encoding='utf-8'))
    incoming={q for v in edges.values() for q in v}
    unused={p for p,n in mapping.items() if p in files and p not in incoming and p not in manifest_sources and (root/n).is_file() and not (root/n).is_symlink() and (root/p).read_bytes()==(root/n).read_bytes()}
    rows={c:[] for c in CATEGORIES}
    for p in files:
        cat=('Active' if p in active else 'Test' if p in tests else 'Unused' if p in unused else 'Legacy' if p in legacy_roots else 'Host Tool' if p in host_roots else 'Optional' if p in optional or p in ('build_iso.py','build_usb.py') else 'Test' if p in test_deps else 'Host Tool' if p in host else 'Legacy' if p in legacy else 'Unknown')
        rows[cat].append(p)
    return {'profile':options,'direct_inputs':sorted(roots),'categories':rows,'counts':{c:len(v) for c,v in rows.items()},'dependencies':edges,'unresolved':missing,'ambiguous':ambiguous,'manifest_errors':errors,'unregistered':sorted(set(files)-registered),'missing_registered':sorted(registered-set(files)),'extensions':dict(Counter(Path(p).suffix for p in files))}

def render(data, category='All'):
    lines=['ReactOS DE - Source Audit','='*64,'Static analysis: conditional includes are possible dependencies, not proof of actual compilation.','Profile: '+json.dumps(data['profile'],sort_keys=True),'']
    if category in ('All','Dependencies'):
        lines.extend(f'{name:14} {n:5}' for name,n in data['counts'].items());lines.append('')
    if category in ('All','Active'):
        lines.extend(['[Selected build roots / direct inputs]',*data['direct_inputs'],''])
    if category!='Dependencies':
        for name,paths in data['categories'].items():
            if category not in ('All',name):continue
            lines.extend([f'[{name}] ({len(paths)})',*paths,''])
    if category=='Dependencies':
        for source,refs in data['dependencies'].items():
            if refs:lines.extend([source,*('  -> '+q for q in refs)])
        lines.extend(['','Unresolved includes (may be generated, external or optional):',*(f"{m['source']}: {m['reference']} ({m['kind']})" for m in data['unresolved'])])
        lines.extend(['','Ambiguous references (all candidates retained):',*(f"{m['source']}: {m['reference']} -> {', '.join(m['matches'])}" for m in data['ambiguous'])])
    lines.extend(['','Manifest errors:',*(data['manifest_errors'] or ['none']),'Unregistered sources:',*(data['unregistered'] or ['none']),'Missing inventory entries:',*(data['missing_registered'] or ['none'])])
    return '\n'.join(lines)+'\n'

def reports(root,data):
    out=Path(root)/'dist/reports';out.mkdir(parents=True,exist_ok=True)
    (out/'source-audit.txt').write_text(render(data),encoding='utf-8')
    (out/'source-audit.json').write_text(json.dumps({k:v for k,v in data.items() if k!='dependencies'},indent=2),encoding='utf-8')
    (out/'source-dependencies.json').write_text(json.dumps({k:data[k] for k in ('dependencies','unresolved','ambiguous')},indent=2),encoding='utf-8')
    (out/'unused-sources.txt').write_text(render(data,'Unused'),encoding='utf-8')
    (out/'source-audit.html').write_text('<!doctype html><meta charset="utf-8"><title>Source audit</title><pre>'+html.escape(render(data))+'</pre>',encoding='utf-8')
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--category',choices=OPTIONS,default='All');p.add_argument('--stage',type=int,default=30);a=p.parse_args();d=audit(ROOT,{'stage':a.stage});print(render(d,a.category),end='');reports(ROOT,d)
if __name__=='__main__':main()
