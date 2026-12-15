"""Recolour CustomMarkers.ini to the Untarnished UI palette. Only the keys below change.
usage: recolor_ini.py <ini> [--out FILE]   (without --out: prints the changes only)
Palette source: styles.ini of the Untarnished patches for Photo Mode and Dialogue History. Colours are AARRGGBB."""
import sys,pathlib
C={'Appearance':dict(TitleColor='FFFFFF',BodyColor='CCCCCC',BgColor='AD000000',BorderColor='AD918A81',HighlightColor='26FFFFFF',TabColor='FF333333',BgGradient='0',BgVignette='0',BgHighlight='0',BgBorder='0'),
'Filters':dict(TextColor='FFFFFF',IconDiscColor='EB000000',IconRingColor='FF918A81',BgColor='AD000000',BorderColor='AD918A81'),
'NavigationOverlay':dict(GlanceBorderColor='FF918A81',GlanceRimBandColor='C8000000',GlanceLabelColor='FFFFFF'),
'PathTrail':dict(Color='E6918A81',PulseColor='FFFFFF'),
'DestinationRoute':dict(ColorR='253',ColorG='216',ColorB='53',GlowR='253',GlowG='216',GlowB='53',ChevronR='255',ChevronG='255',ChevronB='255'),
'Markers':dict(PinTint='FFFDD835',FavColor='E6FDD835')}
def main():
    src=pathlib.Path(sys.argv[1]); raw=src.read_bytes(); lines=raw.decode('utf-8').splitlines(keepends=True); sec=''; seen=set(); n=0
    for i,l in enumerate(lines):
        s=l.strip().lstrip('﻿')
        if s.startswith('['): sec=s.strip('[]'); continue
        if '=' not in l: continue
        k,v=l.split('=',1); key=k.strip(); new=C.get(sec,{}).get(key)
        if new is None: continue
        seen.add((sec,key)); old=v.strip(); eol=l[len(l.rstrip('\r\n')):]
        if old!=new: n+=1; print(f'[{sec}] {key}: {old} -> {new}'); lines[i]=f'{k}= {new}{eol}'
    miss={(s,k) for s in C for k in C[s]}-seen
    if miss: sys.exit(f'ERROR: keys not found, nothing written: {sorted(miss)}')
    print(n,'values change')
    if '--out' in sys.argv: pathlib.Path(sys.argv[sys.argv.index('--out')+1]).write_bytes(''.join(lines).encode('utf-8'))

if __name__ == '__main__':
    main()
