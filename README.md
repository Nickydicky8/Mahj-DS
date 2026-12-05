# Mahj DS

American Mah Jongg for the Nintendo DS, playable on DS / DS Lite hardware and
Android emulators such as DraStic. You play South against three computer
opponents using the 2026 card. Written in C with BlocksDS (libnds).

**Current version: v26** — Sakura Sunset deluxe theme with a painted scene and
portraits, the colour-coded 2026 card on the top screen, title screen with 11
themes (or Shuffle), blind pass off by default; DS-only and DSi ROMs.

## Status

- All 55 card rows and 73 hand variants are playable and verified as 14-tile
  hands (1,589 concrete suit / number / Dragon combinations).
- Full table flow: deal, Charleston (Right, Across, Left; optional second
  Charleston Left, Across, Right; optional blind passes; courtesy pass), turns,
  discard claims with Mah Jongg priority, exposures, Joker exchanges and
  verified Mah Jongg, against three basic AI players.
- Title screen with a main menu: 11 themes (Midnight Brass default, Sakura
  Sunset deluxe) or Shuffle (new theme each hand), and the blind pass on/off
  (off by default).
- The 2026 card (X) opens on the top screen in the printed suit colours, with
  every hand's rule; your rack stays visible below.
- Not built yet: scoring and payments, stronger AI, graphical card list, sound,
  save files (settings reset when the DS is switched off). See `AI_HANDOFF.md` for the plan.
- Built on GitHub (see `BUILD_ON_GITHUB.md`); test the ROM with
  `FIRST_ROM_TEST.md`.

## Controls

| When | Controls |
|---|---|
| Title / main menu | Up/Down choose a line; Left/Right or L/R change the theme or blind pass; A or START plays. Tap a line to use it (theme: tap the left half to go back, right half to go forward). |
| Charleston / courtesy | Tap a tile, or D-pad + A, to mark it; B clears. The pass goes when enough tiles are marked. |
| Blind pass (only if turned ON in the menu; first Left, last Right) | Left/Right choose 0-3 blind tiles (passed on unseen from the tiles coming to you); A confirms, then choose the rest |
| Courtesy / second-Charleston prompts | Left/Right change the number or Yes/No; A confirms |
| Any time during a hand | START sorts your rack |
| Your draw | A draws from the wall |
| Your discard | Tap or D-pad to choose; A discards; SELECT starts a Joker exchange |
| Joker exchange | L/R choose an exposure, X choose a Joker, tap/D-pad your matching tile, A exchange, B exit |
| Opponent discards a tile you can use | Mah Jongg: Y claims, B passes. Exposure: L/R group size, mark tiles with A or tap, Y calls, B passes |
| Any time | X opens the card on the top screen (Up/Down hand, Left/Right or L/R page, A details, B close); Y hand check (A declares Mah Jongg when exact) |
| Hand over | START deals a new hand; B returns to the main menu |

## Project layout

- `source/` — game code. `game.c` rules and turn engine, `card_analyzer.c`
  hand matching, `render.c` / `input.c` DS screens and controls, `title.c` title
  screen and menu, `screen.c`
  flicker-free text buffers, `gfx.c` pixel-art tile layers, `tile_art.c`
  generated tile graphics.
- `cards/` — the 2026 card data. `build_2026_patterns.py` is the single
  source of hand definitions and generates `source/card_patterns.h`;
  `2026-pattern-audit.md` lists every row in plain language.
- `tests/` — host tests (`run_host_tests.sh`) and memory-safety tests
  (`run_sanitizers.sh`). GitHub runs both before every ROM build.
- `tools/` — generators for the card catalog, the audit document and the
  pixel-art tiles (`build_tile_art.py`; `--preview out.png` draws a sheet), and
  the 11 themes (`themes.py`; the deluxe scene in `scene_sakura.py` and
  portraits in `portraits.py`, all read by `build_tile_art.py`).
- `.github/workflows/build-nds.yml` — the GitHub build (BlocksDS Docker image).
- `docs/history/` — notes from versions 6–17.

## Regenerating card data

```sh
python3 cards/build_2026_patterns.py
python3 tools/build_card_catalog.py
python3 tools/build_pattern_audit.py
sh tests/run_host_tests.sh
```
