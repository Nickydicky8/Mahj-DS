# Changelog — v14

- Added partial 13-tile card-hand analysis for currently enabled patterns. The matcher verifies every concealed tile can occupy a remaining card slot, existing exposures match complete groups, and Jokers only occupy eligible groups.
- Wired the partial matcher into exposed-call confirmation. A Pung/Kong/Quint/Sextet is now rejected if no possible discard leaves a one-tile-away hand compatible with one of the implemented patterns.
- Added a user-facing rejection status for a group-shaped call that cannot fit a verified card hand.
- Added direct partial-analysis positive / negative tests and realistic end-to-end AI-discard-to-human-exposure tests.
- Retained all v13 improvements: strict matching for seven rows / ten alternatives, exposure-aware Mah Jongg, fresh-draw win gating, no-Joker passing, ordinary Flowers, and all-seat Joker exchange navigation.
- Re-ran the complete host suite, including 300 opening/turn simulations and 100 full-wall simulations, and reran AddressSanitizer / UndefinedBehaviorSanitizer checks on the card analyzer and game engine.
- Updated browser-only build workflow and guide for the v14 ZIP.
