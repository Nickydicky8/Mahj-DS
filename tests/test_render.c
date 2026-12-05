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

void stub_check_layers(const char *what);
void stub_force_input(u32 keys, int x, int y);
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
    assert(m.item == TITLE_ITEM_START);
    stub_force_input(KEY_A, 0, 0);     assert(title_update(&m) == 1);
    stub_force_input(KEY_START, 0, 0); assert(title_update(&m) == 1);
    stub_force_input(KEY_TOUCH, 60, TITLE_ROW_START * 8 + 3); assert(title_update(&m) == 1);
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
         " change themes live, Shuffle varies, blind pass toggles (off by default).");
}

/* Sakura Sunset: painted scenes on the back layers, dimmed behind the card;
   every other theme keeps its felt pattern. */
static void test_deluxe(void) {
    int t, i, deluxe = GFX_THEME_COUNT - 1;
    gfx_scene_view(GFX_SCENE_GAME);
    for (t = 0; t < GFX_THEME_COUNT; ++t) {
        const u16 *top, *bottom;
        gfx_set_theme(t);
        top = gfx_debug_back_map(GFX_TOP); bottom = gfx_debug_back_map(GFX_BOTTOM);
        assert(top && bottom);
        for (i = 0; i < 32 * 24; ++i) {
            if (t == deluxe) {
                assert(top[i] == tileart_scene_top_game[i] && bottom[i] == tileart_scene_bottom[i]);
                assert((top[i] & 0x3FF) < TILEART_BG_TOP_CELLS && (bottom[i] & 0x3FF) < TILEART_BG_BOTTOM_CELLS);
                assert((top[i] >> 12) >= TILEART_SCENE_BANK_FIRST && (top[i] >> 12) < 15);
            } else {
                assert((top[i] & 0x3FF) == 1 + tileart_theme_felt[t][0] && (top[i] >> 12) == 4);
                assert((bottom[i] & 0x3FF) == 1 + tileart_theme_felt[t][1] && (bottom[i] >> 12) == 5);
            }
        }
    }
    assert(gfx_theme_is_deluxe() && strcmp(gfx_theme_name(deluxe), "Sakura Sunset") == 0);
    gfx_scene_view(GFX_SCENE_DIM);
    for (i = 0; i < TILEART_SCENE_BANK_COUNT * 14; ++i)
        assert(BG_PALETTE[(TILEART_SCENE_BANK_FIRST + i / 14) * 16 + 1 + i % 14] ==
               gfx_dim_colour(tileart_scene_top_palette[i]));
    assert(gfx_debug_back_map(GFX_TOP)[0] == tileart_scene_top_plain[0]);
    assert(gfx_dim_colour(0x7FFF) < 0x7FFF && gfx_dim_colour(0) == 0);
    gfx_scene_view(GFX_SCENE_GAME);
    assert(BG_PALETTE[TILEART_SCENE_BANK_FIRST * 16 + 1] == tileart_scene_top_palette[0]);
    for (i = 0; i < 14; ++i) assert(BG_PALETTE[TILEART_PORTRAIT_BANK * 16 + 1 + i] == tileart_portrait_palette[i]);
    gfx_set_theme(0);
    puts("PASS: Sakura Sunset (deluxe) paints both screens' scenes in banks 7-14, dims the top"
         " scene for the card, and loads portrait colours; other themes keep their felt.");
}

/* Every hand of the card fits its strip, and each character uses the cell for
   its printed colour. */
static void test_card_strips(void) {
    static const char chars[] = TILEART_CARD_CHARS;
    int i, k;
    for (i = 0; i < card_catalog_count(); ++i) {
        const CardCatalogEntry *e = card_catalog_get(i);
        const u16 *map = gfx_debug_map(GFX_TOP);
        int len = (int)strlen(e->notation);
        assert((int)strlen(e->notation_colors) == len);
        if (e->alternative_colors) assert(strlen(e->alternative_colors) == strlen(e->alternative));
        gfx_begin();
        assert(gfx_card_strip(3, 2, 24, e->notation, e->notation_colors, 0) == len + 2);
        assert((map[2 * 32 + 3] & 0x3FF) == TILEART_CARD_CAP_L);
        assert((map[2 * 32 + 4 + len] & 0x3FF) == TILEART_CARD_CAP_R);
        for (k = 0; k < len; ++k) {
            int cell = map[2 * 32 + 4 + k] & 0x3FF;
            if (e->notation[k] == ' ') { assert(cell == TILEART_CARD_BLANK); continue; }
            assert(e->notation_colors[k] >= '0' && e->notation_colors[k] <= '3');
            assert(cell == TILEART_SMALL_CARD_BASE + (e->notation_colors[k] - '0') * TILEART_CARD_CHAR_COUNT +
                           (int)(strchr(chars, e->notation[k]) - chars));
        }
        gfx_end();
    }
    puts("PASS: all 55 card hands fit their strips; every character is drawn in its printed suit colour.");
}

int main(void) {
    GameState g = {0};
    int phase, i, seat;
    render_init();
    test_themes();
    test_menu();
    test_deluxe();
    test_card_strips();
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
    for (i = 0; i < card_catalog_count(); ++i) {
        g.typed_card_index = (u8)i;
        g.typed_card_detail = 0; draw(&g, "card list");
        g.typed_card_detail = 1; draw(&g, "card detail");
    }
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
    /* Key screens in every theme (portraits and scenes in the deluxe one). */
    for (i = 0; i < GFX_THEME_COUNT; ++i) {
        TitleMenu m;
        gfx_set_theme(i);
        title_init(&m); m.theme_choice = i; draw_menu(&m, "title in theme");
        g.view_mode = VIEW_RACK; g.phase = PHASE_AI_TURN; draw(&g, "table in theme");
        g.view_mode = VIEW_TYPED_CARD; g.typed_card_detail = 0; draw(&g, "card list in theme");
        g.typed_card_detail = 1; draw(&g, "card detail in theme");
    }
    gfx_set_theme(0);
    puts("PASS: every screen (all phases, seats, claims, Joker swap, wins, 55 card entries) fits 32 columns;"
         " text never covers a tile.");
    return 0;
}
