# American Mah Jongg DS — v7

## Implemented
- Correct initial 152-tile inventory: 13 tiles to South/West/North, 14 to East,
  and 99 tiles remaining in the wall.
- Mandatory Charleston: Right, Across, Left.
- Optional courtesy pass of 0–3 tiles with the opposite player.
- Optional second Charleston: Left, Across, Right.
- Human pass selection by touch or D-pad + A; three selected tiles auto-submit.
- Three basic AI opponents select and exchange matching pass counts.
- East discards the extra 14th tile after Charleston.
- South draws and discards; West, North and East take prototype draw/discard turns.
- Wall exhaustion ends the hand.
- Discard pile, wall position and each player's hand counts are tracked.
- Rack UI shows passed-tile selection and current player tile counts.

## Not yet implemented
- Blind pass of 1–3 tiles on first-left and/or last-right.
- Calls/exposures (Pung, Kong, Quint, Sextet), call priority and Mah Jongg claims.
- Joker exchange rules, dead-hand checks, misnaming, scoring and full win verification.
- Strategic AI; current AI is a simple heuristic prototype.
- Local multiplayer/pass-and-play.
- Actual `.nds` cross-build and DeSmuME/DraStic testing.

## Validation
`tests/run_host_tests.sh` passes. It verifies tile inventory conservation across
deal, all Charleston passes, courtesy pass, optional second Charleston, East's
initial discard, South's draw/discard and AI turns. C source syntax checks pass
against host stubs. This is not a substitute for a devkitPro `.nds` build.
