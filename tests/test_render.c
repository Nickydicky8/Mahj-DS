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
    puts("PASS: all 10 themes set tile colours, text colour and backdrops on both screens"
         " (Midnight Brass is theme 0).");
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

int main(void) {
    GameState g = {0};
    int phase, i, seat;
    render_init();
    test_themes();
    test_menu();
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
    puts("PASS: every screen (all phases, seats, claims, Joker swap, wins, 55 card entries) fits 32 columns;"
         " text never covers a tile.");
    return 0;
}
