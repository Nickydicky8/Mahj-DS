#include "gfx.h"
#include "tile_art.h"
#include <string.h>

#define MAP_ENTRIES (32 * 32)
#define MAP_BASE_TILES 30   /* BG1 tile map at 60 KB   (the console uses 31) */
#define MAP_BASE_FELT  29   /* BG2 felt map at 58 KB                         */
#define TILE_BASE      1    /* BG1 cells at 16 KB (the console font uses 0)      */
#define TILE_BASE_BACK 4    /* BG2 cells at 64 KB: felt patterns + painted scene */
#define PAL_FELT_TOP    4
#define PAL_FELT_BOTTOM 5

static u16 want[2][MAP_ENTRIES];
static u16 shown[2][MAP_ENTRIES];
static int bg_tiles[2] = {-1, -1};
static int bg_felt[2] = {-1, -1};
static int current_theme = 0;
static int scene_view = GFX_SCENE_GAME;

static inline u16 entry(int cell, int pal) { return (u16)((cell & 0x3FF) | (pal << 12)); }

/* Video memory accepts 16- and 32-bit writes only (never single bytes), so
   copies are explicit 16-bit loops through a volatile pointer. */
static void vram_copy16(u16 *dst, const u16 *src, int count) {
    volatile u16 *d = dst;
    int i;
    for (i = 0; i < count; ++i) d[i] = src[i];
}

static void load_screen(int screen, const u32 *cells, int cell_count,
                        const u32 *back_cells, int back_count) {
    int bg, felt;
    if (screen == GFX_TOP) {
        bg = bgInit(1, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_TILES, TILE_BASE);
        felt = bgInit(2, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_FELT, TILE_BASE_BACK);
    } else {
        bg = bgInitSub(1, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_TILES, TILE_BASE);
        felt = bgInitSub(2, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_FELT, TILE_BASE_BACK);
    }
    bgSetPriority(bg, 1);
    bgSetPriority(felt, 2);
    vram_copy16(bgGetGfxPtr(bg), (const u16 *)cells, cell_count * 16);
    vram_copy16(bgGetGfxPtr(felt), (const u16 *)back_cells, back_count * 16);
    memset(want[screen], 0, sizeof want[screen]);
    memset(shown[screen], 0, sizeof shown[screen]);
    vram_copy16(bgGetMapPtr(bg), shown[screen], MAP_ENTRIES);
    bg_tiles[screen] = bg;
    bg_felt[screen] = felt;
}

void gfx_init(int theme) {
    load_screen(GFX_TOP, tileart_small, TILEART_SMALL_CELLS, tileart_bg_top, TILEART_BG_TOP_CELLS);
    load_screen(GFX_BOTTOM, tileart_big, TILEART_BIG_CELLS, tileart_bg_bottom, TILEART_BG_BOTTOM_CELLS);
    gfx_set_theme(theme);
}

/* 3/8 brightness: keeps the scene recognisable but quiet behind text. */
u16 gfx_dim_colour(u16 c) {
    return (u16)(((c & 0x739C) >> 2) + ((c & 0x6318) >> 3));
}

/* Back layer of one screen: the felt pattern, or for the deluxe theme its
   painted scene (top screen: with or without text panels, dimmed behind the
   card list). Rewrites that screen's scene palette banks and back-layer map. */
static void load_back(int screen) {
    static u16 back_map[MAP_ENTRIES];
    u16 *pal = screen == GFX_TOP ? BG_PALETTE : BG_PALETTE_SUB;
    int felt_pal = screen == GFX_TOP ? PAL_FELT_TOP : PAL_FELT_BOTTOM;
    int i;
    if (tileart_theme_scene[current_theme]) {
        const u16 *scene_pal = screen == GFX_TOP ? tileart_scene_top_palette : tileart_scene_bottom_palette;
        const u16 *map = screen == GFX_BOTTOM ? tileart_scene_bottom
                       : scene_view == GFX_SCENE_GAME ? tileart_scene_top_game : tileart_scene_top_plain;
        int dim = screen == GFX_TOP && scene_view == GFX_SCENE_DIM;
        for (i = 0; i < TILEART_SCENE_BANK_COUNT * 14; ++i) {
            u16 c = scene_pal[i];
            if (dim) c = gfx_dim_colour(c);
            pal[(TILEART_SCENE_BANK_FIRST + i / 14) * 16 + 1 + i % 14] = c;
        }
        memset(back_map, 0, sizeof back_map);
        memcpy(back_map, map, 32 * 24 * sizeof(u16));
    } else {
        for (i = 0; i < MAP_ENTRIES; ++i)
            back_map[i] = entry(1 + tileart_theme_felt[current_theme][screen], felt_pal);
    }
    if (bg_felt[screen] >= 0) vram_copy16(bgGetMapPtr(bg_felt[screen]), back_map, MAP_ENTRIES);
}

/* A theme is colours plus a back layer: the art cells never change, so
   switching rewrites the palette banks, the backdrops, the text colour and the
   two back-layer maps (a few KB of writes, well inside one frame). */
void gfx_set_theme(int theme) {
    int screen, i;
    if (theme < 0 || theme >= TILEART_THEME_COUNT) theme = 0;
    current_theme = theme;
    for (screen = 0; screen < 2; ++screen) {
        u16 *pal = screen == GFX_TOP ? BG_PALETTE : BG_PALETTE_SUB;
        /* Colours 1-14 of banks 1-5 are the art. */
        for (i = 0; i < TILEART_BANK_COUNT * 14; ++i)
            pal[(TILEART_BANK_FIRST + i / 14) * 16 + 1 + i % 14] = tileart_theme_palette[theme][i];
        /* Colour 15 of every bank is console text (the game prints no colour
           codes, so every bank's text colour is set to the theme's). */
        for (i = 0; i < 16; ++i) pal[i * 16 + 15] = tileart_theme_text[theme][screen];
        pal[0] = tileart_theme_backdrop[theme][screen];
        if (screen == GFX_TOP)
            for (i = 0; i < 14; ++i) pal[TILEART_PORTRAIT_BANK * 16 + 1 + i] = tileart_portrait_palette[i];
        load_back(screen);
    }
}

void gfx_scene_view(int view) {
    if (view == scene_view) return;
    scene_view = view;
    if (tileart_theme_scene[current_theme]) load_back(GFX_TOP);
}

int gfx_theme_is_deluxe(void) { return tileart_theme_scene[current_theme]; }

void gfx_portrait(int col, int row, int who) {
    int x, y, base = TILEART_SMALL_PORTRAIT_BASE + who * GFX_SMALL_W * GFX_SMALL_H;
    if (who < 0 || who > 2) return;
    for (y = 0; y < GFX_SMALL_H; ++y)
        for (x = 0; x < GFX_SMALL_W; ++x) {
            int c = col + x, r = row + y;
            if (c < 0 || c >= 32 || r < 0 || r >= 24) continue;
            want[GFX_TOP][r * 32 + c] = entry(base + y * GFX_SMALL_W + x, TILEART_PORTRAIT_BANK);
        }
}

int gfx_card_strip(int col, int row, int max_cells, const char *text, const char *colors, int highlight) {
    static const char chars[] = TILEART_CARD_CHARS;
    int pal = highlight ? GFX_PAL_CURSOR : GFX_PAL_NORMAL;
    int n = 0, c = col, len = text ? (int)strlen(text) : 0, i;
    if (row < 0 || row >= 24 || len + 2 > max_cells) return 0;
    for (i = -1; i <= len; ++i, ++c) {
        int cell = TILEART_CARD_BLANK;
        if (i < 0) cell = TILEART_CARD_CAP_L;
        else if (i == len) cell = TILEART_CARD_CAP_R;
        else {
            const char *at = strchr(chars, text[i]);
            int ink = (colors && colors[i] >= '0' && colors[i] <= '3') ? colors[i] - '0' : 0;
            if (text[i] != ' ' && at && *at) cell = TILEART_SMALL_CARD_BASE + ink * TILEART_CARD_CHAR_COUNT + (int)(at - chars);
        }
        if (c >= 0 && c < 32) { want[GFX_TOP][row * 32 + c] = entry(cell, pal); ++n; }
    }
    return n;
}

int gfx_theme(void) { return current_theme; }
const char *gfx_theme_name(int theme) {
    return (theme >= 0 && theme < TILEART_THEME_COUNT) ? tileart_theme_name[theme] : "";
}

void gfx_logo(int col, int row) {
    int x, y;
    for (y = 0; y < TILEART_LOGO_H_CELLS; ++y)
        for (x = 0; x < TILEART_LOGO_W_CELLS; ++x) {
            int c = col + x, r = row + y;
            if (c < 0 || c >= 32 || r < 0 || r >= 24) continue;
            want[GFX_TOP][r * 32 + c] =
                entry(TILEART_SMALL_LOGO_BASE + y * TILEART_LOGO_W_CELLS + x, GFX_PAL_NORMAL);
        }
}

void gfx_begin(void) {
    memset(want, 0, sizeof want);
}

void gfx_end(void) {
    int s;
    for (s = 0; s < 2; ++s) {
        if (bg_tiles[s] < 0 || memcmp(want[s], shown[s], sizeof want[s]) == 0) continue;
        memcpy(shown[s], want[s], sizeof want[s]);
        vram_copy16(bgGetMapPtr(bg_tiles[s]), shown[s], MAP_ENTRIES);
    }
}

int gfx_face_of(Tile t) {
    switch (t.suit) {
    case SUIT_DOTS:   return (t.value >= 1 && t.value <= 9) ? t.value - 1 : TILEART_FACE_EMPTY;
    case SUIT_BAMS:   return (t.value >= 1 && t.value <= 9) ? 9 + t.value - 1 : TILEART_FACE_EMPTY;
    case SUIT_CRACKS: return (t.value >= 1 && t.value <= 9) ? 18 + t.value - 1 : TILEART_FACE_EMPTY;
    case SUIT_WIND:   /* tiles.h: East=1 South=2 West=3 North=4 */
        return (t.value >= 1 && t.value <= 4) ? TILEART_FACE_EAST + t.value - 1 : TILEART_FACE_EMPTY;
    case SUIT_DRAGON: /* Red=1 Green=2 White=3 */
        return (t.value >= 1 && t.value <= 3) ? TILEART_FACE_RED_DRAGON + t.value - 1 : TILEART_FACE_EMPTY;
    case SUIT_FLOWER: return TILEART_FACE_FLOWER;
    case SUIT_JOKER:  return TILEART_FACE_JOKER;
    default:          return TILEART_FACE_EMPTY;
    }
}

static void put_face(int screen, int col, int row, int face, int pal, int w, int h) {
    int base = 1 + face * w * h, x, y;
    if (face < 0 || face >= TILEART_FACE_COUNT) return;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            int c = col + x, r = row + y;
            if (c < 0 || c >= 32 || r < 0 || r >= 24) continue;
            want[screen][r * 32 + c] = entry(base + y * w + x, pal);
        }
}

void gfx_small_tile(int col, int row, int face, int pal) {
    put_face(GFX_TOP, col, row, face, pal, GFX_SMALL_W, GFX_SMALL_H);
}

void gfx_big_tile(int col, int row, int face, int pal) {
    put_face(GFX_BOTTOM, col, row, face, pal, GFX_BIG_W, GFX_BIG_H);
}

void gfx_ledge(int row, int col0, int col1, int arrow_col) {
    int c;
    if (row < 0 || row >= 24) return;
    for (c = col0; c <= col1 && c < 32; ++c) {
        int ui = TILEART_UI_LEDGE;
        if (arrow_col >= 0 && c == arrow_col) ui = TILEART_UI_ARROW_L;
        else if (arrow_col >= 0 && c == arrow_col + 1) ui = TILEART_UI_ARROW_R;
        if (c >= 0) want[GFX_BOTTOM][row * 32 + c] = entry(TILEART_BIG_UI_BASE + ui, PAL_FELT_BOTTOM);
    }
}

const u16 *gfx_debug_map(GfxScreen screen) { return want[screen]; }
const u16 *gfx_debug_back_map(GfxScreen screen) {
    return bg_felt[screen] >= 0 ? bgGetMapPtr(bg_felt[screen]) : 0;
}
int gfx_debug_cell_count(GfxScreen screen) {
    return screen == GFX_TOP ? TILEART_SMALL_CELLS : TILEART_BIG_CELLS;
}
