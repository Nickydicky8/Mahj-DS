#ifndef AMERICAN_MAHJONGG_RENDER_H
#define AMERICAN_MAHJONGG_RENDER_H

#include "game.h"
#include "title.h"

/* Layout, in 8 x 8-pixel cells (the text grid; 32 x 24 per screen).
   input.c maps touches with the same numbers, so drawing and tapping line up.

   Bottom (touch) screen: two rows of 7 big tiles (4 x 6 cells each) standing
   on wooden ledges. */
#define RACK_TILE_ROW0 4     /* tiles 1-7:  cells rows 4-9,  ledge row 10 */
#define RACK_TILE_ROW1 12    /* tiles 8-14: cells rows 12-17, ledge row 18 */
#define RACK_TILE_COL0 2
#define RACK_TILE_W    4
#define RACK_TILE_H    6

/* Top screen: a 3-row band per player (labels on the left, exposed tiles from
   TOP_TILES_COL), and the discards in two rows of 14 small tiles. */
#define TOP_SEAT_ROW0      1    /* North rows 1-3, West 4-6, East 7-9; badge cols 0-1 */
#define TOP_TILES_COL      8
#define TOP_DISCARD_ROW    11   /* rows 11-16; header on row 10 */
#define TOP_DISCARDS_SHOWN 28
#define TOP_YOU_ROW        17   /* rows 17-19; rows 20-22 banner + message */

/* Card list (top screen): hands per page, each a strip row plus a rule row
   from CARD_LIST_ROW0; the selected hand's full rule is on rows 21-22. */
#define CARD_PAGE_SIZE 9
#define CARD_LIST_ROW0 2

void render_init(void);
void render_game(const GameState *game);
/* Title screen (top) and main menu (bottom). */
void render_title(const TitleMenu *menu);

/* The text last drawn for the top (0) or bottom (1) screen; used by tests. */
struct TextScreen;
const struct TextScreen *render_debug_screen(int bottom);

#endif
