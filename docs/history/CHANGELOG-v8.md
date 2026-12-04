# American Mah Jongg DS — v8

## Blind pass support
- Added blind-pass choice during the first Charleston Left pass and the optional
  second Charleston Right pass, matching the supplied 2026 card rule.
- Player chooses 0–3 blind tiles before selecting the three outgoing tiles.
- Tiles received in the immediately preceding Across pass are marked as blind-
  eligible (`^` in the rack view).
- The selected outgoing set must contain exactly the chosen number of eligible
  incoming tiles. Remaining outgoing tiles may be chosen normally.
- Blind-eligible markers are cleared after the pass; new markers are assigned
  to tiles received from the next Across pass.
- The player may use blind pass on first-left, last-right, both, or neither.
- Regression tests cover one blind tile on first-left and last-right, and zero
  blind tiles while still allowing an incoming tile to be passed normally.

## Validation
- `tests/run_host_tests.sh` passes.
- Existing 152-tile inventory conservation tests still pass through Charleston,
  courtesy exchange, second Charleston, East's discard, and player/AI turns.
- Host C syntax checks pass with libnds calls stubbed.
- No `.nds` ROM has been produced; devkitPro and emulator testing remain needed.
