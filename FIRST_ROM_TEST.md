# Mahj DS — ROM test checklist (v30)

GitHub now names the ROM after the version: use `MahjDS-v30.nds` (DS-only) in
DraStic, RetroArch and on a DS / DS Lite (`MahjDS-v30-DSi.nds` is for DSi/3DS).

**Version**
- [ ] The title screen (bottom right of the top screen) and the main menu
      (top right) show `v30`. DraStic's game list shows "American Mah Jongg v30".

**Music**
- [ ] Music plays on the title screen (Parlor Breeze). The menu line says
      "Music: ON  Parlor Breeze".
- [ ] Change THEME to Sakura Sunset, Sky Hopper, Meadow Route, Forest Quest, Espresso Cappuccino
      (Latte Hour), Matcha (Matcha Morning):
      the song changes with each, and the menu names it.
- [ ] Music: OFF (A, L/R or tap) stops it at once; ON starts it again.
- [ ] During a hand the theme's song keeps looping without gaps or clicks.
- [ ] Is it too loud or too quiet next to DraStic's other sounds? Are any
      notes clearly out of tune or in the wrong octave?

**Deluxe themes**
- [ ] Espresso Cappuccino and Matcha (and the other deluxe themes) show their painted scenes on
      both screens: on the title screen, the table and the card (dimmed).
- [ ] All text sits on its dark panels and is easy to read.
- [ ] Switching between deluxe themes (or Shuffle) shows no garbage tiles.

**New in v30**
- [ ] Open the card (X) and drag a tile in your rack with the stylus: it moves.
      START (or the "START: sort" button) sorts the rack while the card is open.
- [ ] Discard a tile: the cursor stays on the same spot for your next turn
      instead of going back to tile 1.
- [ ] Main menu: "Call time" cycles 3 sec / 5 sec / 8 sec / 12 sec / Wait for me.
      "Joker calls" is gone (Joker calls are always offered). With a call offer
      that uses a Joker, the "passing in N" countdown follows the setting.
- [ ] RECORD opens the Record screen. Play a hand to the end, then look again:
      "Hands played" went up and the win (or loss) is in the lists.
- [ ] Is the Record kept after closing the game and starting it again? The top
      screen of the Record says where it is saved ("Saved in MahjDS-record.dat"
      or "NOT SAVED"). DraStic only keeps it if you set up a drastic_dldi.img;
      melonDS / DeSmuME need an SD folder or image; a DS flashcart needs DLDI
      support (it is usually automatic).

**The card (X)**
- [ ] It opens on the section of the line you were on, e.g. "< 2026 >".
- [ ] R goes to the next section (2468), L back; the last section wraps to the
      first. Up/Down stay inside the section and scroll long ones.
- [ ] Lines are spread out and readable; stars (SELECT) still work.

**Report back**
- Which deluxe theme do you like best? Anything you'd change in a scene?
- How does the music sound on your device (volume, tempo, favourite song)?
