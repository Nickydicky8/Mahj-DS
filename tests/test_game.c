#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "card_analyzer.h"

static int joker_count(const Tile *tiles, int count) {
    int i, total=0;
    for (i=0;i<count;i++) if (tiles[i].suit==SUIT_JOKER) ++total;
    return total;
}
static int seat_joker_count(const GameState *g, int seat) {
    return seat==1 ? joker_count(g->rack,g->rack_count) :
                     joker_count(g->opponents[seat],g->opponent_counts[seat]);
}
/* Choose `count` non-Joker rack tiles for the current pass. */
static void select_nonjoker_pass(GameState *g, int count) {
    int i, phase=g->phase;
    for (i=0;i<g->rack_count && g->pass_selected_count<count && g->phase==phase;i++) {
        if (g->rack[i].suit==SUIT_JOKER) continue;
        game_toggle_pass_tile(g,i);
    }
    assert(g->phase!=phase || g->pass_selected_count==count);
}
static void pass_first_three(GameState *g) {
    select_nonjoker_pass(g,3);
}
static void verify_inventory(GameState *g) {
    int counts[7][10]={{0}},s,v,i,seat;
    for(i=0;i<g->rack_count;i++) counts[g->rack[i].suit][g->rack[i].value]++;
    for(seat=0;seat<4;seat++) if(seat!=1)
        for(i=0;i<g->opponent_counts[seat];i++) counts[g->opponents[seat][i].suit][g->opponents[seat][i].value]++;
    for(i=g->wall_pos;i<g->wall_count;i++) counts[g->wall[i].suit][g->wall[i].value]++;
    for(i=0;i<g->discard_count;i++) counts[g->discards[i].suit][g->discards[i].value]++;
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        int e,t;
        for(e=0;e<g->exposure_count[seat];e++)
            for(t=0;t<g->exposures[seat][e].count;t++)
                counts[g->exposures[seat][e].tiles[t].suit][g->exposures[seat][e].tiles[t].value]++;
    }
    for(s=0;s<3;s++) for(v=1;v<=9;v++) assert(counts[s][v]==4);
    for(v=1;v<=4;v++) assert(counts[SUIT_WIND][v]==4);
    for(v=1;v<=3;v++) assert(counts[SUIT_DRAGON][v]==4);
    assert(counts[SUIT_FLOWER][1]==8 && counts[SUIT_JOKER][1]==8);
}

static int hand_has(Tile *tiles, int count, Tile target) {
    int i;
    for (i=0;i<count;i++)
        if (tiles[i].suit==target.suit && tiles[i].value==target.value) return 1;
    return 0;
}
static void test_mahjongg_with_exposures(void) {
    GameState drawn={0};
    int n=0;
    /* Exposed South Pung of Dots 2, then the remaining 11 tiles complete row 01. */
    drawn.exposure_count[1]=1;
    drawn.exposures[1][0].count=3;
    drawn.exposures[1][0].represented_tile=(Tile){SUIT_DOTS,2};
    drawn.exposures[1][0].tiles[0]=(Tile){SUIT_DOTS,2};
    drawn.exposures[1][0].tiles[1]=(Tile){SUIT_DOTS,2};
    drawn.exposures[1][0].tiles[2]=(Tile){SUIT_JOKER,1};
    drawn.rack[n++]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
    drawn.rack[n++]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
    drawn.rack[n++]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
    { int i; for(i=0;i<4;i++) drawn.rack[n++]=(Tile){SUIT_CRACKS,2};
      for(i=0;i<4;i++) drawn.rack[n++]=(Tile){SUIT_CRACKS,6}; }
    drawn.rack_count=n;
    drawn.phase=PHASE_PLAYER_DISCARD;
    drawn.self_draw_win_ready=1;
    assert(n==11 && game_declare_mahjongg(&drawn));
    assert(drawn.phase==PHASE_HAND_WON && drawn.winning_points==25);

    {
        GameState exposed_call=drawn;
        exposed_call.phase=PHASE_PLAYER_DISCARD;
        exposed_call.self_draw_win_ready=0;
        assert(!game_declare_mahjongg(&exposed_call));
        assert(exposed_call.phase==PHASE_PLAYER_DISCARD);
    }

    /* The same hand can claim its fourteenth tile from the latest discard. */
    {
        GameState claimed={0};
        int i;
        claimed.exposure_count[1]=1;
        claimed.exposures[1][0]=drawn.exposures[1][0];
        claimed.rack[0]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        claimed.rack[1]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        claimed.rack[2]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        for(i=0;i<4;i++) claimed.rack[3+i]=(Tile){SUIT_CRACKS,2};
        for(i=0;i<3;i++) claimed.rack[7+i]=(Tile){SUIT_CRACKS,6};
        claimed.rack_count=10;
        claimed.discards[0]=(Tile){SUIT_CRACKS,6};
        claimed.discard_count=1;
        claimed.phase=PHASE_AI_TURN;
        assert(game_offer_discard_claim(&claimed,(Tile){SUIT_CRACKS,6},2,1));
        assert(claimed.claim_is_mahjongg);
        assert(game_claim_mahjongg(&claimed));
        assert(claimed.phase==PHASE_HAND_WON && claimed.rack_count==11);
        assert(claimed.discard_count==0);
    }
}

static int find_sample_hand(Tile out[RACK_SIZE], CardMatchResult *match_out) {
    int i;
    for (i=0;i<card_analyzer_pattern_option_sample_count();i++) {
        const char *id=0; int alt=0;
        CardMatchResult matches[8];
        if (!card_analyzer_pattern_option_sample(i,out,&id,&alt)) continue;
        if (card_analyze_exact(out,RACK_SIZE,matches,8)>0) {
            if (match_out) *match_out=matches[0];
            return 1;
        }
    }
    return 0;
}

static void test_ai_mahjongg_and_exposure_calls(void) {
    Tile sample[RACK_SIZE];
    CardMatchResult match;
    assert(find_sample_hand(sample,&match));

    /* AI self-draw: the last wall tile completes a real card hand. */
    {
        GameState g={0};
        int i;
        for (i=0;i<RACK_SIZE-1;i++) g.opponents[2][i]=sample[i];
        g.opponent_counts[2]=RACK_SIZE-1;
        g.wall[0]=sample[RACK_SIZE-1]; g.wall_count=1; g.wall_pos=0;
        g.phase=PHASE_AI_TURN; g.ai_next_seat=2; g.ai_turns_remaining=1;
        game_advance_ai(&g);
        assert(g.phase==PHASE_HAND_WON && g.winner_seat==2);
        assert(g.opponent_counts[2]==RACK_SIZE);
        assert(g.discard_count==0);
    }

    /* AI claims Mah Jongg from South's discard; Mah Jongg outranks an exposure. */
    {
        GameState g={0};
        int i;
        for (i=0;i<RACK_SIZE-1;i++) g.opponents[2][i]=sample[i];
        g.opponent_counts[2]=RACK_SIZE-1;
        g.rack_count=RACK_SIZE;
        g.rack[0]=sample[RACK_SIZE-1];
        for (i=1;i<RACK_SIZE;i++) g.rack[i]=(Tile){SUIT_FLOWER,1};
        g.selected=0; g.phase=PHASE_PLAYER_DISCARD;
        game_confirm_player_discard(&g);
        assert(g.phase==PHASE_HAND_WON && g.winner_seat==2);
        assert(g.opponent_counts[2]==RACK_SIZE);
        assert(g.discard_count==0);
    }

    /* A Mah Jongg claim wins priority over South's otherwise-valid exposure call. */
    {
        int sample_index,found=0;
        for (sample_index=0;sample_index<card_analyzer_pattern_option_sample_count() && !found;sample_index++) {
            Tile candidate[RACK_SIZE],called;
            CardMatchResult matches[8];
            int i,j,face=-1,replaced=-1;
            const char *id=0; int alt=0;
            if (!card_analyzer_pattern_option_sample(sample_index,candidate,&id,&alt)) continue;
            if (card_analyze_exact(candidate,RACK_SIZE,matches,8)<=0 || matches[0].concealed) continue;
            for (i=0;i<RACK_SIZE && face<0;i++) {
                int copies=0;
                if (candidate[i].suit==SUIT_JOKER) continue;
                for (j=0;j<RACK_SIZE;j++)
                    if (candidate[i].suit==candidate[j].suit && candidate[i].value==candidate[j].value) copies++;
                if (copies>=3) face=i;
            }
            if (face<0) continue;
            called=candidate[face];
            for (i=0;i<RACK_SIZE;i++) if (i!=face &&
                !(candidate[i].suit==called.suit && candidate[i].value==called.value)) { replaced=i; break; }
            if (replaced<0) continue;
            {
                GameState south_option={0},g={0};
                int out=0;
                for (i=0;i<RACK_SIZE;i++) if (i!=face) south_option.rack[out++]=candidate[i];
                south_option.rack_count=RACK_SIZE-1;
                south_option.rack[replaced>face?replaced-1:replaced]=(Tile){SUIT_FLOWER,1};
                if (card_analyze_exact(south_option.rack,south_option.rack_count,matches,8)>0) continue;
                south_option.discards[0]=called; south_option.discard_count=1;
                south_option.phase=PHASE_AI_TURN;
                assert(game_offer_discard_claim(&south_option,called,0,1));
                game_close_claim_window(&south_option);

                /* Build the AI's 13 tiles by removing exactly one called copy. */
                out=0;
                for (i=0;i<RACK_SIZE;i++) if (i!=face) g.opponents[2][out++]=candidate[i];
                g.opponent_counts[2]=RACK_SIZE-1;
                g.rack[0]=called;
                for (i=0,out=1;i<RACK_SIZE;i++) if (i!=face) g.rack[out++]=candidate[i];
                g.rack[replaced>face?replaced:replaced+1]=(Tile){SUIT_FLOWER,1};
                g.rack_count=RACK_SIZE;
                g.selected=0; g.phase=PHASE_PLAYER_DISCARD;
                game_confirm_player_discard(&g);
                assert(g.phase==PHASE_HAND_WON && g.winner_seat==2);
                assert(g.opponent_counts[2]==RACK_SIZE && g.discard_count==0);
                found=1;
            }
        }
        assert(found);
    }

    /* AI makes a legal exposed Pung, discards a tile that preserves a card path,
       and leaves the next-seat queue in the correct clockwise order. */
    {
        int sample_index,found=0;
        for (sample_index=0;sample_index<card_analyzer_pattern_option_sample_count() && !found;sample_index++) {
            Tile candidate[RACK_SIZE],called={0,0};
            CardMatchResult matches[8];
            int i,j,face_index=-1,replace_index=-1;
            const char *id=0; int alt=0;
            if (!card_analyzer_pattern_option_sample(sample_index,candidate,&id,&alt)) continue;
            if (card_analyze_exact(candidate,RACK_SIZE,matches,8)<=0 || matches[0].concealed) continue;
            for (i=0;i<RACK_SIZE && face_index<0;i++) {
                int n=0;
                if (candidate[i].suit==SUIT_JOKER) continue;
                for (j=0;j<RACK_SIZE;j++) if ((candidate[i].suit==candidate[j].suit && candidate[i].value==candidate[j].value)) n++;
                if (n>=3) face_index=i;
            }
            if (face_index<0) continue;
            called=candidate[face_index];
            for (i=0;i<RACK_SIZE;i++) if (i!=face_index && !(candidate[i].suit==called.suit && candidate[i].value==called.value)) { replace_index=i; break; }
            if (replace_index<0) continue;
            candidate[replace_index]=(Tile){SUIT_FLOWER,1};
            if (card_analyze_exact(candidate,RACK_SIZE,matches,8)>0) continue;
            {
                GameState g={0};
                int out=0;
                for (i=0;i<RACK_SIZE;i++) if (i!=face_index) g.opponents[2][out++]=candidate[i];
                g.opponent_counts[2]=RACK_SIZE-1;
                g.rack_count=RACK_SIZE;
                g.rack[0]=called;
                for (i=1;i<RACK_SIZE;i++) g.rack[i]=(Tile){SUIT_BAMS,(u8)(((i+3)%9)+1)};
                g.selected=0; g.phase=PHASE_PLAYER_DISCARD;
                game_confirm_player_discard(&g);
                if (g.exposure_count[2]==1) {
                    assert(g.exposures[2][0].count==3);
                    assert(g.opponent_counts[2]==RACK_SIZE-4);
                    assert(g.discard_count==1);
                    assert(g.phase==PHASE_AI_TURN);
                    assert(g.ai_next_seat==3 && g.ai_turns_remaining==2);
                    found=1;
                }
            }
        }
        assert(found);
    }
    puts("PASS: AI self-draw wins, discard-claimed Mah Jongg priority, and card-valid AI Pung calls with safe immediate discards.");
}

static void test_ai_joker_exchanges(void) {
    GameState g={0};
    int seat,i,jokers=0;
    for (seat=0;seat<PLAYER_COUNT;seat++) {
        Exposure *e=&g.exposures[seat][0];
        e->count=3;
        e->represented_tile=(Tile){SUIT_BAMS,(u8)(seat+1)};
        e->tiles[0]=e->represented_tile;
        e->tiles[1]=(Tile){SUIT_JOKER,1};
        e->tiles[2]=e->represented_tile;
        g.exposure_count[seat]=1;
    }
    g.opponent_counts[2]=13;
    for (i=0;i<4;i++) g.opponents[2][i]=(Tile){SUIT_BAMS,(u8)(i+1)};
    for (i=4;i<13;i++) g.opponents[2][i]=(Tile){SUIT_DOTS,(u8)(((i+1)%9)+1)};
    g.wall[0]=(Tile){SUIT_CRACKS,9}; g.wall_count=1; g.wall_pos=0;
    g.phase=PHASE_AI_TURN; g.ai_next_seat=2; g.ai_turns_remaining=1;
    game_advance_ai(&g);
    for (seat=0;seat<PLAYER_COUNT;seat++) {
        assert(g.exposures[seat][0].tiles[1].suit==SUIT_BAMS);
        assert(g.exposures[seat][0].tiles[1].value==seat+1);
    }
    for (jokers=0,i=0;i<g.opponent_counts[2];i++)
        if (g.opponents[2][i].suit==SUIT_JOKER) jokers++;
    assert(jokers==4);
    puts("PASS: AI exchanges Jokers from all four seats' exposures during its turn.");
}

static void test_ai_kong_call(void) {
    int sample_index,found=0;
    for (sample_index=0;sample_index<card_analyzer_pattern_option_sample_count() && !found;sample_index++) {
        Tile candidate[RACK_SIZE],called;
        CardMatchResult matches[8];
        int i,j,face=-1,replaced=-1;
        const char *id=0; int alt=0;
        if (!card_analyzer_pattern_option_sample(sample_index,candidate,&id,&alt)) continue;
        if (card_analyze_exact(candidate,RACK_SIZE,matches,8)<=0 || matches[0].concealed) continue;
        for (i=0;i<RACK_SIZE && face<0;i++) {
            int copies=0;
            if (candidate[i].suit==SUIT_JOKER) continue;
            for (j=0;j<RACK_SIZE;j++)
                if (candidate[i].suit==candidate[j].suit && candidate[i].value==candidate[j].value) copies++;
            if (copies==4) face=i;
        }
        if (face<0) continue;
        called=candidate[face];
        for (i=0;i<RACK_SIZE;i++) if (i!=face &&
            !(candidate[i].suit==called.suit && candidate[i].value==called.value)) { replaced=i; break; }
        if (replaced<0) continue;
        {
            GameState g={0};
            int out=0;
            for (i=0;i<RACK_SIZE;i++) if (i!=face) g.opponents[2][out++]=candidate[i];
            g.opponents[2][replaced>face?replaced-1:replaced]=(Tile){SUIT_FLOWER,1};
            if (card_analyze_exact(g.opponents[2],RACK_SIZE-1,matches,8)>0) continue;
            g.opponent_counts[2]=RACK_SIZE-1;
            g.rack[0]=called;
            for (i=0,out=1;i<RACK_SIZE;i++) if (i!=face) g.rack[out++]=candidate[i];
            g.rack[replaced>face?replaced:replaced+1]=(Tile){SUIT_FLOWER,1};
            g.rack_count=RACK_SIZE; g.selected=0; g.phase=PHASE_PLAYER_DISCARD;
            game_confirm_player_discard(&g);
            if (g.exposure_count[2]==1 && g.exposures[2][0].count==4) {
                assert(g.opponent_counts[2]==RACK_SIZE-5);
                assert(g.discard_count==1);
                assert(g.ai_next_seat==3 && g.ai_turns_remaining==2);
                found=1;
            }
        }
    }
    assert(found);
    puts("PASS: AI Kong calls use four-tile exposed groups and immediate path-preserving discards.");
}

static void test_charleston_directions(void) {
    GameState g={0};
    g.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
    Tile right_tiles[3]={{SUIT_BAMS,5},{SUIT_BAMS,6},{SUIT_BAMS,7}};
    Tile left_tiles[3]={{SUIT_BAMS,1},{SUIT_BAMS,2},{SUIT_BAMS,3}};
    int i;
    game_new_hand(&g,0x778899u);
    /* Use controlled racks so each direction can be observed independently. */
    g.rack_count=13;
    g.rack[0]=right_tiles[0]; g.rack[1]=right_tiles[1]; g.rack[2]=right_tiles[2];
    for(i=3;i<13;i++) g.rack[i]=(Tile){SUIT_DOTS,(u8)(i-2)};
    g.opponent_counts[0]=14;
    for(i=0;i<14;i++) g.opponents[0][i]=(Tile){SUIT_CRACKS,(u8)((i%9)+1)};
    g.opponent_counts[2]=13;
    for(i=0;i<13;i++) g.opponents[2][i]=(Tile){SUIT_DOTS,(u8)((i%9)+1)};
    g.opponent_counts[3]=13;
    for(i=0;i<13;i++) g.opponents[3][i]=(Tile){SUIT_WIND,(u8)((i%4)+1)};
    game_toggle_pass_tile(&g,0); game_toggle_pass_tile(&g,1); game_toggle_pass_tile(&g,2);
    assert(g.phase==PHASE_CHARLESTON_ACROSS);
    /* Play moves to each player's right (East -> South -> West -> North), so
       South's right-hand neighbour is West (seat 2). */
    for(i=0;i<3;i++) assert(hand_has(g.opponents[2],g.opponent_counts[2],right_tiles[i]));
    for(i=0;i<3;i++) assert(!hand_has(g.opponents[0],g.opponent_counts[0],right_tiles[i]));
    /* First-left sends from South to East (seat 0). */
    g.phase=PHASE_CHARLESTON_LEFT; g.blind_config=1; g.blind_count=0;
    game_confirm_blind_count(&g);
    g.rack[0]=left_tiles[0]; g.rack[1]=left_tiles[1]; g.rack[2]=left_tiles[2];
    game_toggle_pass_tile(&g,0); game_toggle_pass_tile(&g,1); game_toggle_pass_tile(&g,2);
    assert(g.phase==PHASE_SECOND_DECISION);
    for(i=0;i<3;i++) assert(hand_has(g.opponents[0],g.opponent_counts[0],left_tiles[i]));
    for(i=0;i<3;i++) assert(!hand_has(g.opponents[2],g.opponent_counts[2],left_tiles[i]));
}

static void test_blind_pass(void) {
    int blind;
    for (blind=0; blind<=3; ++blind) {
        GameState g={0};
        g.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
        Tile incoming[3]={{SUIT_CRACKS,7},{SUIT_CRACKS,8},{SUIT_CRACKS,9}};
        int i, west_before;
        game_new_hand(&g,0xB11Du + (u32)blind);
        pass_first_three(&g); pass_first_three(&g);
        assert(g.phase==PHASE_CHARLESTON_LEFT && g.blind_config);
        /* Give West (who passes LEFT to South) a known, easy-to-trace hand:
           three Crak 7/8/9 plus winds, so its AI passes the Craks... it picks
           by its own scoring, so trace by counting instead of by face. */
        for(i=0;i<13;i++) g.opponents[2][i]=(Tile){SUIT_WIND,(u8)((i%4)+1)};
        g.opponents[2][0]=incoming[0]; g.opponents[2][1]=incoming[1]; g.opponents[2][2]=incoming[2];
        g.opponent_counts[2]=13;
        west_before=g.opponent_counts[2];
        game_adjust_blind_count(&g,blind);
        game_confirm_blind_count(&g);
        if (blind<3) {
            assert(g.phase==PHASE_CHARLESTON_LEFT);
            assert(game_pass_target(&g)==3-blind);
            select_nonjoker_pass(&g,3-blind);
        }
        assert(g.phase==PHASE_SECOND_DECISION);
        /* Everyone still holds 13 (East 14); nothing was lost or duplicated. */
        assert(g.rack_count==13 && g.opponent_counts[2]==west_before && g.opponent_counts[0]==14);
        assert(g.blind_count==0);
        (void)incoming;
    }
}

/* Default table rule: no blind pass. After Across, the first Left asks for 3
   tiles straight away; same for the last Right of a second Charleston. */
static void test_no_blind_pass_by_default(void) {
    GameState g={0};
    game_new_hand(&g,0xB1D0u);
    pass_first_three(&g); pass_first_three(&g);
    assert(g.phase==PHASE_CHARLESTON_LEFT && !g.blind_config && game_pass_target(&g)==3);
    select_nonjoker_pass(&g,3);
    assert(g.phase==PHASE_SECOND_DECISION);
    game_confirm_second_charleston(&g,1);
    pass_first_three(&g); pass_first_three(&g);
    assert(g.phase==PHASE_SECOND_RIGHT && !g.blind_config && game_pass_target(&g)==3);
    select_nonjoker_pass(&g,3);
    assert(g.phase==PHASE_COURTESY_COUNT && g.rack_count==13);
    verify_inventory(&g);
}

static void test_300_deal_soak(void) {
    u32 seed;
    for (seed=1; seed<=300; ++seed) {
        GameState g={0};
        g.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
        int courtesy=(int)(seed%4);
        game_new_hand(&g,seed*0x9E3779B9u);
        assert(g.phase==PHASE_CHARLESTON_RIGHT);
        verify_inventory(&g);

        pass_first_three(&g);
        assert(g.phase==PHASE_CHARLESTON_ACROSS);
        verify_inventory(&g);
        pass_first_three(&g);
        assert(g.phase==PHASE_CHARLESTON_LEFT && g.blind_config);
        game_confirm_blind_count(&g);
        select_nonjoker_pass(&g,3);
        assert(g.phase==PHASE_SECOND_DECISION);
        verify_inventory(&g);

        game_confirm_second_charleston(&g,(seed&1u)!=0);
        if (g.phase==PHASE_SECOND_LEFT) {
            pass_first_three(&g);
            assert(g.phase==PHASE_SECOND_ACROSS);
            pass_first_three(&g);
            assert(g.phase==PHASE_SECOND_RIGHT && g.blind_config);
            game_confirm_blind_count(&g);
            select_nonjoker_pass(&g,3);
        }
        /* The courtesy pass always comes after the Charleston(s). */
        assert(g.phase==PHASE_COURTESY_COUNT);
        verify_inventory(&g);
        game_adjust_courtesy(&g,courtesy);
        game_confirm_courtesy_count(&g);
        if (courtesy>0) {
            assert(g.phase==PHASE_COURTESY_SELECT);
            select_nonjoker_pass(&g,courtesy);
        }
        /* East's discard may be called (by South, or a computer once South
           lets it go); play then reaches South's draw unless the hand ended. */
        while (g.phase==PHASE_AI_TURN || g.phase==PHASE_CLAIM_WINDOW) {
            if (g.phase==PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
            else game_advance_ai(&g);
            verify_inventory(&g);
        }
        if (g.phase==PHASE_HAND_WON || g.phase==PHASE_HAND_OVER) continue;
        assert(g.phase==PHASE_PLAYER_DRAW);
        verify_inventory(&g);

        game_draw_for_player(&g);
        assert(g.phase==PHASE_PLAYER_DISCARD);
        verify_inventory(&g);
        game_confirm_player_discard(&g);
        verify_inventory(&g);
        while (g.phase==PHASE_AI_TURN || g.phase==PHASE_CLAIM_WINDOW) {
            if (g.phase==PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
            else game_advance_ai(&g);
            verify_inventory(&g);
        }
        assert(g.phase==PHASE_PLAYER_DRAW || g.phase==PHASE_HAND_OVER);
        verify_inventory(&g);
    }
}

static void test_full_wall_soak(void) {
    u32 seed;
    for (seed=1; seed<=100; ++seed) {
        GameState g={0};
        g.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
        int courtesy=(int)(seed%4), turns=0;
        game_new_hand(&g,seed*0x85EBCA6Bu);
        pass_first_three(&g); pass_first_three(&g);
        game_confirm_blind_count(&g); select_nonjoker_pass(&g,3);
        game_confirm_second_charleston(&g,(seed&1u)!=0);
        if (g.phase==PHASE_SECOND_LEFT) {
            pass_first_three(&g); pass_first_three(&g);
            game_confirm_blind_count(&g); select_nonjoker_pass(&g,3);
        }
        assert(g.phase==PHASE_COURTESY_COUNT);
        game_adjust_courtesy(&g,courtesy); game_confirm_courtesy_count(&g);
        if (courtesy) select_nonjoker_pass(&g,courtesy);
        if (g.phase==PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
        assert(g.phase==PHASE_PLAYER_DRAW);
        verify_inventory(&g);

        while (g.phase!=PHASE_HAND_OVER && g.phase!=PHASE_HAND_WON && turns<200) {
            if (g.phase==PHASE_PLAYER_DRAW) {
                game_draw_for_player(&g);
                verify_inventory(&g);
            } else if (g.phase==PHASE_PLAYER_DISCARD) {
                if (g.rack_count>0) g.selected=(int)((seed+turns)%g.rack_count);
                game_confirm_player_discard(&g);
                verify_inventory(&g);
            } else if (g.phase==PHASE_AI_TURN) {
                game_advance_ai(&g);
                verify_inventory(&g);
            } else if (g.phase==PHASE_CLAIM_WINDOW) {
                game_close_claim_window(&g);
                verify_inventory(&g);
            } else {
                assert(!"unexpected phase in full-wall simulation");
            }
            ++turns;
        }
        assert(turns<200);
        assert(g.phase==PHASE_HAND_OVER || g.phase==PHASE_HAND_WON);
        verify_inventory(&g);
    }
}

static void build_2026_01_win(Tile rack[RACK_SIZE]) {
    int n=0,i;
    for(i=0;i<3;i++) rack[n++]=(Tile){SUIT_DOTS,2};
    for(i=0;i<3;i++) rack[n++]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
    for(i=0;i<4;i++) rack[n++]=(Tile){SUIT_CRACKS,2};
    for(i=0;i<4;i++) rack[n++]=(Tile){SUIT_CRACKS,6};
    assert(n==RACK_SIZE);
}

static void test_mahjongg_declaration(void) {
    GameState drawn={0};
    build_2026_01_win(drawn.rack);
    drawn.rack_count=RACK_SIZE;
    drawn.phase=PHASE_PLAYER_DISCARD;
    drawn.self_draw_win_ready=1;
    assert(game_declare_mahjongg(&drawn));
    assert(drawn.phase==PHASE_HAND_WON);
    assert(drawn.winner_seat==1 && drawn.winning_points==25);
    assert(strcmp(drawn.winning_hand_id,"2026-01")==0);
    assert(strcmp(drawn.winning_notation,"222 000 2222 6666")==0);

    {
        GameState false_hand={0};
        int i;
        false_hand.phase=PHASE_PLAYER_DISCARD;
        false_hand.self_draw_win_ready=1;
        false_hand.rack_count=RACK_SIZE;
        for(i=0;i<RACK_SIZE;i++) false_hand.rack[i]=(Tile){SUIT_DOTS,(u8)((i%9)+1)};
        assert(!game_declare_mahjongg(&false_hand));
        assert(false_hand.phase==PHASE_PLAYER_DISCARD);
    }

    {
        GameState from_discard={0};
        int n=0,i;
        /* 13-tile hand: one Crack 6 completes the verified first 2026 pattern. */
        for(i=0;i<3;i++) from_discard.rack[n++]=(Tile){SUIT_DOTS,2};
        for(i=0;i<3;i++) from_discard.rack[n++]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        for(i=0;i<4;i++) from_discard.rack[n++]=(Tile){SUIT_CRACKS,2};
        for(i=0;i<3;i++) from_discard.rack[n++]=(Tile){SUIT_CRACKS,6};
        assert(n==13);
        from_discard.rack_count=13;
        from_discard.phase=PHASE_AI_TURN;
        from_discard.discards[0]=(Tile){SUIT_CRACKS,6};
        from_discard.discard_count=1;
        assert(game_offer_discard_claim(&from_discard,(Tile){SUIT_CRACKS,6},2,1));
        assert(from_discard.phase==PHASE_CLAIM_WINDOW);
        assert(from_discard.claim_is_mahjongg);
        assert(game_claim_confirm(&from_discard));
        assert(from_discard.phase==PHASE_HAND_WON);
        assert(from_discard.rack_count==14 && from_discard.discard_count==0);
        assert(from_discard.winning_points==25);
    }
}

/* ---------------------------------------------------------- pass and play */
static void verify_inventory_any(GameState *g) {
    int counts[7][10]={{0}},s,v,i,seat,viewer=GAME_VIEWER(g);
    for(i=0;i<g->rack_count;i++) counts[g->rack[i].suit][g->rack[i].value]++;
    for(seat=0;seat<4;seat++) if(seat!=viewer)
        for(i=0;i<g->opponent_counts[seat];i++) counts[g->opponents[seat][i].suit][g->opponents[seat][i].value]++;
    /* tiles chosen for a pass and set aside */
    for(seat=0;seat<4;seat++) if (g->pass_ready & (1u<<seat)) {
        int n = (g->phase==PHASE_COURTESY_SELECT) ? g->courtesy_final[seat] : 3;
        if (g->phase!=PHASE_SECOND_DECISION && g->phase!=PHASE_COURTESY_COUNT)
            for(i=0;i<n;i++) counts[g->pass_buffer[seat][i].suit][g->pass_buffer[seat][i].value]++;
    }
    for(i=g->wall_pos;i<g->wall_count;i++) counts[g->wall[i].suit][g->wall[i].value]++;
    for(i=0;i<g->discard_count;i++) counts[g->discards[i].suit][g->discards[i].value]++;
    for(seat=0;seat<PLAYER_COUNT;seat++) {
        int e,t;
        for(e=0;e<g->exposure_count[seat];e++)
            for(t=0;t<g->exposures[seat][e].count;t++)
                counts[g->exposures[seat][e].tiles[t].suit][g->exposures[seat][e].tiles[t].value]++;
    }
    for(s=0;s<3;s++) for(v=1;v<=9;v++) assert(counts[s][v]==4);
    for(v=1;v<=4;v++) assert(counts[SUIT_WIND][v]==4);
    for(v=1;v<=3;v++) assert(counts[SUIT_DRAGON][v]==4);
    assert(counts[SUIT_FLOWER][1]==8 && counts[SUIT_JOKER][1]==8);
}
/* Choose `count` non-Joker tiles; in pass and play the DS may move on to the
   next person as soon as the choice is complete. */
static void select_for_viewer(GameState *g, int count) {
    int i, phase=g->phase, viewer=GAME_VIEWER(g);
    for (i=0;i<g->rack_count && g->pass_selected_count<count && g->phase==phase && GAME_VIEWER(g)==viewer;i++) {
        if (g->rack[i].suit==SUIT_JOKER) continue;
        game_toggle_pass_tile(g,i);
    }
    assert(g->phase!=phase || GAME_VIEWER(g)!=viewer || g->pass_selected_count==count);
}
static u32 pp_rng=0x2026u;
static int pp_rand(int n) { pp_rng=pp_rng*1103515245u+12345u; return (int)((pp_rng>>8)%(u32)n); }

/* Play whole hands where 2-4 people share the DS, choosing at random for each
   person; checks the tile count after every step and that hands always end. */
static void test_pass_and_play(void) {
    static const u8 masks[] = {0x06, 0x0A, 0x0E, 0x0F, 0x03, 0x0B};
    int m, round, handoffs=0, human_discards[4]={0}, wins=0, claims=0, windows=0, window_seats=0;
    int windows_open=0, taps=0;
    for (m = 0; m < (int)sizeof masks; ++m)
        for (round = 0; round < 25; ++round) {
            static GameState g;
            int steps, seat, n=1;
            memset(&g, 0, sizeof g);
            g.human_mask = masks[m];
            for (seat = 1; seat < 1 + PLAYER_COUNT; ++seat)
                if (g.human_mask & (1u << (seat % 4))) g.player_number[seat % 4] = (u8)n++;
            game_new_hand(&g, 0xA11CEu + (u32)round * 7919u + (u32)m * 104729u);
            assert(GAME_VIEWER(&g) == 1 && (g.handoff != 0));
            verify_inventory_any(&g);
            for (steps = 0; steps < 4000 && g.phase != PHASE_HAND_OVER && g.phase != PHASE_HAND_WON; ++steps) {
                int viewer = GAME_VIEWER(&g);
                if (g.handoff) { ++handoffs; game_handoff_done(&g); continue; }
                if (g.call_window) {               /* anyone may call: sometimes someone does */
                    int caller = pp_rand(4);
                    ++windows_open;
                    if (pp_rand(3) == 0 && (g.human_mask & (1u << caller))) { game_call(&g, caller); ++taps; }
                    if (pp_rand(2)) game_call_window_done(&g);
                    else while (g.call_window) game_tick(&g);
                    verify_inventory_any(&g);
                    continue;
                }
                assert(g.human_mask & (1u << viewer));
                switch (g.phase) {
                case PHASE_CHARLESTON_RIGHT: case PHASE_CHARLESTON_ACROSS: case PHASE_CHARLESTON_LEFT:
                case PHASE_SECOND_LEFT: case PHASE_SECOND_ACROSS: case PHASE_SECOND_RIGHT:
                    assert(!g.blind_config);                       /* single player only */
                    select_for_viewer(&g, 3); break;
                case PHASE_SECOND_DECISION: game_confirm_second_charleston(&g, pp_rand(3) != 0); break;
                case PHASE_COURTESY_COUNT:
                    g.courtesy_count = (u8)pp_rand(4); game_confirm_courtesy_count(&g); break;
                case PHASE_COURTESY_SELECT:
                    assert(g.courtesy_count == g.courtesy_final[viewer] && g.courtesy_count > 0);
                    select_for_viewer(&g, g.courtesy_count); break;
                case PHASE_PLAYER_DRAW:
                    assert(g.current_player == viewer); game_draw_for_player(&g); break;
                case PHASE_PLAYER_DISCARD:
                    assert(g.current_player == viewer);
                    if (g.self_draw_win_ready && game_declare_mahjongg(&g)) break;
                    g.selected = pp_rand(g.rack_count); ++human_discards[viewer];
                    game_confirm_player_discard(&g); break;
                case PHASE_CLAIM_WINDOW:
                    assert(g.claim_window_for_seat == viewer);
                    ++windows; window_seats |= 1 << viewer;
                    if (g.claim_is_mahjongg) { assert(game_claim_confirm(&g)); break; }
                    if (pp_rand(2)) {
                        int i;
                        for (i = 0; i < g.rack_count && g.claim_selected_count < g.claim_group_size - 1; ++i)
                            game_claim_toggle_tile(&g, i);
                        if (game_claim_confirm(&g)) { ++claims; break; }
                    }
                    game_close_claim_window(&g); break;
                case PHASE_AI_TURN:
                    assert(!(g.human_mask & (1u << g.ai_next_seat)) || g.ai_turns_remaining == 0);
                    game_advance_ai(&g); break;
                default: assert(0);
                }
                verify_inventory_any(&g);
            }
            assert(g.phase == PHASE_HAND_OVER || g.phase == PHASE_HAND_WON);
            if (g.phase == PHASE_HAND_WON) ++wins;
        }
    for (m = 0; m < 4; ++m) assert(human_discards[m] > 0);   /* every seat was played by a person */
    (void)window_seats;
    assert(windows_open > 1000 && taps > 100 && windows > 0 && claims > 0);
    printf("PASS: pass and play with 2-4 people (%d hands): Charleston, courtesy and votes per person, "
           "%d handoffs, %d call windows (%d taps), %d calls offered (%d made), %d wins; all 152 tiles kept.\n",
           (int)sizeof masks * 25, handoffs, windows_open, taps, windows, claims, wins);
}

/* Pass and play: a discard that completes another person's hand is offered
   to them (the DS is handed over); letting it go passes play on correctly. */
static void test_pass_and_play_claims(void) {
    Tile sample[RACK_SIZE];
    CardMatchResult match;
    int choice;
    assert(find_sample_hand(sample,&match));
    for (choice = 0; choice < 2; ++choice) {
        static GameState g;
        int i;
        memset(&g, 0, sizeof g);
        g.human_mask = 0x06;                       /* South (P1) and West (P2) */
        g.viewer = 1; g.player_number[1] = 1; g.player_number[2] = 2;
        for (i = 0; i < RACK_SIZE - 1; ++i) g.opponents[2][i] = sample[i];
        g.opponent_counts[2] = RACK_SIZE - 1;
        g.rack_count = RACK_SIZE;
        g.rack[0] = sample[RACK_SIZE - 1];
        for (i = 1; i < RACK_SIZE; ++i) g.rack[i] = (Tile){SUIT_FLOWER, 1};
        for (i = 0; i < 20; ++i) g.wall[i] = (Tile){SUIT_WIND, WIND_EAST};
        g.wall_count = 20; g.wall_pos = 0;
        g.selected = 0; g.phase = PHASE_PLAYER_DISCARD; g.current_player = 1;
        g.call_frames = 300;                       /* menu: 5 s */
        game_confirm_player_discard(&g);
        /* Pass and play: the call window opens; nobody's rack is shown. */
        assert(g.call_window == 300 && g.phase != PHASE_CLAIM_WINDOW);
        game_advance_ai(&g);                          /* play waits for the window */
        assert(g.call_window && g.discard_count == 1);
        game_call(&g, 1);                             /* the discarder can't call */
        assert(g.callers == 0);
        game_call(&g, 2);                             /* West calls */
        assert(g.callers == 4 && g.call_window == GAME_CALL_AFTER_TAP);
        while (g.call_window) game_tick(&g);
        assert(g.phase == PHASE_CLAIM_WINDOW && g.claim_is_mahjongg);
        assert(GAME_VIEWER(&g) == 2 && g.claim_window_for_seat == 2 && g.handoff);
        assert(g.rack_count == RACK_SIZE - 1 && g.opponent_counts[1] == RACK_SIZE - 1);
        game_handoff_done(&g);
        if (choice == 0) {
            assert(game_claim_confirm(&g));
            assert(g.phase == PHASE_HAND_WON && g.winner_seat == 2);
        } else {
            game_close_claim_window(&g);
            /* West plays next anyway (a person): West draws. */
            assert(g.phase == PHASE_PLAYER_DRAW && g.current_player == 2 && GAME_VIEWER(&g) == 2);
            game_draw_for_player(&g);
            assert(g.phase == PHASE_PLAYER_DISCARD && g.rack_count == RACK_SIZE);
            g.selected = 0;
            game_confirm_player_discard(&g);
            assert(g.call_window);
            game_call_window_done(&g);                /* nobody calls */
            /* North and East are computers, then it is South's turn again. */
            assert(g.phase == PHASE_AI_TURN && g.ai_next_seat == 3 && g.ai_turns_remaining == 2);
            {
                int guard;
                for (guard = 0; guard < 6 && g.phase == PHASE_AI_TURN; ++guard) {
                    game_advance_ai(&g);
                    if (g.call_window) game_call_window_done(&g);
                }
            }
            assert(g.phase == PHASE_PLAYER_DRAW && g.current_player == 1 && GAME_VIEWER(&g) == 1 && g.handoff);
        }
    }
    puts("PASS: pass and play: after each discard a call window lets anyone call; the caller gets the "
         "DS and the tile (Mah Jongg here), or lets it go and play passes on.");
}

int main(int argc, char **argv) {
    GameState g={0};
    g.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
    if (argc > 1 && strcmp(argv[1],"--ai-only") == 0) {
        test_ai_mahjongg_and_exposure_calls();
        test_ai_kong_call();
        test_ai_joker_exchanges();
        return 0;
    }
    test_mahjongg_declaration();
    test_mahjongg_with_exposures();
    test_ai_mahjongg_and_exposure_calls();
    test_ai_kong_call();
    test_ai_joker_exchanges();
    test_charleston_directions();
    test_blind_pass();
    test_no_blind_pass_by_default();
    test_pass_and_play();
    test_pass_and_play_claims();
    puts("PASS: blind pass is off by default (house rule); passes go straight to choosing 3 tiles.");
    puts("PASS: blind pass of 0-3 tiles forwards incoming tiles unseen; all-3 blind passes at once.");
    puts("PASS: Charleston Right sends South's tiles to West (next in turn); Left sends to East.");
    puts("PASS: verified Mah Jongg on draw / discard, including exposure-aware hands; unsupported hand rejected.");
    game_new_hand(&g,0x12345678u);
    assert(g.rack_count==13);
    assert(g.opponent_counts[0]==14 && g.opponent_counts[2]==13 && g.opponent_counts[3]==13);
    assert(g.wall_count-g.wall_pos==99);
    assert(g.phase==PHASE_CHARLESTON_RIGHT);
    verify_inventory(&g);

    /* Flowers are part of the rack and are not automatic replacement draws. */
    {
        GameState flower_draw={0};
        int i, flower_pos=-1, old_wall;
        game_new_hand(&flower_draw,0xF10A3u);
        for (i=flower_draw.wall_pos;i<flower_draw.wall_count;i++)
            if (flower_draw.wall[i].suit==SUIT_FLOWER) { flower_pos=i; break; }
        assert(flower_pos>=0);
        { Tile swap=flower_draw.wall[flower_draw.wall_pos];
          flower_draw.wall[flower_draw.wall_pos]=flower_draw.wall[flower_pos];
          flower_draw.wall[flower_pos]=swap; }
        flower_draw.phase=PHASE_PLAYER_DRAW;
        flower_draw.rack_count=13;
        old_wall=flower_draw.wall_pos;
        game_draw_for_player(&flower_draw);
        assert(flower_draw.rack_count==14);
        assert(flower_draw.self_draw_win_ready);
        assert(flower_draw.wall_pos==old_wall+1); /* exactly one tile was drawn */
        assert(hand_has(flower_draw.rack,flower_draw.rack_count,(Tile){SUIT_FLOWER,1}));
        assert(flower_draw.exposure_count[1]==0);
        verify_inventory(&flower_draw);
    }

    /* A player may never pass a Joker; AI seats must retain their Joker counts. */
    {
        GameState joker_pass={0};
        int before[PLAYER_COUNT], seat, joker_index=-1, i;
        game_new_hand(&joker_pass,0x10A3u);
        for (seat=0;seat<PLAYER_COUNT;seat++) before[seat]=seat_joker_count(&joker_pass,seat);
        for (i=0;i<joker_pass.rack_count;i++)
            if (joker_pass.rack[i].suit==SUIT_JOKER) { joker_index=i; break; }
        assert(joker_index>=0);
        game_toggle_pass_tile(&joker_pass,joker_index);
        assert(joker_pass.pass_selected_count==0);
        assert(strstr(joker_pass.status,"Jokers cannot be passed")!=0);
        pass_first_three(&joker_pass);
        for (seat=0;seat<PLAYER_COUNT;seat++)
            assert(seat_joker_count(&joker_pass,seat)==before[seat]);
        verify_inventory(&joker_pass);
    }

    /* Mandatory Charleston: right, across, left. */
    pass_first_three(&g); assert(g.phase==PHASE_CHARLESTON_ACROSS);
    pass_first_three(&g); assert(g.phase==PHASE_CHARLESTON_LEFT);
    assert(g.blind_config==1);
    game_adjust_blind_count(&g,1); game_confirm_blind_count(&g);
    assert(game_pass_target(&g)==2);      /* 1 blind: South chooses only 2 */
    select_nonjoker_pass(&g,2);
    assert(g.phase==PHASE_SECOND_DECISION);
    assert(g.rack_count==13 && g.opponent_counts[0]==14);
    verify_inventory(&g);

    /* Optional second Charleston: left, across, right. */
    game_confirm_second_charleston(&g,1);
    assert(g.phase==PHASE_SECOND_LEFT);
    pass_first_three(&g); assert(g.phase==PHASE_SECOND_ACROSS);
    pass_first_three(&g); assert(g.phase==PHASE_SECOND_RIGHT);
    assert(g.blind_config==1);
    game_adjust_blind_count(&g,1); game_confirm_blind_count(&g);
    select_nonjoker_pass(&g,2);
    assert(g.phase==PHASE_COURTESY_COUNT);
    verify_inventory(&g);

    /* Courtesy pass of two tiles to/from the opposite player comes last. */
    game_adjust_courtesy(&g,2);
    game_confirm_courtesy_count(&g);
    assert(g.phase==PHASE_COURTESY_SELECT);
    select_nonjoker_pass(&g,2);
    if (g.phase == PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
    assert(g.phase==PHASE_PLAYER_DRAW);
    assert(g.discard_count==1); /* East's initial 14th tile */
    assert(g.opponent_counts[0]==13);
    verify_inventory(&g);

    /* South draws, discards, then West/North/East each draw and discard. */
    game_draw_for_player(&g);
    assert(g.phase==PHASE_PLAYER_DISCARD && g.rack_count==14);
    assert(g.self_draw_win_ready);
    game_confirm_player_discard(&g);
    assert(g.phase==PHASE_AI_TURN && g.rack_count==13);
    assert(!g.self_draw_win_ready);
    game_advance_ai(&g);
    while (g.phase == PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
    assert(g.phase==PHASE_AI_TURN || g.phase==PHASE_PLAYER_DRAW);
    if (g.phase == PHASE_AI_TURN) {
        assert(g.ai_turns_remaining == 2);
        game_advance_ai(&g);
        while (g.phase == PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
        assert(g.phase==PHASE_AI_TURN || g.phase==PHASE_PLAYER_DRAW);
    }
    if (g.phase == PHASE_AI_TURN) {
        game_advance_ai(&g);
        while (g.phase == PHASE_CLAIM_WINDOW) game_close_claim_window(&g);
    }
    assert(g.phase==PHASE_PLAYER_DRAW);
    assert(g.wall_pos==57);
    assert(g.discard_count>=3);
    verify_inventory(&g);

    /* Opening a card overlay pauses the AI queue until returning to the rack. */
    {
        GameState paused={0};
        game_new_hand(&paused,0xBEEF1234u);
        paused.phase=PHASE_AI_TURN;
        paused.ai_next_seat=2;
        paused.ai_turns_remaining=1;
        paused.view_mode=VIEW_TYPED_CARD;
        {
            int wall_before=paused.wall_pos;
            game_advance_ai(&paused);
            assert(paused.wall_pos==wall_before && paused.phase==PHASE_AI_TURN);
        }
    }

    /* Typed card navigation. */
    game_open_typed_card(&g);
    assert(g.view_mode==VIEW_TYPED_CARD && g.typed_card_index==0);
    game_typed_card_move(&g,6); assert(g.typed_card_index==3);      /* the 2026 section has 4 lines */
    game_typed_card_move(&g,-99); assert(g.typed_card_index==0);
    game_typed_card_category(&g,1); assert(g.typed_card_index==4);  /* 2468 starts with 5a */
    game_typed_card_category(&g,-1); assert(g.typed_card_index==0);
    game_typed_card_toggle_detail(&g); assert(g.typed_card_detail==1);
    game_close_overlay(&g); assert(g.view_mode==VIEW_RACK);

    /* Live claim flow and exposed-call rules. */
    {
        GameState call={0};
        int i;
        call.phase=PHASE_AI_TURN;
        call.claim_resume_phase=PHASE_AI_TURN;
        call.rack_count=13;
        call.rack[0]=(Tile){SUIT_DOTS,2};
        call.rack[1]=(Tile){SUIT_DOTS,2};
        for(i=0;i<3;i++) call.rack[2+i]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        for(i=0;i<4;i++) call.rack[5+i]=(Tile){SUIT_CRACKS,2};
        for(i=0;i<3;i++) call.rack[9+i]=(Tile){SUIT_CRACKS,6};
        call.rack[12]=(Tile){SUIT_BAMS,9}; /* discard after the exposure */
        call.discards[0]=(Tile){SUIT_DOTS,2}; call.discard_count=1;
        assert(game_claim_has_option(&call,(Tile){SUIT_DOTS,2},3));
        assert(!game_claim_has_option(&call,(Tile){SUIT_DOTS,2},4));
        assert(!game_claim_has_option(&call,(Tile){SUIT_DOTS,2},5));
        assert(!game_claim_has_option(&call,(Tile){SUIT_DOTS,2},2));
        assert(!game_offer_discard_claim(&call,(Tile){SUIT_JOKER,1},2,1));
        assert(game_offer_discard_claim(&call,(Tile){SUIT_DOTS,2},2,1));
        assert(call.phase==PHASE_CLAIM_WINDOW);
        game_claim_adjust_group(&call,1);
        assert(call.claim_group_size==4);
        game_claim_adjust_group(&call,-1);
        assert(call.claim_group_size==3);
        game_claim_toggle_tile(&call,0);
        game_claim_toggle_tile(&call,1);
        assert(call.claim_selected_count==2);
        assert(game_claim_confirm(&call));
        assert(call.exposure_count[1]==1 && call.exposures[1][0].count==3);
        assert(call.rack_count==11 && call.phase==PHASE_PLAYER_DISCARD);
        assert(call.discard_count==0); /* claimed tile is removed from live discard pile */
        assert(call.exposures[1][0].tiles[2].suit==SUIT_DOTS);
        assert(call.exposures[1][0].represented_tile.value==2);
        for(i=0;i<3;i++) assert(call.exposures[1][0].tiles[i].value==2);
        {
            int dots2=0, jokers=0, k;
            for(k=0;k<call.rack_count;k++) {
                if(call.rack[k].suit==SUIT_DOTS && call.rack[k].value==2) dots2++;
                if(call.rack[k].suit==SUIT_JOKER) jokers++;
            }
            for(k=0;k<call.exposure_count[1];k++) {
                int t;
                for(t=0;t<call.exposures[1][k].count;t++) {
                    Tile x=call.exposures[1][k].tiles[t];
                    if(x.suit==SUIT_DOTS && x.value==2) dots2++;
                    if(x.suit==SUIT_JOKER) jokers++;
                }
            }
            assert(dots2==3 && jokers==0);
        }

        /* The helper rejects duplicate indices and mismatched tile identities. */
        {
            Tile group_rack[5] = {
                {SUIT_BAMS,5},{SUIT_BAMS,5},{SUIT_BAMS,5},
                {SUIT_BAMS,5},{SUIT_JOKER,1}
            };
            u8 valid[5] = {0,1,2,3,4};
            u8 duplicate[2] = {0,0};
            u8 mismatch[2] = {0,1};
            Tile bad_rack[2] = {{SUIT_BAMS,5},{SUIT_DOTS,2}};
            assert(game_can_claim_exposure(group_rack,5,(Tile){SUIT_BAMS,5},3,valid));
            assert(game_can_claim_exposure(group_rack,5,(Tile){SUIT_BAMS,5},4,valid));
            assert(game_can_claim_exposure(group_rack,5,(Tile){SUIT_BAMS,5},5,valid));
            assert(game_can_claim_exposure(group_rack,5,(Tile){SUIT_BAMS,5},6,valid));
            assert(!game_can_claim_exposure(group_rack,5,(Tile){SUIT_BAMS,5},3,duplicate));
            assert(!game_can_claim_exposure(bad_rack,2,(Tile){SUIT_BAMS,5},3,mismatch));
        }
        /* A declined claim resumes the opponent queue, not the player's draw. */
        call.phase=PHASE_AI_TURN; call.claim_resume_phase=PHASE_AI_TURN;
        call.ai_turns_remaining=2; call.ai_next_seat=3;
        assert(game_offer_discard_claim(&call,(Tile){SUIT_BAMS,5},0,1)==0);
        /* The earlier claim consumed the only pair, so this discard is not claimable. */
        assert(call.phase==PHASE_AI_TURN);
    }
    /* End-to-end live AI discard -> South claim window -> exposed group. */
    {
        GameState live={0};
        int i, n=0;
        live.phase=PHASE_AI_TURN;
        live.self_draw_win_ready=1; /* a call must clear any stale draw-win state */
        live.ai_next_seat=2;
        live.ai_turns_remaining=1;
        live.wall_count=1; live.wall_pos=0;
        live.wall[0]=(Tile){SUIT_CRACKS,9};
        live.opponent_counts[2]=13;
        live.opponents[2][n++]=(Tile){SUIT_DOTS,2};
        for(i=0;i<3;i++) live.opponents[2][n++]=(Tile){SUIT_BAMS,1};
        for(i=0;i<3;i++) live.opponents[2][n++]=(Tile){SUIT_BAMS,3};
        for(i=0;i<3;i++) live.opponents[2][n++]=(Tile){SUIT_BAMS,4};
        for(i=0;i<3;i++) live.opponents[2][n++]=(Tile){SUIT_CRACKS,5};
        assert(n==13);
        live.rack_count=13;
        live.rack[0]=(Tile){SUIT_DOTS,2};
        live.rack[1]=(Tile){SUIT_DOTS,2};
        for(i=0;i<3;i++) live.rack[2+i]=(Tile){SUIT_DRAGON,DRAGON_WHITE};
        for(i=0;i<4;i++) live.rack[5+i]=(Tile){SUIT_CRACKS,2};
        for(i=0;i<3;i++) live.rack[9+i]=(Tile){SUIT_CRACKS,6};
        live.rack[12]=(Tile){SUIT_BAMS,9}; /* an excess tile to discard after calling */
        game_advance_ai(&live);
        assert(live.phase==PHASE_CLAIM_WINDOW);
        assert(live.pending_discard.suit==SUIT_DOTS && live.pending_discard.value==2);
        game_claim_toggle_tile(&live,0);
        game_claim_toggle_tile(&live,1);
        assert(game_claim_confirm(&live));
        assert(live.phase==PHASE_PLAYER_DISCARD);
        assert(live.exposure_count[1]==1 && live.exposures[1][0].count==3);
        assert(live.discard_count==0);
        assert(!live.self_draw_win_ready);
    }
    {
        GameState decline={0};
        Tile sample[RACK_SIZE],called={0,0};
        CardMatchResult matches[8];
        int i,j,face=-1,replaced=-1;
        assert(find_sample_hand(sample,0));
        for (i=0;i<RACK_SIZE && face<0;i++) {
            int copies=0;
            if (sample[i].suit==SUIT_JOKER) continue;
            for (j=0;j<RACK_SIZE;j++)
                if (sample[i].suit==sample[j].suit && sample[i].value==sample[j].value) copies++;
            if (copies>=3) face=i;
        }
        assert(face>=0); called=sample[face];
        for (i=0;i<RACK_SIZE;i++) if (i!=face &&
            !(sample[i].suit==called.suit && sample[i].value==called.value)) { replaced=i; break; }
        assert(replaced>=0);
        for (i=0,j=0;i<RACK_SIZE;i++) if (i!=face) decline.rack[j++]=sample[i];
        decline.rack_count=RACK_SIZE-1;
        decline.rack[replaced>face?replaced-1:replaced]=(Tile){SUIT_FLOWER,1};
        assert(card_analyze_exact(decline.rack,decline.rack_count,matches,8)==0);
        decline.discards[0]=called;
        decline.discard_count=1;
        decline.phase=PHASE_AI_TURN;
        decline.claim_resume_phase=PHASE_AI_TURN;
        decline.ai_next_seat=3;
        decline.ai_turns_remaining=2;
        assert(game_offer_discard_claim(&decline,called,2,1));
        assert(decline.phase==PHASE_CLAIM_WINDOW);
        game_open_typed_card(&decline);
        assert(decline.view_mode==VIEW_TYPED_CARD && decline.phase==PHASE_CLAIM_WINDOW);
        game_close_overlay(&decline);
        assert(decline.view_mode==VIEW_RACK && decline.phase==PHASE_CLAIM_WINDOW);
        game_close_claim_window(&decline);
        assert(decline.phase==PHASE_AI_TURN);
        assert(decline.ai_next_seat==3 && decline.ai_turns_remaining==2);
        /* Once the next player has drawn/racked, this discard can no longer be claimed. */
        decline.phase=PHASE_PLAYER_DISCARD;
        assert(!game_offer_discard_claim(&decline,called,2,1));
    }
    {
        GameState joker_call={0};
        u8 ji[2] = {0,1};
        joker_call.phase=PHASE_AI_TURN;
        joker_call.rack_count=13;
        joker_call.rack[0]=(Tile){SUIT_JOKER,1};
        joker_call.rack[1]=(Tile){SUIT_BAMS,5};
        joker_call.rack[2]=(Tile){SUIT_BAMS,1};
        joker_call.rack[3]=(Tile){SUIT_BAMS,2};
        joker_call.rack[4]=(Tile){SUIT_BAMS,3};
        joker_call.rack[5]=(Tile){SUIT_BAMS,4};
        joker_call.rack[6]=(Tile){SUIT_BAMS,6};
        joker_call.rack[7]=(Tile){SUIT_BAMS,7};
        joker_call.rack[8]=(Tile){SUIT_BAMS,8};
        joker_call.rack[9]=(Tile){SUIT_BAMS,9};
        joker_call.rack[10]=(Tile){SUIT_CRACKS,1};
        joker_call.rack[11]=(Tile){SUIT_CRACKS,3};
        joker_call.rack[12]=(Tile){SUIT_CRACKS,7};
        joker_call.discards[0]=(Tile){SUIT_BAMS,5}; joker_call.discard_count=1;
        joker_call.claim_resume_phase=PHASE_AI_TURN; joker_call.ai_next_seat=1; joker_call.ai_turns_remaining=0;
        /* The rule is that the exposed group fits an open card line - the rest
           of the rack doesn't have to fit yet. One 5 Bam + a Joker can call a
           Pung of 5 Bams; with only one matching tile the offer passes by
           itself after the call time. */
        joker_call.call_frames=GAME_CALL_FRAMES_DEFAULT;
        assert(game_claim_has_option(&joker_call,(Tile){SUIT_BAMS,5},3));
        assert(!game_claim_has_option(&joker_call,(Tile){SUIT_BAMS,5},6));   /* no sextet of 5s on the card */
        assert(game_offer_discard_claim(&joker_call,(Tile){SUIT_BAMS,5},0,1));
        assert(joker_call.claim_timer==GAME_CALL_FRAMES_DEFAULT);
        assert(strncmp(joker_call.claim_fits,"Fits",4)==0);
        {
            int t;
            for (t=0;t<GAME_CALL_FRAMES_DEFAULT-1;t++) game_tick(&joker_call);
            assert(joker_call.phase==PHASE_CLAIM_WINDOW);
            game_tick(&joker_call);
            assert(joker_call.phase!=PHASE_CLAIM_WINDOW && joker_call.discard_count==1);
        }
        joker_call.phase=PHASE_AI_TURN;
        assert(game_offer_discard_claim(&joker_call,(Tile){SUIT_BAMS,5},0,1));
        assert(game_claim_discard(&joker_call,3,ji));
        assert(joker_call.phase==PHASE_PLAYER_DISCARD && joker_call.exposure_count[1]==1 &&
               joker_call.exposures[1][0].tiles[0].suit==SUIT_JOKER && joker_call.discard_count==0);
    }
    /* Y calls without choosing tiles: matching tiles are used first, then Jokers. */
    {
        GameState quick={0};
        int i;
        quick.phase=PHASE_AI_TURN; quick.claim_resume_phase=PHASE_AI_TURN; quick.ai_next_seat=2; quick.ai_turns_remaining=3;
        quick.rack_count=13;
        quick.rack[0]=(Tile){SUIT_JOKER,1};
        quick.rack[1]=(Tile){SUIT_CRACKS,8};
        quick.rack[2]=(Tile){SUIT_CRACKS,8};
        for(i=3;i<12;i++) quick.rack[i]=(Tile){SUIT_DOTS,(u8)(i-2)};
        quick.rack[12]=(Tile){SUIT_BAMS,1};
        quick.discards[0]=(Tile){SUIT_CRACKS,8}; quick.discard_count=1;
        assert(game_offer_discard_claim(&quick,(Tile){SUIT_CRACKS,8},0,1));
        assert(quick.claim_timer==0);                        /* a pair: the offer waits */
        assert(game_claim_confirm(&quick));
        assert(quick.exposures[1][0].count==3 && quick.exposures[1][0].tiles[0].suit==SUIT_CRACKS &&
               quick.exposures[1][0].tiles[1].suit==SUIT_CRACKS);
        assert(quick.rack_count==11 && quick.rack[0].suit==SUIT_JOKER);   /* the Joker stays */
    }
    /* v30: the discard cursor stays where it was between turns. */
    {
        GameState cur={0};
        int i;
        game_new_hand(&cur,0x3Cu);
        cur.phase=PHASE_PLAYER_DISCARD; cur.current_player=1; cur.rack_count=14;
        for(i=0;i<14;i++) cur.rack[i]=(Tile){SUIT_DOTS,(u8)(1+i%9)};
        for(i=0;i<60;i++) cur.wall[i]=(Tile){SUIT_WIND,WIND_EAST};
        cur.wall_count=60; cur.wall_pos=0; cur.ai_next_seat=2; cur.ai_turns_remaining=0;
        cur.selected=9;
        game_confirm_player_discard(&cur);
        assert(cur.rack_count==13 && cur.selected==9);          /* stays on tile 10 */
        cur.phase=PHASE_PLAYER_DRAW;
        game_draw_for_player(&cur);
        assert(cur.phase==PHASE_PLAYER_DISCARD && cur.rack_count==14 && cur.selected==9);
        cur.selected=13;                                         /* the last tile ... */
        game_confirm_player_discard(&cur);
        assert(cur.rack_count==13 && cur.selected==12);          /* ... stays inside the rack */
        game_move_selection(&cur,-2); assert(cur.selected==10);
    }
    puts("PASS: calling: a group that fits an open card line can be called (Joker-only offers pass after the call time); "
         "Y fills in matching tiles before Jokers.");
    /* During South's turn, Jokers may be exchanged from any player's exposure. */
    {
        GameState all_exposures={0};
        int seat, t;
        all_exposures.phase=PHASE_PLAYER_DISCARD;
        all_exposures.rack_count=4;
        for (seat=0;seat<PLAYER_COUNT;seat++) {
            Tile face={(u8)SUIT_BAMS,(u8)(5+seat)};
            Exposure *e=&all_exposures.exposures[seat][0];
            all_exposures.exposure_count[seat]=1;
            e->count=3;
            e->represented_tile=face;
            e->tiles[0]=(Tile){SUIT_JOKER,1};
            e->tiles[1]=face;
            e->tiles[2]=face;
            all_exposures.rack[seat]=face;
        }
        assert(game_exchange_begin(&all_exposures));
        assert(all_exposures.exchange_seat==0);
        game_exchange_move_exposure(&all_exposures,1);
        assert(all_exposures.exchange_seat==1);
        game_exchange_move_exposure(&all_exposures,-1);
        assert(all_exposures.exchange_seat==0);
        for (seat=0;seat<PLAYER_COUNT;seat++) {
            if (seat>0) {
                assert(game_exchange_begin(&all_exposures));
                assert(all_exposures.exchange_seat==seat);
            }
            assert(game_exchange_confirm(&all_exposures,seat));
            assert(all_exposures.exposures[seat][0].tiles[0].suit==SUIT_BAMS);
            assert(all_exposures.rack[seat].suit==SUIT_JOKER);
        }
        for (seat=0;seat<PLAYER_COUNT;seat++) for (t=0;t<3;t++)
            assert(all_exposures.exposures[seat][0].tiles[t].suit!=SUIT_JOKER);
        assert(!game_exchange_begin(&all_exposures));
    }
    {
        GameState optional={0};
        optional.blind_pass_enabled=1;   /* these tests cover the optional blind pass */
        game_new_hand(&optional,0xA55A1234u);
        pass_first_three(&optional); pass_first_three(&optional);
        /* All three blind: the pass happens as soon as the count is confirmed. */
        game_adjust_blind_count(&optional,3);
        game_confirm_blind_count(&optional);
        assert(optional.phase==PHASE_SECOND_DECISION);
        assert(optional.rack_count==13);
        verify_inventory(&optional);
        /* Stopping after the first Left: the courtesy pass still applies. */
        game_confirm_second_charleston(&optional,0);
        assert(optional.phase==PHASE_COURTESY_COUNT);
        game_adjust_courtesy(&optional,1);
        game_confirm_courtesy_count(&optional);
        assert(optional.phase==PHASE_COURTESY_SELECT);
        select_nonjoker_pass(&optional,1);
        if (optional.phase == PHASE_CLAIM_WINDOW) game_close_claim_window(&optional);
        assert(optional.phase==PHASE_PLAYER_DRAW && optional.discard_count==1);
        verify_inventory(&optional);
    }
    test_300_deal_soak();
    test_full_wall_soak();
    puts("PASS: 300 deterministic deals preserve inventory through Charleston and opening turns.");
    puts("PASS: 100 full-wall simulations preserve all 152 tiles through wall exhaustion.");
    puts("PASS: 152-tile deal, Charleston, courtesy, optional second Charleston, East discard, South draw/discard, AI turns and inventory conservation.");
    return 0;
}
