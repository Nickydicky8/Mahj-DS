# Development status — v17

## Delivered

- v5–v6: color-preserving 2026 card scan viewer, 115 NitroFS bitmap pages and
  typed catalog containing all 55 card rows.
- v7–v10: 152-tile set, deal, mandatory Charleston, courtesy pass, optional
  second Charleston, blind passes, human turn, basic AI draw/discard, human
  claim windows and Joker exchanges.
- v11–v14: South draw/discard Mah Jongg declarations, exposure-aware analysis,
  Joker-free Charleston, ordinary Flower draws, cross-seat Joker exchanges,
  expanded soak tests and browser-only GitHub Actions workflow.
- v15–v16: structured definitions for all 55 rows / 73 alternatives, 68 strict
  14-tile alternatives, generated witnesses, physical tile validation and
  corrections from the clearer user card photos.
- v17: AI self-draw wins, AI discard-claimed Mah Jongg, AI Pung / Kong calls,
  clockwise claim priority, safe immediate AI discards, strict South claim
  prompts and improved opponent exposure / winner display.

## 2026 card coverage

- 55 / 55 printed rows structured.
- 73 / 73 printed alternatives documented.
- 68 valid 14-tile alternatives enabled across 52 rows.
- Five alternatives remain reference-only because their visible printed tile
  count is not 14. They are preserved as printed, not silently repaired.
- 1,644 concrete suit / variable / Dragon assignments.

See `cards/2026-pattern-audit.md` and `cards/2026-transcription-notes.md`.

## Gameplay now implemented

- Four-seat state and 152-tile inventory.
- Mandatory Right / Across / Left Charleston, courtesy pass, optional second
  Charleston and blind pass; Jokers cannot be passed and Flowers are ordinary
  rack tiles.
- South and AI draw / discard turns.
- South discard claims for Pung / Kong / Quint / Sextet with Jokers.
- AI self-draw Mah Jongg and AI discard-claim Mah Jongg.
- AI exposure calls, with the called discard and rack tiles committed to the
  exposure and an immediate safe discard by the caller.
- AI Joker exchanges from exposures belonging to any of the four seats.
- Claim resolution checks all Mah Jongg claims before exposure calls and uses
  clockwise turn priority within each claim type.
- South claim prompts only appear when a supported card pattern can still be
  completed after the call and required discard.
- Joker exchanges from any seat's exposures during South's eligible turn.

## Still unfinished

- AI strategy is basic / deterministic and not competitive.
- Full dead-hand declaration and recovery, misnamed tile process, incorrect
  exposure adjudication and Mah Jongg-in-error settlement.
- Complete scoring / payments, including no-Joker doubles and all card-value
  cases.
- Full multi-human local pass-and-play, save / resume, polished tile artwork,
  sound and final UI refinement.
- Native devkitARM build, DeSmuME / DraStic testing and physical DS / DS Lite
  testing are still pending.

## Test status

`sh tests/run_host_tests.sh` passes. It validates all 55 rows / 73 alternatives,
all 68 strict patterns, 300 deterministic opening / turn simulations, 100
full-wall simulations, AI self-draw and discard wins, AI Pung / Kong calls,
claim priority, inventory conservation, all 115 NitroFS pages and host C syntax
with libnds calls stubbed. Focused AI tests also pass AddressSanitizer and
UndefinedBehaviorSanitizer. This does not compile an `.nds` ROM.

## ROM readiness

The browser ZIP workflow is updated to v17. The first GitHub Actions run is
still needed to confirm devkitARM compilation and linking. After that, the ROM
must be tested in DeSmuME and DraStic and then on DS / DS Lite hardware.
