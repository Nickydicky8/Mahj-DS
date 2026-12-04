# Mahj DS — first ROM test checklist

This build is a text-only prototype: tiles show as short labels such as
`5B` (5 Bam), `2C` (2 Crak), `9D` (9 Dot), `E` (East), `RD` / `GD` / `WD`
(Red / Green / White Dragon), `FL` (Flower) and `JK` (Joker). Retro pixel graphics come in a later version.
What matters now is whether the game boots and plays.

Tick each item, and note anything odd. Screenshots help a lot.

**Which file?** Use `MahjDS.nds` (DS-only) in DraStic, RetroArch and on a DS
or DS Lite. `MahjDS-DSi.nds` is only for DSi / 3DS.

**Boot**
- [ ] Both screens turn coloured straight away (green top, blue bottom).
      Still white? In melonDS, turn off the JIT recompiler
      (Config > Emu settings > CPU) and use melonDS 1.0 or newer; then tell me
      which emulator and version you used.
- [ ] The game's list entry shows the Mahj DS title and a One Dot tile icon.
- [ ] Top screen shows `MAHJ DS - AMERICAN MAH JONGG` and the table.
- [ ] Bottom (touch) screen shows `MAHJ DS - YOUR RACK` and 13 tiles in two rows.
- [ ] Nothing flickers badly or freezes.

**Charleston**
- [ ] Tapping a tile marks it with `*`; D-pad + A also works; B clears.
- [ ] Choosing 3 tiles passes them (Right, then Across, then Left).
- [ ] Before the Left pass, a blind-pass count prompt appears (Left/Right, A).
- [ ] Next comes "Second Charleston?" (Left/Right to change, A to confirm).
- [ ] After that comes the courtesy pass prompt (0–3 tiles).
- [ ] You can never select a Joker to pass.

**Playing**
- [ ] After the Charleston, East discards and it's your turn: A draws.
- [ ] Select a tile and press A to discard; the opponents then take turns.
- [ ] When an opponent discards a tile you can use, a claim prompt appears.
- [ ] X opens the card list: Up/Down move, A shows details, B goes back.
      Check the Winds-Dragons rows look right.
- [ ] Y opens hand analysis; B returns to your rack.
- [ ] The hand ends with a win or an empty wall; START deals a new hand.
- [ ] Close and reopen the game: the first deal is different from last time.

**Report back**
- Did it boot? On which emulator or device?
- Anything that froze, looked wrong, or didn't respond to touch?
- How did the text read on the small screens?
