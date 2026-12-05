#ifndef MAHJDS_GFX_H
#define MAHJDS_GFX_H
/* Pixel-art tile layer. Each screen has three background layers:
     BG0  text console (labels, prompts)      - on top
     BG1  tiles (this module)                 - middle
     BG2  felt texture                        - bottom
   The game draws tiles into RAM tile maps every frame (gfx_begin ...
   gfx_end); gfx_end copies a map to video memory only if it changed.
   Positions are in 8 x 8-pixel cells, the same grid as the text. */
#include <nds.h>
#include "tiles.h"
#include "tile_art.h"

typedef enum { GFX_TOP = 0, GFX_BOTTOM = 1 } GfxScreen;

/* Palette banks (must match tools/build_tile_art.py). */
#define GFX_PAL_NORMAL 1   /* ivory tile face */
#define GFX_PAL_CURSOR 2   /* yellow face: the tile under the cursor */
#define GFX_PAL_LIT    3   /* pale blue face: latest discard, chosen exposure */

/* Tile sizes in cells. Small tiles are used on the top screen, big tiles on
   the bottom (touch) screen. */
#define GFX_SMALL_W 2
#define GFX_SMALL_H 3
#define GFX_BIG_W   4
#define GFX_BIG_H   6

#define GFX_THEME_COUNT TILEART_THEME_COUNT   /* 0 = Midnight Brass (default) */

void gfx_init(int theme);
/* Switch every colour and the felt pattern on both screens (tools/themes.py). */
void gfx_set_theme(int theme);
int gfx_theme(void);
const char *gfx_theme_name(int theme);
/* The MAHJ DS title logo on the top screen (TILEART_LOGO_W/H_CELLS cells). */
void gfx_logo(int col, int row);
void gfx_begin(void);
void gfx_end(void);

/* Face index (0-37) for a tile, as numbered in tools/build_tile_art.py. */
int gfx_face_of(Tile t);
void gfx_small_tile(int col, int row, int face, int pal);   /* top screen */
void gfx_big_tile(int col, int row, int face, int pal);     /* bottom screen */
/* Wooden rack ledge on the bottom screen from col0 to col1 (inclusive);
   arrow_col >= 0 puts the 2-cell cursor arrow at that column. */
void gfx_ledge(int row, int col0, int col1, int arrow_col);

/* For the PC tests: the RAM tile map of a screen (32 x 32 entries), the
   number of valid tile cells on that screen. */
const u16 *gfx_debug_map(GfxScreen screen);
int gfx_debug_cell_count(GfxScreen screen);

#endif
