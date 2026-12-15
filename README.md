# Custom Markers - Untarnished UI Patch

**Version 0.3.0**

Recolours [Custom Markers - Mini Map - Loot Beams](https://www.nexusmods.com/skyrimspecialedition/mods/191027) to match [Untarnished UI](https://www.nexusmods.com/skyrimspecialedition/mods/75188): black see-through panels, white and grey text, grey-beige lines. It does not replace any Custom Markers file.

## Requirements

- Custom Markers - Mini Map - Loot Beams 1.3.9
- SKSE64

## The Problem

Most Custom Markers colours are settings, but some gold and brown ones are fixed in its DLL: the list scrollbar, muted text, the settings window and the cursor, which turns gold over clickable things.

## What the Patch Does

- `SKSE/Plugins/CustomMarkers.ini`: the colour settings.
- `SKSE/Plugins/CustomMarkersUntarnished.dll`: a small SKSE plugin. When the game starts, it changes the fixed colours of the loaded `CustomMarkers.dll` in memory. The file on disk stays as its author made it.

The plugin finds each colour by value and checks that every one is found the expected number of times. If anything differs, for example after a Custom Markers update, it changes nothing and says so in `Documents/My Games/Skyrim Special Edition/SKSE/CustomMarkersUntarnished.log`.

Not changed: colours with a meaning (favourites, notes, cleared places, allies and enemies, loot beams).

## Install

Install with a mod manager. Custom Markers saves its settings to `SKSE/Plugins/CustomMarkers.ini`; with Mod Organizer 2 an existing copy in `overwrite` wins over this patch, so move it out first.

## Build from Source

See `BUILDING.md`.

## Verification Status

- Offline, on the pinned Custom Markers 1.3.9 DLL: 39 places changed, old colours gone, an altered DLL refused unchanged.
- In game (Skyrim 1.7.104, Custom Markers 1.3.9): both plugins load and the log reports all 39 changes. The scrollbar, settings window and cursor match Untarnished UI.

## Credits and Permissions

This patch contains no files from either mod.

- [Custom Markers - Mini Map - Loot Beams](https://www.nexusmods.com/skyrimspecialedition/mods/191027) by rijosan: not granted on the Nexus page for this kind of patch
- [Untarnished UI](https://www.nexusmods.com/skyrimspecialedition/mods/75188) by Vor: only its colours are matched, no permission needed

Permission still needed: Custom Markers - Mini Map - Loot Beams.

## License

MIT, see `LICENSE`.
