# AI Project Handoff — American Mah Jongg DS (v17)

**Purpose:** Give a future coding AI enough project context to continue development from the supplied `AmericanMahjongDS-v17.zip` without relying on prior chat history.

**Project status:** Active Nintendo DS homebrew source project. v17 is not a completed game and is not a confirmed `.nds` ROM. Treat the archive as a development checkpoint, not a release.

---

## 1. Project objective

Build a playable **American Mah Jongg** game for original Nintendo DS / DS Lite, also testable in DeSmuME and DraStic. The game follows the user's supplied **2026 National Mah Jongg League (NMJL) card** and its reverse-side rules.

This is specifically American Mah Jongg:
- Not Chinese Mahjong.
- Not Japanese Riichi.
- Not Mahjong solitaire.
- The 2026 NMJL card is the hand-pattern authority.
- The user's supplied card photographs are bundled in the project. Use them as the primary reference for 2026 patterns and the supplied reverse-side rules.
- Preserve suit-color relationships as *relative suit groups*. Printed colors are not fixed Bams/Craks/Dots labels.

The user wants the project developed into a complete, reliable DS game. They prefer a simple browser-only ROM build process using GitHub Actions rather than installing devkitPro or a local compiler.

## 2. Current v17 status at a glance

### Implemented in source

- Four seats, indexed internally **East=0, South=1, West=2, North=3**.
- 152-tile American set: 108 numbered tiles, 16 Winds, 12 Dragons, 8 Flowers, 8 Jokers.
- Shuffle, deal, rack sorting and tile-inventory tracking.
- Mandatory Charleston: Right, Across, Left.
- Optional courtesy pass (0–3 tiles) to the opposite player.
- Optional second Charleston: Left, Across, Right.
- Blind pass support on first-left and last-right, with incoming Across tiles tracked as eligible.
- Jokers cannot be passed during Charleston.
- Flowers are ordinary hand tiles. They are **not** bonus tiles and do not trigger replacement draws.
- South and AI draw/discard turns.
- South claim UI for Pung, Kong, Quint, Sextet; Jokers can substitute in eligible groups.
- AI opponents can make Pung/Kong/Quint/Sextet exposure calls when a supported 2026 hand remains possible.
- AI must immediately discard after making an exposure call.
- AI checks for Mah Jongg on its own draw and on another player's discard.
- South can declare a verified Mah Jongg on draw or claim a discard.
- Exposure-aware exact hand analysis; exposed groups must map to actual groups in one supported card pattern.
- Partial-hand feasibility checks used to prevent obviously incompatible exposure calls.
- Joker exchange logic supports exposures belonging to any of the four seats during an eligible player's turn.
- Discard-claim resolution checks Mah Jongg before exposure calls, then clockwise priority from the discarder.
- Typed 2026 card catalog and original scanned card viewer.
- 115 NitroFS RGB15 card-viewer bitmap pages (256×192 each), loaded one page at a time.
- GitHub Actions browser-build workflow and browser setup guide.

### Card coverage

The checked-in card data states:
- **55 / 55** printed rows are structured.
- **73 / 73** printed alternatives are documented.
- **68** complete 14-tile alternatives are enabled across **52** rows.
- **5** printed alternatives are preserved as reference-only because the visible source notation does not total 14 tiles.
- The generated matcher has **1,644** concrete suit / variable / Dragon assignments.

The five reference-only source-count conflicts are preserved verbatim; do not “repair” them without new source evidence:
1. Row 36 alt 1: `NNNN EEEE WWWW SSSS` — 16 tiles.
2. Row 36 alt 2: `NNN EEEE WWWWW SSS` — 15 tiles.
3. Row 39 alt 1: `EEE 2222 2222 WWWW` — 15 tiles.
4. Row 42 alt 2: `FF EEEEE WWWWW DD DD` — 16 tiles.
5. Row 43 alt 1: `NN EEE 2026 WWWW SS` — 15 tiles.

Row 42 remains playable through its first alternative. Rows 36, 39 and 43 are reference-only as documented.

### Not complete

- Full dead-hand declarations, dead-hand recovery and enforcement.
- Misnamed-tile process and restrictions.
- Mah Jongg-in-error process and settlement.
- Incorrect exposure adjudication and penalties.
- Complete scoring, payment settlement, no-Joker doubling and Singles & Pairs exception.
- Strategic AI (current AI is basic / deterministic).
- Full multi-human local pass-and-play.
- Save/resume.
- Final tile artwork, polished screen layout, sound and UX refinement.
- Native devkitARM build not yet confirmed.
- No verified DeSmuME, DraStic or physical DS / DS Lite test yet.

## 3. Important source tree

Work from the project folder inside the ZIP: `AmericanMahjongDS-v17/`.

### Core source
- `source/main.c` — application entry and main loop.
- `source/game.h` — `GameState`, phases, seat/rack/wall/discard/exposure structures and public game API.
- `source/game.c` — game state transitions, Charleston, turns, AI, claim resolution, exposures, Joker exchanges and win completion.
- `source/tiles.h`, `source/tiles.c` — tile representation, tile-set construction, shuffle, sort, labels and set validation.
- `source/card_analyzer.h`, `source/card_analyzer.c` — exact concealed-hand matching, exposure-aware matching, partial-hand feasibility and sample-hand API.
- `source/card_patterns.h` — generated strict pattern table; do not hand-edit without regenerating from canonical data.
- `source/card_catalog.h`, `source/card_catalog.c` — 55-row typed card browser data.
- `source/card_viewer.h`, `source/card_viewer.c` — scan viewer and NitroFS image-page loading.
- `source/input.c`, `source/input.h` — DS button/touch mapping.
- `source/render.c`, `source/render.h` — two-screen rendering.

### Card source of truth and generators
- `cards/2026.json` — canonical structured 2026 card data.
- `cards/2026-pattern-audit.md` — row-by-row audit of all rows and alternatives.
- `cards/2026-transcription-notes.md` — scan-based transcription and rule interpretation notes.
- `cards/build_2026_patterns.py` — generator for compiled matcher table.
- `cards/validate_2026.py` — data validator and witness/pattern checks.
- `assets/` — user's card scans, panels, and detailed photos.
- `nitrofs/card_viewer/` — 115 RGB15 pages required by the card viewer.

### Tests and build
- `tests/run_host_tests.sh` — main host regression suite.
- `tests/run_ai_sanitizers.sh` — AddressSanitizer / UndefinedBehaviorSanitizer run for focused AI tests.
- `tests/test_game.c`, `tests/test_card_analyzer.c`, `tests/test_tiles.c`, `tests/test_card_viewer.c`.
- `tests/stubs/` — minimal libnds/filesystem stubs for host syntax tests.
- `Makefile` — devkitPro/libnds native DS build.
- `BROWSER_BUILD_WORKFLOW.yml` — GitHub Actions workflow intended to compile from the uploaded ZIP.
- `BUILD_ON_GITHUB.md` — browser-only setup and run guide.

## 4. Important engine APIs / navigation points

Open `source/game.h` first. `GameState` is the authoritative runtime state. Key fields include:
- `rack`, `rack_count`: South's concealed rack.
- `opponents[PLAYER_COUNT][RACK_SIZE]`, `opponent_counts`: per-seat concealed racks; seat 1 mirrors South.
- `wall`, `wall_count`, `wall_pos`.
- `discards`, `discard_count`, `pending_discard`, `pending_discard_owner`.
- `exposures[PLAYER_COUNT][MAX_EXPOSURES]`, `exposure_count[]`.
- claim-window fields (`claim_window_open`, `claim_is_mahjongg`, `claim_window_for_seat`, `claim_resume_phase`, `claim_group_size`, `claim_selected[]`).
- AI queue (`ai_next_seat`, `ai_turns_remaining`).
- Joker exchange state.
- `self_draw_win_ready`, `winner_seat`, `winning_points`, `winning_hand_id`, `winning_notation`.
- phase and view mode.

Important functions in `source/game.c`:
- `game_new_hand` — resets and deals a hand.
- `game_confirm_pass`, `game_confirm_courtesy_count`, `game_confirm_second_charleston` — Charleston/courtesy state.
- `game_draw_for_player`, `game_confirm_player_discard`, `game_advance_ai` — turn engine.
- `resolve_discard_claims` — central AI / discard reaction ordering.
- `finish_mahjongg_for_seat`, `finish_mahjongg`, `game_declare_mahjongg`, `game_claim_mahjongg` — win completion paths.
- `find_ai_exposure_claim`, `commit_ai_exposure`, `ai_discard_after_exposure` — AI call behavior.
- `game_offer_discard_claim`, `game_claim_discard`, `game_claim_confirm` — South exposure path.
- `exposure_leaves_card_path`, `seat_exposure_leaves_card_path` — exposure feasibility checks.
- `game_exchange_exposure_joker`, `game_exchange_begin`, `game_exchange_confirm` — Joker exchanges.

Important card analyzer APIs:
- `card_analyze_exact` — fully concealed exact 14-tile hand.
- `card_analyze_exact_exposed` — exact complete hand with exposures.
- `card_analyze_partial_exposed` — 13-tile / partial path feasibility with exposures.
- `card_analyzer_supported_pattern_count`, `card_analyzer_supported_row_count`, `card_analyzer_pattern_option_sample*` — test support.

## 5. Rules and data constraints future work must preserve

Treat the bundled scans and transcription notes as the authority. Do not replace them with generic Mahjong rules or online variants.

### Tile and pattern constraints
- Total tile set is 152 as listed above.
- White Dragon may be used as zero in the 2026 line and can be used with any suit.
- Printed color groups are relative: same printed color means same actual numbered suit; different color groups represent distinct suits as required by the line's “Any N Suits” note.
- A pattern must total exactly 14 tiles to be enabled for winning-hand matching.
- A row/alternative with an unclear or invalid source count stays visible in the reference but disabled in the strict matcher.
- Physical tile availability must be respected across concealed rack and exposures.
- Jokers are physical Jokers; when exposed as substitutes, retain their physical identity separately from the represented natural tile.
- Jokers can substitute for eligible same-face groups of 3+ (Pung, Kong, Quint, Sextet), not singles or pairs.
- Flowers are normal tiles in the rack and in the hand pattern; no automatic replacement.
- Do not allow a discarded Joker to be claimed.
- Do not allow Jokers in Charleston passes.
- Joker exchange is allowed from exposures made by any seat during an eligible turn, subject to the no-dead-hand / before-declaration rule from the supplied card. v17 code may not yet enforce every timing restriction; audit this before extending.

### Reverse-side rules photographed by user
The source photos include these statements; consult `assets/2026-detail-photos/05-rules-reverse.webp` and `cards/2026-transcription-notes.md` before coding:
- First Charleston is compulsory: three passes Right, Across, Left. It may be stopped only after first Left.
- Courtesy pass applies; optional 0–3 tiles exchanged with opposite player.
- Second Charleston is optional: Left, Across, Right.
- Blind pass of 1, 2 or 3 tiles permitted on first-left and/or last-right.
- Charleston passes are any three tiles **except Jokers**.
- Game begins with East discarding 14th tile; players to East's right pick/discard in turn. A player's turn begins when they pick or claim a tile.
- A discard may only be claimed to complete an exposed Pung, Kong, Quint or Sextet, or Mah Jongg; not singles or pairs.
- A tile may not be claimed after the next player has picked/racked or discarded.
- Player must verbally/name the tile for a claim; see misnamed-tile section.
- If two players want the same discard for exposure vs Mah Jongg, Mah Jongg has preference.
- If two exposure claimants want the same tile, next player in turn has preference, subject to the exact discard-claim rules in the scan.
- If two Mah Jongg claimants want the same tile, next player in turn has preference.
- Exposure can be changed in number/type until the player has discarded.
- Misnamed tile and Mah Jongg-in-error details are on the reverse photo. Read them directly before implementing penalties.

## 6. Existing controls (v17 README)

- D-pad / touch selects tiles; A selects.
- Three selected tiles submit each mandatory Charleston pass.
- L / R adjusts courtesy or blind-pass counts where shown; A confirms.
- On optional second Charleston prompt, Left / Right chooses Yes / No and A confirms.
- During South draw phase, A draws from wall.
- During South discard phase, D-pad / touch selects a tile and A discards.
- Y opens verified hand analysis; when exact supported hand shown, A declares Mah Jongg.
- When an opponent discards a tile that completes a supported hand, Y claims Mah Jongg; B passes.
- For offered exposure, L / R chooses Pung / Kong / Quint / Sextet; select matching rack tiles or Jokers with A, then Y claims or B passes.
- During discard turn, SELECT enters Joker exchange mode; L / R cycles exposures across East, South, West, North; X cycles Jokers; D-pad / touch chooses matching natural tile; A exchanges; B exits.
- START begins a new hand after win or wall exhaustion.
- Card browser: UP/DOWN moves row, LEFT/RIGHT moves six entries; A toggles details; Y opens scan; B returns. Scan viewer: L/R panels, A overview/zoom, D-pad pans.

## 7. Build and test facts

### Host tests
The main suite is `sh tests/run_host_tests.sh`. It:
- validates 55 rows / 73 alternatives;
- validates 68 enabled strict patterns and generated physical witness hands;
- checks suit / Dragon relationships, Joker slots and physical tile limits;
- checks 152-tile set;
- checks Charleston direction / flow;
- checks win and exposure behavior;
- runs 300 deterministic opening / turn simulations;
- runs 100 full-wall simulations;
- checks all 115 NitroFS bitmap pages and expected dimensions;
- syntax-checks C files against host libnds stubs.

**Audit note from this handoff preparation:** The suite passed when rerun from the extracted v17 archive with a fresh unique `TMPDIR`. A first attempt using the shared default `/tmp/american-mahjongds-tests` failed because the pre-existing output path was not writable. This was an environment collision, not a code assertion failure. For a clean rerun, use a unique temp directory, e.g.:

```sh
TMPDIR="$(mktemp -d)" sh tests/run_host_tests.sh
```

The sanitizer script is included. The project status and v17 changelog report prior sanitizer success, but this handoff preparation could not independently rerun it in this execution environment because the ASan runtime reported that it was not first in the loaded library list. Re-run it in a clean Linux runner / GitHub Actions environment before relying on that claim.

### Native ROM build
- `Makefile` requires devkitARM and devkitPro's DS rules / libnds.
- No native `.nds` ROM is included in v17.
- The browser workflow uses `devkitpro/devkitarm:20260610`.
- `BUILD_ON_GITHUB.md` describes uploading the ZIP and creating `.github/workflows/build-nds.yml` from `BROWSER_BUILD_WORKFLOW.yml`.
- Workflow should run host tests first, then `make clean && make`, confirm the `.nds` exists, and upload `.nds` / `.elf`.
- **No successful GitHub Actions build is recorded in the project.** The first run is an important gate.
- A successful build only proves compilation/linking. Still test in DeSmuME, DraStic and physical DS hardware.

## 8. Recommended next development plan

Do these in order. Make small, testable commits/checkpoints; do not try to implement everything in one patch.

### Milestone A — Dead-hand state and tile-count invariants
1. Read both card reverse-side photos and map exact dead-hand text into a written rule table before coding.
2. Audit all transitions for concealed tile count + exposure tile count, including a turn after draw, after discard, after a claim and after Joker exchange.
3. Add per-seat dead-hand state and a single authoritative function to determine / mark dead status.
4. Implement the exact user-card rule for when a dead player stops drawing/discarding; distinguish “dead” from “Mah Jongg in error” and from an incorrectly named tile.
5. Add South UI prompts and AI behavior.
6. Add tests for every transition and inventory conservation. No automatic penalty should be invented.

### Milestone B — Misnamed tiles and discard claims
1. Read reverse-side wording carefully. Implement the named-tile state for each discard.
2. Block claims until tile naming requirements are met.
3. Implement the special treatment of an incorrectly named tile, including the case where a player attempts Mah Jongg.
4. Implement claim preference exactly as printed. Keep Mah Jongg priority over exposure claims; test multiple simultaneous claimants and clockwise preference.
5. Ensure a discard cannot be claimed after next player picks/racks or discards.

### Milestone C — Mah Jongg in error
1. Model declaration separately from successful validation.
2. Preserve all player exposures if a declaration is invalid, as the card directs.
3. Implement the exact consequences from the card for declarer and other players.
4. Add tests for invalid self-draw declaration, invalid discard claim, intact vs exposed opponents, and hand continuation/termination.
5. Avoid hard-coding generic penalties; use only the photographed card text.

### Milestone D — Scoring and settlement
1. Use each card pattern's printed point value already in the canonical data.
2. Implement winner value and payer calculations according to the reverse-side rules.
3. Implement no-Joker double payment, but honor the Singles & Pairs exception.
4. Add any concealed-hand premium or other printed scoring condition only if visible in the supplied card/rules. Confirm whether it is represented in the card metadata.
5. Test every payer/winner combination, wall exhaustion, multiple dead hands and all supported winning patterns.
6. Keep points in integer units and define a clear settlement report for the UI.

### Milestone E — AI strategy and full game testing
1. Replace deterministic representative tile selection with a reproducible hand evaluator.
2. Score candidate discards by remaining card-pattern feasibility, number of live outs if known, Joker retention, and risk; keep computation bounded for DS ARM9.
3. Add AI decisions for whether to call exposures, pass, exchange Jokers, or declare Mah Jongg.
4. Add randomized full-hand simulations with invariant checks after every state transition.
5. Ensure all AI calls obey same legality and claim priority as human calls.

### Milestone F — Native build and emulator test
1. Run the browser-only GitHub Actions workflow from `BUILD_ON_GITHUB.md`.
2. Fix all devkitARM compile/linker failures; host syntax checks are not enough.
3. Download `.nds` and `.elf` artifacts.
4. Test boot, display, input, card viewer, Charleston, AI turns, calls, win screen, wall exhaustion and restart in DeSmuME.
5. Test DraStic on Android and real DS / DS Lite hardware where available.
6. Watch for ARM9 RAM pressure, NitroFS path errors, bitmap loading issues, touch coordinate mapping, timing and font readability.
7. Do not label ROM testing complete until these have actually been performed.

### Milestone G — UI / product finish
1. Replace text-only tile representation with compact DS tile sprites; keep legibility at 256×192 per screen.
2. Improve opponent rack backs, exposures, discard pool, current-turn indicator and score panel.
3. Add sound and confirmation/error cues.
4. Add a proper hand summary, settlement screen and restart flow.
5. Add optional local pass-and-play only after core one-human-vs-three-AI game is stable.
6. Add save/resume only after state serialization is versioned and tested.

## 9. Engineering rules for the next AI

- **Start by inspecting the archive.** Do not assume this handoff is perfectly current; verify actual files and source.
- Preserve v17 as the baseline. Create a new versioned folder/archive (v18, v19, etc.); never overwrite the user's only checkpoint.
- Before changing code, run host tests with a fresh `TMPDIR`.
- Make the smallest logically complete milestone, add tests, run all tests, and package only after a clean extraction test.
- Keep `cards/2026.json` canonical. If changing pattern definitions, update the authoring DSL, run its generator, update the audit and validator, then test generated witnesses. Never hand-edit generated `source/card_patterns.h` alone.
- Do not alter the five source-count conflicts just to make them playable.
- Keep Flowers ordinary and Jokers out of Charleston.
- Never treat printed suit colors as fixed suit identities.
- Keep physical Joker identity separate from the natural tile it represents in an exposure.
- Check inventory conservation across all 152 physical tiles after calls, wins, Joker exchanges and wall exhaustion.
- Use the supplied card reverse-side photos for all American Mah Jongg rules; if a line is ambiguous, document the ambiguity and ask the user rather than inventing a rule.
- Avoid claiming the ROM compiles or works in an emulator until the actual toolchain / emulator has been run.
- Keep the browser-only build route; user prefers no local software installation.
- Do not spend the next milestone on decorative graphics before dead-hand, claim and settlement rules are correct.

## 10. Suggested kickoff prompt for the next AI

> Continue the American Mah Jongg DS project from `AmericanMahjongDS-v17.zip` using `AI_HANDOFF-v17.md` as context. First inspect the ZIP and compare it with the handoff; run `TMPDIR="$(mktemp -d)" sh tests/run_host_tests.sh`. Do not assume a ROM exists. Read the bundled 2026 reverse-side card photos before implementing the next rules milestone. Start with dead-hand state and exact tile-count invariants, then misnamed-tile claim rules. Preserve all current card patterns and suit-color semantics. Add focused regression tests, run the full suite, and produce a new versioned archive only after clean-extraction validation. Be explicit about anything not actually built or emulator-tested.
