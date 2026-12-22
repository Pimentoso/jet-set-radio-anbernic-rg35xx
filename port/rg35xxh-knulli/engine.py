"""Generate the Linux ARM64 dispatch table from the game and runtime ELF symbols."""
from pathlib import Path
import os
import re
import subprocess as sp

os.chdir(Path(__file__).resolve().parents[2])
out = Path('build/rg35xxh-knulli')
rt = Path('port/runtime')
llvm = Path(sp.check_output(['brew', '--prefix', 'llvm@18'], text=True).strip()) / 'bin'


def symbols(objects, undefined=False):
    mode = '--undefined-only' if undefined else '--defined-only'
    result = sp.check_output([llvm / 'llvm-nm', '-gj', mode, *objects], text=True)
    return set(result.splitlines())


def generate_dispatch():
    objects = (out / 'objects.txt').read_text().splitlines()
    if not objects:
        raise SystemExit('Missing game objects')
    host = [out / 'host' / (p.stem + '.o') for p in rt.glob('*.c')] + [out / 'host/math.o']
    runtime = symbols(host)
    game = symbols(objects)
    functions = {row[3]: int(row[1], 16) for line in Path('functions.txt').read_text().splitlines()
                 if (row := line.split()) and row[0] == 'F'}
    known = game | runtime | {'memcpy', 'memset', 'setjmp', 'longjmp'}
    interp = (symbols(objects, True) & functions.keys()) - known
    functions.update({n: int(n[-8:], 16) for n in runtime if re.fullmatch(r'port_entry_[a-f0-9]{8}', n)})
    table = sorted((addr, n) for n, addr in functions.items() if n in known or n in interp)
    with (out / 'dispatch.c').open('w') as f:
        print('#include "port.h"', file=f)
        for name in sorted(interp):
            print(f'PORT_INTERP({name}, {functions[name]:#x})', file=f)
        for i, (_, name) in enumerate(table):
            print(f'extern char fn{i}[] __asm__("{name}");', file=f)
        print('const struct port_entry port_table[] = {', file=f)
        for i, (addr, name) in enumerate(table):
            print(f'    {{{addr:#x}, fn{i}, "{name}", {int(name in interp)}}},', file=f)
        print('};', file=f)
        print(f'const unsigned port_table_size = {len(table)};', file=f)
    print(len(table), 'dispatch entries, interpreted:', sorted(interp), flush=True)


if __name__ == '__main__':
    generate_dispatch()
