# Version 6 changes

## Typed-first card lookup
- Added `VIEW_TYPED_CARD` as the primary card lookup mode.
- All 55 2026 entries are shown in a paginated list (six entries per page).
- Detail screen shows notation, alternative, value, exposure status and printed rule.
- `X` from rack opens typed card list.
- `Y` from typed card list opens the scanned card reference.
- `B` from scan reference returns to typed list; `B` from typed list returns to rack.

## Card catalog
- Extended `CardCatalogEntry` with `printed_rule`.
- Updated `tools/build_card_catalog.py` to generate the additional field.
- Regenerated all 55 C catalog entries from `cards/2026.json`.

## Important color limitation
Only 2026-01 currently has complete segment-level relative suit-group metadata.
The typed list does not assign suit identities based on print colors. Keep the
scan viewer available until all row-specific color groupings and alternatives
are transcribed and verified. This prevents the UI from implying a false
Bams/Craks/Dots requirement.

## Tests
- Full `tests/run_host_tests.sh` passes.
- C source files pass host syntax checks using libnds/filesystem stubs.
- No actual `.nds` ROM was compiled in this environment.
