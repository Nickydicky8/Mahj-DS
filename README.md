# Mahj DS

American Mah Jongg for the Nintendo DS, playable on DS / DS Lite hardware and
Android emulators such as DraStic. Play alone against three computer players,
or with 2-4 people passing the DS around (pass and play), using the 2026 card.
Written in C with BlocksDS (libnds).

**Current version: v29** — the card one section at a time (L/R between
sections); version-named ROMs (`MahjDS-v29.nds`); three new deluxe themes
(Sky Hopper, Meadow Route, Forest Quest); original chiptune music with a
Music ON/OFF option. Also: calling discards by the card rules, pass and play
for 2-4 people, 14 player icons, touch buttons, drag-to-rearrange, starred
card lines; 14 themes; DS-only and DSi ROMs.

## Status

- All 55 card rows and 73 hand variants are playable and verified as 14-tile
  hands (1,589 concrete suit / number / Dragon combinations).
- Full table flow: deal, Charleston (Right, Across, Left; optional second
  Charleston Left, Across, Right; optional blind passes; courtesy pass), turns,
  discard claims with Mah Jongg priority, exposures, Joker exchanges and
  verified Mah Jongg, against three basic AI players.
- Title screen with a main menu: 14 themes (Midnight Brass default; 10
  colour themes and 4 deluxe painted scenes: Sakura Sunset, Sky Hopper,
  Meadow Route, Forest Quest) or Shuffle (new theme each hand); blind pass
  on/off (off by default); Joker calls; Music on/off. The version (v29) shows
  on the title screen and menu.
- Music: five original four-voice chiptunes, one for the colour themes and
  one per deluxe theme.
- The 2026 card (X) opens on the top screen in the printed suit colours, with
  every hand's rule; your rack stays visible below. One section at a time
  (2026, 2468, ... Singles and Pairs); L/R change section. Rows printed with
  "-or-" are two lines (5a, 5b). Star up to 3 lines (SELECT) to keep them on
  the table screen while you play.
- Setup: 1 player, or 2-4 people passing the DS (the computer fills empty
  seats); everyone picks one of 14 player icons (7 people, 7 animals), and the
  computer players get random icons each match.
- Touch buttons for every action (the button labels show the matching key),
  and drag tiles with the stylus to rearrange your rack.
- Not built yet: scoring and payments, stronger AI, sound effects, save files
  (settings reset when the DS is switched off). See `AI_HANDOFF.md` for the plan.
- Built on GitHub (see `BUILD_ON_GITHUB.md`); test the ROM with
  `FIRST_ROM_TEST.md`.

## Controls

| When | Controls |
|---|---|
| Title / main menu | Up/Down choose a line; Left/Right or L/R change the theme, blind pass, Joker calls or Music; A or START goes on to setup. Tap a line to use it (theme: tap the left half to go back, right half to go forward). |
| Setup | Up/Down or tap: 1-4 players; then each person picks an icon (D-pad or tap; A chooses, B goes back). |
| Pass and play | When the DS has to change hands the rack is hidden: the named player takes the DS and presses A. |
| Your rack | Tap a tile to choose it; drag it with the stylus to move it. Touch buttons at the bottom work like the keys they name. |
| Charleston / courtesy | Tap a tile, or D-pad + A, to mark it; B clears. The pass goes when enough tiles are marked. |
| Blind pass (only if turned ON in the menu; first Left, last Right) | Left/Right choose 0-3 blind tiles (passed on unseen from the tiles coming to you); A confirms, then choose the rest |
| Courtesy / second-Charleston prompts | Left/Right change the number (second Charleston: Left = yes, Right = no); A confirms. In pass and play everyone answers; one "no" stops the second Charleston. |
| Any time during a hand | START sorts your rack |
| Your draw | A draws from the wall |
| Your discard | Tap or D-pad to choose; A discards; SELECT starts a Joker exchange |
| Joker exchange | L/R choose an exposure, X choose a Joker, tap/D-pad your matching tile, A exchange, B exit |
| A discard you can call | The top screen shows the card lines the group fits. Y calls it (your matching tiles first, then Jokers), B lets it go; L/R make the group smaller/bigger, A or a tap picks tiles yourself. Mah Jongg tile: Y declares. A call that needs a Joker passes by itself after 2.5 s. |
| Pass and play: ANYONE CALLING? | Tap your name within 2.5 s to call the tile; the DS then goes to you. B: no calls. |
| Any time | X opens the card on the top screen (Up/Down line, L/R or Left/Right previous/next section, A details, SELECT star/unstar, B close); Y hand check (A declares Mah Jongg when exact) |
| Hand over | START deals a new hand; B returns to the main menu |

## Project layout

- `source/` — game code. `game.c` rules and turn engine, `card_analyzer.c`
  hand matching, `render.c` / `input.c` DS screens, touch buttons and stylus
  dragging, `title.c` title screen, menu and player setup, `screen.c`
  flicker-free text buffers, `gfx.c` pixel-art tile layers, `tile_art.c`
  generated tile graphics, `music.c` the music player, `music_data.c`
  generated songs, `version.h` the version shown on screen.
- `cards/` — the 2026 card data. `build_2026_patterns.py` is the single
  source of hand definitions and generates `source/card_patterns.h`;
  `2026-pattern-audit.md` lists every row in plain language.
- `tests/` — host tests (`run_host_tests.sh`) and memory-safety tests
  (`run_sanitizers.sh`). GitHub runs both before every ROM build.
- `tools/` — generators for the card catalog, the audit document and the
  pixel-art tiles (`build_tile_art.py`; `--preview out.png` draws a sheet), and
  the 14 themes (`themes.py`; the deluxe scenes in `scene_sakura.py`,
  `scene_skyhop.py`, `scene_meadow.py`, `scene_forest.py`, sharing
  `scene_kit.py`), the 14 player icons (`player_icons.py`), all read by
  `build_tile_art.py`. `build_music.py` holds the songs (notes, chords and
  patterns) and writes `source/music_data.c`; `--wav DIR` renders previews.
- `VERSION` — the version (v29). Change it and `source/version.h` together
  for a new release; GitHub names the ROMs from it.
- `.github/workflows/build-nds.yml` — the GitHub build (BlocksDS Docker image).
- `docs/history/` — notes from versions 6–17.

## Regenerating card data

```sh
python3 cards/build_2026_patterns.py
python3 tools/build_card_catalog.py
python3 tools/build_pattern_audit.py
sh tests/run_host_tests.sh
```
