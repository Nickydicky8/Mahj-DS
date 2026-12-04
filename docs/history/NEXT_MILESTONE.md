# Next milestone after v17

1. Implement dead-hand tracking from tile-count and incorrect-exposure states,
   with explicit declaration / confirmation controls and the card's rules for
   when a dead hand stops drawing and discarding.
2. Implement misnamed-tile state so a discard cannot be claimed until correctly
   named; preserve the source card's special handling for an incorrectly named
   Mah Jongg tile.
3. Implement Mah Jongg-in-error handling and the consequences for exposed hands.
4. Implement scoring and settlement from the card values, including the
   no-Joker double-payment rule and Singles & Pairs exception.
5. Improve AI discard strategy and add full randomized claim / win soak tests.
6. Run the first browser-based native build, fix compiler / linker errors, then
   test ROM behavior in DeSmuME and DraStic.
