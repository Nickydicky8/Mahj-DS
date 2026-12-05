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
#include "input.h"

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
    for (i = 0; i < 14; ++i) {
        assert(BG_PALETTE[1 + i] == tileart_icon_palette[0][i] && BG_PALETTE_SUB[6 * 16 + 1 + i] == tileart_icon_palette[1][i]);
        assert(BG_PALETTE[15 * 16 + 1 + i] == tileart_icon_palette[2][i]);
    }
    gfx_set_theme(0);
    puts("PASS: Sakura Sunset (deluxe) paints both screens' scenes in banks 7-14, dims the top"
         " scene for the card; player-icon colours load on both screens; other themes keep their felt.");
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

int main(void) {
    GameState g = {0};
    int phase, i, seat;
    render_init();
    test_themes();
    test_menu();
    test_deluxe();
    test_card_strips();
    test_touch();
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
    puts("PASS: every screen (all phases, seats, claims, Joker swap, wins, 72 card lines, starred lines, pass-and-play viewers and handoff) fits 32 columns;"
         " text never covers a tile.");
    return 0;
}
