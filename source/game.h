#ifndef AMERICAN_MAHJONGG_GAME_H
#define AMERICAN_MAHJONGG_GAME_H
#include "tiles.h"

/* Value 1 was the retired scanned-card viewer; the card is shown as typed text. */
typedef enum { VIEW_RACK=0, VIEW_ANALYSIS=2, VIEW_TYPED_CARD=3 } GameViewMode;
typedef enum {
    PHASE_CHARLESTON_RIGHT=0, PHASE_CHARLESTON_ACROSS, PHASE_CHARLESTON_LEFT,
    PHASE_COURTESY_COUNT, PHASE_COURTESY_SELECT, PHASE_SECOND_DECISION,
    PHASE_SECOND_LEFT, PHASE_SECOND_ACROSS, PHASE_SECOND_RIGHT,
    PHASE_EAST_DISCARD, PHASE_PLAYER_DRAW, PHASE_PLAYER_DISCARD,
    PHASE_AI_TURN, PHASE_HAND_OVER, PHASE_CLAIM_WINDOW, PHASE_HAND_WON
} GamePhase;

#define MAX_EXPOSURES 8
typedef struct {
    Tile tiles[6];
    Tile represented_tile; /* natural tile identity represented by every joker */
    u8 count;          /* 3=Pung, 4=Kong, 5=Quint, 6=Sextet */
    u8 source_seat;
    u8 called_tile_index;
} Exposure;

typedef struct {
    Tile rack[RACK_SIZE];                 /* the tiles of seat `viewer` (the player holding the DS) */
    int rack_count, selected, swap_pending, first_swap, second_swap;
    Tile opponents[PLAYER_COUNT][RACK_SIZE]; /* indexed by seat: E,S,W,N; the viewer's own slot is unused */
    int opponent_counts[PLAYER_COUNT];
    Tile wall[TILE_SET_SIZE];
    int wall_count, wall_pos;
    Tile discards[TILE_SET_SIZE];
    u8 discard_owner[TILE_SET_SIZE];      /* seat that made each discard */
    int discard_count;
    Exposure exposures[PLAYER_COUNT][MAX_EXPOSURES];
    u8 exposure_count[PLAYER_COUNT];
    Tile pending_discard;
    u8 pending_discard_owner;
    u8 claim_window_open;
    u8 claim_is_mahjongg;
    u8 claim_window_for_seat;
    u8 claim_resume_phase;
    u8 claim_group_size;
    u8 claim_selected[5];
    u8 claim_selected_count;
    u8 ai_next_seat;
    u8 ai_turns_remaining;
    u8 exchange_mode;
    u8 exchange_seat;
    u8 exchange_exposure;
    u8 exchange_joker_position;
    Tile pass_buffer[PLAYER_COUNT][3];
    u8 pass_selected[3];
    u8 pass_selected_count;
    u8 courtesy_count;
    u8 blind_count;
    u8 blind_config;
    u8 blind_pass_enabled;   /* table option: offer blind passes (default off) */
    u8 hand_number;
    u8 current_player;
    u8 self_draw_win_ready; /* set only by a fresh South draw; cleared by discard/call */
    u8 winner_seat;
    u8 winning_points;
    char winning_hand_id[12];
    u8 winning_alt;          /* pattern option of the winning card line */
    char winning_notation[32];
    u8 phase;
    u8 second_charleston;
    u8 view_mode;
    u8 typed_card_index, typed_card_detail, return_view_mode;
    char status[64];
    /* Players. human_mask has one bit per seat (E=1, S=2, W=4, N=8); 0 means
       South only (single player). Pass and play: the viewer's tiles live in
       rack[]; handing the DS to another player swaps their tiles in. */
    u8 human_mask;
    u8 viewer;
    u8 handoff;              /* 1 = hide the rack until the next player is ready */
    u8 pass_ready;           /* seats that have chosen their pass / voted */
    u8 courtesy_want[PLAYER_COUNT], courtesy_final[PLAYER_COUNT];
    u8 claim_owner, claim_stage, claim_k;   /* resumable discard-claim scan */
    u8 claim_declined;                      /* people who let this discard go */
    u8 player_icon[PLAYER_COUNT];           /* 0-13, tools/player_icons.py */
    u8 player_number[PLAYER_COUNT];         /* 1-4 for people, 0 for the computer */
    u8 starred[PLAYER_COUNT][3];            /* card line + 1 per star, per seat */
    /* Calling discards. claim_timer: frames left before a Joker-call offer
       passes by itself (0 = wait for the player). Pass and play: after each
       discard a call window lets anyone call (call_window frames left;
       callers = seats that tapped "call"). */
    u16 claim_timer;
    u16 call_frames;         /* menu "Call time": frames to call a tile; 0 = wait for the player */
    u16 call_window;
    u8 callers;
    u8 win_by_discard;       /* the winning tile was another player's discard */
    u8 hand_recorded;        /* this hand's result is already in the Record */
    char claim_fits[40];                    /* card lines the offered call fits */
    /* Stylus drag in the rack (display only): from = 0xFF when idle. */
    u8 drag_from, drag_to;
    short drag_x, drag_y;
} GameState;

#define GAME_IS_HUMAN(g, seat) (((g)->human_mask ? (g)->human_mask : 2u) & (1u << (seat)))
/* The seat whose tiles are in rack[] (South until a game sets the players). */
#define GAME_VIEWER(g) ((g)->human_mask ? (int)(g)->viewer : 1)

void game_new_hand(GameState *game, u32 seed);
void game_select_tile(GameState *game, int index);
void game_touch_tile(GameState *game, int index);
void game_discard_selected(GameState *game);
void game_move_selection(GameState *game, int delta);
void game_sort_rack(GameState *game);
void game_toggle_pass_tile(GameState *game, int index);
void game_confirm_pass(GameState *game);
void game_adjust_courtesy(GameState *game, int delta);
void game_adjust_blind_count(GameState *game, int delta);
void game_confirm_blind_count(GameState *game);
int game_pass_target(const GameState *game);
void game_confirm_courtesy_count(GameState *game);
void game_confirm_second_charleston(GameState *game, int yes);
void game_draw_for_player(GameState *game);
void game_confirm_player_discard(GameState *game);
void game_advance_ai(GameState *game);
int game_offer_discard_claim(GameState *game, Tile tile, int owner_seat, int claimant_seat);
int game_can_claim_exposure(const Tile *rack, int rack_count, Tile called, int group_size, const u8 *indices);
int game_claim_discard(GameState *game, int group_size, const u8 *indices);
int game_claim_has_option(const GameState *game, Tile called, int group_size);
void game_claim_adjust_group(GameState *game, int delta);
void game_claim_toggle_tile(GameState *game, int index);
int game_claim_confirm(GameState *game);
int game_declare_mahjongg(GameState *game);
int game_claim_mahjongg(GameState *game);
int game_exchange_exposure_joker(GameState *game, int seat, int exposure_index,
                                 int joker_position, int rack_index);
int game_exchange_begin(GameState *game);
void game_exchange_end(GameState *game);
void game_exchange_move_exposure(GameState *game, int delta);
void game_exchange_move_joker(GameState *game, int delta);
int game_exchange_confirm(GameState *game, int rack_index);
void game_close_claim_window(GameState *game);
void game_open_typed_card(GameState *game);
void game_typed_card_move(GameState *game, int delta);
void game_typed_card_category(GameState *game, int delta);
void game_typed_card_toggle_detail(GameState *game);
void game_close_overlay(GameState *game);
void game_open_analysis(GameState *game);
/* Pass and play */
int game_human_count(const GameState *game);
int game_viewer_is_human_turn(const GameState *game);
void game_handoff_done(GameState *game);
/* Move a rack tile (stylus drag); chosen tiles follow it. */
void game_move_tile(GameState *game, int from, int to);
/* Once per frame: counts down the call window and Joker-call offers. */
void game_tick(GameState *game);
/* Pass and play call window: `seat` calls the discard / nobody calls. */
void game_call(GameState *game, int seat);
void game_call_window_done(GameState *game);
/* Call time (menu setting, GameState.call_frames): how long a Joker-call
   offer waits before it passes, and how long the pass and play call window
   stays open. 0 = no timer (wait for the player). */
#define GAME_CALL_FRAMES_DEFAULT 300    /* 5 s */
#define GAME_CALL_WAIT_FRAMES   0xFFFF  /* pass and play window with no timer (about 18 min) */
#define GAME_CALL_AFTER_TAP     45      /* others still have 0.75 s after a call */
#define GAME_CALL_KEY(seat) (1u << (24 + (seat)))   /* touch "call" button of a seat */
/* Stars: up to 3 card lines per player. Returns 1 if starred, 0 if
   unstarred, -1 if already 3 stars. */
int game_toggle_star(GameState *game, int line);
int game_star_count(const GameState *game, int seat);
int game_is_starred(const GameState *game, int seat, int line);
#endif
