# Notes

- The colours come from the Photo Mode and Dialogue History patches for Untarnished UI (`styles.ini`).
- 21 values are immediates of `mov` instructions in `.text`, 17 are 16-byte constants in `.rdata`, and one pair of floats (41, 115) is the cursor's hover tint in `DrawCursor`, used nowhere else in 1.3.9.
- The compiler merges equal constants, so pop-up border, window border and button hover share one colour, and so do check mark and pressed button.
- The plugin runs on SKSE's PostLoad message, so plugin load order does not matter. It uses no game addresses.
- Versions 0.1.0 (INI only) and 0.2.0 (full rebuilt CustomMarkers.dll) came before this repository.
- Open: the colour-only INI (default build) has not been tried in game.
