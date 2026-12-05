#include "gfx.h"
#include "tile_art.h"
#include <string.h>

#define MAP_ENTRIES (32 * 32)
#define MAP_BASE_TILES 30   /* BG1 tile map at 60 KB   (the console uses 31) */
#define MAP_BASE_FELT  29   /* BG2 felt map at 58 KB                         */
#define TILE_BASE      1    /* BG1/BG2 cells at 16 KB (the console font uses 0) */
#define PAL_FELT_TOP    4
#define PAL_FELT_BOTTOM 5

static u16 want[2][MAP_ENTRIES];
static u16 shown[2][MAP_ENTRIES];
static int bg_tiles[2] = {-1, -1};
static int bg_felt[2] = {-1, -1};
static int current_theme = 0;

static inline u16 entry(int cell, int pal) { return (u16)((cell & 0x3FF) | (pal << 12)); }

/* Video memory accepts 16- and 32-bit writes only (never single bytes), so
   copies are explicit 16-bit loops through a volatile pointer. */
static void vram_copy16(u16 *dst, const u16 *src, int count) {
    volatile u16 *d = dst;
    int i;
    for (i = 0; i < count; ++i) d[i] = src[i];
}

static void load_screen(int screen, const u32 *cells, int cell_count) {
    int bg, felt;
    if (screen == GFX_TOP) {
        bg = bgInit(1, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_TILES, TILE_BASE);
        felt = bgInit(2, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_FELT, TILE_BASE);
    } else {
        bg = bgInitSub(1, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_TILES, TILE_BASE);
        felt = bgInitSub(2, BgType_Text4bpp, BgSize_T_256x256, MAP_BASE_FELT, TILE_BASE);
    }
    bgSetPriority(bg, 1);
    bgSetPriority(felt, 2);
    vram_copy16(bgGetGfxPtr(bg), (const u16 *)cells, cell_count * 16);
    memset(want[screen], 0, sizeof want[screen]);
    memset(shown[screen], 0, sizeof shown[screen]);
    vram_copy16(bgGetMapPtr(bg), shown[screen], MAP_ENTRIES);
    bg_tiles[screen] = bg;
    bg_felt[screen] = felt;
}

void gfx_init(int theme) {
    load_screen(GFX_TOP, tileart_small, TILEART_SMALL_CELLS);
    load_screen(GFX_BOTTOM, tileart_big, TILEART_BIG_CELLS);
    gfx_set_theme(theme);
}

/* A theme is only colours and a felt pattern: the art cells never change, so
   switching rewrites 2 x 5 palette banks, the backdrops, the text colour and
   the two felt maps (about 4 KB of writes, well inside one frame). */
void gfx_set_theme(int theme) {
    static u16 felt_map[MAP_ENTRIES];
    int screen, i;
    if (theme < 0 || theme >= TILEART_THEME_COUNT) theme = 0;
    current_theme = theme;
    for (screen = 0; screen < 2; ++screen) {
        u16 *pal = screen == GFX_TOP ? BG_PALETTE : BG_PALETTE_SUB;
        int ui_base = screen == GFX_TOP ? TILEART_SMALL_UI_BASE : TILEART_BIG_UI_BASE;
        int felt_pal = screen == GFX_TOP ? PAL_FELT_TOP : PAL_FELT_BOTTOM;
        /* Colours 1-14 of banks 1-5 are the art. */
        for (i = 0; i < TILEART_BANK_COUNT * 14; ++i)
            pal[(TILEART_BANK_FIRST + i / 14) * 16 + 1 + i % 14] = tileart_theme_palette[theme][i];
        /* Colour 15 of every bank is console text (the game prints no colour
           codes, so every bank's text colour is set to the theme's). */
        for (i = 0; i < 16; ++i) pal[i * 16 + 15] = tileart_theme_text[theme][screen];
        pal[0] = tileart_theme_backdrop[theme][screen];
        if (bg_felt[screen] < 0) continue;
        for (i = 0; i < MAP_ENTRIES; ++i)
            felt_map[i] = entry(ui_base + tileart_theme_felt[theme][screen], felt_pal);
        vram_copy16(bgGetMapPtr(bg_felt[screen]), felt_map, MAP_ENTRIES);
    }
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
int gfx_debug_cell_count(GfxScreen screen) {
    return screen == GFX_TOP ? TILEART_SMALL_CELLS : TILEART_BIG_CELLS;
}
