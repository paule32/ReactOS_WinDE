"""Capture actual subprocess invocations, including compiler commands in child builders."""
import atexit
import html
import json
import os
import sys
import time
from pathlib import Path
_INSTALLED=False

def argv_parts(argv):
    if isinstance(argv,(list,tuple)):return list(map(str,argv))
    # Windows Popen audit events can carry the already-quoted command line.
    if os.name=='nt':
        import ctypes
        from ctypes import wintypes
        fn=ctypes.windll.shell32.CommandLineToArgvW
        fn.argtypes=(wintypes.LPCWSTR,ctypes.POINTER(ctypes.c_int))
        fn.restype=ctypes.POINTER(wintypes.LPWSTR)
        free=ctypes.windll.kernel32.LocalFree
        free.argtypes=(ctypes.c_void_p,);free.restype=ctypes.c_void_p
        count=ctypes.c_int();ptr=fn(str(argv),ctypes.byref(count))
        if ptr:
            try:return [ptr[i] for i in range(count.value)]
            finally:free(ctypes.cast(ptr,ctypes.c_void_p))
    return [str(argv)]

def install():
    global _INSTALLED
    target=os.environ.get('REDE_BUILD_TRACE227')
    if not target or _INSTALLED:return
    _INSTALLED=True
    def hook(event,args):
        if event!='subprocess.Popen':return
        executable,argv,cwd,_=args
        record={'time':time.time(),'pid':os.getpid(),'cwd':str(cwd or os.getcwd()),'argv':argv_parts(argv)}
        with open(target,'a',encoding='utf-8') as f:f.write(json.dumps(record)+'\n')
    sys.addaudithook(hook)

def start(root,profile):
    out=Path(root)/'dist/reports';out.mkdir(parents=True,exist_ok=True);trace=out/'build-commands.jsonl';trace.write_text('',encoding='utf-8')
    os.environ['REDE_BUILD_TRACE227']=str(trace.resolve());install();state={'status':'failed or interrupted','profile':profile,'start':time.time()}
    def finish():
        rows=[json.loads(line) for line in trace.read_text(encoding='utf-8').splitlines() if line.strip()]
        state['seconds']=round(time.time()-state['start'],3);state['commands']=rows
        inputs=set()
        for row in rows:
            for arg in row['argv'][1:]:
                if arg.startswith('/def:'):arg=arg[5:]
                elif arg.startswith(('-', '/out:', '/implib:')):continue
                candidate=Path(arg)
                if candidate.suffix.lower() not in ('.c','.s','.asm','.py','.inc','.ld','.def'):continue
                if not candidate.is_absolute():candidate=Path(row['cwd'])/candidate
                try:inputs.add(candidate.resolve().relative_to(Path(root).resolve()).as_posix())
                except ValueError:pass
        state['observed_input_arguments']=sorted(inputs)
        (out/'build-report.json').write_text(json.dumps(state,indent=2),encoding='utf-8')
        commands='\n'.join(f"{i:04d}  {json.dumps(row['argv'],ensure_ascii=False)}" for i,row in enumerate(rows,1))
        text=f"ReactOS DE build report\nStatus: {state['status']}\nDuration: {state['seconds']} s\nCommands: {len(rows)}\nProfile: {profile}\n\nObserved source / linker input arguments:\n"+'\n'.join(state['observed_input_arguments'])+'\n\n'+commands
        (out/'build-report.html').write_text('<!doctype html><meta charset="utf-8"><title>Build report</title><pre>'+html.escape(text)+'</pre>',encoding='utf-8')
    atexit.register(finish)
    return state
