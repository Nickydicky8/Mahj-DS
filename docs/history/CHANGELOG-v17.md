# v17 — AI claim / win reactions

## Gameplay

- Generalized exact exposed-hand analysis to all four seats.
- AI opponents now check for Mah Jongg immediately after drawing. A verified
  self-draw ends the hand without discarding.
- AI opponents now check for Mah Jongg on another player's latest discard.
  The called tile is transferred into the winner's hand before the discard is
  removed, preserving tile inventory.
- Discard resolution checks Mah Jongg claims before exposure calls. Claimants
  are considered in clockwise order from the discarder, so the next player has
  priority among claims of the same type.
- AI opponents can call card-valid Pungs, Kongs, Quints and Sextets using
  matching natural tiles and/or Jokers. A call is accepted only if the exposed
  group matches a group in a supported 2026 pattern and the remaining tiles can
  still form a one-tile-short hand after a discard.
- AI opponents exchange matching natural tiles for Jokers in any seat's
  exposures during their turns, including immediately after making a call.
- An AI caller takes the called discard into its exposure, removes the selected
  rack tiles, immediately discards a tile that preserves a supported partial
  card path, and resumes play with the seat after the caller.
- South's claim prompt is now based on an actual supported card path, not merely
  a matching-tile count. This avoids prompting for calls that would be rejected
  at confirmation.
- The top-screen table now displays West and East exposure tiles, and the win
  screen identifies East, South, West or North as the winner.

## Tests

- Added AI self-draw Mah Jongg test.
- Added AI discard-claim Mah Jongg test.
- Added a priority test where an AI Mah Jongg claim outranks South's otherwise
  valid exposure call.
- Added AI exposure-call tests for both Pung and Kong, verifying immediate
  discard, exposure contents and next-seat queue.
- Added AI Joker-exchange coverage across all four seats' exposures.
- Added an AddressSanitizer / UndefinedBehaviorSanitizer script for the focused
  AI win / call tests.
- Host tests now compile with `-O2` so the expanded multi-deal suite remains
  practical while still treating warnings as errors.

## Remaining limitations

- AI claim choice is deterministic and not strategic; it evaluates representative
  natural/Joker mixes rather than playing optimally.
- Full dead-hand declarations, misnamed-tile handling, incorrect-exposure
  settlement, scoring and payments are not complete.
- No native `.nds` build or emulator / hardware test has yet been confirmed.
