#!/usr/bin/env python3
"""Builds and checks CustomMarkersUntarnished.dll, then packs the patch.
usage: build.py [--ini FILE]
  --ini FILE  pack a full copy of this CustomMarkers.ini with only the colours changed (keeps a player's own settings).
  default     pack an INI with the colour keys only; Custom Markers uses its own defaults for every other key.
Environment: WINSDK_PATH (xwin sysroot with crt/ and sdk/), LLVM_BIN (folder with clang-cl and lld-link)."""
import argparse, hashlib, os, pathlib, shutil, struct, subprocess, sys, zipfile
from recolor_ini import C as COLOURS

ROOT = pathlib.Path(__file__).resolve().parent
NAME, VERSION = 'Custom Markers - Untarnished UI Patch', '0.3.0'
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

def test_patch():
    """The plugin's own code on the pinned CustomMarkers.dll: only the expected bytes may change."""
    exe, out = BUILD / 'apply_test', BUILD / 'image.bin'
    run(LLVM / 'clang++', '-std=c++20', '-O1', ROOT / 'tests/apply_test.cpp', '-o', exe)
    r = run(exe, ROOT / 'inputs/CustomMarkers.dll', out)
    b = out.read_bytes(); a, b = b[:len(b) // 2], b[len(b) // 2:]

    diff = [k for k in range(len(a)) if a[k] != b[k]]

    if not r.startswith('ok=1 changed=39 '):
        sys.exit('patch test: ' + r)
    left = [c for c in ((140, 115, 65, 180), (160, 150, 130, 255)) if bytes(c) in b] + \
           [v for v in ((.55, .45, .25, 1.), (1., .86, .55, 1.)) if struct.pack('<4f', *v) in b]
    if left or len(diff) > 21 * 4 + 17 * 16 + 8:
        sys.exit(f'patch test: colours left {left}, {len(diff)} bytes changed')
    n = run(exe, ROOT / 'inputs/CustomMarkers.dll', out, 'break')
    if 'ok=0 changed=0 failed=cursor untouched=1' not in n:
        sys.exit('refusal test: ' + n)
    print(f'patch test: 39 places, {len(diff)} bytes changed, old colours gone; changed DLL is refused untouched')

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
