# v15 — complete 2026 card encoding pass

- Added structured pattern definitions for all 55 front-card rows and all 73
  printed alternatives.
- Generated 69 strict 14-tile alternatives across 53 rows, with 1,646 concrete
  suit / number-variable / Dragon candidates.
- Re-read all three front panels at higher zoom; corrected row 41 to
  `1 N 2 EE 3 WWW 4 SSSS` and enabled its exact 14-tile pattern.
- Corrected 369 row 1 so its two-suit alternative keeps 333+666 in suit A and
  6666+9999 in suit B; its three-suit alternative assigns 6666 to B and 9999
  to C.
- Automatically applies Joker slots to all same-face groups of 3 or more;
  singles and pairs remain ineligible.
- Enforces physical tile-set limits (four naturals per number / Wind / Dragon,
  eight Flowers and eight Jokers) across concealed and exposed tiles.
- Added a 55-row / 73-alternative pattern audit and refreshed the transcription
  notes, README, development status and next milestones.
- Preserved four non-14-tile source alternatives as reference-only / disabled:
  row 39 (15), row 42 alt 2 (16), row 43 (15), and row 46 alt 1 (13).
- All 69 enabled alternatives have generated physical witness hands that pass
  the public exact matcher. The host regression suite and C syntax checks pass.

This is a card-data / host-engine checkpoint. No native `.nds` ROM has yet been
built or emulator-tested.
