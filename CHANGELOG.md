# Changelog

## v31 — Saving is OFF until you turn it on (2026-12-19)

- Fix: v30 froze on the title screen in DraStic because the game started the
  SD card system at launch. The game no longer touches the SD card at start-up.
- The Record screen has a Saving ON/OFF switch (START, or the "START: save"
  button). It starts OFF. Turn it ON on a flashcart, DSi, or an emulator with an
  SD folder/image (melonDS). Turning it ON loads the saved record (it replaces
  the hands counted so far this session). If there is no SD card it says so and
  stays OFF.

## v30 — Record, call time, card-view sorting, two café themes (2026-12-18)

Playing
- **Rearrange while the card is open**: with the 2026 card on the top screen,
  the rack on the touch screen can be dragged with the stylus, and START (or
  the new "START: sort" button) sorts it.
- **Call time** replaces "Joker calls" in the menu: 3 sec, 5 sec (default),
  8 sec, 12 sec or Wait for me. It sets how long a Joker call offer waits
  before passing, and how long the pass and play "anyone calling?" window
  stays open. The old fixed time was 2.5 sec. Joker calls are now always
  offered (the option to turn them off is gone).
- **The discard cursor stays put** between turns (it used to jump back to the
  first tile after every discard and draw). After a claim it stays inside the
  rack.

Record
- New **RECORD** line in the main menu: hands played, wins (from the wall /
  from a discard), losses, wall games, best and average hand, a list of the
  card lines you have won and how often, and your last 20 results. Single
  player hands only; pass and play hands are not counted.
- Saved in `MahjDS-record.dat` next to the game, on whatever SD card or SD
  image the system gives the game (flashcart SD, DSi SD, melonDS/DeSmuME SD
  folder). The file has a checksum; a damaged file is ignored. Where there is
  no card (for example DraStic without a DLDI image) the Record is kept while
  the game runs and the screen says "NOT SAVED". SELECT twice erases it.

Two new deluxe themes (16 themes in all, each with its own song)
- **Espresso Cappuccino**: a café window scene with dark espresso browns,
  cream foam and latte art. **Matcha**: a calm green tea house.

## v29 — card sections, versioned ROMs, new deluxe themes, music (2026-12-06)

Card
- The 2026 card shows **one section at a time** (2026, 2468, Any Like
  Numbers, Quints, Consecutive Run, 13579, Winds-Dragons, 369, Singles and
  Pairs). **L/R** (or Left/Right) go to the previous/next section: from line 1,
  R goes to 2468. Up/Down move inside the section; long sections scroll.
- The section name is at the top ("< 2468 >"), and lines are spread out: one
  hand every 3 rows, 6 at a time, with "line 3 of 9" and your stars below.

Version in the name
- A new `VERSION` file (now `v29`) names everything: the ROMs GitHub builds
  are `MahjDS-v29.nds` (DS / DS Lite / DraStic) and `MahjDS-v29-DSi.nds`, the
  download is `MahjDS-v29-ROM`, the DS menu shows "American Mah Jongg v29",
  and the title screen and main menu show v29. (`source/version.h` holds the
  same text; a test checks they match.)

Three new deluxe themes (painted scenes on both screens)
- **Sky Hopper**: a bright 8-bit sky with clouds, rolling hills, floating
  grassy platforms and gold coins; earthy soil on the touch screen.
- **Meadow Route**: a sunny route seen from above, with a sandy path, tall
  grass, a pond, a white fence, trees and a cottage; dark tall grass below.
- **Forest Quest**: a clearing ringed by trees, a river with a wooden bridge,
  a waterfall from rocky cliffs, a stone path and a treasure chest; stone
  floor tiles below.
- They are inspired by the *feel* of classic platform, creature-collecting
  and adventure games, but are drawn from scratch: no characters, items,
  logos, names, maps or music from any real game.
- Each has its own tile colours, rack, buttons and text panels; the title
  screen gets panels under its text so it stays readable on bright scenes.
- Under the hood: each scene's cells are loaded into video memory when you
  pick its theme (one scene at a time), so more scenes fit. 14 themes now.

Music
- Five **original chiptune songs**, written for Mahj DS: Parlor Breeze (title
  screen and the 10 colour themes), Sakura Dusk, Sky Hopper, Meadow Route and
  Forest Quest (one per deluxe theme). Four voices each: tune, harmony, bass
  and drums, looping smoothly.
- New menu line **Music: ON / OFF** (on by default) that also names the song
  for the chosen theme. The song changes with the theme (Shuffle plays a new
  theme's song each hand).
- The music plays small square, triangle and noise waveforms on DS sound
  channels 0-3 through libnds (`soundPlaySampleChannel`), so pitches are exact.

Menu
- Main menu rows moved down one line for Music; the help line is now
  "UP/DOWN, L/R: set  START: play".

Tests
- New `tests/test_music.c`: song data, timing, looping, drums, theme songs and
  Music on/off against a stub sound API that checks every argument.
- The 60,000-frame main-loop run now checks the music plays and only uses
  channels 0-3. The deluxe-theme test covers all four scenes.

## v28 — calling discards (2026-12-06)

The rules (NMJL): a discard may be called for a Pung, Kong, Quint or Sextet
that is exposed at once, or for the tile that completes Mah Jongg (which may
also make a pair or single). Only open (X) hands can call for an exposure,
never for a pair; a discarded Joker can't be called. Mah Jongg beats an
exposure; otherwise the player next in turn wins. The caller exposes,
discards, and play continues to the caller's right. The chance ends when the
next player draws.

- **Calls are now offered by the real rule**: the exposed group (with any
  earlier exposures) must fit an open line on the card. Before, the game only
  offered a call when your whole rack already fitted a hand, so calls almost
  never came up. A single-player test run now sees about 2 pair calls and 7
  Joker calls offered per hand.
- The call prompt shows which card lines the group fits on the top screen
  ("Fits 5a *19b 32 ..."; * = starred), the group (PUNG of 5B) and buttons
  Y: call it / B: let it go / L: fewer / R: more / A: tiles. Y alone calls:
  it uses your matching tiles first, then Jokers. L/R update the fitting lines.
- A call that needs a Joker (one matching tile + Joker) passes by itself after
  2.5 seconds, like a real table moving on; a pair or a Mah Jongg tile waits
  for you. New menu option "Joker calls: ASK / OFF".
- When you let a tile go, the players after you can still call it.
- Computers call more often too: when the group fits a card line that already
  uses nearly all their tiles. The table says who called what
  ("WEST called 5B for a Pung").
- **Pass and play**: after every discard an "ANYONE CALLING?" window (2.5 s)
  shows the tile and a button for each person (except the one who discarded
  it). Tap your name to call, like calling out at a table; nobody's tiles are
  shown, so nobody learns who could have called. The caller then gets the DS,
  sees their rack and calls (or lets it go). Several callers: Mah Jongg first,
  then the next in turn. B: no calls ends the window early.
- Fixes: three button rows were too wide and lost their last button (Y: check
  on the courtesy / second-Charleston screens, B: menu after a hand). A test
  now fails if any button doesn't fit. The bottom screen no longer shows the
  tile count over long prompts (it is on the top screen).

## v27 — pass and play, player icons, touch buttons, stars (2026-12-05)

Card
- Rows printed with "-or-" are now two lines on the card, 5a and 5b (17 rows,
  72 lines in all), each with its own colours. Their rule is made specific:
  5a "Any 1 suit", 5b "Any 2 suits"; the details (A) also show what the card
  says ("Any 1 or 2 suits"). Line 5 was fixed in the card data (it is printed
  "222 444 6666 8888 -or- 222 444 6666 8888").
- Long rules: the selected line's rule scrolls slowly; other lines are cut
  neatly with "..". The latest message on the table also scrolls when long.
- Stars: SELECT (or the touch button) stars up to 3 card lines. Starred lines
  appear on the table screen during play (bottom rows), each with its line
  number and value; a star marks them in the card list. Each person in pass
  and play has their own stars, hidden while the DS changes hands.
- "Choose a tile to discard..." replaces "throw away".

Players
- Setup after START GAME: 1 player against the computer, or 2-4 people
  passing the DS (pass and play); the computer fills the empty seats. Player 1
  sits South, then West, North, East.
- 14 player icons (7 people, 7 animals; all original pixel art) - each person
  picks one; computer players get random icons, new each match. Icons show on
  every player's band on the table screen in all themes.
- Pass and play: when the DS has to change hands the rack is hidden behind a
  "Pass the DS to Player 2 - WEST" screen until that player presses A. Each
  person chooses their own Charleston passes (the pass happens when everyone
  has chosen), answers the second-Charleston question (any "no" stops it) and
  sets their courtesy number (facing players swap the smaller number). A
  discard that another person can call is offered to them. A person sitting
  East discards the 14th tile. The blind pass stays a single-player option.
- The table is drawn from the point of view of the player holding the DS.

Touch
- Every action has a touch button (sprites on the touch screen, labelled with
  the key they press, e.g. "A: discard", "X: card"); the keys still work.
- Drag tiles with the stylus to rearrange your rack: the tile follows the
  stylus and the others make room; a quick tap still chooses a tile.

Look
- Text sits 1 pixel in from every edge; player bands show the name and tile
  count with room around them; the Sakura Sunset panels moved to match.
- Touch-screen layout: prompts on the top two rows, the rack one row higher,
  buttons below the rack.

Technical
- Engine: rack[] holds the tiles of the player holding the DS (viewer);
  human_mask marks people. Discard claims are a resumable scan, so after one
  person lets a tile go the later seats can still call it. Single-player play
  is unchanged (all earlier tests still pass) and new tests cover pass and
  play (150 random 2-4 person hands, claims, handoffs), touch buttons and
  dragging.
- Sub-engine sprites (VRAM bank D) for buttons and the dragged tile; player
  icon colours use palette banks 0, 6 and 15.

## v26 — Sakura Sunset deluxe theme, the card on the top screen (2026-12-05)

- **New deluxe theme, Sakura Sunset** (the 11th theme; the other 10 stay). A
  painted dusk scene on the top screen - cherry tree, setting sun, mountains,
  a pagoda on a hill, a lake - with dark gold-trimmed panels behind the text,
  and a plum lacquer touch screen with blossom sprigs. The three opponents get
  portraits (North: a silver-haired lady with glasses, West: a young man,
  East: a red-haired woman). Drawn by `tools/scene_sakura.py` and
  `tools/portraits.py`; Shuffle can pick it too.
- **Seat badges in every theme:** each player's band on the top screen starts
  with their wind tile (lit blue on their turn); in the deluxe theme the
  opponents show portraits instead. The tile count now reads "13 / tiles".
- **The 2026 card is on the top screen**, so your rack stays in view on the
  touch screen while you browse. Hands are printed like the real card: cream
  strips with the characters in up to three colours (same colour = same suit;
  Dragons in their suit's colour; Flowers, Winds and zeros in dark ink). The
  colours are the theme's Bam green, Crak red and Dot blue. Every hand keeps its
  rule underneath ("Any 2 suits ..."), the selected hand's full rule is shown at
  the bottom, and A opens the details (alternative, value, rule). 9 hands per
  page. In the deluxe theme the scene dims behind the card.
- Card colours are worked out from the structured patterns by
  `tools/build_card_catalog.py` (new `notation_colors` / `alternative_colors`).
- Technical: the back layer (BG2) now has its own cells (felt patterns and
  the scene) at 64 KB; scene colours use palette banks 7-14, portraits bank 6.
- Tests: the deluxe scene, dimming and portrait colours; every card hand's
  colours; the title, table and card screens in every theme.

## v25 — title screen, 10 themes, blind pass off (2026-12-05)

- **Title screen.** Top: a pixel-art MAHJ DS logo, a row of tiles and a
  blinking PRESS START. Bottom: the main menu - START GAME, THEME, Blind pass.
  D-pad Up/Down chooses a line, Left/Right (or L/R) changes it, A or START
  plays; tapping works too (left/right half of the theme line steps back or
  forward). Sample tiles under the menu show the theme, including the yellow
  cursor tile and a pale-blue lit tile.
- **All 10 themes in the game**, switched live from the menu: Midnight Brass
  (default), Classic Parlor, Pocket Mono, Jade Palace, Neon Arcade, Palm Beach,
  Butterscotch Bakelite, Mid-Century Modern, Seaside, Night High-Contrast.
  **Shuffle** picks a different theme for every hand (the menu previews them
  in turn). A theme changes only colours and the felt pattern, so switching is
  instant. Defined once in `tools/themes.py`; `tools/build_tile_art.py` turns
  them into palettes, text colours and nine felt patterns in `tile_art.c`.
- **Blind pass is off by default** (house rule): the first Left and last Right
  go straight to choosing 3 tiles. Turn "Blind pass: ON" in the menu to get
  the 0-3 blind question back.
- After a hand ends, **B returns to the main menu** (START still deals the next hand).
- Settings last until the DS is switched off (no save file yet).
- Tests: every theme's palettes; the menu in every theme and state (layout,
  keys, touch, Shuffle never repeats the current theme, blind pass default
  off); the random 60,000-frame game now starts from the title screen.

## v24 — retro pixel-art tiles (2026-12-05)

- All 38 tile faces drawn as 16 x 24 pixel art by `tools/build_tile_art.py`
  (Dots, Bams with a 1 Bam bird, Craks with a red character mark, Winds,
  Red/Green/White Dragons, Flower, Joker, tile back), with corner index numbers.
  The script writes `source/tile_art.c/.h`; GitHub checks they are current.
- New `source/gfx.c`: each screen now has three layers - text on top, a tile
  layer, and a felt texture (green on top, blue on the touch screen). Tile maps
  are built in RAM each frame and copied to video memory only when they change.
- Touch screen: your rack as big 32 x 48 tiles in two rows of 7 on wooden
  ledges. Chosen tiles lift up; the cursor tile turns yellow with an arrow on
  the ledge. Taps map to the new tile positions.
- Top screen: every player's exposed groups as small tiles (Jokers visible;
  during a Joker swap the chosen group is highlighted), and the newest 28
  discards with the latest one highlighted.
- Card list and hand check stay text for now.
- Tests: text may never cover a tile, and every tile-map entry must point at
  real art in an art palette (checked every frame of the random game and on
  every screen of the render test).

## v23 — readable screens and a working blind pass (2026-12-05)

First real play test (melonDS, v22) found: half-drawn screens, only one rack
row visible, flashing text, lines wrapping, and a freeze on the blind pass.

Display
- New `source/screen.c`: both screens are drawn into RAM buffers each frame and
  only changed characters are sent to the console (BlocksDS `consoleSetCursor`
  + `consolePrintString`). Removed the per-frame `consoleClear` + `printf`
  redraw: it flickered, tore mid-screen, and BlocksDS's buffered stdout sent
  text late, which hid the second rack row and made text flash.
- `render.c` rewritten for the 32 x 24 text grid: nothing wraps or runs off.
  Top screen: opponents (tile counts, exposures), last 28 discards with who
  threw the last one, you, a phase banner and the latest message. Bottom
  screen: two rows of 7 tiles with a `^^` cursor, chosen tiles in `*`, clear
  prompts and the buttons that apply right now. Card list shows 12 hands per
  page with the rule of the selected hand.
- Opponents now take about 2/3 second per turn so you can follow them.
- The rack is sorted when dealt; START sorts it any time during a hand.
- Shorter status messages.

Rules
- Blind pass now works the standard way: on the first Left or the last Right,
  choose 0-3 blind tiles; that many of the tiles coming to you are passed
  straight on, unseen, and you choose only the rest from your rack (choosing
  3 passes immediately). v22 used tiles from the Across pass instead, and
  with 3 blind there was nothing selectable on screen, which looked frozen.
- Each discard now records who threw it.

Tests
- The PC test harness now emulates both 32 x 24 consoles (wrapping and
  scrolling) and checks every frame of a 60,000-frame random game shows exactly
  what was meant, with no overflow and no scrolling.
- New `tests/test_render.c` draws every screen in every phase (claims, Joker
  swap, wins, all 55 card entries) with worst-case content and checks it fits.
- New blind-pass test for 0, 1, 2 and 3 blind tiles.

## v22 — DS-only ROM and icon (2026-12-05)

- RetroArch's melonDS DS core refused the v21 ROM ("DSi mode requires a NAND
  image") because BlocksDS builds NDS/DSi hybrid ROMs by default. The build
  now also makes a plain DS-only ROM (`ndstool -h 0x200`, per BlocksDS's
  legacy-support guide) and ships it as the main `MahjDS.nds`, for DraStic,
  RetroArch and DS/DS Lite. The hybrid is shipped as `MahjDS-DSi.nds` for
  DSi/3DS.
- New 32x32, 16-colour pixel-art icon (`icon.png`, a One Dot tile) and banner
  title "Mahj DS / American Mah Jongg / 2026 card".
- New `tests/check_rom_header.py`: GitHub checks that the main ROM is DS-only
  and has a banner, and prints both ROMs' header details in the log.

## v21 — BlocksDS build: fixes white screens (2026-12-05)

- The v20 ROM showed two white screens in melonDS. Cause: devkitPro's current
  libnds 2.x ("calico") runtime does not boot in DraStic, DeSmuME, older
  melonDS, or melonDS with its JIT recompiler enabled (widely reported). The
  game now builds with BlocksDS, a maintained DS SDK with the same classic
  libnds API, via the official `skylyrac/blocksds:slim-latest` Docker image.
- `Makefile` is now a short BlocksDS file using its standard ARM9 rules.
- `main.c`: plain main loop (pmMainLoop is calico-only). Both screens are
  coloured the moment the program starts (green table, blue rack), so a
  white screen always means the ROM never started.
- `render.c`: console text uses `printf` through a `con_printf` macro
  (`iprintf` is not guaranteed in BlocksDS's C library).
- Host tests: the stand-in main loop now stops from `swiWaitForVBlank`, checks
  the boot colours, and the code is also syntax-checked as C23.
- Workflow: builds with BlocksDS and finds the ROM wherever it is written;
  workflow-content checks are notes, never failures.

## v20 — non-blocking docs check (2026-12-04)

- The check that compares `BUILD_ON_GITHUB.md`'s copy of the workflow with
  `.github/workflows/build-nds.yml` is now a note, not a failure, and ignores
  whitespace. In v19 it stopped the build when the hidden `.github` folder was
  not re-uploaded. Only `tests/run_host_tests.sh` changed.

## v19 — first link fix (2026-12-04)

- First real DS build (v18): all seven source files compiled with devkitARM
  GCC 15.2.0; linking failed because `game_move_selection` (D-pad cursor on
  the rack) was declared but never written. It is now implemented: Left/Right
  move one tile, Up/Down one row of seven, stopping at the rack's ends.
- New safety net: the host tests now link the complete game, including
  `main.c`, `input.c` and `render.c`, against PC stand-ins for libnds
  (`tests/stubs/nds_stub.c`) and run the real main loop for 60,000 frames of
  random button presses and taps under AddressSanitizer + UBSan. Any missing
  function now fails on the test job instead of the ROM job.
- Workflow: the toolchain version line now calls the compiler by its full path
  (the bare name is not on PATH in the devkitPro image; harmless before).

## v18 — first-ROM-ready (2026-12-04)

Card data (checked against the user's card photos and the League 2026 card listing)
- Fixed five Winds-Dragons hands that v15–v17 had miscounted and disabled:
  `NNNN EEE WWW SSSS` / `NNN EEEE WWWW SSS`, `EEE 2222 2222 WWW`,
  `FF EEEE WWWW DD DD`, `NN EEE 2026 WWW SS`. All are 14 tiles.
- 13579 row 4 (`11 3579 1111 1111`): the pair may be any odd number and the
  other four odd numbers are the singles; kongs match the pair (user-confirmed).
- Winds-Dragons row 2 (`1234 DDD DDD DDDD`): the kong is the dragon matching
  the run's suit; the pungs are the other two dragons (user-confirmed).
- All 55 rows and 73 alternatives are now playable (1,589 combinations).
  The generator now refuses any alternative that is not 14 tiles.
- New `tools/build_pattern_audit.py` regenerates the audit document from data.

Rules engine
- Charleston directions corrected: play moves to each player's right, so a
  Right pass goes to the next seat in turn (South → West) and Left to the
  previous seat (South → East). v17 had them reversed.
- Courtesy pass moved to after the optional second Charleston, per the card.

Nintendo DS build
- Removed the scanned card viewer, its 115 NitroFS pages and all card images
  (31 MB → under 1 MB). The card is shown as a typed list; the pixel-art
  card display comes with the graphics milestone. No NitroFS or libfat needed.
- Makefile aligned with devkitPro's current nds-examples template
  (calico / libnds 2.x). ROM renamed `MahjDS.nds`, title "Mahj DS".
- Fixed swapped screens: `consoleInit`'s 7th argument is `mainDisplay`, so the
  table now shows on the top screen and the rack on the touch screen.
- Replaced `consoleSetCursor` (not guaranteed in devkitPro libnds) with the
  standard cursor escape; aligned rack touch zones with the drawn tiles.
- Deals are now seeded from the DS clock instead of a fixed number.

Build and tests
- New GitHub workflow: host tests, sanitizer run, then the devkitPro Docker
  build; uploads `MahjDS.nds` plus `FIRST_ROM_TEST.md`. Uses action and image
  versions confirmed to exist (checkout@v6, upload-artifact@v6,
  devkitpro/devkitarm:20260221).
- `tests/run_sanitizers.sh` runs the full game and analyzer suites under
  AddressSanitizer + UBSan (previously only a subset).
- Beginner guide `BUILD_ON_GITHUB.md` and checklist `FIRST_ROM_TEST.md`.

Earlier versions: see `docs/history/`.
