# v11 — Mah Jongg declaration and cloud build workflow

## Gameplay

- Added an explicit Mah Jongg win state and winner / hand metadata.
- A 14-tile South hand can declare Mah Jongg from the analysis screen when it
  exactly matches one of the fully verified 2026 patterns.
- A discard claim window now also checks whether the just-discarded natural
  tile completes one of those exact verified patterns. If so, Y claims Mah
  Jongg and the discard is moved into the winning rack.
- The verified-hand path is deliberately separate from exposure-group calls.
  It does not infer matches for the other unverified card rows.
- Added win-state and claim prompts to the two-screen UI. START begins the next
  hand after Mah Jongg or wall exhaustion.

## Build and handoff

- Added `.github/workflows/build-nds.yml`. GitHub Actions runs the host
  regression suite and then uses the official `devkitpro/devkitarm:20260610`
  container to compile the `.nds` ROM and upload it as an artifact.
- Added `BUILD_ON_GITHUB.md` with one-time repository setup and browser build
  instructions.
- Updated README and status docs to describe the actual v11 feature set and
  remaining limitations.

## Validation

- Host tests cover a verified self-draw win, a verified discard-claim win, and
  rejection of a hand that does not match a supported pattern.
- All existing v10 regression tests remain passing.
- The GitHub cloud build has not yet been executed; no `.nds` output is claimed
  by this development snapshot.
