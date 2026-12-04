# v16 — 2026 card photo reconciliation and browser-build correction

- Added the five clearer user-provided December 3 front / reverse photos under
  `assets/2026-detail-photos/` as source documentation.
- Corrected Winds & Dragons row 36 to the two printed alternatives
  `NNNN EEEE WWWW SSSS` (16 tiles) and `NNN EEEE WWWWW SSS` (15 tiles);
  both are reference-only, and the second totals 15 tiles.
- Preserved row 39 (`EEE 2222 2222 WWWW`, 15 tiles), row 42 alternative 2
  (`FF EEEEE WWWWW DD DD`, 16 tiles), and row 43
  (`NN EEE 2026 WWWW SS`, 15 tiles) exactly as printed and disabled.
- Corrected 369 row 46: both alternatives are
  `FFF 33 666 99 DDDD`, one matching-Dragon and one opposite-Dragon; both are
  valid 14-tile forms.
- Rechecked the Consecutive Run panel at higher resolution: row 23 is
  `FFF 11 22 333 DDDD` in both alternatives, with the second suit carrying the
  middle-number pair and matching Dragon. Both alternatives are 14 tiles.
- Corrected the audit table to show Winds & Dragons row 36 alternative 2 as
  15 tiles (`NNN EEEE WWWWW SSS`), not 16. The source DSL and validator already
  held the correct 3+4+5+3 count.
- Updated the source audit and generated 2026 card data. Coverage is now 68
  strict 14-tile alternatives across 52 rows, producing 1,644 concrete suit /
  number / Dragon candidates.
- Fixed the browser ZIP workflow's working directory. The ZIP has a top-level
  `AmericanMahjongDS-v16/` folder, so GitHub Actions now runs tests and make
  from inside that folder and uploads the ROM from the correct path.
- Added checks for the corrected source readings, tile counts, matching / 
  opposite Dragon alternatives, 1,644 generated candidates and ZIP workflow
  paths.

The host regression suite remains separate from a real devkitARM compile or
emulator test; v16 is a source package, not a confirmed `.nds` ROM.
