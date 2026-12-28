"""Recolour CustomMarkers.ini to the Untarnished UI palette. Only the keys below change.
usage: recolor_ini.py <ini> [--out FILE]   (without --out: prints the changes only). Missing keys are added to their section.
Palette source: styles.ini of the Untarnished patches for Photo Mode and Dialogue History. Colours are AARRGGBB."""
import sys,pathlib
C={'Appearance':dict(TitleColor='FFFFFF',BodyColor='CCCCCC',BgColor='AD000000',BorderColor='AD918A81',HighlightColor='26FFFFFF',TabColor='FF333333',BgGradient='0',BgVignette='0',BgHighlight='0',BgBorder='0'),
'Filters':dict(TextColor='FFFFFF',IconDiscColor='EB000000',IconRingColor='FF918A81',BgColor='AD000000',BorderColor='AD918A81'),
'NavigationOverlay':dict(GlanceBorderColor='FF918A81',GlanceRimBandColor='C8000000',GlanceLabelColor='FFFFFF',GlanceGilded='0',GlanceLabelGilded='0',InspectGilded='0'),
'PathTrail':dict(Color='E6918A81',PulseColor='FFFFFF'),
'DestinationRoute':dict(ColorR='253',ColorG='216',ColorB='53',GlowR='253',GlowG='216',GlowB='53',ChevronR='255',ChevronG='255',ChevronB='255'),
'Markers':dict(PinTint='FFFDD835',FavColor='E6FDD835'),
'PanelStyle':dict(Style='0',CustomColors='1',BgColor='AD000000',BorderColor='AD918A81',TitleColor='FFFFFF',BodyColor='CCCCCC',IconTint='00FFFFFF'),
'StatCard':dict(CustomColors='1',BgColor='AD000000',TitleColor='FFFFFF',BodyColor='CCCCCC',BorderTint='FF918A81',IconTint='FFFFFFFF',MinimalTextColor='FFFFFFFF',MinimalBorderColor='00918A81'),
'HoldMap':dict(BannerCustomColor='1',BannerBgColor='AD000000',ColourStyle='2',BorderStyle='0',TintStrength='10')}
# HoldMap: without BannerCustomColor the hold banner is filled with 32% of the hold's own colour, gold for Whiterun.
# ColourStyle=2 draws the hovered hold in the title colour, white; BorderStyle=0 is a plain line; TintStrength is 22 by default.
# 1.4.0: HoldMap, PanelStyle and StatCard are new, and Style=0 keeps the flat panels instead of the new Gilded default; the Gilded keys
# turn the new gold frames of the Mini Radar, its label and Inspect off. 1.3.9 ignores all of these; 1.4.0 ignores [Filters] TextColor.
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
    eol='\r\n' if raw.count(b'\r\n') else '\n'
    for s in C:
        add=[f'{k} = {v}{eol}' for k,v in C[s].items() if (s,k) not in seen]
        if not add: continue
        n+=len(add); print(f'[{s}] adds', ', '.join(a.split(' =')[0] for a in add))
        heads=[i for i,l in enumerate(lines) if l.strip().lstrip('\ufeff')==f'[{s}]']
        if heads:
            i=heads[0]+1
            while i<len(lines) and not lines[i].strip().startswith('['): i+=1
            while i>heads[0]+1 and not lines[i-1].strip(): i-=1
            lines[i:i]=add
        else:
            if lines and not lines[-1].endswith(('\n','\r')): lines[-1]+=eol
            lines+=[eol,f'[{s}]{eol}',*add]
    print(n,'values change')
    if '--out' in sys.argv: pathlib.Path(sys.argv[sys.argv.index('--out')+1]).write_bytes(''.join(lines).encode('utf-8'))

if __name__ == '__main__':
    main()
