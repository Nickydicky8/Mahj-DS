#include "game.h"
#include "card_analyzer.h"
#include <stdio.h>
#include <string.h>

static Tile *hand(GameState *g, int seat) { return seat == 1 ? g->rack : g->opponents[seat]; }
static int *hand_count(GameState *g, int seat) { return seat == 1 ? &g->rack_count : &g->opponent_counts[seat]; }
static void set_status(GameState *g, const char *s) { snprintf(g->status, sizeof(g->status), "%s", s); }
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
static void ai_choose_n(GameState *g, int seat, int count, int blind_required, Tile out[3]) {
    Tile *h=hand(g,seat); int *n=hand_count(g,seat); u8 ix[3]; int k,i,best,score;
    int blind_picks=0;
    if (blind_required) {
        for (i=0;i<*n;i++) if (g->blind_eligible[seat][i]) { blind_picks=1; break; }
    }
    for(k=0;k<count;k++) {
        best=-1; score=10000;
        for(i=0;i<*n;i++) {
            int used=0,j;
            for(j=0;j<k;j++) if(ix[j]==i) used=1;
            if (used || h[i].suit == SUIT_JOKER) continue;
            if (k < blind_picks) {
                if (!g->blind_eligible[seat][i]) continue;
            } else if (blind_picks && g->blind_eligible[seat][i]) {
                continue;
            }
            if (ai_tile_score(h,*n,i)<score) { best=i; score=ai_tile_score(h,*n,i); }
        }
        /* Defensive fallback if an unusually small hand has too few non-blind tiles. */
        if (best < 0) {
            for(i=0;i<*n;i++) {
                int used=0,j;
                for(j=0;j<k;j++) if(ix[j]==i) used=1;
                if(!used && h[i].suit != SUIT_JOKER && ai_tile_score(h,*n,i)<score) { best=i; score=ai_tile_score(h,*n,i); }
            }
        }
        ix[k]=(u8)(best<0?0:best);
    }
    remove_tiles(h,n,ix,count,out);
}
static void do_pass(GameState *g, int offset, int count) {
    Tile outgoing[PLAYER_COUNT][3]; int seat,recipient;
    int blind_phase = (g->phase == PHASE_CHARLESTON_LEFT || g->phase == PHASE_SECOND_RIGHT);
    int across_phase = (g->phase == PHASE_CHARLESTON_ACROSS || g->phase == PHASE_SECOND_ACROSS);
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        if(seat==1) {
            u8 ix[3], sorted[3]; int k,j,tmp;
            for(k=0;k<count;k++) ix[k]=g->pass_selected[k], sorted[k]=ix[k];
            for(k=0;k<count;k++) for(j=k+1;j<count;j++) if(sorted[j]<sorted[k]) {
                tmp=sorted[k]; sorted[k]=sorted[j]; sorted[j]=(u8)tmp;
            }
            for(k=0;k<count;k++) outgoing[seat][k]=g->rack[ix[k]];
            for(k=0;k<count;k++) {
                int idx=(int)sorted[k]-k;
                for(j=idx;j<g->rack_count-1;j++) {
                    g->rack[j]=g->rack[j+1];
                    g->blind_eligible[seat][j]=g->blind_eligible[seat][j+1];
                }
                --g->rack_count;
            }
            memset(&g->blind_eligible[seat][g->rack_count],0,
                   (RACK_SIZE-g->rack_count)*sizeof(u8));
        } else ai_choose_n(g,seat,count,blind_phase,outgoing[seat]);
        memset(g->blind_eligible[seat],0,sizeof(g->blind_eligible[seat]));
    }
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        recipient=(seat+offset)%PLAYER_COUNT;
        if(recipient==1) {
            int start=g->rack_count;
            insert_tiles(g->rack,&g->rack_count,outgoing[seat],count);
            if(offset==2 && across_phase) {
                int k; for(k=0;k<count;k++) g->blind_eligible[1][start+k]=1;
            }
        } else {
            int start=*hand_count(g,recipient);
            insert_tiles(hand(g,recipient),hand_count(g,recipient),outgoing[seat],count);
            if(offset==2 && across_phase) {
                int k; for(k=0;k<count;k++) g->blind_eligible[recipient][start+k]=1;
            }
        }
    }
    g->pass_selected_count=0; memset(g->pass_selected,0,sizeof(g->pass_selected));
}
static void begin_pass(GameState *g, int phase) {
    g->phase=(u8)phase; g->pass_selected_count=0; g->blind_config=0;
    memset(g->pass_selected,0,sizeof(g->pass_selected));
}
static int ai_exchange_exposed_jokers(GameState *g, int seat) {
    Tile *rack=hand(g,seat);
    int *rack_count=hand_count(g,seat);
    int exposure_seat,e,t,exchanged=0;
    if (!g || seat<0 || seat>=PLAYER_COUNT || seat==1) return 0;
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

static void ai_discard(GameState *g, int seat) {
    Tile *h=hand(g,seat); int *n=hand_count(g,seat); int i,best=0,score=10000;
    for(i=0;i<*n;i++) {
        int s=ai_tile_score(h,*n,i);
        if(s<score) { score=s; best=i; }
    }
    if(*n>0) {
        if(g->discard_count<TILE_SET_SIZE) g->discards[g->discard_count++]=h[best];
        for(i=best;i<*n-1;i++) h[i]=h[i+1];
        --(*n);
    }
}
static void start_play(GameState *g) {
    /* East's 14th tile is discarded after the Charleston. South has first
       opportunity, followed by West and North if South cannot claim it. */
    ai_discard(g,0);
    g->current_player=1;
    g->phase=PHASE_PLAYER_DRAW;
    g->ai_next_seat=2;
    g->ai_turns_remaining=0;
    g->claim_resume_phase=PHASE_PLAYER_DRAW;
    set_status(g,"Charleston complete. Draw your tile.");
    if (g->discard_count > 0) resolve_discard_claims(g,0);
}
void game_new_hand(GameState *g, u32 seed) {
    Tile set[TILE_SET_SIZE]; int i,seat;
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
    g->rack_count=13; g->opponent_counts[0]=13; g->opponent_counts[2]=13; g->opponent_counts[3]=13;
    g->opponents[0][13]=g->wall[52]; g->opponent_counts[0]=14; g->wall_pos=53;
    g->selected=0; g->swap_pending=0; g->first_swap=-1; g->second_swap=-1;
    g->discard_count=0; g->hand_number++; g->current_player=0;
    g->second_charleston=0; g->courtesy_count=0; g->pass_selected_count=0;
    g->claim_window_open=0; g->claim_is_mahjongg=0; g->claim_selected_count=0; g->claim_group_size=3;
    g->winner_seat=0; g->self_draw_win_ready=0; g->winning_points=0; g->winning_hand_id[0]='\0'; g->winning_notation[0]='\0';
    g->ai_next_seat=2; g->ai_turns_remaining=0; g->exchange_mode=0;
    memset(g->exposure_count,0,sizeof(g->exposure_count));
    memset(g->exposures,0,sizeof(g->exposures));
    g->blind_count=0; g->blind_config=0;
    memset(g->blind_eligible,0,sizeof(g->blind_eligible));
    g->phase=PHASE_CHARLESTON_RIGHT; g->view_mode=VIEW_RACK;
    set_status(g,"Charleston: select 3 tiles to pass RIGHT");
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
void game_toggle_pass_tile(GameState *g,int index) {
    int i, limit;
    if(index<0||index>=g->rack_count)return;
    if(g->rack[index].suit==SUIT_JOKER) { set_status(g,"Jokers cannot be passed"); return; }
    if(g->phase!=PHASE_CHARLESTON_RIGHT && g->phase!=PHASE_CHARLESTON_ACROSS &&
       g->phase!=PHASE_CHARLESTON_LEFT && g->phase!=PHASE_SECOND_LEFT &&
       g->phase!=PHASE_SECOND_ACROSS && g->phase!=PHASE_SECOND_RIGHT &&
       g->phase!=PHASE_COURTESY_SELECT)return;
    limit=(g->phase==PHASE_COURTESY_SELECT)?g->courtesy_count:3;
    if(limit==0)return;
    for(i=0;i<g->pass_selected_count;i++) if(g->pass_selected[i]==index) {
        for(;i<g->pass_selected_count-1;i++) g->pass_selected[i]=g->pass_selected[i+1];
        --g->pass_selected_count; return;
    }
    if(g->pass_selected_count<limit) {
        int eligible=0,k;
        for(k=0;k<g->pass_selected_count;k++)
            if(g->blind_eligible[1][g->pass_selected[k]]) eligible++;
        if((g->phase==PHASE_CHARLESTON_LEFT || g->phase==PHASE_SECOND_RIGHT) &&
           g->blind_count > 0 && g->pass_selected_count < 3 &&
           g->blind_eligible[1][index] && eligible >= g->blind_count) return;
        if((g->phase==PHASE_CHARLESTON_LEFT || g->phase==PHASE_SECOND_RIGHT) &&
           !g->blind_eligible[1][index] && eligible + (3-g->pass_selected_count-1) < g->blind_count) return;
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
    set_status(g,"Select 3 tiles; marked incoming tiles count as blind");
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

static void begin_courtesy(GameState *g) {
    g->phase=PHASE_COURTESY_COUNT;
    g->courtesy_count=0;
    g->pass_selected_count=0;
    set_status(g,"Courtesy pass: LEFT/RIGHT choose 0-3; A confirms");
}

void game_confirm_pass(GameState *g) {
    if (!g || pass_selection_has_joker(g)) {
        if (g) set_status(g,"Jokers cannot be passed");
        return;
    }
    if(g->phase==PHASE_COURTESY_SELECT) {
        if(g->pass_selected_count!=g->courtesy_count)return;
        do_pass(g,PASS_ACROSS_OFFSET,g->courtesy_count);
        start_play(g);
        return;
    }
    if(g->pass_selected_count!=3)return;
    if(g->phase==PHASE_CHARLESTON_RIGHT) { do_pass(g,PASS_RIGHT_OFFSET,3); begin_pass(g,PHASE_CHARLESTON_ACROSS); set_status(g,"Charleston: select 3 tiles to pass ACROSS"); }
    else if(g->phase==PHASE_CHARLESTON_ACROSS) { do_pass(g,PASS_ACROSS_OFFSET,3); begin_pass(g,PHASE_CHARLESTON_LEFT); g->blind_count=0; g->blind_config=1; set_status(g,"Blind pass optional: LEFT/RIGHT choose 0-3; A confirms"); }
    else if(g->phase==PHASE_CHARLESTON_LEFT) { do_pass(g,PASS_LEFT_OFFSET,3); g->phase=PHASE_SECOND_DECISION; set_status(g,"Optional second Charleston? LEFT/RIGHT then A"); }
    else if(g->phase==PHASE_SECOND_LEFT) { do_pass(g,PASS_LEFT_OFFSET,3); begin_pass(g,PHASE_SECOND_ACROSS); set_status(g,"Second Charleston: pass 3 ACROSS"); }
    else if(g->phase==PHASE_SECOND_ACROSS) { do_pass(g,PASS_ACROSS_OFFSET,3); begin_pass(g,PHASE_SECOND_RIGHT); g->blind_count=0; g->blind_config=1; set_status(g,"Blind pass optional: LEFT/RIGHT choose 0-3; A confirms"); }
    else if(g->phase==PHASE_SECOND_RIGHT) { do_pass(g,PASS_RIGHT_OFFSET,3); begin_courtesy(g); }
}
void game_adjust_courtesy(GameState *g,int d) { int n=(int)g->courtesy_count+d; if(n<0)n=0;if(n>3)n=3;g->courtesy_count=(u8)n; }
void game_confirm_courtesy_count(GameState *g) {
    if(g->courtesy_count==0){start_play(g);}
    else {g->phase=PHASE_COURTESY_SELECT;g->pass_selected_count=0;set_status(g,"Select courtesy tiles to exchange with opposite player");}
}
void game_confirm_second_charleston(GameState *g,int yes) {
    if(yes){g->second_charleston=1;begin_pass(g,PHASE_SECOND_LEFT);set_status(g,"Second Charleston: pass 3 LEFT");}
    else begin_courtesy(g);
}
void game_draw_for_player(GameState *g) {
    if(g->phase!=PHASE_PLAYER_DRAW)return;
    if(g->wall_pos>=g->wall_count){g->phase=PHASE_HAND_OVER;set_status(g,"Wall exhausted. Hand is over.");return;}
    if(g->rack_count<RACK_SIZE) {
        g->rack[g->rack_count++]=g->wall[g->wall_pos++];
        g->self_draw_win_ready=1;
    }
    g->phase=PHASE_PLAYER_DISCARD;g->selected=0;set_status(g,"Your turn: select a tile and press A to discard");
}
void game_confirm_player_discard(GameState *g) {
    int i;
    if(g->phase!=PHASE_PLAYER_DISCARD||g->rack_count<=0)return;
    if(g->discard_count<TILE_SET_SIZE)g->discards[g->discard_count++]=g->rack[g->selected];
    for(i=g->selected;i<g->rack_count-1;i++)g->rack[i]=g->rack[i+1];
    --g->rack_count;g->selected=0;g->phase=PHASE_AI_TURN;g->current_player=2;
    g->self_draw_win_ready=0;
    g->ai_next_seat=2; g->ai_turns_remaining=3;
    g->exchange_mode=0;
    set_status(g,"Discard recorded. West is next.");
    if (g->discard_count > 0) resolve_discard_claims(g,1);
}
void game_discard_selected(GameState *g) {
    if(g->phase==PHASE_PLAYER_DISCARD)game_confirm_player_discard(g);
    else if(g->phase==PHASE_PLAYER_DRAW)game_draw_for_player(g);
}
void game_advance_ai(GameState *g) {
    int seat, *n;
    if (!g || g->phase != PHASE_AI_TURN || g->view_mode != VIEW_RACK) return;
    if (g->ai_turns_remaining == 0) {
        g->phase = PHASE_PLAYER_DRAW;
        g->current_player = 1;
        set_status(g,"Your turn: draw a tile");
        return;
    }
    seat = g->ai_next_seat;
    n = hand_count(g,seat);
    if (g->wall_pos >= g->wall_count) {
        g->phase = PHASE_HAND_OVER;
        set_status(g,"Wall exhausted. Hand is over.");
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
    if (g->phase == PHASE_CLAIM_WINDOW || g->phase == PHASE_HAND_WON ||
        g->phase == PHASE_HAND_OVER) return;
    if (g->ai_turns_remaining == 0) {
        g->phase = PHASE_PLAYER_DRAW;
        g->current_player = 1;
        set_status(g,"Your turn: draw a tile");
    } else {
        g->phase = PHASE_AI_TURN;
        set_status(g,"Opponent turn continuing");
    }
}

static int same_face(Tile a, Tile b) {
    return a.suit == b.suit && a.value == b.value;
}

static int player_exposed_tile_count(const GameState *g) {
    int i, total=0;
    for (i=0; i<g->exposure_count[1] && i<MAX_EXPOSURES; ++i)
        total += g->exposures[1][i].count;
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
    for (i=0; i<g->exposure_count[1] && i<MAX_EXPOSURES; ++i) {
        const Exposure *source=&g->exposures[1][i];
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
static int exposure_leaves_card_path(const GameState *g, int group_size,
                                     const u8 *indices) {
    Tile remaining[RACK_SIZE], candidate[RACK_SIZE];
    CardExposureGroup groups[MAX_EXPOSURES];
    CardMatchResult matches[8];
    u8 selected[RACK_SIZE] = {0};
    int i,j,count=0,group_count=0,discard;
    if (!g || !indices || group_size < 3 || group_size > 6 ||
        g->exposure_count[1] >= MAX_EXPOSURES) return 0;
    if (g->rack_count + player_exposed_tile_count(g) != RACK_SIZE - 1) return 0;
    for (i=0; i<group_size-1; ++i) {
        if (indices[i] >= g->rack_count || selected[indices[i]]) return 0;
        selected[indices[i]]=1;
    }
    for (i=0; i<g->rack_count; ++i)
        if (!selected[i]) remaining[count++]=g->rack[i];

    for (i=0; i<g->exposure_count[1]; ++i) {
        const Exposure *source=&g->exposures[1][i];
        CardExposureGroup *target=&groups[group_count++];
        if (source->count < 3 || source->count > 6) return 0;
        target->count=source->count;
        target->represented_tile=source->represented_tile;
        for (j=0; j<source->count; ++j) target->tiles[j]=source->tiles[j];
    }
    {
        CardExposureGroup *target=&groups[group_count++];
        target->count=(u8)group_size;
        target->represented_tile=g->pending_discard;
        for (i=0; i<group_size-1; ++i) target->tiles[i]=g->rack[indices[i]];
        target->tiles[group_size-1]=g->pending_discard;
    }

    /* One of the unexposed tiles must be discardable while preserving a 13-tile path. */
    for (discard=0; discard<count; ++discard) {
        int candidate_count=0;
        for (i=0; i<count; ++i) if (i!=discard) candidate[candidate_count++]=remaining[i];
        if (card_analyze_partial_exposed(candidate,candidate_count,groups,group_count,
                                         matches,8)>0) return 1;
    }
    return 0;
}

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
    return 0;
}

static void set_ai_queue_after_seat(GameState *g, int seat) {
    int next=(seat+1)%PLAYER_COUNT,remaining=0;
    while (next!=1 && remaining<PLAYER_COUNT) {
        ++remaining;
        next=(next+1)%PLAYER_COUNT;
    }
    g->ai_next_seat=(u8)((seat+1)%PLAYER_COUNT);
    g->ai_turns_remaining=(u8)remaining;
    g->claim_resume_phase=(remaining>0)?PHASE_AI_TURN:PHASE_PLAYER_DRAW;
}

static int finish_mahjongg_for_seat(GameState *g, int seat, const Tile *extra, int extra_count) {
    CardMatchResult matches[8];
    if (analyze_seat_hand(g,seat,extra,extra_count,matches,8)<=0) return 0;
    g->winner_seat=(u8)seat;
    g->winning_points=matches[0].points;
    snprintf(g->winning_hand_id,sizeof(g->winning_hand_id),"%s",matches[0].hand_id);
    snprintf(g->winning_notation,sizeof(g->winning_notation),"%s",matches[0].notation);
    g->claim_window_open=0; g->claim_is_mahjongg=0; g->self_draw_win_ready=0;
    g->claim_selected_count=0; g->exchange_mode=0; g->view_mode=VIEW_RACK;
    g->phase=PHASE_HAND_WON;
    set_status(g,seat==1?"MAH JONGG! Exact verified 2026 card match.":
                         "Opponent declared MAH JONGG. Exact verified 2026 card match.");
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
    if (g->discard_count<TILE_SET_SIZE) g->discards[g->discard_count++]=rack[best];
    for (i=best;i<count-1;i++) rack[i]=rack[i+1];
    --(*hand_count(g,seat));
}

static int commit_ai_exposure(GameState *g, int seat, Tile called,
                              int group_size, const u8 *indices) {
    Exposure *e;
    Tile *rack=hand(g,seat);
    int *count=hand_count(g,seat),i,j;
    u8 sorted[5];
    if (g->exposure_count[seat]>=MAX_EXPOSURES || !seat_exposure_leaves_card_path(
        g,seat,called,group_size,indices)) return 0;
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
    set_status(g,"Opponent called an exposure and discarded.");
    return 1;
}

/* Resolve all claims for the latest discard. Mah Jongg has priority over an
   exposure; among equal claim types, the next player in turn order has priority. */
static void resolve_discard_claims(GameState *g, int owner_seat) {
    int guard=0;
    if (!g || g->discard_count<=0) return;
    while (guard++<PLAYER_COUNT) {
        Tile called=g->discards[g->discard_count-1];
        int order[3],k,seat;
        if (called.suit==SUIT_JOKER) return;
        for (k=0;k<3;k++) order[k]=(owner_seat+1+k)%PLAYER_COUNT;
        /* First scan every seat for Mah Jongg, regardless of exposure options. */
        for (k=0;k<3;k++) {
            CardMatchResult matches[8];
            seat=order[k];
            if (seat==1) {
                if (g->rack_count+seat_exposed_tile_count(g,1)==RACK_SIZE-1 &&
                    analyze_player_hand(g,&called,1,matches,8)>0) {
                    game_offer_discard_claim(g,called,owner_seat,1);
                    return;
                }
            } else if (analyze_seat_hand(g,seat,&called,1,matches,8)>0) {
                finish_mahjongg_for_seat(g,seat,&called,1);
                if (seat!=1) {
                    int *winner_count=hand_count(g,seat);
                    if (*winner_count<RACK_SIZE) hand(g,seat)[(*winner_count)++]=called;
                }
                --g->discard_count;
                return;
            }
        }
        /* Then scan for exposures in turn order. */
        for (k=0;k<3;k++) {
            int group_size=0;
            u8 indices[5]={0};
            seat=order[k];
            if (seat==1) {
                if (game_offer_discard_claim(g,called,owner_seat,1)) return;
            } else if (find_ai_exposure_claim(g,seat,called,&group_size,indices)) {
                g->pending_discard=called;
                g->pending_discard_owner=(u8)owner_seat;
                g->current_player=(u8)owner_seat;
                if (!commit_ai_exposure(g,seat,called,group_size,indices)) return;
                owner_seat=seat;
                if (g->discard_count<=0) return;
                continue;
            }
        }
        return;
    }
}

static int finish_mahjongg(GameState *g, const Tile *extra, int extra_count) {
    CardMatchResult matches[8];
    int found;
    if (!g) return 0;
    found=analyze_player_hand(g,extra,extra_count,matches,8);
    if (found <= 0) return 0;
    g->winner_seat = 1;
    g->winning_points = matches[0].points;
    snprintf(g->winning_hand_id, sizeof(g->winning_hand_id), "%s", matches[0].hand_id);
    snprintf(g->winning_notation, sizeof(g->winning_notation), "%s", matches[0].notation);
    g->claim_window_open = 0;
    g->claim_is_mahjongg = 0;
    g->self_draw_win_ready = 0;
    g->claim_selected_count = 0;
    g->exchange_mode = 0;
    g->view_mode = VIEW_RACK;
    g->phase = PHASE_HAND_WON;
    set_status(g, "MAH JONGG! Exact verified 2026 card match.");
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
    if (g->exposure_count[1] >= MAX_EXPOSURES) return 0;
    for (i=0; i<g->rack_count; ++i) {
        if (g->rack[i].suit == SUIT_JOKER) ++jokers;
        else if (same_face(g->rack[i],called)) ++matching;
    }
    return (matching + jokers >= group_size - 1) && (g->rack_count >= group_size - 1);
}

int game_offer_discard_claim(GameState *g, Tile tile, int owner_seat, int claimant_seat) {
    int possible=0, mahjongg_possible=0, selected_size=3;
    u8 claim_indices[5];
    if (!g || owner_seat < 0 || owner_seat >= PLAYER_COUNT ||
        claimant_seat < 0 || claimant_seat >= PLAYER_COUNT ||
        owner_seat == claimant_seat || tile.suit == SUIT_JOKER ||
        g->claim_window_open || claimant_seat != 1 ||
        (g->phase != PHASE_AI_TURN && g->phase != PHASE_PLAYER_DRAW) ||
        g->discard_count <= 0 ||
        !same_face(g->discards[g->discard_count-1],tile)) return 0;
    if (find_ai_exposure_claim(g,claimant_seat,tile,&selected_size,claim_indices))
        possible=1;
    if (g->rack_count + player_exposed_tile_count(g) == RACK_SIZE - 1) {
        CardMatchResult matches[8];
        mahjongg_possible = analyze_player_hand(g,&tile,1,matches,8) > 0;
        if (mahjongg_possible) possible = 1;
    }
    if (!possible) return 0;
    g->pending_discard = tile;
    g->pending_discard_owner = (u8)owner_seat;
    g->claim_window_for_seat = (u8)claimant_seat;
    g->claim_window_open = 1;
    g->claim_is_mahjongg = (u8)(mahjongg_possible != 0);
    g->claim_group_size = (u8)selected_size;
    g->claim_selected_count = 0;
    memset(g->claim_selected,0,sizeof(g->claim_selected));
    g->phase = PHASE_CLAIM_WINDOW;
    if (mahjongg_possible)
        set_status(g, "MAH JONGG available! Press Y to claim the win.");
    else
        set_status(g, "Discard available: choose Pung/Kong/Quint/Sextet or pass");
    return 1;
}

int game_claim_discard(GameState *g, int group_size, const u8 *indices) {
    Exposure *e;
    int i, j;
    u8 sorted[5];
    if (!g || !g->claim_window_open || g->claim_window_for_seat != 1 ||
        g->phase != PHASE_CLAIM_WINDOW || g->claim_is_mahjongg ||
        g->discard_count <= 0 ||
        !same_face(g->discards[g->discard_count-1],g->pending_discard) ||
        g->exposure_count[1] >= MAX_EXPOSURES ||
        !game_can_claim_exposure(g->rack, g->rack_count, g->pending_discard,
                                 group_size, indices) ||
        !exposure_leaves_card_path(g,group_size,indices)) return 0;
    e = &g->exposures[1][g->exposure_count[1]++];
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
    g->self_draw_win_ready = 0;
    g->phase = PHASE_PLAYER_DISCARD;
    g->current_player = 1;
    g->selected = 0;
    g->ai_next_seat = 2;
    g->ai_turns_remaining = 3;
    set_status(g, "Exposure claimed. Discard one tile to complete your turn.");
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
    memset(g->claim_selected,0,sizeof(g->claim_selected));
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
    if (g->claim_selected_count < max)
        g->claim_selected[g->claim_selected_count++] = (u8)index;
}

int game_claim_confirm(GameState *g) {
    if (!g || g->phase != PHASE_CLAIM_WINDOW) return 0;
    if (g->claim_is_mahjongg) return game_claim_mahjongg(g);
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
    set_status(g,"Joker exchange: choose a matching natural tile; A confirms");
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

void game_close_claim_window(GameState *g) {
    if (!g) return;
    g->claim_window_open = 0;
    g->claim_is_mahjongg = 0;
    g->claim_selected_count = 0;
    if (g->phase == PHASE_CLAIM_WINDOW) {
        g->phase = g->claim_resume_phase;
        if (g->phase == PHASE_AI_TURN)
            set_status(g,"Claim declined. Next opponent continues.");
        else
            set_status(g,"Claim declined. Your turn to draw.");
    }
}

void game_sort_rack(GameState *g){tiles_sort(g->rack,g->rack_count);g->selected=0;g->swap_pending=0;set_status(g,"Rack sorted");}
void game_open_typed_card(GameState *g){g->return_view_mode=VIEW_RACK;g->view_mode=VIEW_TYPED_CARD;g->typed_card_index=0;g->typed_card_detail=0;set_status(g,"2026 typed card");}
void game_typed_card_move(GameState *g,int d){int n=(int)g->typed_card_index+d;if(n<0)n=0;if(n>=55)n=54;g->typed_card_index=(u8)n;}
void game_typed_card_toggle_detail(GameState *g){g->typed_card_detail=!g->typed_card_detail;}
void game_close_overlay(GameState *g){g->view_mode=g->return_view_mode;if(g->view_mode==VIEW_ANALYSIS)g->view_mode=VIEW_RACK;g->return_view_mode=VIEW_RACK;set_status(g,"Returned to previous screen");}
void game_open_analysis(GameState *g){g->return_view_mode=VIEW_RACK;g->view_mode=VIEW_ANALYSIS;set_status(g,"2026 card hand analysis");}
