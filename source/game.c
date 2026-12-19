#include "game.h"
#include "card_analyzer.h"
#include "card_catalog.h"
#include <stdio.h>
#include <string.h>

/* rack[] always holds the tiles of seat GAME_VIEWER(g) (South in single player). */
static Tile *hand(GameState *g, int seat) { return seat == GAME_VIEWER(g) ? g->rack : g->opponents[seat]; }
static int *hand_count(GameState *g, int seat) { return seat == GAME_VIEWER(g) ? &g->rack_count : &g->opponent_counts[seat]; }
static void set_status(GameState *g, const char *s) { snprintf(g->status, sizeof(g->status), "%s", s); }
static const char *const seat_word[PLAYER_COUNT] = {"EAST", "SOUTH", "WEST", "NORTH"};
#define IS_HUMAN(g, seat) GAME_IS_HUMAN(g, seat)
#define AI_CALL_SCORE 11

int game_human_count(const GameState *g) {
    int seat, n = 0;
    for (seat = 0; seat < PLAYER_COUNT; ++seat) if (IS_HUMAN(g, seat)) ++n;
    return n;
}
static int multi(const GameState *g) { return game_human_count(g) > 1; }
/* Status for the player holding the DS; pass and play names them first. */
static void set_player_status(GameState *g, const char *text) {
    if (multi(g)) snprintf(g->status, sizeof(g->status), "P%d %s: %s",
                           g->player_number[GAME_VIEWER(g)], seat_word[GAME_VIEWER(g)], text);
    else set_status(g, text);
}
/* First human seat at or after `start` in turn order. */
static int next_human_from(const GameState *g, int start) {
    int k;
    for (k = 0; k < PLAYER_COUNT; ++k) {
        int seat = (start + k) % PLAYER_COUNT;
        if (IS_HUMAN(g, seat)) return seat;
    }
    return 1;
}
/* Hand the DS to `seat`: its tiles move into rack[], the previous viewer's
   tiles go back to their slot. In pass and play the rack stays hidden until
   the new player presses A (handoff). */
static void switch_viewer(GameState *g, int seat) {
    if (seat < 0 || seat >= PLAYER_COUNT || seat == GAME_VIEWER(g)) return;
    memcpy(g->opponents[GAME_VIEWER(g)], g->rack, sizeof g->rack);
    g->opponent_counts[GAME_VIEWER(g)] = g->rack_count;
    memcpy(g->rack, g->opponents[seat], sizeof g->rack);
    g->rack_count = g->opponent_counts[seat];
    g->viewer = (u8)seat;
    g->selected = 0; g->pass_selected_count = 0; g->claim_selected_count = 0;
    g->exchange_mode = 0; g->drag_from = 0xFF; g->view_mode = VIEW_RACK;
    if (multi(g)) g->handoff = 1;
}
void game_handoff_done(GameState *g) { if (g) g->handoff = 0; }
int game_viewer_is_human_turn(const GameState *g) {
    return g && (g->phase == PHASE_PLAYER_DRAW || g->phase == PHASE_PLAYER_DISCARD) &&
           g->current_player == GAME_VIEWER(g);
}
static void resolve_discard_claims(GameState *g, int owner_seat);
static int finish_mahjongg_for_seat(GameState *g, int seat, const Tile *extra, int extra_count);
static int seat_exposed_tile_count(const GameState *g, int seat);
static void remove_tiles(Tile *h, int *count, const u8 *indices, int n, Tile out[3]) {
    u8 sorted[3]; int i,j,k,tmp;
    for(i=0;i<n;i++) sorted[i]=indices[i];
    for(i=0;i<n;i++) for(j=i+1;j<n;j++) if(sorted[j]<sorted[i]) { tmp=sorted[i];sorted[i]=sorted[j];sorted[j]=(u8)tmp; }
    for(i=0;i<n;i++) out[i]=h[indices[i]];
    for(i=0;i<n;i++) {
        int idx=(int)sorted[i]-i;
        for(k=idx;k<*count-1;k++) h[k]=h[k+1];
        --(*count);
    }
}
static void insert_tiles(Tile *h, int *count, const Tile *in, int n) {
    int i; for(i=0;i<n && *count<RACK_SIZE;i++) h[(*count)++]=in[i];
}
static int tile_same(Tile a, Tile b) { return a.suit==b.suit && a.value==b.value; }
static int ai_tile_score(Tile *h, int n, int i) {
    int j, same=0;
    for(j=0;j<n;j++) if(i!=j && tile_same(h[i],h[j])) same++;
    /* Pass isolated tiles first; keep pairs and larger groups. */
    if(h[i].suit==SUIT_JOKER) return 100;
    if(same>=2) return 90;
    if(same==1) return 55;
    if(h[i].suit==SUIT_FLOWER) return 12;
    if(h[i].suit==SUIT_WIND || h[i].suit==SUIT_DRAGON) return 18;
    return 30;
}
static void ai_choose_n(GameState *g, int seat, int count, Tile out[3]) {
    Tile *h=hand(g,seat); int *n=hand_count(g,seat); u8 ix[3]; int k,i,best,score;
    for(k=0;k<count;k++) {
        best=-1; score=10000;
        for(i=0;i<*n;i++) {
            int used=0,j;
            for(j=0;j<k;j++) if(ix[j]==i) used=1;
            if (used || h[i].suit == SUIT_JOKER) continue;
            if (ai_tile_score(h,*n,i)<score) { best=i; score=ai_tile_score(h,*n,i); }
        }
        ix[k]=(u8)(best<0?0:best);
    }
    remove_tiles(h,n,ix,count,out);
}
/* Every seat passes counts[seat] tiles to seat+offset at the same time.
   People who chose earlier in pass and play have their tiles waiting in
   pass_buffer (pass_ready); the player holding the DS passes pass_selected.
   Blind pass (single player, first Left / last Right only): the viewer passes
   `blind_count` of the tiles arriving from the neighbour on the other side
   straight on, unseen, and chooses only the rest from the rack. The viewer
   keeps the arriving tiles that were not passed on, so every rack still ends
   with the same number of tiles. */
static void do_pass(GameState *g, int offset, const int counts[PLAYER_COUNT]) {
    Tile outgoing[PLAYER_COUNT][3]; int seat,recipient,k,j,tmp;
    int me = GAME_VIEWER(g);
    int blind_phase = (g->phase == PHASE_CHARLESTON_LEFT || g->phase == PHASE_SECOND_RIGHT);
    int blind = (blind_phase && counts[me] == 3 && !multi(g)) ? (int)g->blind_count : 0;
    int own = counts[me] - blind;                               /* tiles the viewer picks */
    int sender = (me + PLAYER_COUNT - offset) % PLAYER_COUNT;   /* seat passing to the viewer */
    if (blind < 0) blind = 0;
    if (blind > counts[me]) { blind = counts[me]; own = 0; }
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        if (counts[seat] <= 0) continue;
        if (IS_HUMAN(g,seat) && (g->pass_ready & (1u << seat))) {
            for(k=0;k<counts[seat];k++) outgoing[seat][k]=g->pass_buffer[seat][k];
        } else if(seat==me) {
            u8 sorted[3];
            for(k=0;k<own;k++) sorted[k]=g->pass_selected[k];
            for(k=0;k<own;k++) for(j=k+1;j<own;j++) if(sorted[j]<sorted[k]) {
                tmp=sorted[k]; sorted[k]=sorted[j]; sorted[j]=(u8)tmp;
            }
            for(k=0;k<own;k++) outgoing[seat][k]=g->rack[g->pass_selected[k]];
            for(k=0;k<own;k++) {
                int idx=(int)sorted[k]-k;
                for(j=idx;j<g->rack_count-1;j++) g->rack[j]=g->rack[j+1];
                --g->rack_count;
            }
        } else ai_choose_n(g,seat,counts[seat],outgoing[seat]);
    }
    /* Blind tiles: the first `blind` arriving tiles go straight on, unseen. */
    for(k=0;k<blind;k++) outgoing[me][own+k]=outgoing[sender][k];
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        int first = (seat==sender) ? blind : 0;
        recipient=(seat+offset)%PLAYER_COUNT;
        if (counts[seat]-first <= 0) continue;
        insert_tiles(hand(g,recipient),hand_count(g,recipient),&outgoing[seat][first],counts[seat]-first);
    }
    g->blind_count=0; g->pass_ready=0;
    g->pass_selected_count=0; memset(g->pass_selected,0,sizeof(g->pass_selected));
}
static void do_pass_all(GameState *g, int offset, int count) {
    int counts[PLAYER_COUNT] = {count, count, count, count};
    do_pass(g, offset, counts);
}
static void begin_pass(GameState *g, int phase) {
    g->phase=(u8)phase; g->pass_selected_count=0; g->blind_config=0; g->pass_ready=0;
    memset(g->pass_selected,0,sizeof(g->pass_selected));
}
static int ai_exchange_exposed_jokers(GameState *g, int seat) {
    Tile *rack=hand(g,seat);
    int *rack_count=hand_count(g,seat);
    int exposure_seat,e,t,exchanged=0;
    if (!g || seat<0 || seat>=PLAYER_COUNT || IS_HUMAN(g,seat)) return 0;
    for (exposure_seat=0;exposure_seat<PLAYER_COUNT;exposure_seat++) {
        for (e=0;e<g->exposure_count[exposure_seat] && e<MAX_EXPOSURES;e++) {
            Exposure *exposure=&g->exposures[exposure_seat][e];
            for (t=0;t<exposure->count;t++) {
                int i;
                if (exposure->tiles[t].suit!=SUIT_JOKER) continue;
                for (i=0;i<*rack_count;i++) {
                    if (rack[i].suit==exposure->represented_tile.suit &&
                        rack[i].value==exposure->represented_tile.value) {
                        Tile replacement=rack[i];
                        rack[i]=exposure->tiles[t];
                        exposure->tiles[t]=replacement;
                        ++exchanged;
                        break;
                    }
                }
            }
        }
    }
    return exchanged;
}

static void push_discard(GameState *g, Tile tile, int seat) {
    if (g->discard_count >= TILE_SET_SIZE) return;
    g->discard_owner[g->discard_count] = (u8)seat;
    g->discards[g->discard_count++] = tile;
}
static void ai_discard(GameState *g, int seat) {
    Tile *h=hand(g,seat); int *n=hand_count(g,seat); int i,best=0,score=10000;
    for(i=0;i<*n;i++) {
        int s=ai_tile_score(h,*n,i);
        if(s<score) { score=s; best=i; }
    }
    if(*n>0) {
        push_discard(g,h[best],seat);
        for(i=best;i<*n-1;i++) h[i]=h[i+1];
        --(*n);
    }
}
/* Turn queue: the computer seats that play, one after another, from `seat`
   until the next person's turn (ai_turns_remaining of them). */
static void queue_from(GameState *g, int seat) {
    int n = 0;
    seat %= PLAYER_COUNT;
    while (n < PLAYER_COUNT && !IS_HUMAN(g, (seat + n) % PLAYER_COUNT)) ++n;
    g->ai_next_seat = (u8)seat;
    g->ai_turns_remaining = (u8)n;
    g->claim_resume_phase = (n > 0) ? PHASE_AI_TURN : PHASE_PLAYER_DRAW;
}
static void begin_human_draw(GameState *g, int seat) {
    switch_viewer(g, seat);
    g->current_player = (u8)seat;
    g->phase = PHASE_PLAYER_DRAW;
    set_player_status(g, "Your turn: draw a tile");
}
/* After a discard and every claim on it: the computers play on, or the next
   person draws (unless a claim window, a call or a win took over). */
static void continue_after_claims(GameState *g) {
    if (g->call_window) return;              /* pass and play: people may still call */
    if (g->phase == PHASE_CLAIM_WINDOW || g->phase == PHASE_HAND_WON ||
        g->phase == PHASE_HAND_OVER || g->phase == PHASE_PLAYER_DISCARD) return;
    if (g->claim_resume_phase == PHASE_AI_TURN && g->ai_turns_remaining > 0) {
        g->phase = PHASE_AI_TURN;
        set_status(g, "Opponents are playing");
    } else {
        begin_human_draw(g, next_human_from(g, g->ai_next_seat));
    }
}
static void start_play(GameState *g) {
    /* East's 14th tile is discarded after the Charleston; in pass and play a
       person sitting East chooses it. South has first chance to call it. */
    g->pass_ready = 0;
    if (IS_HUMAN(g, 0)) {
        switch_viewer(g, 0);
        g->current_player = 0;
        g->phase = PHASE_PLAYER_DISCARD;
        g->self_draw_win_ready = 1;
        g->selected = 0;
        set_player_status(g, "Charleston done. Discard a tile");
        return;
    }
    ai_discard(g,0);
    g->current_player=0;
    queue_from(g, 1);
    g->phase = g->ai_turns_remaining ? PHASE_AI_TURN : PHASE_PLAYER_DRAW;
    set_status(g,"Charleston complete. Draw your tile.");
    if (g->discard_count > 0) resolve_discard_claims(g,0);
    continue_after_claims(g);
}
void game_new_hand(GameState *g, u32 seed) {
    Tile set[TILE_SET_SIZE]; int i,seat;
    if (!g->human_mask) g->human_mask = 1u << 1;          /* single player: South */
    for (seat = 0; seat < PLAYER_COUNT; ++seat)
        if (IS_HUMAN(g, seat) && !g->player_number[seat]) g->player_number[seat] = 1;
    g->viewer = (u8)next_human_from(g, 1);                   /* player 1 sits South */
    g->handoff = (u8)multi(g);
    g->pass_ready = 0; g->drag_from = 0xFF;
    memset(g->opponents,0,sizeof(g->opponents));
    memset(g->opponent_counts,0,sizeof(g->opponent_counts));
    tiles_build_set(set);
    if(!tiles_validate_set(set)) { g->rack_count=0; set_status(g,"Tile set validation failed"); return; }
    tiles_shuffle(set,TILE_SET_SIZE,seed);
    g->wall_count=TILE_SET_SIZE; g->wall_pos=53;
    for(i=0;i<TILE_SET_SIZE;i++) g->wall[i]=set[i];
    /* 13 each, then East receives the fourteenth tile. */
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        Tile *h=hand(g,seat); int *n=hand_count(g,seat); *n=13;
        for(i=0;i<13;i++) h[i]=g->wall[seat*13+i];
    }
    if (GAME_VIEWER(g) == 0) { g->rack[13] = g->wall[52]; g->rack_count = 14; }
    else { g->opponents[0][13] = g->wall[52]; g->opponent_counts[0] = 14; }
    g->wall_pos=53;
    g->selected=0; g->swap_pending=0; g->first_swap=-1; g->second_swap=-1;
    g->discard_count=0; g->hand_number++; g->current_player=0;
    g->second_charleston=0; g->courtesy_count=0; g->pass_selected_count=0;
    g->claim_window_open=0; g->claim_is_mahjongg=0; g->claim_selected_count=0; g->claim_group_size=3;
    g->winner_seat=0; g->self_draw_win_ready=0; g->win_by_discard=0; g->hand_recorded=0; g->winning_points=0; g->winning_hand_id[0]='\0'; g->winning_notation[0]='\0';
    g->ai_next_seat=2; g->ai_turns_remaining=0; g->exchange_mode=0;
    memset(g->exposure_count,0,sizeof(g->exposure_count));
    memset(g->exposures,0,sizeof(g->exposures));
    g->blind_count=0; g->blind_config=0;
    g->phase=PHASE_CHARLESTON_RIGHT; g->view_mode=VIEW_RACK;
    for (seat = 0; seat < PLAYER_COUNT; ++seat)          /* deal arrives sorted */
        if (IS_HUMAN(g, seat)) tiles_sort(hand(g, seat), *hand_count(g, seat));
    if (multi(g)) set_player_status(g, "New hand. Pass 3 tiles RIGHT");
    else set_status(g,"New hand dealt. Pass 3 tiles RIGHT");
}
/* The discard cursor stays where it was between turns (v30); it only moves
   back inside the rack when the rack got shorter. */
static void keep_cursor(GameState *g) {
    if (g->rack_count <= 0) g->selected = 0;
    else if (g->selected >= g->rack_count) g->selected = (u8)(g->rack_count - 1);
}
void game_select_tile(GameState *g,int index) { if(index>=0 && index<g->rack_count) g->selected=index; }
/* D-pad cursor: LEFT/RIGHT move one tile, UP/DOWN move one row of seven.
   The cursor stops at the ends of the rack instead of wrapping. */
void game_move_selection(GameState *g,int delta) {
    int n;
    if(!g || g->rack_count<=0) { if(g) g->selected=0; return; }
    n=g->selected+delta;
    if(n<0) n=0;
    if(n>=g->rack_count) n=g->rack_count-1;
    g->selected=n;
}
void game_touch_tile(GameState *g,int index) {
    Tile t; if(index<0||index>=g->rack_count)return;
    if(!g->swap_pending){g->first_swap=index;g->swap_pending=1;g->selected=index;set_status(g,"Tile selected; touch another to swap");}
    else {t=g->rack[g->first_swap];g->rack[g->first_swap]=g->rack[index];g->rack[index]=t;g->selected=index;g->swap_pending=0;set_status(g,"Rack rearranged");}
}
/* Number of rack tiles South must choose for the current pass. */
int game_pass_target(const GameState *g) {
    if (!g) return 0;
    if (g->phase==PHASE_COURTESY_SELECT) return g->courtesy_count;
    if ((g->phase==PHASE_CHARLESTON_LEFT || g->phase==PHASE_SECOND_RIGHT) && !g->blind_config)
        return 3 - (int)g->blind_count;
    return 3;
}
void game_toggle_pass_tile(GameState *g,int index) {
    int i, limit;
    if(index<0||index>=g->rack_count)return;
    if(g->phase!=PHASE_CHARLESTON_RIGHT && g->phase!=PHASE_CHARLESTON_ACROSS &&
       g->phase!=PHASE_CHARLESTON_LEFT && g->phase!=PHASE_SECOND_LEFT &&
       g->phase!=PHASE_SECOND_ACROSS && g->phase!=PHASE_SECOND_RIGHT &&
       g->phase!=PHASE_COURTESY_SELECT)return;
    if(g->blind_config)return;                 /* still choosing the blind count */
    if(g->rack[index].suit==SUIT_JOKER) { set_status(g,"Jokers cannot be passed"); return; }
    limit=game_pass_target(g);
    for(i=0;i<g->pass_selected_count;i++) if(g->pass_selected[i]==index) {
        for(;i<g->pass_selected_count-1;i++) g->pass_selected[i]=g->pass_selected[i+1];
        --g->pass_selected_count; return;
    }
    if(g->pass_selected_count<limit) {
        g->pass_selected[g->pass_selected_count++]=(u8)index;
        if(g->pass_selected_count==limit) game_confirm_pass(g);
    }
}
void game_adjust_blind_count(GameState *g,int d) {
    int n=(int)g->blind_count+d;
    if(n<0) n=0;
    if(n>3) n=3;
    g->blind_count=(u8)n;
}
void game_confirm_blind_count(GameState *g) {
    if(g->phase!=PHASE_CHARLESTON_LEFT && g->phase!=PHASE_SECOND_RIGHT)return;
    g->blind_config=0; g->pass_selected_count=0;
    if(g->blind_count>=3) { game_confirm_pass(g); return; }  /* all 3 blind */
    if(g->blind_count==0) set_status(g,"Choose 3 tiles to pass");
    else if(g->blind_count==1) set_status(g,"Choose 2 tiles; 1 passes blind");
    else set_status(g,"Choose 1 tile; 2 pass blind");
}

static int pass_selection_has_joker(const GameState *g) {
    int i;
    for (i=0; i<g->pass_selected_count; ++i) {
        int index = g->pass_selected[i];
        if (index >= g->rack_count || g->rack[index].suit == SUIT_JOKER) return 1;
    }
    return 0;
}

/* Seats are East=0, South=1, West=2, North=3 and play moves to each player's
   right: East -> South -> West -> North. A player's right-hand neighbour is
   therefore the next seat in turn (+1), the left-hand neighbour is the previous
   seat (+3) and Across is +2. Order per the card: first Charleston (Right,
   Across, Left), optional second Charleston (Left, Across, Right), then the
   optional courtesy pass, then East discards. */
#define PASS_RIGHT_OFFSET  1
#define PASS_ACROSS_OFFSET 2
#define PASS_LEFT_OFFSET   3

/* First Left / last Right: ask for a blind pass only when the table plays it
   (house-rule option, off by default); otherwise go straight to choosing. */
static void offer_blind_pass(GameState *g, const char *plain_status) {
    int ask = g->blind_pass_enabled && !multi(g);          /* single player only */
    g->blind_count=0;
    g->blind_config=(u8)ask;
    if (ask) set_status(g, "Blind pass? Choose 0-3");
    else set_player_status(g, plain_status);
}

/* Pass and play: the next person (after the viewer, in turn order) who still
   has to choose; -1 when everyone is ready. */
static int next_unready_human(const GameState *g) {
    int k;
    for (k = 1; k <= PLAYER_COUNT; ++k) {
        int seat = (GAME_VIEWER(g) + k) % PLAYER_COUNT;
        if (IS_HUMAN(g, seat) && !(g->pass_ready & (1u << seat))) return seat;
    }
    return -1;
}
/* Pass and play: put the viewer's chosen tiles aside for the coming pass. */
static void stash_selection(GameState *g, int count) {
    Tile out[3]; int k, me = GAME_VIEWER(g);
    remove_tiles(g->rack, &g->rack_count, g->pass_selected, count, out);
    for (k = 0; k < count; ++k) g->pass_buffer[me][k] = out[k];
    g->pass_ready |= (u8)(1u << me);
    g->pass_selected_count = 0;
}

static void begin_courtesy(GameState *g) {
    g->phase=PHASE_COURTESY_COUNT;
    g->courtesy_count=0;
    g->pass_selected_count=0;
    g->pass_ready=0;
    memset(g->courtesy_want, 0, sizeof g->courtesy_want);
    memset(g->courtesy_final, 0, sizeof g->courtesy_final);
    set_player_status(g,"Courtesy pass? Choose 0-3 tiles");
}
static void courtesy_pass(GameState *g) {
    int counts[PLAYER_COUNT], seat;
    for (seat = 0; seat < PLAYER_COUNT; ++seat) counts[seat] = g->courtesy_final[seat];
    do_pass(g, 2, counts);
}

static const char *pass_word(int phase) {
    switch (phase) {
    case PHASE_CHARLESTON_RIGHT: case PHASE_SECOND_RIGHT: return "Pass 3 tiles RIGHT";
    case PHASE_CHARLESTON_ACROSS: case PHASE_SECOND_ACROSS: return "Pass 3 tiles ACROSS";
    default: return "Pass 3 tiles LEFT";
    }
}
void game_confirm_pass(GameState *g) {
    if (!g || pass_selection_has_joker(g)) {
        if (g) set_status(g,"Jokers cannot be passed");
        return;
    }
    if(g->phase==PHASE_COURTESY_SELECT) {
        if(g->pass_selected_count!=g->courtesy_count)return;
        if (multi(g)) {
            int next;
            stash_selection(g, g->courtesy_count);
            next = next_unready_human(g);
            if (next >= 0) {
                switch_viewer(g, next);
                g->courtesy_count = g->courtesy_final[next];
                set_player_status(g, "Choose your courtesy tiles");
                return;
            }
        }
        courtesy_pass(g);
        start_play(g);
        return;
    }
    if(g->pass_selected_count!=game_pass_target(g))return;
    if (multi(g)) {
        int next;
        stash_selection(g, 3);
        next = next_unready_human(g);
        if (next >= 0) {                    /* hand the DS on; pass when all have chosen */
            switch_viewer(g, next);
            set_player_status(g, pass_word(g->phase));
            return;
        }
    }
    if(g->phase==PHASE_CHARLESTON_RIGHT) { do_pass_all(g,PASS_RIGHT_OFFSET,3); begin_pass(g,PHASE_CHARLESTON_ACROSS); set_player_status(g,"Pass 3 tiles ACROSS"); }
    else if(g->phase==PHASE_CHARLESTON_ACROSS) { do_pass_all(g,PASS_ACROSS_OFFSET,3); begin_pass(g,PHASE_CHARLESTON_LEFT); offer_blind_pass(g,"Pass 3 tiles LEFT"); }
    else if(g->phase==PHASE_CHARLESTON_LEFT) { do_pass_all(g,PASS_LEFT_OFFSET,3); g->phase=PHASE_SECOND_DECISION; g->pass_ready=0; g->second_charleston=0; set_player_status(g,"Second Charleston?"); }
    else if(g->phase==PHASE_SECOND_LEFT) { do_pass_all(g,PASS_LEFT_OFFSET,3); begin_pass(g,PHASE_SECOND_ACROSS); set_player_status(g,"Pass 3 tiles ACROSS"); }
    else if(g->phase==PHASE_SECOND_ACROSS) { do_pass_all(g,PASS_ACROSS_OFFSET,3); begin_pass(g,PHASE_SECOND_RIGHT); offer_blind_pass(g,"Pass 3 tiles RIGHT"); }
    else if(g->phase==PHASE_SECOND_RIGHT) { do_pass_all(g,PASS_RIGHT_OFFSET,3); begin_courtesy(g); }
}
void game_adjust_courtesy(GameState *g,int d) { int n=(int)g->courtesy_count+d; if(n<0)n=0;if(n>3)n=3;g->courtesy_count=(u8)n; }
/* Courtesy: opposite players (East-West, South-North) swap 0-3 tiles. Two
   people facing each other swap the smaller of their numbers; a person facing
   the computer swaps theirs; computers facing each other follow player 1. */
void game_confirm_courtesy_count(GameState *g) {
    static const int pair_of[PLAYER_COUNT] = {2, 3, 0, 1};
    int seat, any = 0, first_want;
    g->courtesy_want[GAME_VIEWER(g)] = g->courtesy_count;
    g->pass_ready |= (u8)(1u << GAME_VIEWER(g));
    if (multi(g)) {
        int next = next_unready_human(g);
        if (next >= 0) {
            switch_viewer(g, next);
            g->courtesy_count = 0;
            set_player_status(g, "Courtesy pass? Choose 0-3 tiles");
            return;
        }
    }
    first_want = g->courtesy_want[next_human_from(g, 1)];
    for (seat = 0; seat < PLAYER_COUNT; ++seat) {
        int other = pair_of[seat], n;
        if (IS_HUMAN(g, seat) && IS_HUMAN(g, other))
            n = g->courtesy_want[seat] < g->courtesy_want[other] ? g->courtesy_want[seat] : g->courtesy_want[other];
        else if (IS_HUMAN(g, seat)) n = g->courtesy_want[seat];
        else if (IS_HUMAN(g, other)) n = g->courtesy_want[other];
        else n = first_want;
        g->courtesy_final[seat] = (u8)n;
        if (n && IS_HUMAN(g, seat)) any = 1;
    }
    g->pass_ready = 0;
    if (!any) { start_play(g); return; }
    /* People with nothing to swap are ready already. */
    for (seat = 0; seat < PLAYER_COUNT; ++seat)
        if (IS_HUMAN(g, seat) && !g->courtesy_final[seat]) g->pass_ready |= (u8)(1u << seat);
    g->phase = PHASE_COURTESY_SELECT;
    g->pass_selected_count = 0;
    if (!g->courtesy_final[GAME_VIEWER(g)]) switch_viewer(g, next_unready_human(g));
    g->courtesy_count = g->courtesy_final[GAME_VIEWER(g)];
    set_player_status(g, "Choose your courtesy tiles");
}
/* Any player may stop the second Charleston; everyone has to agree to it. */
void game_confirm_second_charleston(GameState *g,int yes) {
    if (yes && multi(g)) {
        int next;
        g->pass_ready |= (u8)(1u << GAME_VIEWER(g));
        next = next_unready_human(g);
        if (next >= 0) {
            switch_viewer(g, next);
            g->second_charleston = 0;
            set_player_status(g, "Second Charleston?");
            return;
        }
    }
    if(yes){g->second_charleston=1;begin_pass(g,PHASE_SECOND_LEFT);set_player_status(g,"Second Charleston: pass 3 LEFT");}
    else begin_courtesy(g);
}
void game_draw_for_player(GameState *g) {
    if(g->phase!=PHASE_PLAYER_DRAW)return;
    if(g->wall_pos>=g->wall_count){g->phase=PHASE_HAND_OVER;set_status(g,"The wall is empty. Hand over");return;}
    if(g->rack_count<RACK_SIZE) {
        g->rack[g->rack_count++]=g->wall[g->wall_pos++];
        g->self_draw_win_ready=1;
    }
    g->phase=PHASE_PLAYER_DISCARD;keep_cursor(g);set_player_status(g,"Your turn: discard a tile");
}
void game_confirm_player_discard(GameState *g) {
    int i, me;
    if(g->phase!=PHASE_PLAYER_DISCARD||g->rack_count<=0)return;
    me = GAME_VIEWER(g);
    push_discard(g,g->rack[g->selected],me);
    for(i=g->selected;i<g->rack_count-1;i++)g->rack[i]=g->rack[i+1];
    --g->rack_count;keep_cursor(g);g->phase=PHASE_AI_TURN;g->current_player=(u8)me;
    g->self_draw_win_ready=0;
    g->exchange_mode=0;
    queue_from(g, me + 1);
    set_status(g, multi(g) ? "Discarded" : "West is next");
    if (g->discard_count > 0) resolve_discard_claims(g,me);
    continue_after_claims(g);
}
void game_discard_selected(GameState *g) {
    if(g->phase==PHASE_PLAYER_DISCARD)game_confirm_player_discard(g);
    else if(g->phase==PHASE_PLAYER_DRAW)game_draw_for_player(g);
}
void game_advance_ai(GameState *g) {
    int seat, *n;
    if (!g || g->phase != PHASE_AI_TURN || g->view_mode != VIEW_RACK || g->handoff || g->call_window) return;
    if (g->ai_turns_remaining == 0) {
        begin_human_draw(g, next_human_from(g, g->ai_next_seat));
        return;
    }
    seat = g->ai_next_seat;
    if (IS_HUMAN(g, seat)) { begin_human_draw(g, seat); return; }
    n = hand_count(g,seat);
    if (g->wall_pos >= g->wall_count) {
        g->phase = PHASE_HAND_OVER;
        set_status(g,"The wall is empty. Hand over");
        return;
    }
    if (*n < RACK_SIZE) hand(g,seat)[(*n)++] = g->wall[g->wall_pos++];
    ai_exchange_exposed_jokers(g,seat);
    if (*n + seat_exposed_tile_count(g,seat) == RACK_SIZE &&
        finish_mahjongg_for_seat(g,seat,0,0)) return;
    ai_discard(g,seat);
    /* The next seat and queue are committed before claim resolution. A called
       exposure gets its own immediate discard, then play resumes after caller. */
    g->ai_next_seat = (u8)((seat + 1) % PLAYER_COUNT);
    --g->ai_turns_remaining;
    g->claim_resume_phase = (g->ai_turns_remaining > 0) ? PHASE_AI_TURN : PHASE_PLAYER_DRAW;
    g->current_player = (u8)seat;
    g->phase = PHASE_AI_TURN;
    if (g->discard_count > 0) resolve_discard_claims(g,seat);
    continue_after_claims(g);
}

static int same_face(Tile a, Tile b) {
    return a.suit == b.suit && a.value == b.value;
}

static int player_exposed_tile_count(const GameState *g) {
    int i, total=0;
    for (i=0; i<g->exposure_count[GAME_VIEWER(g)] && i<MAX_EXPOSURES; ++i)
        total += g->exposures[GAME_VIEWER(g)][i].count;
    return total;
}

static int analyze_player_hand(const GameState *g, const Tile *extra, int extra_count,
                               CardMatchResult *matches, int capacity) {
    Tile combined[RACK_SIZE];
    CardExposureGroup groups[MAX_EXPOSURES];
    int i,j,group_count=0,count;
    if (!g || extra_count < 0 || extra_count > 1 || g->rack_count + extra_count > RACK_SIZE)
        return 0;
    count=g->rack_count;
    for (i=0; i<g->rack_count; ++i) combined[i]=g->rack[i];
    for (i=0; i<extra_count; ++i) combined[count++]=extra[i];
    for (i=0; i<g->exposure_count[GAME_VIEWER(g)] && i<MAX_EXPOSURES; ++i) {
        const Exposure *source=&g->exposures[GAME_VIEWER(g)][i];
        CardExposureGroup *target=&groups[group_count++];
        if (source->count > 6) return 0;
        target->count=source->count;
        target->represented_tile=source->represented_tile;
        for (j=0; j<source->count; ++j) target->tiles[j]=source->tiles[j];
    }
    if (count + player_exposed_tile_count(g) != RACK_SIZE) return 0;
    return card_analyze_exact_exposed(combined,count,groups,group_count,matches,capacity);
}

/*
 * Before committing a discard call, prove that after making the exposure and
 * discarding one remaining rack tile, the 13-tile hand is still a subset of at
 * least one supported 2026 pattern. The next draw could then complete it.
 */
static int seat_exposed_tile_count(const GameState *g, int seat) {
    int i,total=0;
    for (i=0; i<g->exposure_count[seat] && i<MAX_EXPOSURES; ++i)
        total += g->exposures[seat][i].count;
    return total;
}

static int analyze_seat_hand(const GameState *g, int seat, const Tile *extra,
                             int extra_count, CardMatchResult *matches, int capacity) {
    Tile combined[RACK_SIZE];
    CardExposureGroup groups[MAX_EXPOSURES];
    Tile *source;
    int source_count,i,j,count,group_count=0;
    if (!g || seat<0 || seat>=PLAYER_COUNT || extra_count<0 || extra_count>1) return 0;
    source=hand((GameState *)g,seat);
    source_count=*hand_count((GameState *)g,seat);
    if (source_count+extra_count>RACK_SIZE) return 0;
    count=source_count;
    for (i=0;i<source_count;i++) combined[i]=source[i];
    for (i=0;i<extra_count;i++) combined[count++]=extra[i];
    for (i=0;i<g->exposure_count[seat] && i<MAX_EXPOSURES;i++) {
        const Exposure *e=&g->exposures[seat][i];
        CardExposureGroup *out=&groups[group_count++];
        if (e->count<3 || e->count>6) return 0;
        out->count=e->count;
        out->represented_tile=e->represented_tile;
        for (j=0;j<e->count;j++) out->tiles[j]=e->tiles[j];
    }
    if (count+seat_exposed_tile_count(g,seat)!=RACK_SIZE) return 0;
    return card_analyze_exact_exposed(combined,count,groups,group_count,matches,capacity);
}

static int seat_exposure_leaves_card_path(const GameState *g, int seat, Tile called,
                                           int group_size, const u8 *indices) {
    Tile remaining[RACK_SIZE],candidate[RACK_SIZE],*source;
    CardExposureGroup groups[MAX_EXPOSURES];
    CardMatchResult matches[8];
    u8 selected[RACK_SIZE]={0};
    int i,j,count=0,group_count=0,discard,source_count;
    if (!g || seat<0 || seat>=PLAYER_COUNT || !indices || group_size<3 || group_size>6 ||
        g->exposure_count[seat]>=MAX_EXPOSURES) return 0;
    source=hand((GameState *)g,seat);
    source_count=*hand_count((GameState *)g,seat);
    if (source_count+seat_exposed_tile_count(g,seat)!=RACK_SIZE-1) return 0;
    for (i=0;i<group_size-1;i++) {
        if (indices[i]>=source_count || selected[indices[i]]) return 0;
        selected[indices[i]]=1;
        if (source[indices[i]].suit!=SUIT_JOKER && !tile_same(source[indices[i]],called)) return 0;
    }
    for (i=0;i<source_count;i++) if (!selected[i]) remaining[count++]=source[i];
    for (i=0;i<g->exposure_count[seat];i++) {
        const Exposure *e=&g->exposures[seat][i];
        CardExposureGroup *out=&groups[group_count++];
        if (e->count<3 || e->count>6) return 0;
        out->count=e->count; out->represented_tile=e->represented_tile;
        for (j=0;j<e->count;j++) out->tiles[j]=e->tiles[j];
    }
    {
        CardExposureGroup *out=&groups[group_count++];
        out->count=(u8)group_size; out->represented_tile=called;
        for (i=0;i<group_size-1;i++) out->tiles[i]=source[indices[i]];
        out->tiles[group_size-1]=called;
    }
    for (discard=0;discard<count;discard++) {
        int candidate_count=0;
        for (i=0;i<count;i++) if (i!=discard) candidate[candidate_count++]=remaining[i];
        if (card_analyze_partial_exposed(candidate,candidate_count,groups,group_count,matches,8)>0) return 1;
    }
    return 0;
}

/* ----------------------------------------------------- calling discards
   Rules (NMJL): a discard may be called for a Pung, Kong, Quint or Sextet that
   is exposed at once, or for the tile that completes Mah Jongg (which may also
   make a pair or single). Only open (X) hands can call for an exposure, never
   for a pair; a discarded Joker can't be called. Mah Jongg beats an exposure;
   otherwise the player next in turn wins. The caller exposes, discards, and
   play continues to the caller's right. The window closes when the next
   player draws. A call is accepted when the exposed group (with any earlier
   exposures) still fits an open line on the card - otherwise the hand would
   be dead. */

/* Card lines (best first) that `seat` could still make after exposing the
   called tile with rack tiles `indices` as a group of `size`. */
static int seat_call_fits(const GameState *g, int seat, Tile called, int size,
                          const u8 *indices, CardFit *fits, int capacity) {
    CardExposureGroup groups[MAX_EXPOSURES + 1];
    Tile remaining[RACK_SIZE];
    u8 used[RACK_SIZE] = {0};
    const Tile *rack = hand((GameState *)g, seat);
    int count = *hand_count((GameState *)g, seat), n = 0, i, j, kept = 0;
    if (size < 3 || size > 6 || g->exposure_count[seat] >= MAX_EXPOSURES) return 0;
    for (i = 0; i < g->exposure_count[seat]; ++i) {
        const Exposure *e = &g->exposures[seat][i];
        groups[n].count = e->count; groups[n].represented_tile = e->represented_tile;
        for (j = 0; j < e->count; ++j) groups[n].tiles[j] = e->tiles[j];
        ++n;
    }
    groups[n].count = (u8)size; groups[n].represented_tile = called;
    for (i = 0; i < size - 1; ++i) {
        if (indices[i] >= count || used[indices[i]]) return 0;
        used[indices[i]] = 1;
        groups[n].tiles[i] = rack[indices[i]];
        if (rack[indices[i]].suit != SUIT_JOKER && !same_face(rack[indices[i]], called)) return 0;
    }
    groups[n].tiles[size - 1] = called;
    ++n;
    for (i = 0; i < count; ++i) if (!used[i]) remaining[kept++] = rack[i];
    return card_lines_for_exposures(remaining, kept, groups, n, fits, capacity);
}

/* The tiles a call would use: matching tiles first, then Jokers. */
static int call_tiles(const GameState *g, int seat, Tile called, int size, u8 indices[5]) {
    const Tile *rack = hand((GameState *)g, seat);
    int count = *hand_count((GameState *)g, seat), i, k = 0;
    for (i = 0; i < count && k < size - 1; ++i)
        if (rack[i].suit != SUIT_JOKER && same_face(rack[i], called)) indices[k++] = (u8)i;
    for (i = 0; i < count && k < size - 1; ++i)
        if (rack[i].suit == SUIT_JOKER) indices[k++] = (u8)i;
    return k == size - 1;
}

/* Can a person call this tile for an exposure? Picks the group size whose
   best card line uses the most of their tiles. *strong = they hold a pair or
   more of it (a Joker-only call is offered briefly). */
static int human_call_option(const GameState *g, int seat, Tile called, int *size_out,
                             u8 indices[5], int *strong, int *best_score) {
    const Tile *rack = hand((GameState *)g, seat);
    int count = *hand_count((GameState *)g, seat), i, naturals = 0, jokers = 0, size, found = 0;
    *best_score = -1;
    if (called.suit == SUIT_JOKER || g->exposure_count[seat] >= MAX_EXPOSURES ||
        count + seat_exposed_tile_count(g, seat) != RACK_SIZE - 1) return 0;
    for (i = 0; i < count; ++i) {
        if (rack[i].suit == SUIT_JOKER) ++jokers;
        else if (same_face(rack[i], called)) ++naturals;
    }
    if (naturals < 1 || naturals + jokers < 2) return 0;
    for (size = 3; size <= 6; ++size) {
        CardFit fits[1];
        u8 trial[5];
        if (naturals + jokers < size - 1 || count - (size - 1) < 1) continue;
        if (!call_tiles(g, seat, called, size, trial)) continue;
        /* Prefer a group of real tiles (a Joker in an exposure can be taken),
           then the group whose best card line uses most of the hand. */
        if (seat_call_fits(g, seat, called, size, trial, fits, 1) > 0) {
            int key = (naturals >= size - 1 ? 100 : 0) + fits[0].score;
            if (key > *best_score) {
                *best_score = key;
                *size_out = size;
                memcpy(indices, trial, 5);
                found = 1;
            }
        }
    }
    *strong = naturals >= 2;
    return found;
}

/* "Fits 5a 19b *46b" (starred lines marked) for the offered call. */
static void describe_fits(GameState *g, int seat, Tile called, int size) {
    CardFit fits[6];
    u8 indices[5];
    int n, i, len;
    g->claim_fits[0] = '\0';
    if (!call_tiles(g, seat, called, size, indices)) return;
    n = seat_call_fits(g, seat, called, size, indices, fits, 6);
    if (n <= 0) { snprintf(g->claim_fits, sizeof g->claim_fits, "Fits no open card line"); return; }
    len = snprintf(g->claim_fits, sizeof g->claim_fits, "Fits");
    for (i = 0; i < n && i < 4 && len < (int)sizeof g->claim_fits - 6; ++i) {
        int line = card_line_find(fits[i].row_index, fits[i].alternative);
        const CardLine *l = card_line_get(line);
        if (!l) continue;
        len += snprintf(g->claim_fits + len, sizeof g->claim_fits - (size_t)len, " %s%s",
                        game_is_starred(g, seat, line) ? "*" : "", l->label);
    }
    if (n > 4 && len < (int)sizeof g->claim_fits - 4)
        snprintf(g->claim_fits + len, sizeof g->claim_fits - (size_t)len, " ...");
}

static int find_ai_exposure_claim(const GameState *g, int seat, Tile called,
                                  int *group_size_out, u8 indices_out[5]) {
    Tile *rack;
    int count,i,size,natural_count=0,joker_count=0;
    u8 natural[ RACK_SIZE ],jokers[ RACK_SIZE ];
    if (!g || seat<0 || seat>=PLAYER_COUNT || called.suit==SUIT_JOKER) return 0;
    rack=hand((GameState *)g,seat);
    count=*hand_count((GameState *)g,seat);
    for (i=0;i<count;i++) {
        if (rack[i].suit==SUIT_JOKER) jokers[joker_count++]=(u8)i;
        else if (tile_same(rack[i],called)) natural[natural_count++]=(u8)i;
    }
    for (size=3;size<=6;size++) {
        int needed=size-1,minimum_natural,maximum_natural,natural_used;
        if (natural_count+joker_count<needed) continue;
        minimum_natural=needed-joker_count;
        if (minimum_natural<0) minimum_natural=0;
        maximum_natural=natural_count<needed?natural_count:needed;
        /* Tiles of the same face and Jokers are interchangeable for the
           meld identity. One representative per natural/Joker mix is enough. */
        for (natural_used=maximum_natural;natural_used>=minimum_natural;natural_used--) {
            int k=0,joker_used=needed-natural_used;
            for (i=0;i<natural_used;i++) indices_out[k++]=natural[i];
            for (i=0;i<joker_used;i++) indices_out[k++]=jokers[i];
            if (seat_exposure_leaves_card_path(g,seat,called,size,indices_out)) {
                *group_size_out=size;
                return 1;
            }
        }
    }
    /* Computers also call when the group fits a card line that already uses
       nearly all their tiles (AI_CALL_SCORE of the 13 after the call). */
    if (natural_count >= 2) {
        for (size=3;size<=4 && size-1<=natural_count;size++) {
            CardFit fits[1];
            int k;
            for (k=0;k<size-1;k++) indices_out[k]=natural[k];
            if (seat_call_fits(g,seat,called,size,indices_out,fits,1)>0 &&
                fits[0].score + size >= AI_CALL_SCORE) {
                *group_size_out=size;
                return 1;
            }
        }
    }
    return 0;
}

static void set_ai_queue_after_seat(GameState *g, int seat) {
    queue_from(g, seat + 1);
}

static int finish_mahjongg_for_seat(GameState *g, int seat, const Tile *extra, int extra_count) {
    CardMatchResult matches[8];
    if (analyze_seat_hand(g,seat,extra,extra_count,matches,8)<=0) return 0;
    g->winner_seat=(u8)seat;
    g->winning_points=matches[0].points;
    snprintf(g->winning_hand_id,sizeof(g->winning_hand_id),"%s",matches[0].hand_id);
    g->winning_alt=matches[0].alternative;
    snprintf(g->winning_notation,sizeof(g->winning_notation),"%s",matches[0].notation);
    g->claim_window_open=0; g->claim_is_mahjongg=0; g->self_draw_win_ready=0;
    g->claim_selected_count=0; g->exchange_mode=0; g->view_mode=VIEW_RACK;
    g->phase=PHASE_HAND_WON;
    if (IS_HUMAN(g,seat) && multi(g)) {
        char text[64];
        snprintf(text, sizeof text, "P%d %s: MAH JONGG!", g->player_number[seat], seat_word[seat]);
        set_status(g, text);
    } else {
        set_status(g,IS_HUMAN(g,seat)?"MAH JONGG!":
                         "Opponent declared MAH JONGG. Exact verified 2026 card match.");
    }
    return 1;
}

static int ai_discard_preserves_card_path(const GameState *g, int seat, int discard_index) {
    Tile candidate[RACK_SIZE],*rack=hand((GameState *)g,seat);
    CardExposureGroup groups[MAX_EXPOSURES];
    CardMatchResult matches[4];
    int count=*hand_count((GameState *)g,seat),i,j,n=0,group_count=0;
    for (i=0;i<count;i++) if (i!=discard_index) candidate[n++]=rack[i];
    for (i=0;i<g->exposure_count[seat];i++) {
        const Exposure *e=&g->exposures[seat][i];
        CardExposureGroup *out=&groups[group_count++];
        out->count=e->count; out->represented_tile=e->represented_tile;
        for (j=0;j<e->count;j++) out->tiles[j]=e->tiles[j];
    }
    return card_analyze_partial_exposed(candidate,n,groups,group_count,matches,4)>0;
}

static void ai_discard_after_exposure(GameState *g, int seat) {
    Tile *rack=hand(g,seat);
    int count=*hand_count(g,seat),i,best=-1,best_score=10000;
    for (i=0;i<count;i++) {
        int score=ai_tile_score(rack,count,i);
        if (score<best_score && ai_discard_preserves_card_path(g,seat,i)) {
            best=i; best_score=score;
        }
    }
    if (best<0) { ai_discard(g,seat); return; }
    push_discard(g,rack[best],seat);
    for (i=best;i<count-1;i++) rack[i]=rack[i+1];
    --(*hand_count(g,seat));
}

static int commit_ai_exposure(GameState *g, int seat, Tile called,
                              int group_size, const u8 *indices) {
    Exposure *e;
    Tile *rack=hand(g,seat);
    int *count=hand_count(g,seat),i,j;
    u8 sorted[5];
    CardFit fits[1];
    if (g->exposure_count[seat]>=MAX_EXPOSURES ||
        seat_call_fits(g,seat,called,group_size,indices,fits,1)<=0) return 0;
    e=&g->exposures[seat][g->exposure_count[seat]++];
    e->count=(u8)group_size; e->represented_tile=called;
    e->source_seat=g->pending_discard_owner;
    e->called_tile_index=(u8)(g->discard_count-1);
    for (i=0;i<group_size-1;i++) { e->tiles[i]=rack[indices[i]]; sorted[i]=indices[i]; }
    e->tiles[group_size-1]=called;
    for (i=0;i<group_size-1;i++) for (j=i+1;j<group_size-1;j++)
        if (sorted[j]>sorted[i]) { u8 t=sorted[i]; sorted[i]=sorted[j]; sorted[j]=t; }
    for (i=0;i<group_size-1;i++) {
        int idx=sorted[i];
        for (j=idx;j<*count-1;j++) rack[j]=rack[j+1];
        --(*count);
    }
    if (g->discard_count>0) --g->discard_count;
    g->pending_discard=called; g->pending_discard_owner=(u8)g->current_player;
    g->claim_window_open=0; g->claim_is_mahjongg=0; g->self_draw_win_ready=0;
    g->phase=PHASE_AI_TURN;
    ai_exchange_exposed_jokers(g,seat);
    ai_discard_after_exposure(g,seat); /* The call requires an immediate safe discard. */
    g->current_player=(u8)seat;
    set_ai_queue_after_seat(g,seat);
    {
        char text[64], name[4];
        tile_label(called, name);
        snprintf(text, sizeof text, "%s called %s for a %s", seat_word[seat], name,
                 group_size == 3 ? "Pung" : group_size == 4 ? "Kong" : group_size == 5 ? "Quint" : "Sextet");
        set_status(g, text);
    }
    return 1;
}

/* Resolve all claims for the latest discard. Mah Jongg has priority over an
   exposure; among equal claim types, the next player in turn order has
   priority. The scan is resumable: when a person is offered the tile and lets
   it go, scanning continues with the next seat (claim_stage / claim_k). */
static int offer_claim(GameState *g, Tile tile, int owner_seat, int claimant_seat, int allow_mahjongg);
static int open_call_window(GameState *g);
static void continue_after_claims(GameState *g);
static void scan_claims(GameState *g) {
    int guard=0;
    while (guard++<PLAYER_COUNT*2) {
        Tile called;
        int owner=g->claim_owner,k,seat,restart=0;
        if (g->discard_count<=0) return;
        called=g->discards[g->discard_count-1];
        if (called.suit==SUIT_JOKER) return;
        /* First scan every seat for Mah Jongg, regardless of exposure options. */
        if (g->claim_stage==0) {
            for (k=g->claim_k;k<3;k++) {
                CardMatchResult matches[8];
                seat=(owner+1+k)%PLAYER_COUNT;
                if (IS_HUMAN(g,seat) && multi(g) && !(g->callers & (1u << seat))) continue;
                if (analyze_seat_hand(g,seat,&called,1,matches,8)<=0) continue;
                if (IS_HUMAN(g,seat)) {
                    g->claim_k=(u8)k;
                    if (offer_claim(g,called,owner,seat,1)) return;
                } else {
                    int *winner_count;
                    finish_mahjongg_for_seat(g,seat,&called,1);
                    winner_count=hand_count(g,seat);
                    if (*winner_count<RACK_SIZE) hand(g,seat)[(*winner_count)++]=called;
                    --g->discard_count;
                    return;
                }
            }
            g->claim_stage=1; g->claim_k=0;
        }
        /* Then scan for exposures in turn order. */
        for (k=g->claim_k;k<3;k++) {
            int group_size=0;
            u8 indices[5]={0};
            seat=(owner+1+k)%PLAYER_COUNT;
            if (IS_HUMAN(g,seat)) {
                if (g->claim_declined & (1u << seat)) continue;   /* let it go already */
                if (multi(g) && !(g->callers & (1u << seat))) continue;  /* didn't call */
                g->claim_k=(u8)k;
                if (offer_claim(g,called,owner,seat,0)) return;
                if (multi(g)) {                                    /* called, but can't */
                    char text[64], name[4];
                    tile_label(called, name);
                    snprintf(text, sizeof text, "P%d %s can't call that %s", g->player_number[seat], seat_word[seat], name);
                    set_status(g, text);
                }
            } else if (find_ai_exposure_claim(g,seat,called,&group_size,indices)) {
                g->pending_discard=called;
                g->pending_discard_owner=(u8)owner;
                g->current_player=(u8)owner;
                if (!commit_ai_exposure(g,seat,called,group_size,indices)) return;
                /* The caller discarded at once: claims on that tile (in pass
                   and play the call window opens again for it). */
                g->claim_owner=(u8)seat; g->claim_stage=0; g->claim_k=0; g->claim_declined=0;
                if (open_call_window(g)) return;
                restart=1;
                break;
            }
        }
        if (!restart) return;
    }
}
static void resolve_discard_claims(GameState *g, int owner_seat) {
    if (!g || g->discard_count<=0) return;
    g->claim_owner=(u8)owner_seat; g->claim_stage=0; g->claim_k=0; g->claim_declined=0;
    if (open_call_window(g)) return;
    scan_claims(g);
}

/* Pass and play: a short window after each discard in which any person
   (except the one who discarded it) taps to call it, like calling out at the
   table. Nobody's tiles are shown. Claims are settled when it closes. */
static int open_call_window(GameState *g) {
    int seat;
    if (!multi(g) || g->discard_count <= 0 || g->discards[g->discard_count-1].suit == SUIT_JOKER) return 0;
    for (seat = 0; seat < PLAYER_COUNT; ++seat)
        if (IS_HUMAN(g, seat) && seat != g->claim_owner) break;
    if (seat == PLAYER_COUNT) return 0;
    g->call_window = g->call_frames ? g->call_frames : GAME_CALL_WAIT_FRAMES;
    g->callers = 0;
    return 1;
}
static void close_call_window(GameState *g) {
    g->call_window = 0;
    scan_claims(g);
    continue_after_claims(g);
}
void game_call(GameState *g, int seat) {
    if (!g || !g->call_window || seat < 0 || seat >= PLAYER_COUNT || !IS_HUMAN(g, seat) ||
        seat == g->claim_owner) return;
    g->callers |= (u8)(1u << seat);
    if (g->call_window > GAME_CALL_AFTER_TAP) g->call_window = GAME_CALL_AFTER_TAP;
}
void game_call_window_done(GameState *g) {
    if (g && g->call_window) close_call_window(g);
}
void game_tick(GameState *g) {
    if (!g) return;
    if (g->call_window && --g->call_window == 0) close_call_window(g);
    if (g->phase == PHASE_CLAIM_WINDOW && g->claim_timer && !g->handoff &&
        g->view_mode == VIEW_RACK && --g->claim_timer == 0)
        game_close_claim_window(g);
}

static int finish_mahjongg(GameState *g, const Tile *extra, int extra_count) {
    CardMatchResult matches[8];
    int found;
    if (!g) return 0;
    found=analyze_player_hand(g,extra,extra_count,matches,8);
    if (found <= 0) return 0;
    g->winner_seat = GAME_VIEWER(g);
    g->winning_points = matches[0].points;
    snprintf(g->winning_hand_id, sizeof(g->winning_hand_id), "%s", matches[0].hand_id);
    g->winning_alt = matches[0].alternative;
    snprintf(g->winning_notation, sizeof(g->winning_notation), "%s", matches[0].notation);
    g->win_by_discard = (u8)!g->self_draw_win_ready;      /* a discard completed the hand */
    g->claim_window_open = 0;
    g->claim_is_mahjongg = 0;
    g->self_draw_win_ready = 0;
    g->claim_selected_count = 0;
    g->exchange_mode = 0;
    g->view_mode = VIEW_RACK;
    g->phase = PHASE_HAND_WON;
    set_player_status(g, "MAH JONGG!");
    return 1;
}

int game_declare_mahjongg(GameState *g) {
    if (!g || g->phase != PHASE_PLAYER_DISCARD || !g->self_draw_win_ready ||
        g->rack_count + player_exposed_tile_count(g) != RACK_SIZE) return 0;
    return finish_mahjongg(g,0,0);
}

int game_claim_mahjongg(GameState *g) {
    Tile winning_tile;
    if (!g || g->phase != PHASE_CLAIM_WINDOW || !g->claim_window_open ||
        !g->claim_is_mahjongg ||
        g->rack_count + player_exposed_tile_count(g) != RACK_SIZE - 1 ||
        g->discard_count <= 0 ||
        !same_face(g->discards[g->discard_count - 1], g->pending_discard)) return 0;
    winning_tile=g->pending_discard;
    if (!finish_mahjongg(g,&winning_tile,1)) return 0;
    if (g->rack_count < RACK_SIZE) g->rack[g->rack_count++] = winning_tile;
    --g->discard_count;
    return 1;
}

int game_can_claim_exposure(const Tile *rack, int rack_count, Tile called,
                            int group_size, const u8 *indices) {
    int i, j;
    if (!rack || !indices || group_size < 3 || group_size > 6) return 0;
    if (called.suit == SUIT_JOKER) return 0; /* discarded jokers are dead tiles */
    for (i = 0; i < group_size - 1; ++i) {
        if (indices[i] >= rack_count) return 0;
        for (j = 0; j < i; ++j) if (indices[j] == indices[i]) return 0;
        if (rack[indices[i]].suit == SUIT_JOKER) continue;
        if (!same_face(rack[indices[i]], called)) return 0;
    }
    /* The called natural tile itself anchors the group; jokers may fill the rest. */
    return 1;
}

int game_claim_has_option(const GameState *g, Tile called, int group_size) {
    int i, matching=0, jokers=0;
    if (!g || called.suit == SUIT_JOKER || group_size < 3 || group_size > 6) return 0;
    if (g->exposure_count[GAME_VIEWER(g)] >= MAX_EXPOSURES) return 0;
    for (i=0; i<g->rack_count; ++i) {
        if (g->rack[i].suit == SUIT_JOKER) ++jokers;
        else if (same_face(g->rack[i],called)) ++matching;
    }
    if (!((matching + jokers >= group_size - 1) && (g->rack_count >= group_size - 1) && matching >= 1))
        return 0;
    {
        CardFit fits[1];
        u8 indices[5];
        if (!call_tiles(g, GAME_VIEWER(g), called, group_size, indices)) return 0;
        return seat_call_fits(g, GAME_VIEWER(g), called, group_size, indices, fits, 1) > 0;
    }
}

/* Offer the latest discard to a person (claimant_seat), if the card allows
   them a call or it completes their hand. The DS is handed to them first in
   pass and play. allow_mahjongg = 0 offers exposures only. */
static int offer_claim(GameState *g, Tile tile, int owner_seat, int claimant_seat, int allow_mahjongg) {
    int possible=0, mahjongg_possible=0, selected_size=3, strong=0;
    u8 claim_indices[5];
    CardMatchResult matches[8];
    if (!g || owner_seat < 0 || owner_seat >= PLAYER_COUNT ||
        claimant_seat < 0 || claimant_seat >= PLAYER_COUNT ||
        owner_seat == claimant_seat || tile.suit == SUIT_JOKER ||
        g->claim_window_open || !IS_HUMAN(g, claimant_seat) ||
        (g->phase != PHASE_AI_TURN && g->phase != PHASE_PLAYER_DRAW) ||
        g->discard_count <= 0 ||
        !same_face(g->discards[g->discard_count-1],tile)) return 0;
    {
        int best_score;
        if (human_call_option(g,claimant_seat,tile,&selected_size,claim_indices,&strong,&best_score))
            possible=1;
    }
    if (allow_mahjongg && analyze_seat_hand(g,claimant_seat,&tile,1,matches,8) > 0) {
        mahjongg_possible = 1;
        possible = 1;
    }
    if (!possible) return 0;
    switch_viewer(g, claimant_seat);
    g->pending_discard = tile;
    g->pending_discard_owner = (u8)owner_seat;
    g->claim_window_for_seat = (u8)claimant_seat;
    g->claim_window_open = 1;
    g->claim_is_mahjongg = (u8)(mahjongg_possible != 0);
    g->claim_group_size = (u8)selected_size;
    g->claim_selected_count = 0;
    memset(g->claim_selected,0,sizeof(g->claim_selected));
    g->phase = PHASE_CLAIM_WINDOW;
    /* A call with only one matching tile (plus Jokers) passes by itself after
       the menu's call time unless taken - like a real table, where the next player
       goes on. A pair, a Mah Jongg tile, or a pass-and-play call waits. */
    g->claim_timer = (mahjongg_possible || strong || multi(g)) ? 0 : g->call_frames;
    if (mahjongg_possible) {
        g->claim_fits[0] = '\0';
        set_player_status(g, "That tile completes your hand!");
    } else {
        describe_fits(g, claimant_seat, tile, selected_size);
        set_player_status(g, g->claim_fits);
    }
    return 1;
}
int game_offer_discard_claim(GameState *g, Tile tile, int owner_seat, int claimant_seat) {
    if (!g) return 0;
    /* Called directly: letting it go continues with the seats after them. */
    g->claim_owner = (u8)owner_seat;
    g->claim_stage = 1;
    g->claim_k = (u8)((claimant_seat - owner_seat - 1 + 2 * PLAYER_COUNT) % PLAYER_COUNT);
    g->claim_declined = 0;
    return offer_claim(g, tile, owner_seat, claimant_seat, 1);
}

int game_claim_discard(GameState *g, int group_size, const u8 *indices) {
    Exposure *e;
    int i, j;
    u8 sorted[5];
    if (!g || !g->claim_window_open || g->claim_window_for_seat != GAME_VIEWER(g) ||
        g->phase != PHASE_CLAIM_WINDOW || g->claim_is_mahjongg ||
        g->discard_count <= 0 ||
        !same_face(g->discards[g->discard_count-1],g->pending_discard) ||
        g->exposure_count[GAME_VIEWER(g)] >= MAX_EXPOSURES ||
        !game_can_claim_exposure(g->rack, g->rack_count, g->pending_discard,
                                 group_size, indices)) return 0;
    {
        CardFit fits[1];
        if (seat_call_fits(g, GAME_VIEWER(g), g->pending_discard, group_size, indices, fits, 1) <= 0) {
            set_player_status(g, "That group fits no open card line");
            return 0;
        }
    }
    e = &g->exposures[GAME_VIEWER(g)][g->exposure_count[GAME_VIEWER(g)]++];
    e->count = (u8)group_size;
    e->represented_tile = g->pending_discard;
    e->source_seat = g->pending_discard_owner;
    e->called_tile_index = (u8)(g->discard_count - 1);
    for (i = 0; i < group_size - 1; ++i) e->tiles[i] = g->rack[indices[i]];
    e->tiles[group_size - 1] = g->pending_discard;
    /* Remove selected rack tiles in descending index order. */
    for (i = 0; i < group_size - 1; ++i) sorted[i] = indices[i];
    for (i = 0; i < group_size - 1; ++i) {
        for (j = i + 1; j < group_size - 1; ++j)
            if (sorted[j] > sorted[i]) {
                u8 t = sorted[i]; sorted[i] = sorted[j]; sorted[j] = t;
            }
    }
    for (i = 0; i < group_size - 1; ++i) {
        int idx = sorted[i];
        for (j = idx; j < g->rack_count - 1; ++j) g->rack[j] = g->rack[j + 1];
        --g->rack_count;
    }
    if (g->discard_count > 0 && same_face(g->discards[g->discard_count-1],g->pending_discard))
        --g->discard_count;
    g->claim_window_open = 0;
    g->claim_is_mahjongg = 0;
    g->claim_selected_count = 0;
    g->claim_timer = 0;
    g->self_draw_win_ready = 0;
    g->phase = PHASE_PLAYER_DISCARD;
    g->current_player = GAME_VIEWER(g);
    keep_cursor(g);
    queue_from(g, GAME_VIEWER(g) + 1);
    set_player_status(g, "Called! Now discard a tile");
    return 1;
}

void game_claim_adjust_group(GameState *g, int delta) {
    int n;
    if (!g || g->phase != PHASE_CLAIM_WINDOW || g->claim_is_mahjongg) return;
    n = (int)g->claim_group_size + delta;
    if (n < 3) n = 3;
    if (n > 6) n = 6;
    g->claim_group_size = (u8)n;
    g->claim_selected_count = 0;
    g->claim_timer = 0;                      /* the player is choosing: stop the clock */
    memset(g->claim_selected,0,sizeof(g->claim_selected));
    describe_fits(g, GAME_VIEWER(g), g->pending_discard, n);
    set_player_status(g, g->claim_fits);
}

void game_claim_toggle_tile(GameState *g, int index) {
    int i, max;
    if (!g || g->phase != PHASE_CLAIM_WINDOW || g->claim_is_mahjongg ||
        index < 0 || index >= g->rack_count) return;
    if (g->rack[index].suit != SUIT_JOKER &&
        !same_face(g->rack[index],g->pending_discard)) return;
    for (i=0;i<g->claim_selected_count;i++) {
        if (g->claim_selected[i] == index) {
            for (;i<g->claim_selected_count-1;i++)
                g->claim_selected[i] = g->claim_selected[i+1];
            --g->claim_selected_count;
            return;
        }
    }
    max = g->claim_group_size - 1;
    g->claim_timer = 0;
    if (g->claim_selected_count < max)
        g->claim_selected[g->claim_selected_count++] = (u8)index;
}

/* Y: call. Tiles the player didn't choose are filled in (matching tiles
   first, then Jokers). */
int game_claim_confirm(GameState *g) {
    int i;
    if (!g || g->phase != PHASE_CLAIM_WINDOW) return 0;
    if (g->claim_is_mahjongg) return game_claim_mahjongg(g);
    for (i = 0; i < 2 && g->claim_selected_count < g->claim_group_size - 1; ++i) {
        int k;
        for (k = 0; k < g->rack_count && g->claim_selected_count < g->claim_group_size - 1; ++k) {
            int taken = 0, j;
            Tile t = g->rack[k];
            if (i == 0 ? (t.suit == SUIT_JOKER || !same_face(t, g->pending_discard)) : t.suit != SUIT_JOKER) continue;
            for (j = 0; j < g->claim_selected_count; ++j) if (g->claim_selected[j] == k) taken = 1;
            if (!taken) g->claim_selected[g->claim_selected_count++] = (u8)k;
        }
    }
    if (g->claim_selected_count != g->claim_group_size - 1) return 0;
    return game_claim_discard(g,g->claim_group_size,g->claim_selected);
}

static int exposure_has_joker(const Exposure *exposure) {
    int i;
    for (i=0; i<exposure->count; ++i)
        if (exposure->tiles[i].suit == SUIT_JOKER) return 1;
    return 0;
}

/* Exposure navigation is flattened in E, S, W, N order. */
static int find_exchange_target(const GameState *g, int start_flat, int direction,
                                int *seat_out, int *exposure_out) {
    int total = PLAYER_COUNT * MAX_EXPOSURES;
    int step;
    if (!g || !seat_out || !exposure_out || (direction != 1 && direction != -1)) return 0;
    for (step=0; step<total; ++step) {
        int flat = (start_flat + direction * step) % total;
        int seat, exposure;
        if (flat < 0) flat += total;
        seat = flat / MAX_EXPOSURES;
        exposure = flat % MAX_EXPOSURES;
        if (exposure < g->exposure_count[seat] &&
            exposure_has_joker(&g->exposures[seat][exposure])) {
            *seat_out = seat;
            *exposure_out = exposure;
            return 1;
        }
    }
    return 0;
}

int game_exchange_exposure_joker(GameState *g, int seat, int exposure_index,
                                 int joker_position, int rack_index) {
    Exposure *e;
    Tile replacement, joker;
    if (!g || g->phase != PHASE_PLAYER_DISCARD ||
        seat < 0 || seat >= PLAYER_COUNT ||
        exposure_index < 0 || exposure_index >= g->exposure_count[seat] ||
        rack_index < 0 || rack_index >= g->rack_count) return 0;
    e = &g->exposures[seat][exposure_index];
    if (joker_position < 0 || joker_position >= e->count) return 0;
    joker = e->tiles[joker_position];
    replacement = g->rack[rack_index];
    if (joker.suit != SUIT_JOKER || replacement.suit == SUIT_JOKER ||
        !same_face(replacement, e->represented_tile))
        return 0;
    e->tiles[joker_position] = replacement;
    g->rack[rack_index] = joker;
    set_status(g, "Joker exchanged from exposure");
    return 1;
}

int game_exchange_begin(GameState *g) {
    int seat, exposure;
    if (!g || g->phase != PHASE_PLAYER_DISCARD) return 0;
    if (!find_exchange_target(g, 0, 1, &seat, &exposure)) {
        set_status(g,"No exposed Joker available to exchange");
        return 0;
    }
    g->exchange_mode=1;
    g->exchange_seat=(u8)seat;
    g->exchange_exposure=(u8)exposure;
    g->exchange_joker_position=0;
    while (g->exchange_joker_position < g->exposures[seat][exposure].count &&
           g->exposures[seat][exposure].tiles[g->exchange_joker_position].suit != SUIT_JOKER)
        ++g->exchange_joker_position;
    set_status(g,"Joker swap: pick your matching tile");
    return 1;
}

void game_exchange_end(GameState *g) {
    if (!g) return;
    g->exchange_mode=0;
    set_status(g,"Joker exchange cancelled");
}

void game_exchange_move_exposure(GameState *g,int delta) {
    int total, current, next, seat, exposure;
    if (!g || !g->exchange_mode || (delta != 1 && delta != -1)) return;
    total = PLAYER_COUNT * MAX_EXPOSURES;
    current = (int)g->exchange_seat * MAX_EXPOSURES + (int)g->exchange_exposure;
    next = (current + delta + total) % total;
    if (!find_exchange_target(g,next,delta,&seat,&exposure)) return;
    g->exchange_seat=(u8)seat;
    g->exchange_exposure=(u8)exposure;
    g->exchange_joker_position=0;
    while (g->exchange_joker_position < g->exposures[seat][exposure].count &&
           g->exposures[seat][exposure].tiles[g->exchange_joker_position].suit != SUIT_JOKER)
        ++g->exchange_joker_position;
}

void game_exchange_move_joker(GameState *g,int delta) {
    int seat,e,p,start;
    if (!g || !g->exchange_mode) return;
    seat = g->exchange_seat;
    e = g->exchange_exposure;
    if (seat >= PLAYER_COUNT || e >= g->exposure_count[seat]) return;
    start=g->exchange_joker_position;
    for (p=1;p<=g->exposures[seat][e].count;p++) {
        int count = g->exposures[seat][e].count;
        int candidate=(start+delta*p+count*2)%count;
        if (g->exposures[seat][e].tiles[candidate].suit==SUIT_JOKER) {
            g->exchange_joker_position=(u8)candidate;
            return;
        }
    }
}

int game_exchange_confirm(GameState *g,int rack_index) {
    int ok;
    if (!g || !g->exchange_mode) return 0;
    ok=game_exchange_exposure_joker(g,g->exchange_seat,g->exchange_exposure,
                                    g->exchange_joker_position,rack_index);
    if (ok) g->exchange_mode=0;
    return ok;
}

/* Let the offered discard go: later seats may still call it, then play on. */
void game_close_claim_window(GameState *g) {
    if (!g) return;
    g->claim_window_open = 0;
    g->claim_is_mahjongg = 0;
    g->claim_selected_count = 0;
    g->claim_timer = 0;
    if (g->phase == PHASE_CLAIM_WINDOW) {
        g->phase = PHASE_AI_TURN;               /* placeholder while scanning on */
        g->claim_declined |= (u8)(1u << GAME_VIEWER(g));
        ++g->claim_k;
        scan_claims(g);
        if (g->phase == PHASE_CLAIM_WINDOW || g->phase == PHASE_HAND_WON) return;
        continue_after_claims(g);
        if (g->phase == PHASE_AI_TURN) set_status(g,"Discard passed");
        else if (!multi(g)) set_status(g,"Discard passed. Your turn to draw");
    }
}

/* Sort South's rack. Not while calling a discard (chosen tiles are by index). */
void game_sort_rack(GameState *g){
    if(!g || g->phase==PHASE_CLAIM_WINDOW || g->exchange_mode) return;
    tiles_sort(g->rack,g->rack_count);
    g->selected=0; g->swap_pending=0; g->pass_selected_count=0;
    set_status(g,"Rack sorted");
}
/* The card opens where it was last left (the line list keeps its place). */
void game_open_typed_card(GameState *g){g->return_view_mode=VIEW_RACK;g->view_mode=VIEW_TYPED_CARD;g->typed_card_detail=0;if(g->typed_card_index>=card_line_count())g->typed_card_index=0;set_status(g,"2026 card");}
/* Up/Down: the next line within the current section of the card. */
void game_typed_card_move(GameState *g,int d){
    const CardLine *line=card_line_get(g->typed_card_index);
    int cat=line?line->category:0, first=card_category_first_line(cat), n=(int)g->typed_card_index+d;
    int last=first+card_category_line_count(cat)-1;
    if(n<first)n=first;
    if(n>last)n=last;
    g->typed_card_index=(u8)n;
}
/* L/R: the first line of the previous / next section (wraps around). */
void game_typed_card_category(GameState *g,int d){
    const CardLine *line=card_line_get(g->typed_card_index);
    int count=card_category_count(), cat=((line?line->category:0)+d%count+count)%count;
    g->typed_card_index=(u8)card_category_first_line(cat);
}
void game_typed_card_toggle_detail(GameState *g){g->typed_card_detail=!g->typed_card_detail;}
void game_close_overlay(GameState *g){g->view_mode=g->return_view_mode;if(g->view_mode==VIEW_ANALYSIS)g->view_mode=VIEW_RACK;g->return_view_mode=VIEW_RACK;set_status(g,"Returned to previous screen");}
void game_open_analysis(GameState *g){g->return_view_mode=VIEW_RACK;g->view_mode=VIEW_ANALYSIS;set_status(g,"2026 card hand analysis");}

/* Stylus drag: move rack tile `from` to position `to`; the cursor and any
   chosen tiles keep pointing at the same tiles. */
static int moved_index(int i, int from, int to) {
    if (i == from) return to;
    if (from < to && i > from && i <= to) return i - 1;
    if (to < from && i >= to && i < from) return i + 1;
    return i;
}
void game_move_tile(GameState *g, int from, int to) {
    Tile t; int i;
    if (!g || from < 0 || from >= g->rack_count || to < 0 || to >= g->rack_count || from == to) return;
    t = g->rack[from];
    if (from < to) for (i = from; i < to; ++i) g->rack[i] = g->rack[i + 1];
    else for (i = from; i > to; --i) g->rack[i] = g->rack[i - 1];
    g->rack[to] = t;
    g->selected = moved_index(g->selected, from, to);
    for (i = 0; i < g->pass_selected_count; ++i) g->pass_selected[i] = (u8)moved_index(g->pass_selected[i], from, to);
    for (i = 0; i < g->claim_selected_count; ++i) g->claim_selected[i] = (u8)moved_index(g->claim_selected[i], from, to);
}

/* Stars: each player bookmarks up to 3 card lines to keep in view. */
int game_star_count(const GameState *g, int seat) {
    int k, n = 0;
    if (!g || seat < 0 || seat >= PLAYER_COUNT) return 0;
    for (k = 0; k < 3; ++k) if (g->starred[seat][k]) ++n;
    return n;
}
int game_is_starred(const GameState *g, int seat, int line) {
    int k;
    if (!g || seat < 0 || seat >= PLAYER_COUNT) return 0;
    for (k = 0; k < 3; ++k) if (g->starred[seat][k] == line + 1) return 1;
    return 0;
}
int game_toggle_star(GameState *g, int line) {
    int k, me;
    if (!g || line < 0 || line >= card_line_count()) return 0;
    me = GAME_VIEWER(g);
    for (k = 0; k < 3; ++k)
        if (g->starred[me][k] == line + 1) {
            for (; k < 2; ++k) g->starred[me][k] = g->starred[me][k + 1];
            g->starred[me][2] = 0;
            set_status(g, "Star removed");
            return 0;
        }
    for (k = 0; k < 3; ++k)
        if (!g->starred[me][k]) {
            g->starred[me][k] = (u8)(line + 1);
            set_status(g, "Starred: shown on the table screen");
            return 1;
        }
    set_status(g, "3 stars already: unstar one first");
    return -1;
}
