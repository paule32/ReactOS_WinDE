"""Locate PE build tools across MSYS2 environments without changing PATH."""
import os
import shlex
import shutil
from pathlib import Path


def command(value):
    # An unquoted absolute filename may itself contain spaces.
    if Path(value).is_file():
        return [value]
    # Windows backslashes in paths must not be interpreted as escapes.
    if os.name == 'nt':
        return [x[1:-1] if x.startswith('"') and x.endswith('"') else x
                for x in shlex.split(value, posix=False)]
    return shlex.split(value)


def resolve(value, env, name, sibling=None):
    explicit = value or os.getenv(env)
    if explicit:
        args = command(explicit)
        if args and (Path(args[0]).is_file() or shutil.which(args[0])):
            return args
        raise FileNotFoundError(f'{env}: executable not found: {explicit}')
    roots = []
    if sibling:
        roots.append(Path(sibling).parent)
    native = os.getenv('NATIVE_CC')
    if native:
        args = command(native)
        if args:
            found = shutil.which(args[0]) or args[0]
            roots.append(Path(found).parent)
    found = shutil.which(name)
    if found:
        return [found]
    if os.name == 'nt':
        bases = [Path(p) for p in (os.getenv('MSYS2_ROOT'), os.getenv('MSYS2_ROOT_DIR')) if p]
        import sys
        bases.extend(Path(sys.executable).parents)
        for p in list(roots):
            bases.extend(p.parents)
        for base in bases:
            roots.extend(base / part / 'bin' for part in ('ucrt64', 'clang32', 'clang64', 'mingw32', 'mingw64'))
    for root in roots:
        for suffix in ('.exe', ''):
            path = root / (name + suffix)
            if path.is_file():
                return [str(path)]
    raise FileNotFoundError(f'{name} not found; set {env} to its executable path')


def pe_tools(cc=None, link=None):
    compiler = resolve(cc, 'PE_CC', 'clang')
    linker = resolve(link, 'PE_LINK', 'lld-link', compiler[0])
    return compiler, linker
