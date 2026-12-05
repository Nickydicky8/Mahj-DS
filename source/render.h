#ifndef AMERICAN_MAHJONGG_RENDER_H
#define AMERICAN_MAHJONGG_RENDER_H

#include "game.h"

/* Rack layout on the touch screen, in 8x8-pixel text cells. input.c maps
   touches with the same numbers, so drawing and tapping always line up. */
#define RACK_TEXT_ROW0 6     /* tiles 1-7  */
#define RACK_TEXT_ROW1 9     /* tiles 8-14 */
#define RACK_TEXT_COL0 2
#define RACK_CELL_W    4     /* each tile is drawn as " 5B " */

/* Card list: hands shown per page. */
#define CARD_PAGE_SIZE 12

void render_init(void);
void render_game(const GameState *game);

/* The text last drawn for the top (0) or bottom (1) screen; used by tests. */
struct TextScreen;
const struct TextScreen *render_debug_screen(int bottom);

#endif
