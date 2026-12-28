# Custom Markers - Untarnished UI Patch

**Version 0.4.3**

Recolours [Custom Markers - Mini Map - Loot Beams](https://www.nexusmods.com/skyrimspecialedition/mods/191027) to match [Untarnished UI](https://www.nexusmods.com/skyrimspecialedition/mods/75188): black see-through panels, white and grey text, grey-beige lines. It does not replace any Custom Markers file.

## Requirements

- Custom Markers - Mini Map - Loot Beams 1.4.0 (1.3.9 also works)
- SKSE64

## The Problem

Most Custom Markers colours are settings, but some gold and brown ones are fixed in its DLL: the list scrollbar, muted text, the settings window, Inspect titles, the glow of hovered markers, and the cursor, which turns gold over clickable things. The hover card of 1.4.0 also shades its light, border and icons towards gold, whatever colour is set.

## What the Patch Does

- `SKSE/Plugins/CustomMarkers.ini`: the colour settings.
- `SKSE/Plugins/CustomMarkersUntarnished.dll`: a small SKSE plugin. When the game starts, it changes the fixed colours of the loaded `CustomMarkers.dll` in memory. The file on disk stays as its author made it.

The plugin finds each colour by value and checks that every one is found the expected number of times. If anything differs, for example after a Custom Markers update, it changes nothing and says so in `Documents/My Games/Skyrim Special Edition/SKSE/CustomMarkersUntarnished.log`.

Custom Markers 1.4.0 adds a gold Gilded look. The INI sets the List panel and both Legends to the flat Color style with the patch colours, gives the hover card and the hold banner the same colours, draws the outline and tint of a hovered hold in white instead of the hold's own colour (Settings, Map, Hold Colours, Heraldic to undo), and turns off the gold frames of the Mini Radar, its label and Inspect (Settings, Gilded Frame, to turn them back on).

Not changed: colours with a meaning (favourites, notes, cleared places, allies and enemies, loot beams, danger level).

## Install

Install with a mod manager. Custom Markers saves its settings to `SKSE/Plugins/CustomMarkers.ini`; with Mod Organizer 2 an existing copy in `overwrite` wins over this patch, so move it out first.

## Build from Source

See `BUILDING.md`.

## Verification Status

- Offline, on the pinned Custom Markers DLLs: 67 colours changed in 1.3.9 and 104 in 1.4.0. The code is disassembled before and after with `llvm-objdump`: only colour values and the shading constants differ, no old colour is left in it, and an altered DLL is refused unchanged.
- In game (Skyrim 1.7.104, Custom Markers 1.3.9, patch 0.3.0): both plugins load and the log reports all 39 changes. The scrollbar, settings window and cursor match Untarnished UI.
- In game with Custom Markers 1.4.0: patch 0.4.0 loads and logs all its changes, but some gold was left. 0.4.1 loads, logs all 104 changes and its hover card is neutral. The hold banner of 0.4.2 is black as intended. 0.4.3 logs all 104 changes; the world map (Legend, List panel, hover card, hold banner, hold outline) shows no gold. Inspect and the Mini Radar are not checked with 0.4.3.

## Credits and Permissions

This patch contains no files from either mod.

- [Custom Markers - Mini Map - Loot Beams](https://www.nexusmods.com/skyrimspecialedition/mods/191027) by rijosan: permission to share this patch on Nexus and GitHub given by private message, 2026-12-16
- [Untarnished UI](https://www.nexusmods.com/skyrimspecialedition/mods/75188) by Vor: only its colours are matched, no permission needed

## License

MIT, see `LICENSE`.
