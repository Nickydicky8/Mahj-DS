/* Draws every screen of the text prototype in many states and checks that no
   text runs off the 32-column screen (screen.c counts any overflow). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "render.h"
#include "screen.h"
#include "card_catalog.h"
#include "gfx.h"
#include "tile_art.h"
#include "title.h"
#include "record.h"
#include "input.h"
#include "music.h"

void stub_check_layers(const char *what);
void stub_force_input(u32 keys, int x, int y);
void stub_force_input2(u32 down, u32 held, int x, int y);
static void check_text(const char *what, unsigned long before);
static void draw(GameState *g, const char *what) {
    unsigned long before = scr_overflow_count;
    render_game(g);
    stub_check_layers(what);
    check_text(what, before);
}
static void draw_menu(const TitleMenu *m, const char *what) {
    unsigned long before = scr_overflow_count;
    render_title(m);
    stub_check_layers(what);
    check_text(what, before);
}
static void check_text(const char *what, unsigned long before) {
    if (scr_overflow_count != before) {
        const TextScreen *t = render_debug_screen(0), *b = render_debug_screen(1);
        int r;
        fprintf(stderr, "FAIL: text overflow on screen: %s\n", what);
        for (r = 0; r < SCR_ROWS; ++r) fprintf(stderr, "T|%.32s|  B|%.32s|\n", t->cell[r], b->cell[r]);
        assert(0);
    }
}

static void give_exposures(GameState *g) {
    int seat, e, t;
    for (seat = 0; seat < PLAYER_COUNT; ++seat) {
        g->exposure_count[seat] = 4;
        for (e = 0; e < 4; ++e) {
            Exposure *x = &g->exposures[seat][e];
            x->count = (u8)(3 + e);          /* pung, kong, quint, sextet */
            x->represented_tile = (Tile){SUIT_DRAGON, DRAGON_GREEN};
            for (t = 0; t < x->count; ++t)
                x->tiles[t] = (t == 0) ? (Tile){SUIT_JOKER, 1} : x->represented_tile;
        }
    }
}

/* Every theme writes its colours, text colour and backdrops. */
static void test_themes(void) {
    int t, k;
    for (t = 0; t < GFX_THEME_COUNT; ++t) {
        gfx_set_theme(t);
        assert(gfx_theme() == t);
        assert(gfx_theme_name(t)[0] != '\0');
        assert(BG_PALETTE[0] == tileart_theme_backdrop[t][0]);
        assert(BG_PALETTE_SUB[0] == tileart_theme_backdrop[t][1]);
        for (k = 0; k < 16; ++k) {
            assert(BG_PALETTE[k * 16 + 15] == tileart_theme_text[t][0]);
            assert(BG_PALETTE_SUB[k * 16 + 15] == tileart_theme_text[t][1]);
        }
        for (k = 0; k < 5 * 14; ++k) {
            assert(BG_PALETTE[(1 + k / 14) * 16 + 1 + k % 14] == tileart_theme_palette[t][k]);
            assert(BG_PALETTE_SUB[(1 + k / 14) * 16 + 1 + k % 14] == tileart_theme_palette[t][k]);
        }
    }
    gfx_set_theme(0);
    assert(strcmp(gfx_theme_name(0), "Midnight Brass") == 0);
    printf("PASS: all %d themes set tile colours, text colour and backdrops on both screens"
           " (Midnight Brass is theme 0).\n", GFX_THEME_COUNT);
}

/* The menu: keys, touch, live theme preview, Shuffle and the blind-pass switch. */
static int bottom_row_has(int row, const char *text) {
    char line[SCR_COLS + 1];
    memcpy(line, render_debug_screen(1)->cell[row], SCR_COLS);
    line[SCR_COLS] = 0;
    return strstr(line, text) != NULL;
}

static void test_menu(void) {
    TitleMenu m;
    int c, item, blind, frame, seen[GFX_THEME_COUNT] = {0};
    u32 r;
    char what[64];
    title_init(&m);
    assert(m.item == TITLE_ITEM_START && m.theme_choice == 0 && m.blind_pass == 0);
    for (c = 0; c <= TITLE_SHUFFLE; ++c)
        for (item = 0; item < TITLE_ITEM_COUNT; ++item)
            for (blind = 0; blind < 2; ++blind)
                for (frame = 0; frame < 60; frame += 30) {
                    m.theme_choice = c; m.item = item; m.blind_pass = blind; m.frame = (unsigned)frame;
                    m.music = !blind;
                    gfx_set_theme(c % GFX_THEME_COUNT);
                    snprintf(what, sizeof what, "menu theme %d item %d", c, item);
                    draw_menu(&m, what);
                }
    title_init(&m);
    stub_force_input(KEY_DOWN, 0, 0);  assert(!title_update(&m) && m.item == TITLE_ITEM_THEME);
    stub_force_input(KEY_RIGHT, 0, 0); assert(!title_update(&m) && m.theme_choice == 1 && gfx_theme() == 1);
    stub_force_input(KEY_LEFT, 0, 0);  assert(!title_update(&m) && m.theme_choice == 0 && gfx_theme() == 0);
    stub_force_input(KEY_LEFT, 0, 0);  assert(!title_update(&m) && m.theme_choice == TITLE_SHUFFLE);
    stub_force_input(KEY_DOWN, 0, 0);  assert(!title_update(&m) && m.item == TITLE_ITEM_BLIND);
    stub_force_input(KEY_A, 0, 0);     assert(!title_update(&m) && m.blind_pass == 1);
    stub_force_input(KEY_TOUCH, 100, TITLE_ROW_BLIND * 8 + 2);
    assert(!title_update(&m) && m.blind_pass == 0);
    stub_force_input(KEY_TOUCH, 200, TITLE_ROW_THEME * 8 + 10);   /* right half: next */
    assert(!title_update(&m) && m.item == TITLE_ITEM_THEME && m.theme_choice == 0);
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    assert(m.item == TITLE_ITEM_CALLS && m.call_time == TITLE_CALL_TIME_DEFAULT && title_call_frames(&m) == 300);
    draw_menu(&m, "call time");
    assert(bottom_row_has(TITLE_ROW_CALLS, "Call time: 5 sec"));
    stub_force_input(KEY_A, 0, 0); title_update(&m);                 /* 5 s -> 8 s */
    assert(title_call_frames(&m) == 480);
    stub_force_input(KEY_RIGHT, 0, 0); title_update(&m);             /* 12 s */
    assert(title_call_frames(&m) == 720);
    stub_force_input(KEY_RIGHT, 0, 0); title_update(&m);             /* wait for me */
    assert(m.call_time == TITLE_CALL_TIME_COUNT - 1 && title_call_frames(&m) == 0);
    draw_menu(&m, "call time wait");
    assert(bottom_row_has(TITLE_ROW_CALLS, "Wait for me"));
    stub_force_input(KEY_RIGHT, 0, 0); title_update(&m);             /* wraps to 3 s */
    assert(m.call_time == 0 && title_call_frames(&m) == 180);
    stub_force_input(KEY_TOUCH, 200, TITLE_ROW_CALLS * 8 + 2); title_update(&m);   /* right half: longer */
    assert(m.call_time == 1);
    stub_force_input(KEY_TOUCH, 20, TITLE_ROW_CALLS * 8 + 2); title_update(&m);    /* left half: shorter */
    assert(m.call_time == 0);
    m.call_time = TITLE_CALL_TIME_DEFAULT;
    /* Music: on by default; A, L/R and a tap switch it; the song follows the theme. */
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    assert(m.item == TITLE_ITEM_MUSIC && m.music == 1);
    stub_force_input(KEY_A, 0, 0); title_update(&m);     assert(m.music == 0);
    draw_menu(&m, "music off");
    stub_force_input(KEY_RIGHT, 0, 0); title_update(&m); assert(m.music == 1);
    stub_force_input(KEY_TOUCH, 100, TITLE_ROW_MUSIC * 8 + 2); title_update(&m); assert(m.music == 0);
    stub_force_input(KEY_TOUCH, 100, TITLE_ROW_MUSIC * 8 + 2); title_update(&m); assert(m.music == 1);
    for (c = 0; c <= TITLE_SHUFFLE; ++c) {
        m.theme_choice = c;
        assert(title_song(&m) == (c == TITLE_SHUFFLE ? MUSIC_SONG_PARLOR : gfx_theme_scene(c)));
        draw_menu(&m, "music row");
        assert(bottom_row_has(TITLE_ROW_MUSIC, "Music: ON") && bottom_row_has(TITLE_ROW_MUSIC, music_song_name(title_song(&m))));
    }
    /* RECORD: opens its own screens (no record -> still fine to draw). */
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    assert(m.item == TITLE_ITEM_RECORD);
    draw_menu(&m, "menu with record line");
    assert(bottom_row_has(TITLE_ROW_RECORD, "RECORD"));
    stub_force_input(KEY_A, 0, 0); assert(!title_update(&m) && m.screen == TITLE_SCREEN_RECORD);
    draw_menu(&m, "record screen without a record");
    stub_force_input(KEY_B, 0, 0); assert(!title_update(&m) && m.screen == TITLE_SCREEN_MENU);
    {
        static Record rec;
        int k, line, res, pts;
        record_init(&rec);
        m.record = &rec;
        draw_menu(&m, "record screen empty");
        for (k = 0; k < 40; ++k)                     /* wins on many different lines */
            record_add_hand(&rec, k % 3 ? RECORD_RESULT_SELF : RECORD_RESULT_DISCARD, (k * 7) % CARD_LINE_COUNT, 25 + (k % 4) * 5);
        record_add_hand(&rec, RECORD_RESULT_LOST, -1, 0);
        record_add_hand(&rec, RECORD_RESULT_WALL, -1, 0);
        for (rec.storage = RECORD_STORAGE_NONE; rec.storage <= RECORD_STORAGE_OFF; ++rec.storage) {
            stub_force_input(KEY_TOUCH, 100, TITLE_ROW_RECORD * 8 + 2); title_update(&m);   /* a tap opens it */
            assert(m.screen == TITLE_SCREEN_RECORD && m.record_view == 0);
            draw_menu(&m, "record: hands won");
            stub_force_input(KEY_B, 0, 0); title_update(&m);
        }
        stub_force_input(KEY_A, 0, 0); title_update(&m);
        assert(m.screen == TITLE_SCREEN_RECORD && title_record_list_count(&m) > TITLE_RECORD_LINES);
        assert(!rec.saving);                                   /* OFF unless the player turns it on */
        stub_force_input(KEY_START, 0, 0); title_update(&m);   /* START: saving ON (the stub has a card) */
        assert(rec.saving); draw_menu(&m, "record: saving on");
        stub_force_input(KEY_START, 0, 0); title_update(&m);
        assert(!rec.saving && rec.hands == 42);
        for (k = 0; k < 40; ++k) { stub_force_input(KEY_DOWN, 0, 0); title_update(&m); draw_menu(&m, "record: scroll"); }
        assert(m.record_scroll == title_record_list_count(&m) - TITLE_RECORD_LINES);
        stub_force_input(KEY_UP, 0, 0); title_update(&m); assert(m.record_scroll == title_record_list_count(&m) - TITLE_RECORD_LINES - 1);
        stub_force_input(KEY_R, 0, 0); title_update(&m);               /* recent results */
        assert(m.record_view == 1 && m.record_scroll == 0 && title_record_list_count(&m) == RECORD_HISTORY);
        for (k = 0; k < 30; ++k) { stub_force_input(KEY_DOWN, 0, 0); title_update(&m); draw_menu(&m, "record: recent"); }
        assert(record_recent(&rec, 0, &res, &line, &pts) && res == RECORD_RESULT_WALL);
        /* SELECT twice erases; anything else in between cancels. */
        stub_force_input(KEY_SELECT, 0, 0); title_update(&m); assert(m.record_armed);
        draw_menu(&m, "record: erase armed");
        stub_force_input(KEY_UP, 0, 0); title_update(&m); assert(!m.record_armed && rec.hands == 42);
        stub_force_input(KEY_SELECT, 0, 0); title_update(&m);
        stub_force_input(KEY_SELECT, 0, 0); title_update(&m);
        assert(rec.hands == 0 && rec.wins == 0 && !m.record_armed);
        draw_menu(&m, "record: erased");
        stub_force_input(KEY_B, 0, 0); title_update(&m);
        m.record = NULL;
    }
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    m.theme_choice = TITLE_SHUFFLE;
    assert(m.item == TITLE_ITEM_START);
    /* START GAME -> how many players -> each person picks an icon. */
    stub_force_input(KEY_A, 0, 0);     assert(!title_update(&m) && m.screen == TITLE_SCREEN_PLAYERS);
    draw_menu(&m, "players screen");
    stub_force_input(KEY_B, 0, 0);     assert(!title_update(&m) && m.screen == TITLE_SCREEN_MENU);
    stub_force_input(KEY_TOUCH, 60, TITLE_ROW_START * 8 + 3);
    assert(!title_update(&m) && m.screen == TITLE_SCREEN_PLAYERS);
    stub_force_input(KEY_TOUCH, 60, (TITLE_PLAYERS_ROW0 + 2 * 3) * 8 + 3);   /* 3 players */
    assert(!title_update(&m) && m.players == 3 && m.screen == TITLE_SCREEN_ICONS && m.picking == 0);
    draw_menu(&m, "icon picker P1");
    stub_force_input(KEY_RIGHT, 0, 0); title_update(&m);
    assert(m.icon_cursor == 1);
    stub_force_input(KEY_A, 0, 0);     assert(!title_update(&m) && m.icons[0] == 1 && m.picking == 1);
    draw_menu(&m, "icon picker P2");
    assert(m.icon_cursor != 1 && title_icon_taken(&m, 1, 1) == 1);   /* P1's icon is taken */
    /* tap icon 9 (Panda) for player 2 */
    stub_force_input(KEY_TOUCH, TITLE_ICON_COL(9) * 8 + 6, TITLE_ICON_ROW1 * 8 + 8);
    assert(!title_update(&m) && m.icons[1] == 9 && m.picking == 2);
    stub_force_input(KEY_TOUCH, TITLE_ICON_COL(1) * 8 + 6, TITLE_ICON_ROW0 * 8 + 8);  /* taken: ignored */
    assert(!title_update(&m) && m.picking == 2);
    stub_force_input(KEY_DOWN, 0, 0); title_update(&m);
    stub_force_input(KEY_START, 0, 0); assert(title_update(&m) == 1);
    assert(m.icons[2] != 1 && m.icons[2] != 9 && m.screen == TITLE_SCREEN_MENU);
    /* A chosen theme is kept every hand; Shuffle never repeats the theme showing
       and reaches every other theme. */
    m.theme_choice = 4;
    assert(title_theme_for_hand(&m, 12345u) == 4);
    m.theme_choice = TITLE_SHUFFLE;
    gfx_set_theme(0);
    for (r = 0; r < 500; ++r) {
        int t = title_theme_for_hand(&m, r * 2654435761u);
        assert(t >= 0 && t < GFX_THEME_COUNT && t != 0);
        seen[t] = 1;
    }
    for (c = 1; c < GFX_THEME_COUNT; ++c) assert(seen[c]);
    gfx_set_theme(0);
    puts("PASS: title screen and menu fit the screens in every theme; keys and touch choose,"
         " change themes live, Shuffle varies, blind pass toggles (off by default), Music toggles (on by default)"
         " and names the theme's song.");
}

/* Deluxe themes (Sakura Sunset, Sky Hopper, Meadow Route, Forest Quest):
   each one's painted scene is loaded into the back layers when it is chosen,
   with the table, title, plain and dimmed views; other themes keep felt. */
static void check_scene_cells(int scene) {
    const TileArtScene *sc = &tileart_scene[scene];
    int screen, i;
    for (screen = 0; screen < 2; ++screen) {
        const u16 *vram = gfx_debug_back_cells((GfxScreen)screen) + TILEART_SCENE_CELL_BASE * 16;
        const u16 *want = (const u16 *)sc->cells[screen];
        assert(sc->cell_count[screen] > 0 && sc->cell_count[screen] <= TILEART_SCENE_MAX_CELLS);
        for (i = 0; i < sc->cell_count[screen] * 16; ++i) assert(vram[i] == want[i]);
        for (i = 0; i < TILEART_BG_LEAD_CELLS * 16; ++i)      /* felt cells stay put */
            assert(gfx_debug_back_cells((GfxScreen)screen)[i] == ((const u16 *)tileart_bg_lead)[i]);
    }
}

static void test_deluxe(void) {
    static const char *const names[TILEART_SCENE_COUNT] = {"Sakura Sunset", "Sky Hopper", "Meadow Route", "Forest Quest",
                                                       "Espresso Cappuccino", "Matcha"};
    int t, i, deluxe_seen = 0, seen[TILEART_SCENE_COUNT] = {0};
    gfx_scene_view(GFX_SCENE_GAME);
    for (t = 0; t < GFX_THEME_COUNT; ++t) {
        const u16 *top, *bottom;
        int scene = gfx_theme_scene(t) - 1;
        gfx_set_theme(t);
        top = gfx_debug_back_map(GFX_TOP); bottom = gfx_debug_back_map(GFX_BOTTOM);
        assert(top && bottom);
        assert(gfx_theme_is_deluxe() == (scene >= 0));
        if (scene >= 0) {
            const TileArtScene *sc = &tileart_scene[scene];
            assert(scene < TILEART_SCENE_COUNT && strcmp(gfx_theme_name(t), names[scene]) == 0);
            seen[scene] = 1; ++deluxe_seen;
            check_scene_cells(scene);
            for (i = 0; i < 32 * 24; ++i) {
                int v;
                assert(top[i] == sc->top_map[TILEART_SCENE_MAP_GAME][i] && bottom[i] == sc->bottom_map[i]);
                for (v = 0; v < 3; ++v) {
                    int cell = sc->top_map[v][i] & 0x3FF, bank = sc->top_map[v][i] >> 12;
                    assert(cell >= TILEART_SCENE_CELL_BASE && cell < TILEART_SCENE_CELL_BASE + sc->cell_count[0]);
                    assert(bank >= TILEART_SCENE_BANK_FIRST && bank < TILEART_SCENE_BANK_FIRST + TILEART_SCENE_BANK_COUNT);
                }
                assert((bottom[i] & 0x3FF) >= TILEART_SCENE_CELL_BASE &&
                       (bottom[i] & 0x3FF) < TILEART_SCENE_CELL_BASE + sc->cell_count[1]);
                assert((bottom[i] >> 12) >= TILEART_SCENE_BANK_FIRST && (bottom[i] >> 12) < 15);
            }
            for (i = 32 * 24; i < 32 * 32; ++i) assert(top[i] == 0 && bottom[i] == 0);
            gfx_scene_view(GFX_SCENE_TITLE);
            assert(memcmp(top, sc->top_map[TILEART_SCENE_MAP_TITLE], 32 * 24 * 2) == 0);
            assert(BG_PALETTE[TILEART_SCENE_BANK_FIRST * 16 + 1] == sc->palette[0][0]);
            gfx_scene_view(GFX_SCENE_DIM);
            assert(memcmp(top, sc->top_map[TILEART_SCENE_MAP_PLAIN], 32 * 24 * 2) == 0);
            for (i = 0; i < TILEART_SCENE_BANK_COUNT * 14; ++i) {
                assert(BG_PALETTE[(TILEART_SCENE_BANK_FIRST + i / 14) * 16 + 1 + i % 14] == gfx_dim_colour(sc->palette[0][i]));
                assert(BG_PALETTE_SUB[(TILEART_SCENE_BANK_FIRST + i / 14) * 16 + 1 + i % 14] == sc->palette[1][i]);
            }
            gfx_scene_view(GFX_SCENE_GAME);
            assert(BG_PALETTE[TILEART_SCENE_BANK_FIRST * 16 + 1] == sc->palette[0][0]);
        } else {
            for (i = 0; i < 32 * 32; ++i) {
                assert((top[i] & 0x3FF) == 1 + tileart_theme_felt[t][0] && (top[i] >> 12) == 4);
                assert((bottom[i] & 0x3FF) == 1 + tileart_theme_felt[t][1] && (bottom[i] >> 12) == 5);
            }
        }
    }
    assert(deluxe_seen == TILEART_SCENE_COUNT);
    for (i = 0; i < TILEART_SCENE_COUNT; ++i) assert(seen[i]);
    /* Switching straight from one deluxe theme to another reloads the cells. */
    for (t = GFX_THEME_COUNT - 1; t >= 0; --t)
        if (gfx_theme_scene(t)) { gfx_set_theme(t); check_scene_cells(gfx_theme_scene(t) - 1); }
    assert(gfx_dim_colour(0x7FFF) < 0x7FFF && gfx_dim_colour(0) == 0);
    for (i = 0; i < 14; ++i) {
        assert(BG_PALETTE[1 + i] == tileart_icon_palette[0][i] && BG_PALETTE_SUB[6 * 16 + 1 + i] == tileart_icon_palette[1][i]);
        assert(BG_PALETTE[15 * 16 + 1 + i] == tileart_icon_palette[2][i]);
    }
    gfx_set_theme(0);
    printf("PASS: %d deluxe themes load their own scene cells and maps for the table, title, plain and dimmed views"
           " (top-screen cells:", TILEART_SCENE_COUNT);
    for (i = 0; i < TILEART_SCENE_COUNT; ++i) printf(" %s %d%s", names[i], tileart_scene[i].cell_count[0], i + 1 < TILEART_SCENE_COUNT ? "," : "");
    puts("); felt themes keep their felt.");
}

/* Every hand of the card fits its strip, and each character uses the cell for
   its printed colour. */
static void test_card_strips(void) {
    static const char chars[] = TILEART_CARD_CHARS;
    int i, k, ab = 0;
    for (i = 0; i < card_line_count(); ++i) {
        const CardLine *e = card_line_get(i);
        const u16 *map = gfx_debug_map(GFX_TOP);
        int len = (int)strlen(e->notation);
        assert((int)strlen(e->colors) == len && e->row < 55 && e->rule[0]);
        if (e->label[strlen(e->label) - 1] == 'a') {          /* an -or- row: a then b */
            const CardLine *b = card_line_get(i + 1);
            assert(b && b->row == e->row && b->label[strlen(b->label) - 1] == 'b');
            ++ab;
        }
        gfx_begin();
        assert(gfx_card_strip(3, 2, 24, e->notation, e->colors, 0) == len + 2);
        assert((map[2 * 32 + 3] & 0x3FF) == TILEART_CARD_CAP_L);
        assert((map[2 * 32 + 4 + len] & 0x3FF) == TILEART_CARD_CAP_R);
        for (k = 0; k < len; ++k) {
            int cell = map[2 * 32 + 4 + k] & 0x3FF;
            if (e->notation[k] == ' ') { assert(cell == TILEART_CARD_BLANK); continue; }
            assert(e->colors[k] >= '0' && e->colors[k] <= '3');
            assert(cell == TILEART_SMALL_CARD_BASE + (e->colors[k] - '0') * TILEART_CARD_CHAR_COUNT +
                           (int)(strchr(chars, e->notation[k]) - chars));
        }
        gfx_end();
    }
    /* Line 5 is printed "222 444 6666 8888 -or- 222 444 6666 8888": 5a one suit, 5b two. */
    assert(strcmp(card_line_get(4)->label, "5a") == 0 && strcmp(card_line_get(4)->rule, "Any 1 suit") == 0);
    assert(strcmp(card_line_get(5)->label, "5b") == 0 && strcmp(card_line_get(5)->rule, "Any 2 suits") == 0);
    assert(strcmp(card_line_get(4)->colors, "111 111 1111 1111") == 0);
    assert(strcmp(card_line_get(5)->colors, "111 111 2222 2222") == 0);
    printf("PASS: the card's %d printed lines (%d rows with -or- shown as a/b) fit their strips; every "
           "character is in its printed suit colour.\n", card_line_count(), ab);
}

/* Touch buttons press their keys; the stylus drags a tile to a new place. */
static void test_touch(void) {
    static GameState g;
    u32 key = 0;
    Tile first, moved_to;
    int x0, y0, x3;
    memset(&g, 0, sizeof g);
    game_new_hand(&g, 0x51u);
    g.phase = PHASE_PLAYER_DISCARD; g.current_player = 1;
    render_game(&g);
    assert(render_button_count() == 5);
    assert(gfx_sprite_count() > 0);
    /* The first button is "A: discard" on row BUTTON_ROW0. */
    assert(render_button_at(128 - 70, BUTTON_ROW0 * 8 + 3, &key) || render_button_at(100, BUTTON_ROW0 * 8 + 3, &key));
    assert(key == KEY_A || key == KEY_Y);
    assert(!render_button_at(128, 60, &key));                   /* the rack is not a button */
    /* Drag tile 0 to slot 3: down on it, move while held, lift off. */
    first = g.rack[0];
    x0 = RACK_TILE_COL0 * 8 + 16; y0 = RACK_TILE_ROW0 * 8 + 24; x3 = x0 + 3 * RACK_TILE_W * 8;
    stub_force_input2(KEY_TOUCH, KEY_TOUCH, x0, y0); input_update(&g);
    stub_force_input2(0, KEY_TOUCH, x0 + 40, y0);    input_update(&g);
    stub_force_input2(0, KEY_TOUCH, x3, y0);         input_update(&g);
    assert(g.drag_from == 0 && g.drag_to == 3);
    render_game(&g);
    stub_check_layers("dragging");
    stub_force_input2(0, 0, 0, 0);                   input_update(&g);
    moved_to = g.rack[3];
    assert(g.drag_from == 0xFF && moved_to.suit == first.suit && moved_to.value == first.value);
    /* A quick tap selects without moving. */
    stub_force_input2(KEY_TOUCH, KEY_TOUCH, x0 + 2 * RACK_TILE_W * 8, y0); input_update(&g);
    stub_force_input2(0, 0, 0, 0);                                          input_update(&g);
    assert(g.selected == 2);
    /* Touching the "A: discard" button discards. */
    render_game(&g);
    {
        int i, before = g.discard_count, found = 0;
        for (i = 0; i < 256 && !found; i += 4) {
            u32 k;
            if (render_button_at(i, BUTTON_ROW0 * 8 + 3, &k) && k == KEY_A) {
                stub_force_input2(KEY_TOUCH, KEY_TOUCH, i, BUTTON_ROW0 * 8 + 3); input_update(&g);
                found = 1;
            }
        }
        assert(found && g.discard_count == before + 1);
    }
    puts("PASS: touch buttons press their keys (A: discard discards); the stylus drags a tile to a "
         "new place in the rack; a tap still selects.");
}

/* v30: with the card open the rack can still be rearranged (stylus drag, START). */
static void test_card_rearrange(void) {
    static GameState g;
    int x0, y0, x3, i, sorted;
    Tile first;
    memset(&g, 0, sizeof g);
    game_new_hand(&g, 0x2Fu);
    /* In the Charleston: the card opens, a drag moves a tile, a tap does not pick a pass tile. */
    assert(g.phase == PHASE_CHARLESTON_RIGHT);
    game_open_typed_card(&g);
    render_game(&g);
    stub_check_layers("card with rack");
    assert(render_button_count() == 8);              /* UP DOWN A  L R START  SELECT B */
    {
        u32 k = 0; int found = 0, bx;
        render_game(&g);
        for (bx = 0; bx < 256 && !found; bx += 2)
            if (render_button_at(bx, (BUTTON_ROW0 + 2) * 8 + 3, &k) && k == KEY_START) found = 1;
        assert(found);
    }
    first = g.rack[0];
    x0 = RACK_TILE_COL0 * 8 + 16; y0 = RACK_TILE_ROW0 * 8 + 24; x3 = x0 + 3 * RACK_TILE_W * 8;
    stub_force_input2(KEY_TOUCH, KEY_TOUCH, x0, y0); input_update(&g);
    stub_force_input2(0, KEY_TOUCH, x0 + 40, y0);    input_update(&g);
    stub_force_input2(0, KEY_TOUCH, x3, y0);         input_update(&g);
    assert(g.view_mode == VIEW_TYPED_CARD && g.drag_from == 0 && g.drag_to == 3);
    render_game(&g);
    stub_check_layers("card with a dragged tile");
    stub_force_input2(0, 0, 0, 0);                   input_update(&g);
    assert(g.rack[3].suit == first.suit && g.rack[3].value == first.value && g.view_mode == VIEW_TYPED_CARD);
    stub_force_input2(KEY_TOUCH, KEY_TOUCH, x0 + 2 * RACK_TILE_W * 8, y0); input_update(&g);
    stub_force_input2(0, 0, 0, 0);                                          input_update(&g);
    assert(g.selected == 2 && g.pass_selected_count == 0);     /* a tap only moves the cursor here */
    /* START sorts (the deal arrives sorted, so shuffle two tiles first). */
    { Tile t = g.rack[0]; g.rack[0] = g.rack[12]; g.rack[12] = t; }
    stub_force_input(KEY_START, 0, 0); input_update(&g);
    sorted = 1;
    for (i = 1; i < g.rack_count; ++i)
        if (g.rack[i - 1].suit > g.rack[i].suit) sorted = 0;
    assert(sorted && g.view_mode == VIEW_TYPED_CARD);
    /* The sort button on the touch screen does the same. */
    { Tile t = g.rack[0]; g.rack[0] = g.rack[12]; g.rack[12] = t; }
    render_game(&g);
    {
        u32 k = 0; int bx;
        for (bx = 0; bx < 256; bx += 2)
            if (render_button_at(bx, (BUTTON_ROW0 + 2) * 8 + 3, &k) && k == KEY_START) break;
        assert(bx < 256);
        stub_force_input2(KEY_TOUCH, KEY_TOUCH, bx, (BUTTON_ROW0 + 2) * 8 + 3); input_update(&g);
        stub_force_input2(0, 0, 0, 0); input_update(&g);
    }
    for (i = 1, sorted = 1; i < g.rack_count; ++i)
        if (g.rack[i - 1].suit > g.rack[i].suit) sorted = 0;
    assert(sorted);
    puts("PASS: with the card open, the stylus drags rack tiles, taps only move the cursor, and START / the sort button sorts.");
}

/* The card: one section at a time; L/R change section, Up/Down stay inside it. */
static void test_card_sections(void) {
    static GameState g;
    int k, seen = 0;
    memset(&g, 0, sizeof g);
    game_new_hand(&g, 0x3u);
    game_open_typed_card(&g);
    g.typed_card_index = 0;
    for (k = 0; k < card_category_count(); ++k) {
        int first = card_category_first_line(k), n = card_category_line_count(k), i;
        assert(g.typed_card_index == first && card_line_get(first)->category == k);
        draw(&g, "card section");
        for (i = 0; i < n + 3; ++i) { game_typed_card_move(&g, 1); draw(&g, "card section scrolled"); }
        assert(g.typed_card_index == first + n - 1);              /* stops at the section's end */
        game_typed_card_move(&g, -100);
        assert(g.typed_card_index == first);
        seen += n;
        game_typed_card_category(&g, 1);
    }
    assert(seen == card_line_count() && g.typed_card_index == 0);   /* wrapped to 2026 */
    game_typed_card_category(&g, -1);
    assert(card_line_get(g.typed_card_index)->category == card_category_count() - 1);
    puts("PASS: the card shows one section at a time (9 sections); L/R move between them, Up/Down "
         "and scrolling stay inside a section.");
}

int main(void) {
    GameState g = {0};
    int phase, i, seat;
    render_init();
    test_themes();
    test_menu();
    test_deluxe();
    test_card_strips();
    test_touch();
    test_card_rearrange();
    test_card_sections();
    game_new_hand(&g, 0x1234u);
    /* Worst cases for the table: 99 discards, every seat with 4 exposures. */
    for (i = 0; i < 99; ++i) { g.discards[i] = (Tile){SUIT_WIND, WIND_NORTH}; g.discard_owner[i] = 3; }
    g.discard_count = 99;
    g.hand_number = 255;
    give_exposures(&g);
    memset(g.status, 'W', sizeof g.status - 1); g.status[sizeof g.status - 1] = '\0';
    for (i = 5; i < (int)sizeof g.status - 1; i += 6) g.status[i] = ' ';
    memset(g.winning_notation, '8', sizeof g.winning_notation - 1);
    g.winning_notation[sizeof g.winning_notation - 1] = '\0';
    g.winning_points = 75;

    for (phase = PHASE_CHARLESTON_RIGHT; phase <= PHASE_HAND_WON; ++phase) {
        for (seat = 0; seat < PLAYER_COUNT; ++seat) {
            g.phase = (u8)phase;
            g.ai_next_seat = (u8)seat; g.current_player = (u8)seat; g.winner_seat = (u8)seat;
            g.pending_discard = (Tile){SUIT_DRAGON, DRAGON_RED}; g.pending_discard_owner = (u8)seat;
            g.exchange_seat = (u8)seat; g.exchange_exposure = 7; g.exchange_joker_position = 5;
            for (i = 0; i < 4; ++i) {
                g.claim_group_size = (u8)(3 + i);
                g.claim_is_mahjongg = (u8)(i & 1);
                g.blind_config = (u8)(i & 1); g.blind_count = (u8)i;
                g.courtesy_count = (u8)i; g.second_charleston = (u8)(i & 1);
                g.exchange_mode = (u8)(i & 1);
                g.view_mode = VIEW_RACK;     draw(&g, "rack");
                g.view_mode = VIEW_ANALYSIS; draw(&g, "hand check");
            }
        }
    }
    g.phase = PHASE_PLAYER_DISCARD; g.view_mode = VIEW_TYPED_CARD;
    for (i = 0; i < card_line_count(); ++i) {
        g.typed_card_index = (u8)i;
        g.starred[1][0] = (u8)(i + 1);
        g.typed_card_detail = 0; draw(&g, "card list");
        g.typed_card_detail = 1; draw(&g, "card detail");
    }
    /* Three starred lines on the table screen, including the longest. */
    g.view_mode = VIEW_RACK; g.phase = PHASE_AI_TURN; g.typed_card_detail = 0;
    for (i = 0; i < card_line_count(); ++i) {
        g.starred[1][0] = (u8)(i + 1); g.starred[1][1] = (u8)((i + 7) % card_line_count() + 1);
        g.starred[1][2] = (u8)((i + 30) % card_line_count() + 1);
        draw(&g, "starred lines");
        assert(gfx_debug_map(GFX_TOP)[TOP_STAR_ROW * 32] == (TILEART_MISC_STAR | (GFX_PAL_NORMAL << 12)));
    }
    memset(g.starred, 0, sizeof g.starred);
    /* Joker swap: every exposure/Joker position highlighted in turn. */
    g.view_mode = VIEW_RACK; g.phase = PHASE_PLAYER_DISCARD; g.exchange_mode = 1;
    for (seat = 0; seat < PLAYER_COUNT; ++seat)
        for (i = 0; i < 4; ++i) {
            g.exchange_seat = (u8)seat; g.exchange_exposure = (u8)i; g.exchange_joker_position = 0;
            draw(&g, "joker swap highlight");
        }
    /* Racks of every size, with tiles chosen and the cursor everywhere. */
    g.exchange_mode = 0; g.phase = PHASE_CHARLESTON_RIGHT;
    for (i = 0; i <= RACK_SIZE; ++i) {
        g.rack_count = (u8)i; g.selected = i ? i - 1 : 0;
        g.pass_selected_count = i >= 2 ? 2 : 0; g.pass_selected[0] = 0; g.pass_selected[1] = 1;
        draw(&g, "rack sizes");
    }
    /* Pass and play: every seat as the viewer, with the handoff screen. */
    {
        static GameState pp;
        int v, phase2;
        memset(&pp, 0, sizeof pp);
        pp.human_mask = 0x0F;
        for (v = 0; v < 4; ++v) { pp.player_number[(v + 1) % 4] = (u8)(v + 1); pp.player_icon[v] = (u8)(v * 3); }
        game_new_hand(&pp, 0x77u);
        draw(&pp, "handoff");
        assert(render_button_count() == 1);
        /* The call window: one button per other person, plus "no calls". */
        pp.handoff = 0; pp.discards[0] = (Tile){SUIT_DOTS, 5}; pp.discard_count = 1;
        pp.claim_owner = 1; pp.call_window = GAME_CALL_FRAMES_DEFAULT; pp.callers = 0;
        draw(&pp, "call window");
        assert(render_button_count() == 4);
        {
            int bx; u32 key = 0, found = 0;
            for (bx = 0; bx < 256 && !found; bx += 4)
                if (render_button_at(bx, BUTTON_ROW0 * 8 + 3, &key) && key == GAME_CALL_KEY(3)) found = 1;
            assert(found);
            stub_force_input2(KEY_TOUCH, KEY_TOUCH, bx - 4, BUTTON_ROW0 * 8 + 3); input_update(&pp);
            assert(pp.callers == (1u << 3) && pp.call_window == GAME_CALL_AFTER_TAP);
            draw(&pp, "call window with a caller");
        }
        pp.call_window = 0; pp.callers = 0; pp.discard_count = 0;
        for (v = 0; v < 4; ++v)
            for (phase2 = PHASE_CHARLESTON_RIGHT; phase2 <= PHASE_HAND_WON; ++phase2) {
                pp.viewer = (u8)v; pp.handoff = 0; pp.phase = (u8)phase2; pp.current_player = (u8)v;
                draw(&pp, "pass and play viewer");
            }
    }
    /* Key screens in every theme (scenes in the deluxe one). */
    for (i = 0; i < GFX_THEME_COUNT; ++i) {
        TitleMenu m;
        gfx_set_theme(i);
        title_init(&m); m.theme_choice = i; draw_menu(&m, "title in theme");
        g.view_mode = VIEW_RACK; g.phase = PHASE_AI_TURN; draw(&g, "table in theme");
        g.view_mode = VIEW_TYPED_CARD; g.typed_card_detail = 0; draw(&g, "card list in theme");
        g.typed_card_detail = 1; draw(&g, "card detail in theme");
    }
    gfx_set_theme(0);
    assert(render_buttons_dropped() == 0);         /* every touch button fits its row */
    puts("PASS: every screen (all phases, seats, claims, Joker swap, wins, 72 card lines, starred lines, pass-and-play viewers and handoff) fits 32 columns;"
         " text never covers a tile.");
    return 0;
}
