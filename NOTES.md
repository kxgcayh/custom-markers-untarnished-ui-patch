# Notes

- The colours come from the Photo Mode and Dialogue History patches for Untarnished UI (`styles.ini`).
- 21 values are immediates of `mov` instructions in `.text`, 17 are 16-byte constants in `.rdata`, and one pair of floats (41, 115) is the cursor's hover tint in `DrawCursor`, used nowhere else in 1.3.9.
- The compiler merges equal constants, so pop-up border, window border and button hover share one colour, and so do check mark and pressed button.
- The plugin runs on SKSE's PostLoad message, so plugin load order does not matter. It uses no game addresses.
- Versions 0.1.0 (INI only) and 0.2.0 (full rebuilt CustomMarkers.dll) came before this repository.
- The colour-only INI (default build) of 0.3.0 was tested in game on 2026-12-16.
- 1.4.0 (2026-12-28): the theme constants are unchanged, but the compiler loads them into more registers (`mov edx`, `ecx`, `r12d` to `r14d`), so the matcher takes any `mov r32, imm32` and the counts are kept per version. With 0.3.0, 1.4.0 failed at `scrollbar and separators` (1 of 2) and changed nothing.
- 1.4.0 INI: panels default to `[PanelStyle] Style = 2` (Gilded), whose border is `PanelGoldCol()`: gold unless `CustomColors = 1`. `PanelIconTint` defaults to gold at full strength; alpha 0 keeps the icons' own colour. The hover card border is gold unless `[StatCard] CustomColors = 1`. `[Filters] TextColor` is no longer read; `[Filters] BgColor` and `BorderColor` are, before `[PanelStyle]`.
- 0.4.0 in game (2026-12-28, 1.4.0): log OK with 52 colours, but gold was left. Two causes, both fixed in 0.4.1:
  - Colours with a run-time alpha are compiled to `or r32, 0x00BBGGRR`, or to a `mov` with alpha 0, which the matcher did not look for. Colours typed at the place of use (marker hover, player pulse, beacon label, Inspect) were not in the table.
  - Some 1.4.0 code scales red, green and blue differently, so any input turns gold and no INI value helps: `DrawLamplight` (0.75, 0.60, 0.35), `GildedColour` (exponents 1, 1.25, 1.6), `ShadeIconGilded` (0.78, 0.66, 0.52). The `[rip + disp32]` of those loads is pointed at one shared constant. The constants themselves are shared with other code and must not be edited.
- The build test was checked with two deliberate faults (wrong shading target, write one byte off): both stop the build.
- Left warm on purpose: hold colours, danger level, loot and container glyphs, the door glyph (only when its icon is missing), the retrace arrow, and the yellow of favourites, pins and the route. Not patched, only used by Gilded styles the INI turns off: the ring light in `MinimapRenderer.cpp` and the dark end of the gems (48, 26, 8).
- 0.4.1 in game (2026-12-28): log OK with 104 colours, hover card neutral. The hold banner was still gold for Whiterun: `BannerBackground()` fills it with 32% of the hold colour. 0.4.2 sets `[HoldMap] BannerCustomColor = 1` and `BannerBgColor`.
- 0.4.2 in game (2026-12-28): the user confirmed the hold banner.
- 0.4.3: `[HoldMap] ColourStyle = 2` draws the outline and tint of the hovered hold in the title colour, white here, `BorderStyle = 0` drops the glow and `TintStrength = 10` keeps the white tint light. Approved in game by the user (2026-12-28). Not checked: Inspect, Mini Radar, the line in an all-snow hold.
