# AI handoff — Mahj DS (v31)

Read this first when continuing the project in a new session. Verify claims
against the actual files; this note can lag the code.

## 1. Goal and user preferences
- American Mah Jongg (not Chinese, Riichi or solitaire) for Nintendo DS / DS
  Lite, playable in DraStic on Android and on real hardware. Final look:
  retro pixel art.
- One human (South) vs three AI opponents first; pass-and-play later, if at all.
- The user's own 2026 card is the rules and hands authority. The League 2026
  listing at mahjonggschool.com/cards/065b0b3ba6ba matches it line for line and
  is a useful cross-check with plain-language descriptions of every hand.
- Builds happen in the browser via GitHub Actions; the user installs nothing.
  The user is new to GitHub: give exact click-by-click steps and list exactly
  which files changed in each new version.
- Repository: https://github.com/Nickydicky8/Mahj-DS (public; the user chose
  this and is fine with it). Do not add card scans or images back in.

## 2. Status at v31
- Engine: 152-tile set; deal (East 14, others 13); Charleston Right/Across/Left,
  optional second Charleston Left/Across/Right, blind passes on first Left and
  last Right only when `blind_pass_enabled` (menu option, default OFF - the
  user's house rule skips them), then optional courtesy pass; Jokers never passable; Flowers are
  ordinary tiles; turns; claims (Mah Jongg beats exposure, then next-in-turn
  priority); Pung/Kong/Quint/Sextet calls with Jokers; Joker exchanges from any
  seat's exposures; verified Mah Jongg on self-draw or discard; basic AI that
  calls, exchanges and declares.
- Card: all 55 rows / 73 alternatives enabled, 1,589 concrete patterns.
- Display: text consoles over pixel-art tile and felt layers (gfx.c). The app
  opens on a title screen / main menu (title.c, render_title): START GAME,
  THEME (16 themes or Shuffle = new theme each hand), Blind pass ON/OFF,
  Call time (3/5/8/12 sec/Wait; title_call_frames()), Music ON/OFF, RECORD
  (TITLE_ROW_* in title.h; hint line on TITLE_ROW_HINT).
  B after a hand returns to the menu. Menu settings are not saved yet.
- Call time (v31): GameState.call_frames (0 = wait) is set from the menu in
  seat_players(); it is the Joker-offer claim_timer (u16) and the pass and
  play call_window (0 -> GAME_CALL_WAIT_FRAMES). The Joker calls option was
  removed: Joker offers are always on.
- Discard cursor (v31): keep_cursor() in game.c keeps `selected` between
  turns (clamped to the rack).
- Card view (v31): VIEW_TYPED_CARD keeps the rack live: stylus drag and
  START sort work (input.c rack_touch_allowed, tap_tile only selects there).
- Record (v31): source/record.c. Single player hands only (game_human_count
  == 1). main.c calls record_note_game() every frame; it counts a hand once
  (GameState.hand_recorded) when phase is HAND_WON/HAND_OVER, using
  winner_seat, win_by_discard, winning_hand_id + winning_alt -> card line.
  File "MahjDS-record.dat" (relative path; libnds fatInitDefault() sets the
  working directory), 20-result history, per-card-line win counts, CRC-32,
  tmp-file + rename. fatInitDefault() fails with no SD/DLDI (DraStic without
  drastic_dldi.img): the Record then works in RAM and says NOT SAVED.
  Tests stub fat.h (tests/stubs/fat_stub.c, temp working directory).
  Record screen: TITLE_SCREEN_RECORD (title.c update_record, render.c
  draw_record_*). The BlocksDS filesystem code is part of libnds: no -lfat.
  v31: v30 froze at the title in DraStic because main() called
  fatInitDefault() at boot (DraStic has no DLDI for unpatched homebrew). Now
  Record.saving starts 0 (storage OFF); only record_set_saving(r,1) (START on
  the Record screen) touches the SD card; record_save does nothing while OFF.
  NOT yet confirmed on real builds: the user should check the CI build and
  whether saving works on their devices.
- Version (v31): `VERSION` file -> Makefile GAME_SUBTITLE ("American Mah
  Jongg v31"), the workflow's ROM names (MahjDS-$MAHJDS_VERSION.nds,
  -DSi.nds, artifact MahjDS-vNN-ROM) and `source/version.h` (MAHJDS_VERSION,
  shown on the title screen and menu). run_host_tests.sh checks VERSION,
  version.h, Makefile and the CHANGELOG head agree. Bump all for a release.
- Card sections (v29): draw_card shows one category (card_category_*) with
  lines every 3 rows (CARD_LINES_SHOWN 6, CARD_LIST_ROW0 3);
  game_typed_card_move stays in the category, game_typed_card_category(+-1)
  jumps to the first line of the previous/next one (L/R, Left/Right).
- Players (v27): GameState.human_mask (bit per seat; 0 = South only) and
  viewer (GAME_VIEWER(g); seat whose tiles are in rack[]). switch_viewer()
  swaps rack[] with opponents[seat] and sets handoff=1 in pass and play
  (render hides the rack until A). Per-person Charleston choices are stashed
  in pass_buffer with pass_ready bits; courtesy_want/final per seat; claims
  scan via scan_claims() (claim_owner/stage/k, claim_declined) so a person
  letting a tile go resumes the scan. queue_from()/continue_after_claims()
  drive turns: computers play ai_turns_remaining seats, then the next person
  draws. Player 1 = South, then West, North, East (TITLE_PLAYER_SEAT).
  player_icon/player_number per seat; AI icons random per match (main.c).
- Calling (v28): human_call_option() offers a call when the exposed group
  (with earlier exposures) fits an open line - card_lines_for_exposures() in
  card_analyzer.c (pattern-level; concealed rows excluded). Joker calls (one
  matching tile) get claim_timer = call_frames and pass by
  themselves (game_tick, called every frame from main.c). game_claim_confirm() fills unchosen tiles (naturals, then
  Jokers). Computers call when strict-path OR fit score >= AI_CALL_SCORE (11).
  Pass and play: open_call_window() after each discard; game_call(seat) from
  touch buttons (GAME_CALL_KEY); close_call_window() -> scan_claims() only
  offers to people in `callers`. Rules summary is in the comment above
  seat_call_fits() in game.c.
- Card lines (v27): card_line_get() = 72 printed lines (rows with -or- are
  a/b); typed_card_index indexes lines. Stars: starred[seat][3] (line+1).
- Touch: render.c builds touch buttons each frame (BUTTONS macro, sprites via
  gfx_button) and input/title hit-test the previous frame's buttons with
  render_button_at(). Drag: input.c tracks the stylus; GameState drag_* is
  display state; game_move_tile() remaps chosen indices.
- Card view (X): drawn on the TOP screen (render.c draw_card) so the rack
  stays visible on the touch screen. Hands are coloured strips
  (gfx_card_strip, glyph cells in the small set) using per-character colour
  codes from `tools/build_card_catalog.py` (notation_colors: '1'/'2'/'3' suit
  groups A/B/C = green/red/blue = theme GREEN/RED/BLUE, '0' = no suit). The
  user asked for colours like the printed card and loves the rule text under
  each hand - keep it.
- Deluxe themes (v26 Sakura Sunset; v29 Sky Hopper, Meadow Route, Forest
  Quest - original scenes "in the spirit of" classic platform / creature-RPG
  / adventure games; the user asked for no copyrighted material, so never add
  real characters, items, logos, names, maps or music). Each theme with
  `scene=<key>` draws tools/scene_<key>.py (top_scene(variant) for "game",
  "title", "plain"; bottom_scene()). build_tile_art.py emits a TileArtScene
  table (cells per screen, 3 top maps, bottom map, palettes) and
  tileart_theme_scene[] = 1 + scene index (0 = felt). BG2 (tile base 4)
  keeps 10 lead cells (transparent + felts); gfx.c load_back() copies the
  chosen scene's cells to cell 10+ when the scene changes (loaded_scene per
  screen), palettes to banks 7-14 (8 x 14 colours per screen, packed by
  build_scene; keep each 8x8 cell within 14 colours and merge near-identical
  colours if packing fails). Limit 1014 cells per screen (Forest Quest top
  uses 951). Views: GFX_SCENE_GAME (table panels), GFX_SCENE_TITLE (title
  menu panels), GFX_SCENE_PLAIN, GFX_SCENE_DIM (3/8 brightness, card and
  setup). Panel positions for the new scenes are in tools/scene_kit.py
  (game_panels/title_panels/bottom_header); Sakura keeps its own in
  scene_sakura.py. Changing the text layout means moving panels too.
- Music (v29): source/music.c plays music_data.c (generated by
  tools/build_music.py from note/chord/pattern text). 4 voices on sound
  channels 0-3 (lead, harmony, bass, drums) using libnds
  soundPlaySampleChannel with 32-sample looped square/triangle waves and a
  4 KB noise wave: pitch = sample rate = Hz x 32 (chosen over the PSG API
  because it was unclear whether libnds scales PSG frequencies by 8).
  Envelopes via soundSetVolume each frame; the kick falls in pitch via
  soundSetFreq. music_update() runs once per frame in main.c; main calls
  music_play(title_song()) in the menu and music_song_for_theme(gfx_theme())
  in game; song index = gfx_theme_scene(theme) (0 = Parlor Breeze).
  All seven songs are original. `--wav DIR` renders previews on a PC.
  Untested on hardware: the user should confirm pitch and loudness.
- Themes: `tools/themes.py` (Midnight Brass first = default, the user's
  favourite; the six deluxe themes are last). A theme = palettes for banks 1-5, the console text colour
  (index 15 of every bank; the game prints no ANSI colour codes), backdrops
  and one of 9 felt patterns per screen. `gfx_set_theme()` rewrites those only.
- User verdict: v23 "great, couldn't find bugs"; v24 tiles "look great".
- Tests: `sh tests/run_host_tests.sh` and `sh tests/run_sanitizers.sh` pass.
  The host suite links the WHOLE game (incl. main/input/render) against
  `tests/stubs/nds_stub.c` and runs the real main loop for 60,000 frames of
  random input under ASan/UBSan.
- History: v18 compiled with devkitARM but failed to link (missing
  `game_move_selection`, added in v19). v20 linked but booted to white screens
  in melonDS because of the calico runtime; v21 switched to BlocksDS.

## 3. Conventions
- Seats East=0, South=1 (human), West=2, North=3. Play moves to each player's
  right: E -> S -> W -> N. Right neighbour = seat+1, Left = seat+3, Across = +2.
  (v17 had Right/Left reversed; fixed in v18 with tests.)
- Suits: SUIT_DOTS=0, BAMS=1, CRACKS=2, WIND=3, DRAGON=4, FLOWER=5, JOKER=6.
  Winds E=1 S=2 W=3 N=4. Dragons Red=1 Green=2 White=3.
- Matching Dragons: Craks/Red, Bams/Green, Dots/White. White Dragon doubles as 0.
- Card suit labels A/B/C are relative; never hard-code printed colors to suits.
- `GameState` (source/game.h) is the single runtime state, about 1.5 KB.

## 4. Card data workflow
`cards/build_2026_patterns.py` is the only place hands are defined. After any
change run, in order: `python3 cards/build_2026_patterns.py`,
`python3 tools/build_card_catalog.py`, `python3 tools/build_pattern_audit.py`,
then the tests. The generator rejects any alternative that is not 14 tiles.
User-confirmed readings are listed in `cards/2026-transcription-notes.md`.

## 5. Decisions already made by the user
- Scoring: standard American payments. Discarder pays 2x the hand value and
  the other two pay 1x; a self-drawn win is paid 2x by all three. A win with
  no Jokers doubles payments, except Singles and Pairs (per the card). Quint
  hands can never be Jokerless (only four of each tile exist).
- Misnamed tile, dead hand and Mah Jongg-in-error rules cannot arise because
  the game names every discard and validates every exposure and declaration.
  They are deferred; possibly an optional "table practice" mode later.
- The scanned card viewer is gone; show the card with game graphics instead.
- Blind pass: the user's table skips it, so it is OFF by default (menu option).
- Themes: keep all 10 colour themes plus the deluxe Sakura Sunset, Sky
  Hopper, Meadow Route, Forest Quest and Shuffle; Midnight Brass is the
  default. Deluxe themes inspired by Nintendo classics must stay original.
- Card view: one category at a time, L/R between categories (v29 request).
- Every release: the version is in the ROM name and on the start menu.

## 6. Build facts
- Toolchain: **BlocksDS** (since v21), Docker image `skylyrac/blocksds:slim-latest`.
  The Makefile sets NAME/GAME_* and includes
  `$(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile`. Output `MahjDS.nds`.
- Do NOT go back to devkitPro's libnds 2.x (calico): its ROMs boot to white
  screens in DraStic (the user's target, no longer updated), DeSmuME, older
  melonDS and melonDS with JIT. v18-v20 used it; v20 compiled and linked but
  showed white screens in melonDS.
- `main.c` colours both screens' backdrop first (boot signal), then a plain
  `for (;;)` loop with `swiWaitForVBlank()`.
- Display (v24): render.c draws both screens into `TextScreen` RAM buffers
  (`screen.c`); `scr_present` sends only changed runs via `consoleSelect` +
  `consoleSetCursor(con, x, y)` + `consolePrintString`. Never use printf for
  screen text (BlocksDS stdout is buffered: text arrived late and flashed) and
  never `consoleClear` per frame (flicker/tearing). Rows 0-22 only (row 23 could
  scroll). Rack layout constants live in render.h and drive input.c's touch map.
- Graphics (v24): per screen BG0 = console (map 31, font tile base 0),
  BG1 = tiles (map 30, tile base 1 = 16 KB), BG2 = felt (map 29, same tile
  base). Priorities 0/1/2. Art palette banks 1-5, colours 1-14 only (colour
  15 of every bank and banks 0/15 are left to the console). VRAM is written
  with 16-bit volatile loops only (no byte writes, no DMA cache issues).
  Top uses the small set (16x24, 233 cells); bottom uses the big set (32x48
  pixel-doubled, 917 cells; limit 1024). Faces are numbered in
  tools/build_tile_art.py and gfx_face_of(); keep them in step.
  Layout constants (rack rows/cols, top bands) are in render.h.
- Untested on hardware so far: BG layer setup and palette sharing with the
  console. If text vanishes or changes colour, suspect palette banks; if tiles
  are garbage, suspect tile/map bases.
- libnds calls in use: bgInit/bgInitSub, bgSetPriority, bgGetGfxPtr,
  bgGetMapPtr, videoSetMode(Sub), vramSetBankA/C, consoleInit (7th arg
  is mainDisplay), consoleSelect, consoleClear (start-up only), consoleSetCursor,
  consolePrintString, scanKeys, keysDown, keysHeld, touchRead,
  swiWaitForVBlank, BG_PALETTE / BG_PALETTE_SUB, RGB15, time(), oam*
  (sub sprites), soundEnable, soundPlaySampleChannel, soundSetVolume,
  soundSetFreq, soundKill (music, v29).
- Workflow `.github/workflows/build-nds.yml`: tests, sanitizers, BlocksDS build,
  artifact `MahjDS-vNN-ROM` with `MahjDS-vNN.nds` / `MahjDS-vNN-DSi.nds`
  (names from VERSION). `BUILD_ON_GITHUB.md` embeds a copy; mismatches are notes.
- `tests/stubs/nds.h` + `nds_stub.c` stand in for libnds on a PC (not the real API).
- Two ROMs: `make` builds the NDS/DSi hybrid `MahjDS.nds`; `make ds-only` runs
  ndstool with `-h 0x200` to make `MahjDS-ds.nds` (unit code 0). The workflow
  ships the DS-only one as `MahjDS.nds` and the hybrid as `MahjDS-DSi.nds`.
  Reason: RetroArch's melonDS DS core puts hybrid ROMs in DSi mode and then
  demands a DSi NAND. `tests/check_rom_header.py` verifies the headers on GitHub.
- Icon: `icon.png` (32x32, palette PNG, <=16 colours), `GAME_ICON` in Makefile.
- Not yet verified by the user: whether the BlocksDS ROM boots in DraStic/melonDS.

## 7. Known simplifications and risks
- Blind pass (v23+, optional since v25): South picks N (0-3); N of the tiles arriving from the
  passing neighbour go straight on unseen (do_pass), South chooses 3-N.
  AI players never blind-pass.
- Opponent turns are paced in main.c (AI_TURN_FRAMES = 40); game logic itself
  still advances one opponent per game_advance_ai call.
- The rack is sorted at deal (game_new_hand) and by START (game_sort_rack).
- AI picks tiles by simple scoring; it is not strategic.
- Courtesy pass: every pair of opposite players exchanges the count South
  chose; real play lets each pair agree its own count.
- The second Charleston is decided by South alone.
- East does not rotate between hands; there is no running score.
- The matcher scans all 1,589 patterns per check; fine for now, but AI work
  should cache per-turn results on the 67 MHz ARM9.

## 8. Plan
1. **Pixel graphics:** v24 tiles, v25 title screen + 10 themes, v26 deluxe
   theme + colour card on top, v29 three more deluxe themes, card sections
   and music, v31 Record/call time/two café themes. Next: user feedback on
   v31 (does the Record save on their devices?) and v29 music pitch/volume
   on hardware; then scoring/payments, saved
   settings (theme, music, players, icons, stars), sound effects.
2. **Full game loop:** scoring and payments (section 5), wall game, East
   rotation, running scores, end-of-hand summary and next-hand flow.
3. **AI:** pick target hands by distance from the current tiles; use them for
   Charleston passes, discards, calls and Joker exchanges; easy/normal levels;
   spread work across frames.
4. **Retro pixel graphics:** step 1 done in v24 (tile art, rack, exposures,
   discards, felt). Still to do: pixel font, card browser with coloured
   suit groups, opponents' tile backs, touch buttons, hint mode.
5. **Polish:** sound effects (tile clicks, calls; music exists since v29),
   saved settings (theme, music, blind pass; could reuse record.c's file code),
   real-hardware testing (flashcart, TWiLight Menu++).

## 9. Engineering rules
- Make each version a new folder/zip (v20, v21 ...); never overwrite the last.
- The user uploads through the GitHub website; on a Mac the hidden `.github`
  folder is easily skipped. Never let a docs or workflow-copy check fail the
  build, and prefer changes that only touch visible folders.
- Run both test scripts before packaging; test a clean extraction of the zip.
- Keep inventory conservation (all 152 tiles) true after every transition.
- Never claim the ROM builds or runs until the user reports it.
- Ask the user about any ambiguous card line instead of guessing.
