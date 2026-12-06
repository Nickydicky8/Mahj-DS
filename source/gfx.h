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

#define GFX_THEME_COUNT TILEART_THEME_COUNT   /* 0 = Midnight Brass (default); the deluxe themes are last */

void gfx_init(int theme);
/* Switch every colour and the felt pattern on both screens (tools/themes.py). */
void gfx_set_theme(int theme);
int gfx_theme(void);
const char *gfx_theme_name(int theme);
/* Top-screen back layer while a painted (deluxe) theme is on: the scene with
   the table's text panels, with the title screen's panels, without panels,
   or without panels and dimmed (behind the card and the setup screens). */
#define GFX_SCENE_GAME  0
#define GFX_SCENE_PLAIN 1
#define GFX_SCENE_DIM   2
#define GFX_SCENE_TITLE 3
void gfx_scene_view(int view);
u16 gfx_dim_colour(u16 c);   /* the dimmed scene colour (3/8 brightness) */
int gfx_theme_is_deluxe(void);
/* 0 for a felt theme, else 1 + the theme's painted scene (and its song). */
int gfx_theme_scene(int theme);
/* Player icon 0-13 (2 x 3 cells, 16 x 24 px) on either screen. */
void gfx_icon(GfxScreen screen, int col, int row, int icon);
/* One small 8x8 icon cell on the top screen (TILEART_MISC_*). */
void gfx_misc(int col, int row, int cell);
/* Touch screen sprites, in pixels: a button background (width a multiple
   of 8, 13 px high) and the tile being dragged by the stylus. */
void gfx_button(int x, int y, int width, int pressed);
void gfx_drag_tile(int x, int y, int face);
int gfx_sprite_count(void);
/* Call right after swiWaitForVBlank(): sends this frame's sprites. */
void gfx_vblank(void);
/* A hand from the card as coloured characters on a cream strip (top screen):
   colors[i] '1'-'3' = printed suit colour, '0' = no suit. Draws nothing and
   returns 0 if text + 2 end caps is wider than max_cells; else cells used. */
int gfx_card_strip(int col, int row, int max_cells, const char *text, const char *colors, int highlight);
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
const u16 *gfx_debug_back_map(GfxScreen screen);   /* the back layer (felt or scene) */
const u16 *gfx_debug_back_cells(GfxScreen screen); /* the back layer's cells in video memory */
int gfx_debug_cell_count(GfxScreen screen);

#endif
