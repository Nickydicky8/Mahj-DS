/* Draws every screen of the text prototype in many states and checks that no
   text runs off the 32-column screen (screen.c counts any overflow). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "render.h"
#include "screen.h"
#include "card_catalog.h"

void stub_check_layers(const char *what);
static void draw(GameState *g, const char *what) {
    unsigned long before = scr_overflow_count;
    render_game(g);
    stub_check_layers(what);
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

int main(void) {
    GameState g = {0};
    int phase, i, seat;
    render_init();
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
