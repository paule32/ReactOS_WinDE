"""Conservative static dependency graph. Conditional branches are not evaluated."""
import ast
import re
from collections import defaultdict
from pathlib import Path, PurePosixPath

SUFFIXES={'.py','.asm','.s','.c','.h','.inc','.ld','.def'}
EXCLUDED={'dist','.git','.venv','venv','__pycache__','_site','manifests'}

def inventory(root):
    root=Path(root)
    files=[]
    for folder in ('src','tools','tests'):
        files.extend(p for p in (root/folder).rglob('*') if p.is_file() and not p.is_symlink() and p.suffix.lower() in SUFFIXES and not EXCLUDED.intersection(p.relative_to(root).parts))
    files.extend(p for p in root.glob('*.py') if p.is_file() and not p.is_symlink())
    return sorted(p.relative_to(root).as_posix() for p in files)

INCLUDE=re.compile(r'^\s*(?:#\s*include|%include|%?incbin|\.include)\s*(["<])([^">]+)[">]',re.M|re.I)

def graph(root, files):
    root=Path(root).resolve(); known=set(files); basename=defaultdict(set)
    for p in files:basename[PurePosixPath(p).name].add(p)
    edges={p:set() for p in files}; unresolved=[]; ambiguous=[]
    def resolve(owner, name, kind, report=False):
        name=name.replace('\\','/'); local=(root/owner).parent/name
        matches=set()
        for p in (local,root/name,root/'src'/name,root/'tools'/name):
            try:r=p.resolve().relative_to(root).as_posix()
            except ValueError:continue
            if r in known:matches.add(r)
        if not matches:matches.update(basename.get(PurePosixPath(name).name,()))
        if matches:
            edges[owner].update(matches-{owner})
            if len(matches)>1:ambiguous.append({'source':owner,'reference':name,'matches':sorted(matches)})
        elif report:unresolved.append({'source':owner,'reference':name,'kind':kind})
    for owner in files:
        text=(root/owner).read_text(encoding='utf-8',errors='replace')
        if owner.endswith('.py'):
            try:tree=ast.parse(text)
            except SyntaxError as exc:
                unresolved.append({'source':owner,'reference':str(exc),'kind':'python syntax'});continue
            for node in ast.walk(tree):
                if isinstance(node,ast.Import):
                    for n in node.names:resolve(owner,n.name.replace('.','/')+'.py','python import')
                elif isinstance(node,ast.ImportFrom):
                    if node.module:resolve(owner,node.module.replace('.','/')+'.py','python import')
                    for n in node.names:
                        if n.name!='*':resolve(owner,((node.module.replace('.','/')+'/') if node.module else '')+n.name+'.py','python import')
                elif isinstance(node,ast.Constant) and isinstance(node.value,str):
                    v=node.value
                    if len(v)<240 and '\n' not in v and re.fullmatch(r'[\w./\\-]+\.(?:py|c|h|inc|asm|[sS]|ld|def)',v):resolve(owner,v,'python literal')
        else:
            for match in INCLUDE.finditer(text):
                name=match[2]; resolve(owner,name,'include' if match[1]=='"' else 'system/generated',True)
    return {p:sorted(v) for p,v in edges.items()},unresolved,ambiguous

def closure(edges, roots):
    seen=set();todo=list(roots)
    while todo:
        p=todo.pop()
        if p in seen or p not in edges:continue
        seen.add(p);todo.extend(edges[p])
    return seen
