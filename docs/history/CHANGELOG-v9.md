# American Mah Jongg DS — v9

## Exposure and discard-claim rule foundation
- Added an Exposure record per player, with 3–6 tile groups and represented
  natural tile identity for joker substitutions.
- Added a discard-claim window API for the human South seat.
- Added validation for exposed Pung (3), Kong (4), Quint (5), and Sextet (6).
- Claim validation requires every selected rack tile to match the called tile
  or be a Joker; no duplicate rack indices are accepted.
- A discarded Joker cannot be claimed.
- A discard can only be claimed as an exposure group, never as a pair/single.
- A successful claim moves the called tile into the exposure, removes the
  selected rack tiles, and gives the caller a discard phase.
- Added joker exchange from an exposure on the player's turn when the
  replacement tile matches the exposure's represented natural tile.
- Added claim-window pass control and phase display.

## Scope / not yet connected
The claim/exposure functions are currently tested engine primitives. The
existing AI round loop does not yet create a live claim window after each
opponent discard, and there is not yet a touchscreen group-size/claim selector.
Mah Jongg declarations, multi-player claim priority, exposed-set editing before
discard, dead-hand penalties, scoring, and full card-hand verification remain
unimplemented.

## Source basis
Rule behavior was transcribed from the user's 2026 card reverse photo:
"Claiming a Discard" and "Rules for Jokers". The implementation intentionally
does not infer additional claim behavior beyond the readable printed rules.

## Validation
`tests/run_host_tests.sh` passes, including 3–6 tile group validation, Joker
substitution, discarded-Joker rejection, exposure creation, and turn-based
joker exchange. Host syntax checks pass. No `.nds` ROM was produced.
