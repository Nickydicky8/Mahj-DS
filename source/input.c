#include "input.h"
#include "render.h"
#include <nds.h>
#include <stdio.h>
#include <time.h>

static int rack_index_from_touch(int x, int y) {
    /* Same grid as render.c: 7 tiles per row, RACK_TILE_W cells (32 px) wide
       from cell column RACK_TILE_COL0. A row's touch band runs from one cell
       above its tiles (chosen tiles are raised) down through its ledge. */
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

int input_update(GameState *game) {
    u32 down, held;
    scanKeys();
    down = keysDown();
    held = keysHeld();

    /* START sorts the rack at any time during a hand (new hand when it ends). */
    if ((down & KEY_START) && game->view_mode == VIEW_RACK &&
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
        if (down & KEY_UP) game_typed_card_move(game, -1);
        if (down & KEY_DOWN) game_typed_card_move(game, 1);
        if (down & (KEY_LEFT | KEY_L)) game_typed_card_move(game, -CARD_PAGE_SIZE);
        if (down & (KEY_RIGHT | KEY_R)) game_typed_card_move(game, CARD_PAGE_SIZE);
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
        if (down & (KEY_LEFT|KEY_RIGHT)) game->second_charleston = !game->second_charleston;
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
        if ((held & KEY_TOUCH) && (down & KEY_TOUCH)) {
            touchPosition touch; int index;
            touchRead(&touch); index=rack_index_from_touch(touch.px,touch.py);
            if(index>=0 && index<game->rack_count) { game_select_tile(game,index); game_toggle_pass_tile(game,index); }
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
        if ((held & KEY_TOUCH) && (down & KEY_TOUCH)) {
            touchPosition touch; int index;
            touchRead(&touch); index=rack_index_from_touch(touch.px,touch.py);
            if(index>=0 && index<game->rack_count) {
                game_select_tile(game,index);
                game_claim_toggle_tile(game,index);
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
            if ((held & KEY_TOUCH) && (down & KEY_TOUCH)) {
                touchPosition touch; int index;
                touchRead(&touch); index=rack_index_from_touch(touch.px,touch.py);
                if(index>=0 && index<game->rack_count) game_select_tile(game,index);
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
        if ((held & KEY_TOUCH) && (down & KEY_TOUCH)) {
            touchPosition touch; int index;
            touchRead(&touch); index=rack_index_from_touch(touch.px,touch.py);
            if(index>=0 && index<game->rack_count) game_select_tile(game,index);
        }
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
