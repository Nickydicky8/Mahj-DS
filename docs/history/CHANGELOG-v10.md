# American Mah Jongg DS — v10

## Live discard claims and exposures
- AI turns now execute one opponent at a time: West, North, then East after South.
- Each AI discard is added to the discard pile and checked for a possible South
  exposed-group claim before the next opponent picks from the wall.
- The first East discard after the Charleston also opens a claim window when
  South's rack has enough matching natural tiles/Jokers.
- Claim offers are limited to the interval after a discard and before the next
  pick/rack; the API checks the actual latest discard and rejects discarded
  Jokers.
- The player can choose Pung (3), Kong (4), Quint (5), or Sextet (6), select
  matching rack tiles/Jokers with touch or A, confirm with Y, or pass with B.
- A successful claim creates an exposure, removes the selected tiles from the
  concealed rack, removes the called tile from the live discard pile, and
  immediately returns the player to a discard phase.
- South's exposed group is shown below the rack; North's exposure is displayed
  on the table and West/East exposure counts are shown.
- SELECT on the player's discard turn enters Joker exchange mode; L/R changes
  exposure, X cycles its exposed Joker, rack selection chooses a natural tile,
  A performs the exchange, and B exits.
- Card reference can be opened during a claim and returns to the same pending
  claim window.
- Corrected Charleston direction mapping for seat order East/South/West/North:
  Right passes to East, Across to North, Left to West. The second Charleston
  follows Left/Across/Right.
- AI now includes one Across-received tile in its blind pass on first-left and
  second-right when it has an eligible tile.

## Important limitations
- The claim checker currently verifies matching-tile group structure (3–6) and
  Joker substitution, but does not yet prove that the exposure is a valid
  component of a complete selected 2026 NMJL card hand. Only a small subset of
  card patterns has strict machine-readable matching so far.
- AI players still do not claim one another's discards or build full card-based
  exposures; the live claim UI is for the human South seat.
- Mah Jongg declarations, multiple-claim priority, dead-hand handling, scoring,
  and full 2026 card-hand validation remain unimplemented.
- No `.nds` ROM was cross-compiled: DEVKITPRO, DEVKITARM, arm-none-eabi-gcc and
  ndstool are not present in this environment. DeSmuME/DraStic testing remains
  outstanding.

## Validation
`tests/run_host_tests.sh` passes, including:
- Charleston Right-to-East and Left-to-West seat mapping.
- Live AI discard -> South claim window -> exposure creation.
- Claim decline resumes the next AI seat.
- A card-reference overlay preserves an open claim window.
- 3–6 tile exposure group validation and Joker exchange.
- Existing tile inventory, Charleston, card-catalog and NitroFS tests.

- Blind-eligibility markers are created only by actual Across passes, not by
  the courtesy exchange. AI opponents take one eligible Across tile blind on
  first-left and second-right when one is available.
- Claim offer API is phase-gated so a claim cannot be reopened after the next
  player has drawn/racked.
- Typed card reference is accessible during Charleston decisions and claim
  windows without discarding or advancing the pending game state.
