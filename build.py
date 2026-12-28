#!/usr/bin/env python3
"""Builds and checks CustomMarkersUntarnished.dll, then packs the patch.
usage: build.py [--ini FILE]
  --ini FILE  pack a full copy of this CustomMarkers.ini with only the colours changed (keeps a player's own settings).
  default     pack an INI with the colour keys only; Custom Markers uses its own defaults for every other key.
Environment: WINSDK_PATH (xwin sysroot with crt/ and sdk/), LLVM_BIN (folder with clang-cl and lld-link)."""
import argparse, hashlib, os, pathlib, re, shutil, struct, subprocess, sys, zipfile
from recolor_ini import C as COLOURS

ROOT = pathlib.Path(__file__).resolve().parent
NAME, VERSION = 'Custom Markers - Untarnished UI Patch', '0.4.3'
SDK = pathlib.Path(os.environ.get('WINSDK_PATH', '/Volumes/S512/Windows/Build-Tools/winsdk'))
LLVM = pathlib.Path(os.environ.get('LLVM_BIN', '/opt/homebrew/opt/llvm/bin'))
BUILD, DLL = ROOT / 'build', ROOT / 'build/CustomMarkersUntarnished.dll'

def run(*cmd):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'FAILED: {cmd[0]}\n{r.stdout[-3000:]}{r.stderr[-3000:]}')
    return r.stdout

def check_inputs():
    for line in (ROOT / 'inputs.sha256').read_text().splitlines():
        want, name = line.split(maxsplit=1)
        p = ROOT / name
        if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest() != want:
            sys.exit(f'{name} is missing or is not the pinned version: see BUILDING.md')

def compile_dll():
    inc = [x for d in ('crt/include', 'sdk/include/ucrt', 'sdk/include/shared', 'sdk/include/um') for x in ('-imsvc', SDK / d)]
    run(LLVM / 'clang-cl', '--target=x86_64-pc-windows-msvc', '/nologo', '/O2', '/MT', '/GS-', '/W4', '/WX', '/std:c++20', '/EHs-c-',
        '-DWIN32_LEAN_AND_MEAN', '-DNOMINMAX', *inc, '/c', ROOT / 'src/main.cpp', f'/Fo{BUILD / "main.obj"}')
    libs = [f'/libpath:{SDK / d}' for d in ('crt/lib/x86_64', 'sdk/lib/ucrt/x86_64', 'sdk/lib/um/x86_64')]
    run(shutil.which('lld-link') or LLVM / 'lld-link', '/nologo', '/dll', '/machine:x64', '/Brepro', '/opt:ref', '/opt:icf', f'/out:{DLL}',
        BUILD / 'main.obj', *libs, 'kernel32.lib', 'shell32.lib', 'ole32.lib', 'uuid.lib')
    exports = run(LLVM / 'llvm-readobj', '--coff-exports', DLL)
    for e in ('SKSEPlugin_Load', 'SKSEPlugin_Query', 'SKSEPlugin_Version'):
        if e not in exports:
            sys.exit(f'missing export {e}')

# Custom Markers versions the plugin supports: input DLL and the number of colours it must change there.
TARGETS = {'1.3.9': 67, '1.4.0': 104}
DATA_BYTES = 19 * 16 + 8  # 16-byte colours and the cursor tint in .rdata
NEW_ALPHA = ('0xf50c1012', '0xb441738c')  # panel background and separators; every other colour keeps its alpha
# Constants the shading reads, before and after, in code order per place.
SHADES = {'1.3.9': [], '1.4.0': [(1.6, 1.0), (1.25, 1.0)] + 2 * [(.52, .66), (.66, .66), (.78, .66)] + [(.75, .35), (.6, .35), (.35, .35)]}
LINE = re.compile(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)\s*(.*?)\s*(?:# (.*))?$')
IMM = re.compile(r'^\$(-?0x[0-9a-f]+), (.*)$')
RIP = re.compile(r'^-?0x[0-9a-f]+\(%rip\), (%xmm\d+)$')

def sections(dll):
    pe = struct.unpack_from('<I', dll, 0x3C)[0]; n = struct.unpack_from('<H', dll, pe + 6)[0]; opt = struct.unpack_from('<H', dll, pe + 20)[0]
    s = {}
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        vs, va, rs, raw = struct.unpack_from('<IIII', dll, o + 8)
        s[dll[o:o + 8].rstrip(b'\0').decode()] = (va, min(vs, rs), raw)
    return struct.unpack_from('<Q', dll, pe + 24 + 24)[0], s

def disassemble(dll):
    out = {}
    for line in run(LLVM / 'llvm-objdump', '-d', '--section=.text', dll).splitlines():
        m = LINE.match(line)
        if m:
            out[int(m[1], 16)] = (len(m[2].split()), m[3], m[4], m[5] or '')
    return out

def test_patch():
    """The plugin's own code on each pinned CustomMarkers.dll, checked by an independent disassembler: the patched code
    must have the same instructions, and only colour immediates and the constants read by the shading may differ."""
    exe, out = BUILD / 'apply_test', BUILD / 'image.bin'
    run(LLVM / 'clang++', '-std=c++20', '-O1', ROOT / 'tests/apply_test.cpp', '-o', exe)
    for ver, want in TARGETS.items():
        def fail(why):
            sys.exit(f'patch test {ver}: {why}')
        dll = ROOT / 'inputs' / ver / 'CustomMarkers.dll'
        r = run(exe, dll, out)
        if not r.startswith(f'ok=1 changed={want} ') or f'version={ver}' not in r:
            fail(r)
        img = out.read_bytes(); a, b = img[:len(img) // 2], img[len(img) // 2:]
        orig = dll.read_bytes(); base, sec = sections(orig)
        patched = bytearray(orig); allowed = set()
        for name in ('.text', '.rdata'):
            va, size, raw = sec[name]
            patched[raw:raw + size] = b[va:va + size]; allowed.update(range(va, va + size))
        diff = [k for k in range(len(a)) if a[k] != b[k]]
        if any(k not in allowed for k in diff):
            fail('bytes changed outside .text and .rdata')
        va, size, _ = sec['.rdata']
        data = sum(va <= k < va + size for k in diff)
        if data > DATA_BYTES:
            fail(f'{data} data bytes changed, expected at most {DATA_BYTES}')
        new = BUILD / f'CustomMarkers-{ver}-patched.dll'; new.write_bytes(patched)
        before, after = disassemble(dll), disassemble(new); new.unlink()
        if before.keys() != after.keys():
            fail('the instruction boundaries changed')
        def constant(note):
            m = re.search(r'0x([0-9a-f]+)', note)
            return struct.unpack_from('<f', a, int(m[1], 16) - base)[0]
        old, imms, loads = set(), 0, []
        for at, x in before.items():
            y = after[at]
            if x == y:
                continue
            p, q = IMM.match(x[2]), IMM.match(y[2])
            if x[:2] == y[:2] and x[1] in ('movl', 'orl') and p and q and p[2] == q[2]:
                if int(p[1], 16) >> 24 != int(q[1], 16) >> 24 and p[1] not in NEW_ALPHA:
                    fail(f'alpha changed at {at:x}')
                old.add(p[1]); imms += 1
                continue
            p, q = RIP.match(x[2]), RIP.match(y[2])
            if x[:2] == y[:2] and x[1] in ('movss', 'mulss') and p and q and p[1] == q[1]:
                loads.append((round(constant(x[3]), 6), round(constant(y[3]), 6)))
                continue
            fail(f'unexpected change at {at:x}: {x} -> {y}')
        # An instruction that already read the shared constant may be unchanged or read another copy of it.
        moved = lambda pairs: sorted(x for x in pairs if x[0] != x[1])
        if moved(loads) != moved(SHADES[ver]):
            fail(f'shading constants are {loads}, expected {SHADES[ver]}')
        left = [f'{at:x}' for at, x in after.items() if (m := re.match(r'\$(0x[0-9a-f]+)', x[2])) and m[1] in old]
        if left:
            fail(f'old colours left in the code: {left[:8]}')
        n = run(exe, dll, out, 'break')
        if 'ok=0 changed=0 failed=cursor untouched=1' not in n:
            fail('refusal: ' + n)
        print(f'patch test {ver}: {want} colours; llvm-objdump: {len(before)} instructions, {imms} colour immediates and {len(loads)} shading '
              f'constants differ, nothing else; no old colour left; an altered DLL is refused untouched')
        if loads:
            print('  shading constants:', ', '.join(f'{x} -> {y}' for x, y in loads))

def make_ini(src):
    out = BUILD / 'CustomMarkers.ini'
    if src:
        run(sys.executable, ROOT / 'recolor_ini.py', src, '--out', out)
    else:
        out.write_text('﻿' + ''.join(f'[{s}]\r\n' + ''.join(f'{k} = {v}\r\n' for k, v in d.items()) + '\r\n' for s, d in COLOURS.items()),
                       encoding='utf-8', newline='')
    return out

def pack(ini):
    dist = ROOT / 'dist'; dist.mkdir(exist_ok=True)
    z = dist / f'{NAME} {VERSION}.zip'
    with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as f:
        for p in (DLL, ini):
            f.write(p, f'SKSE/Plugins/{p.name}')
    meta = z.with_name(z.name + '.meta')
    meta.write_text('[General]\r\n' + ''.join(f'{k}={v}\r\n' for k, v in dict(gameName='SkyrimSE', modID=0, fileID=0, name=NAME, modName=NAME,
                    version=VERSION, category=84, fileCategory=1, installed='false', removed='false').items()), newline='')
    print(z); print(meta)

if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--ini', type=pathlib.Path)
    a = ap.parse_args()
    BUILD.mkdir(exist_ok=True)
    check_inputs(); compile_dll(); test_patch(); pack(make_ini(a.ini))
