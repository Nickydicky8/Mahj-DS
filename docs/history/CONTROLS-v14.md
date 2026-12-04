# Controls — v14

## Charleston

- D-pad / touch selects a rack tile; A toggles it into the pass selection.
- Jokers are not passable. The game rejects manual Joker selections and AI passes exclude Jokers.
- Mandatory passes are Right, Across, Left. Courtesy and second Charleston are optional as prompted. Blind pass choices are available on first-left / last-right.

## Turns and calls

- On South's draw phase, A draws. Select a rack tile and press A to discard.
- Y opens exact 2026 hand analysis. An exact supported hand can be declared with A.
- A valid latest discard may be claimed for a supported Mahjongg win with Y, or for an exposed Pung/Kong/Quint/Sextet with the group-selection controls.
- Exposure-aware win validation checks every open group against a complete group in the same supported card pattern.
- Before an exposure is committed, the engine checks whether one remaining discard can leave a 13-tile partial hand that still fits a supported pattern. Unsupported card rows are not considered by this check yet.
- During South's discard turn, SELECT enters Joker exchange mode. L/R navigates Joker-containing exposures across East/South/West/North, X cycles the Joker in that exposure, and A exchanges it for the matching natural tile selected in South's rack. B exits.

## 2026 card viewer

- X opens the typed card browser; Up/Down moves one row and Left/Right moves six rows.
- A toggles details; Y opens the original color scan; B returns.
- In the scan viewer, L/R changes panels, A toggles overview/zoom, D-pad pans, B returns.

## Known scope limit

Strict hand analysis currently covers rows 1, 2, 3, 5, 13, 14 and 36 (ten alternatives). A catalog row being visible does not mean it is enabled for winning-hand validation or exposure-feasibility checking yet. A self-drawn Mah Jongg declaration is available only after a fresh draw; after claiming an exposure you must discard first.
