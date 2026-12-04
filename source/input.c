#include "input.h"
#include <nds.h>
#include <stdio.h>
#include <time.h>

static int rack_index_from_touch(int x, int y) {
    int col, row;
    /* render_rack draws a 7 x 2 grid of 4-character cells starting at text
       column 2, on text rows 5 and 11: pixels x=16+32*col, y=40 and y=88.
       Each touch band is centred on its text row. */
    if (x < 16 || x >= 240) return -1;
    col = (x - 16) / 32;
    if (y >= 20 && y < 68) row = 0;
    else if (y >= 68 && y < 116) row = 1;
    else return -1;
    return row * 7 + col;
}

void input_update(GameState *game) {
    u32 down, held;
    scanKeys();
    down = keysDown();
    held = keysHeld();

    if (game->view_mode == VIEW_ANALYSIS) {
        if (down & KEY_A) {
            if (!game_declare_mahjongg(game))
                snprintf(game->status,sizeof(game->status),"No exact win in verified 2026 patterns");
        }
        if (down & (KEY_B | KEY_Y)) game_close_overlay(game);
        if (down & KEY_X) game_open_typed_card(game);
        return;
    }

    if (game->view_mode == VIEW_TYPED_CARD) {
        if (down & KEY_B) { game_close_overlay(game); return; }
        if (down & KEY_A) game_typed_card_toggle_detail(game);
        if (down & KEY_UP) game_typed_card_move(game, -1);
        if (down & KEY_DOWN) game_typed_card_move(game, 1);
        if (down & KEY_LEFT) game_typed_card_move(game, -6);
        if (down & KEY_RIGHT) game_typed_card_move(game, 6);
        return;
    }

    if (game->phase == PHASE_COURTESY_COUNT) {
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (down & KEY_Y) { game_open_analysis(game); return; }
        if (down & KEY_LEFT) game_adjust_courtesy(game,-1);
        if (down & KEY_RIGHT) game_adjust_courtesy(game,1);
        if (down & KEY_A) game_confirm_courtesy_count(game);
        return;
    }
    if (game->phase == PHASE_SECOND_DECISION) {
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (down & KEY_Y) { game_open_analysis(game); return; }
        if (down & (KEY_LEFT|KEY_RIGHT)) game->second_charleston = !game->second_charleston;
        if (down & KEY_A) game_confirm_second_charleston(game,game->second_charleston);
        return;
    }
    if (game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_SECOND_RIGHT) {
        if (game->blind_config) {
            if (down & KEY_X) { game_open_typed_card(game); return; }
            if (down & KEY_Y) { game_open_analysis(game); return; }
            if (down & KEY_LEFT) game_adjust_blind_count(game,-1);
            if (down & KEY_RIGHT) game_adjust_blind_count(game,1);
            if (down & KEY_A) game_confirm_blind_count(game);
            return;
        }
    }
    if (game->phase == PHASE_CHARLESTON_RIGHT || game->phase == PHASE_CHARLESTON_ACROSS ||
        game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_COURTESY_SELECT ||
        game->phase == PHASE_SECOND_LEFT || game->phase == PHASE_SECOND_ACROSS ||
        game->phase == PHASE_SECOND_RIGHT) {
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (down & KEY_Y) { game_open_analysis(game); return; }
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
        return;
    }

    if (game->phase == PHASE_CLAIM_WINDOW) {
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (game->claim_is_mahjongg) {
            if (down & KEY_B) { game_close_claim_window(game); return; }
            if (down & KEY_Y && !game_claim_confirm(game))
                snprintf(game->status,sizeof(game->status),"Unable to verify this Mah Jongg claim");
            return;
        }
        if (down & KEY_B) { game_close_claim_window(game); return; }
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
        return;
    }
    if (game->phase != PHASE_PLAYER_DISCARD && game->phase != PHASE_HAND_WON &&
        game->phase != PHASE_HAND_OVER) {
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (down & KEY_Y) { game_open_analysis(game); return; }
    }
    if (game->phase == PHASE_PLAYER_DRAW) {
        if (down & KEY_A) game_draw_for_player(game);
        return;
    }
    if (game->phase == PHASE_PLAYER_DISCARD) {
        if (game->exchange_mode) {
            if (down & KEY_B) { game_exchange_end(game); return; }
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
            return;
        }
        if (down & KEY_X) { game_open_typed_card(game); return; }
        if (down & KEY_Y) { game_open_analysis(game); return; }
        if (down & KEY_SELECT) { game_exchange_begin(game); return; }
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
        return;
    }
    if ((game->phase == PHASE_HAND_OVER || game->phase == PHASE_HAND_WON) && (down & KEY_START)) {
        /* Mix the DS clock into the seed so every hand is a fresh deal. */
        game_new_hand(game,((u32)time(NULL)*2654435761u) ^ ((u32)(game->hand_number+1)*0x45D9F3Bu));
        return;
    }

}
