#ifndef AMERICAN_MAHJONGG_RENDER_H
#define AMERICAN_MAHJONGG_RENDER_H

#include "game.h"
#include "title.h"

/* Layout, in 8 x 8-pixel cells (the text grid; 32 x 24 per screen). The text
   layer is drawn 1 pixel right and down, so letters never touch an edge.
   input.c maps touches with the same numbers, so drawing and tapping line up.

   Bottom (touch) screen: prompts on rows 0-1, two rows of 7 big tiles
   (4 x 6 cells each) standing on wooden ledges, touch buttons on rows 18,
   20 and 22. */
#define RACK_TILE_ROW0 3     /* tiles 1-7:  cells rows 3-8,   ledge row 9  */
#define RACK_TILE_ROW1 11    /* tiles 8-14: cells rows 11-16, ledge row 17 */
#define RACK_TILE_COL0 2
#define RACK_TILE_W    4
#define RACK_TILE_H    6
#define BUTTON_ROW0    18    /* button rows 18, 20, 22 */

/* Top screen: the banner on row 0 (columns 9-31); a 3-row band per player
   (icon on the left, name and tile count, exposed tiles from TOP_TILES_COL);
   the discard line on row 10 and the discards in two rows of 14 small tiles;
   your band; the latest message on row 20 and your starred card lines on
   rows 21-23. */
#define TOP_SEAT_ROW0      1    /* across rows 1-3, right 4-6, left 7-9 */
#define TOP_TILES_COL      8
#define TOP_DISCARD_ROW    11   /* rows 11-16; the discard line is row 10 */
#define TOP_DISCARDS_SHOWN 28
#define TOP_YOU_ROW        17   /* rows 17-19 */
#define TOP_STATUS_ROW     20
#define TOP_STAR_ROW       21   /* rows 21-23 */

/* Card (top screen): one section at a time; each line takes 3 rows (strip,
   rule, space) from CARD_LIST_ROW0; longer sections scroll. */
#define CARD_LINES_SHOWN 6
#define CARD_LIST_ROW0   3

void render_init(void);
void render_game(const GameState *game);
/* Title screen, main menu and setup screens. */
void render_title(const TitleMenu *menu);

/* Touch buttons drawn on the last frame: if (px, py) is on one, returns 1
   and sets *key to the button's key (KEY_A, KEY_X ...), and lights it up. */
int render_button_at(int px, int py, u32 *key);
int render_button_count(void);
unsigned long render_buttons_dropped(void);   /* for tests: must stay 0 */

/* The text last drawn for the top (0) or bottom (1) screen; used by tests. */
struct TextScreen;
const struct TextScreen *render_debug_screen(int bottom);

#endif
