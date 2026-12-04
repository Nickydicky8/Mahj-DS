# Changelog — v13

- Expanded strict 2026 matching to seven rows / ten alternatives: rows 01, 02 and 03; 2468 row 05; Any Like Numbers rows 13 and 14; and Winds & Dragons row 36.
- Added row 03 with the three distinct numbered-suit requirement and 2468 row 05 with both printed one-suit / two-suit arrangements.
- Enforced relative suit grouping and matching Dragon relationships for enabled alternatives; suit colors are not fixed suit identities.
- Added completed exposed-group-aware winning-hand validation. An exposed group must match one entire Pung/Kong/Quint/Sextet group in the chosen pattern, not merely contribute to aggregate tile totals.
- Preserved physical Joker identity in exposures; exposed Jokers count as Jokers and may only occupy Joker-eligible meld groups.
- Enabled Mahjongg declaration from a draw or claimed discard with existing exposures for currently verified patterns.
- Tied self-draw declaration to a fresh draw and clear that eligibility when an exposure is claimed, preventing a win before the mandatory post-call discard.
- Blocked Jokers from all Charleston/courtesy/blind passing for the player and AI.
- Expanded exchange navigation to Joker-containing exposures at all four seats.
- Added a Flower draw regression test confirming Flowers remain ordinary hand tiles with no automatic replacement draw.
- Added 300 deterministic opening/turn inventory simulations and 100 full-wall simulations through wall exhaustion.
- Passed host AddressSanitizer and UndefinedBehaviorSanitizer checks for the card analyzer and game engine.
- Added a browser-only GitHub Actions ZIP workflow and simplified browser compilation instructions; first GitHub-hosted native build is still outstanding.
