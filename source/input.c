#include "input.h"
#include "render.h"
#include <nds.h>
#include <stdio.h>
#include <time.h>

/* Rack slot under a touch, or -1. Same grid as render.c: 7 tiles per row,
   RACK_TILE_W cells (32 px) wide from cell column RACK_TILE_COL0. A row's
   touch band runs from one cell above its tiles (chosen tiles are raised)
   down through its ledge. */
static int rack_slot_from_touch(int x, int y) {
    int col, row;
    int left = RACK_TILE_COL0 * 8, cell = RACK_TILE_W * 8;
    int band0 = (RACK_TILE_ROW0 - 1) * 8, band1 = (RACK_TILE_ROW1 - 1) * 8;
    int band_end = (RACK_TILE_ROW1 + RACK_TILE_H + 1) * 8;
    if (x < left || x >= left + 7 * cell) return -1;
    col = (x - left) / cell;
    if (y >= band0 && y < band1) row = 0;
    else if (y >= band1 && y < band_end) row = 1;
    else return -1;
    return row * 7 + col;
}
/* Nearest rack slot while dragging (always a valid position). */
static int nearest_slot(const GameState *g, int x, int y) {
    int left = RACK_TILE_COL0 * 8, cell = RACK_TILE_W * 8, col, row, slot;
    col = (x - left) / cell;
    if (col < 0) col = 0;
    if (col > 6) col = 6;
    row = y >= (RACK_TILE_ROW1 - 1) * 8 ? 1 : 0;
    slot = row * 7 + col;
    if (slot >= g->rack_count) slot = g->rack_count - 1;
    return slot < 0 ? 0 : slot;
}

/* Stylus: touch a tile and lift off to tap it; move more than a few pixels
   while holding to drag it to a new place in the rack. */
static struct { int active, from, start_x, start_y, x, y, moved; } drag;

static int rack_touch_allowed(const GameState *g) {
    return (g->view_mode == VIEW_RACK || g->view_mode == VIEW_TYPED_CARD) && !g->handoff && g->phase != PHASE_HAND_WON &&
           g->phase != PHASE_HAND_OVER;
}

/* A tap on rack tile `index` (what a touch did before dragging existed). */
static void tap_tile(GameState *game, int index) {
    if (index < 0 || index >= game->rack_count) return;
    if (game->view_mode == VIEW_TYPED_CARD) { game_select_tile(game, index); return; }
    switch (game->phase) {
    case PHASE_CHARLESTON_RIGHT: case PHASE_CHARLESTON_ACROSS: case PHASE_CHARLESTON_LEFT:
    case PHASE_COURTESY_SELECT: case PHASE_SECOND_LEFT: case PHASE_SECOND_ACROSS: case PHASE_SECOND_RIGHT:
        if (game->blind_config) return;
        game_select_tile(game, index);
        game_toggle_pass_tile(game, index);
        break;
    case PHASE_CLAIM_WINDOW:
        game_select_tile(game, index);
        if (!game->claim_is_mahjongg) game_claim_toggle_tile(game, index);
        break;
    default:
        game_select_tile(game, index);
        break;
    }
}

/* Returns the extra keys that a touch pressed this frame (buttons, taps). */
static u32 handle_touch(GameState *game, u32 down, u32 held) {
    touchPosition touch;
    u32 key = 0;
    int touching = (held & KEY_TOUCH) != 0;
    if (touching) touchRead(&touch);
    if ((down & KEY_TOUCH) && touching) {
        if (render_button_at(touch.px, touch.py, &key)) return key;      /* touch button */
        if (rack_touch_allowed(game)) {
            int slot = rack_slot_from_touch(touch.px, touch.py);
            if (slot >= 0 && slot < game->rack_count) {
                drag.active = 1; drag.from = slot; drag.moved = 0;
                drag.start_x = drag.x = touch.px; drag.start_y = drag.y = touch.py;
            }
        }
        return 0;
    }
    if (!drag.active) return 0;
    if (touching) {
        int dx = touch.px - drag.start_x, dy = touch.py - drag.start_y;
        drag.x = touch.px; drag.y = touch.py;
        if (dx * dx + dy * dy > 36) drag.moved = 1;
        if (drag.moved && drag.from < game->rack_count) {
            game->drag_from = (u8)drag.from;
            game->drag_to = (u8)nearest_slot(game, drag.x, drag.y);
            game->drag_x = (short)drag.x; game->drag_y = (short)drag.y;
        }
        return 0;
    }
    /* Lifted off: drop the dragged tile, or treat it as a tap. */
    drag.active = 0;
    game->drag_from = 0xFF;
    if (drag.moved) game_move_tile(game, drag.from, nearest_slot(game, drag.x, drag.y));
    else tap_tile(game, drag.from);
    return 0;
}

int input_update(GameState *game) {
    u32 down, held;
    scanKeys();
    down = keysDown();
    held = keysHeld();
    down |= handle_touch(game, down, held);

    /* Pass and play call window: people tap their names to call. */
    if (game->call_window) {
        int seat;
        for (seat = 0; seat < PLAYER_COUNT; ++seat)
            if (down & GAME_CALL_KEY(seat)) game_call(game, seat);
        if (down & KEY_B) game_call_window_done(game);
        return INPUT_PLAY;
    }

    /* Pass and play: the next person takes the DS and presses A. */
    if (game->handoff) {
        if (down & (KEY_A | KEY_START)) game_handoff_done(game);
        return INPUT_PLAY;
    }

    /* START sorts the rack at any time during a hand (new hand when it ends). */
    if ((down & KEY_START) && (game->view_mode == VIEW_RACK || game->view_mode == VIEW_TYPED_CARD) &&
        game->phase != PHASE_HAND_OVER && game->phase != PHASE_HAND_WON &&
        game->phase != PHASE_CLAIM_WINDOW) {
        game_sort_rack(game);
        return INPUT_PLAY;
    }

    if (game->view_mode == VIEW_ANALYSIS) {
        if (down & KEY_A) {
            if (!game_declare_mahjongg(game))
                snprintf(game->status,sizeof(game->status),"No exact win in verified 2026 patterns");
        }
        if (down & (KEY_B | KEY_Y)) game_close_overlay(game);
        if (down & KEY_X) game_open_typed_card(game);
        return INPUT_PLAY;
    }

    if (game->view_mode == VIEW_TYPED_CARD) {
        if (down & KEY_B) { game_close_overlay(game); return INPUT_PLAY; }
        if (down & KEY_A) game_typed_card_toggle_detail(game);
        if (down & KEY_SELECT) game_toggle_star(game, game->typed_card_index);
        if (down & KEY_UP) game_typed_card_move(game, -1);
        if (down & KEY_DOWN) game_typed_card_move(game, 1);
        if (down & (KEY_LEFT | KEY_L)) game_typed_card_category(game, -1);
        if (down & (KEY_RIGHT | KEY_R)) game_typed_card_category(game, 1);
        return INPUT_PLAY;
    }

    if (game->phase == PHASE_COURTESY_COUNT) {
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
        if (down & KEY_LEFT) game_adjust_courtesy(game,-1);
        if (down & KEY_RIGHT) game_adjust_courtesy(game,1);
        if (down & KEY_A) game_confirm_courtesy_count(game);
        return INPUT_PLAY;
    }
    if (game->phase == PHASE_SECOND_DECISION) {
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
        if (down & KEY_LEFT) game->second_charleston = 1;
        if (down & KEY_RIGHT) game->second_charleston = 0;
        if (down & KEY_A) game_confirm_second_charleston(game,game->second_charleston);
        return INPUT_PLAY;
    }
    if (game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_SECOND_RIGHT) {
        if (game->blind_config) {
            if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
            if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
            if (down & KEY_LEFT) game_adjust_blind_count(game,-1);
            if (down & KEY_RIGHT) game_adjust_blind_count(game,1);
            if (down & KEY_A) game_confirm_blind_count(game);
            return INPUT_PLAY;
        }
    }
    if (game->phase == PHASE_CHARLESTON_RIGHT || game->phase == PHASE_CHARLESTON_ACROSS ||
        game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_COURTESY_SELECT ||
        game->phase == PHASE_SECOND_LEFT || game->phase == PHASE_SECOND_ACROSS ||
        game->phase == PHASE_SECOND_RIGHT) {
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
        if (down & KEY_LEFT) game_move_selection(game,-1);
        if (down & KEY_RIGHT) game_move_selection(game,1);
        if (down & KEY_UP) game_move_selection(game,-7);
        if (down & KEY_DOWN) game_move_selection(game,7);
        if (down & KEY_A) game_toggle_pass_tile(game,game->selected);
        if (down & KEY_B) {
            /* B clears the current pass selection without changing the rack. */
            game->pass_selected_count=0;
        }
        return INPUT_PLAY;
    }

    if (game->phase == PHASE_CLAIM_WINDOW) {
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (game->claim_is_mahjongg) {
            if (down & KEY_B) { game_close_claim_window(game); return INPUT_PLAY; }
            if (down & KEY_Y && !game_claim_confirm(game))
                snprintf(game->status,sizeof(game->status),"Unable to verify this Mah Jongg claim");
            return INPUT_PLAY;
        }
        if (down & KEY_B) { game_close_claim_window(game); return INPUT_PLAY; }
        if (down & KEY_L) game_claim_adjust_group(game,-1);
        if (down & KEY_R) game_claim_adjust_group(game,1);
        if (down & KEY_LEFT) game_move_selection(game,-1);
        if (down & KEY_RIGHT) game_move_selection(game,1);
        if (down & KEY_UP) game_move_selection(game,-7);
        if (down & KEY_DOWN) game_move_selection(game,7);
        if (down & KEY_A) game_claim_toggle_tile(game,game->selected);
        if (down & KEY_Y) {
            if (!game_claim_confirm(game)) {
                if (game->claim_is_mahjongg)
                    snprintf(game->status,sizeof(game->status),"Unable to verify this Mah Jongg claim");
                else if (game->claim_selected_count == game->claim_group_size - 1)
                    snprintf(game->status,sizeof(game->status),"Call rejected: no verified card-hand path");
                else
                    snprintf(game->status,sizeof(game->status),"Select %d matching tiles or Jokers",game->claim_group_size-1);
            }
        }
        return INPUT_PLAY;
    }
    if (game->phase != PHASE_PLAYER_DISCARD && game->phase != PHASE_HAND_WON &&
        game->phase != PHASE_HAND_OVER) {
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
    }
    if (game->phase == PHASE_PLAYER_DRAW) {
        if (down & KEY_A) game_draw_for_player(game);
        return INPUT_PLAY;
    }
    if (game->phase == PHASE_PLAYER_DISCARD) {
        if (game->exchange_mode) {
            if (down & KEY_B) { game_exchange_end(game); return INPUT_PLAY; }
            if (down & KEY_L) game_exchange_move_exposure(game,-1);
            if (down & KEY_R) game_exchange_move_exposure(game,1);
            if (down & KEY_X) game_exchange_move_joker(game,1);
            if (down & KEY_LEFT) game_move_selection(game,-1);
            if (down & KEY_RIGHT) game_move_selection(game,1);
            if (down & KEY_UP) game_move_selection(game,-7);
            if (down & KEY_DOWN) game_move_selection(game,7);
            if (down & KEY_A) {
                if (!game_exchange_confirm(game,game->selected))
                    snprintf(game->status,sizeof(game->status),"Selected tile does not match this Joker");
            }
            return INPUT_PLAY;
        }
        if (down & KEY_X) { game_open_typed_card(game); return INPUT_PLAY; }
        if (down & KEY_Y) { game_open_analysis(game); return INPUT_PLAY; }
        if (down & KEY_SELECT) { game_exchange_begin(game); return INPUT_PLAY; }
        if (down & KEY_LEFT) game_move_selection(game,-1);
        if (down & KEY_RIGHT) game_move_selection(game,1);
        if (down & KEY_UP) game_move_selection(game,-7);
        if (down & KEY_DOWN) game_move_selection(game,7);
        if (down & KEY_A) game_confirm_player_discard(game);
        return INPUT_PLAY;
    }
    if (game->phase == PHASE_HAND_OVER || game->phase == PHASE_HAND_WON) {
        if (down & KEY_START) {
            /* Mix the DS clock into the seed so every hand is a fresh deal. */
            game_new_hand(game,((u32)time(NULL)*2654435761u) ^ ((u32)(game->hand_number+1)*0x45D9F3Bu));
            return INPUT_PLAY;
        }
        if (down & KEY_B) return INPUT_TO_MENU;
    }
    return INPUT_PLAY;
}
