#include "render.h"
#include "card_catalog.h"
#include "card_analyzer.h"
#include <nds.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* All screen text goes through con_printf. On the DS it is printf, which the
   libnds console draws on the selected screen. Host tests redefine it. */
#ifndef con_printf
#define con_printf printf
#endif

/* Background colours behind the text (15-bit RGB, 0-31 per channel). */
#define TABLE_BACKDROP RGB15(1, 9, 5)   /* top screen: mahjong-table green */
#define RACK_BACKDROP  RGB15(3, 4, 12)  /* touch screen: deep blue */

static PrintConsole topConsole;
static PrintConsole bottomConsole;
static int player_card_matches(const GameState *game, CardMatchResult matches[8]) {
    CardExposureGroup groups[MAX_EXPOSURES];
    int i,j,count=0,exposed_tiles=0;
    if (!game) return 0;
    for (i=0; i<game->exposure_count[1] && i<MAX_EXPOSURES; ++i) {
        const Exposure *source=&game->exposures[1][i];
        CardExposureGroup *target=&groups[count++];
        if (source->count > 6) return 0;
        target->count=source->count;
        target->represented_tile=source->represented_tile;
        exposed_tiles += source->count;
        for (j=0; j<source->count; ++j) target->tiles[j]=source->tiles[j];
    }
    if (game->rack_count + exposed_tiles != RACK_SIZE) return 0;
    return card_analyze_exact_exposed(game->rack,game->rack_count,groups,count,matches,8);
}

void render_init(void) {
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    /* libnds: the 7th argument is mainDisplay. The main engine drives the top
       screen, the sub engine drives the bottom (touch) screen. The table goes
       on top; the rack goes on the touch screen so tiles can be tapped. */
    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    /* Palette entry 0 is the backdrop seen behind the text on each screen. */
    BG_PALETTE[0] = TABLE_BACKDROP;
    BG_PALETTE_SUB[0] = RACK_BACKDROP;
}

static void render_exposure_line(const GameState *game, int seat, int row, const char *label) {
    int e, t, col = 0;
    consoleSelect(&topConsole);
    con_printf("\x1b[%d;1H%s:", row, label);
    col = 2 + (int)strlen(label);
    if (game->exposure_count[seat] == 0) {
        con_printf("\x1b[%d;%dH--", row, col);
        return;
    }
    for (e=0; e<game->exposure_count[seat] && col < 29; ++e) {
        con_printf("\x1b[%d;%dH[", row, col++);
        for (t=0; t<game->exposures[seat][e].count && col < 31; ++t) {
            char name[4];
            tile_label(game->exposures[seat][e].tiles[t],name);
            con_printf("\x1b[%d;%dH%s", row, col, name);
            col += (int)strlen(name);
        }
        if (col < 31) con_printf("\x1b[%d;%dH]",row,col++);
        col++;
    }
}

static int tile_is_claim_selected(const GameState *game, int index) {
    int i;
    for (i=0;i<game->claim_selected_count;i++)
        if (game->claim_selected[i] == index) return 1;
    return 0;
}

static void render_table(const GameState *game) {
    consoleSelect(&topConsole);
    consoleClear();
    con_printf("\x1b[1;5HMAHJ DS - AMERICAN MAH JONGG");
    con_printf("\x1b[3;3H+--------------------------+");
    con_printf("\x1b[4;3H| NORTH PLAYER (%2d)        |", game->opponent_counts[3]);
    con_printf("\x1b[6;3H+--------------------------+");
    render_exposure_line(game,3,5,"N");
    {
        char west_label[12],east_label[12];
        snprintf(west_label,sizeof(west_label),"W(%02d)",game->opponent_counts[2]);
        snprintf(east_label,sizeof(east_label),"E(%02d)",game->opponent_counts[0]);
        render_exposure_line(game,2,8,west_label);
        render_exposure_line(game,0,9,east_label);
    }
    con_printf("\x1b[10;4H       DISCARD TABLE");
    con_printf("\x1b[11;4H   ----------------------");
    con_printf("\x1b[12;4H   |                    |");
    if (game->discard_count > 0) {
        char last[4]; tile_label(game->discards[game->discard_count-1],last);
        con_printf("\x1b[13;4H   |  Last: %-3s Count:%-2d |",last,game->discard_count);
    } else {
        con_printf("\x1b[13;4H   |  Discards: %-3d     |", game->discard_count);
    }
    con_printf("\x1b[14;4H   |                    |");
    con_printf("\x1b[15;4H   ----------------------");
    con_printf("\x1b[17;4HSOUTH YOU(%2d)        NORTH(%2d)", game->rack_count, game->opponent_counts[3]);
    render_exposure_line(game,1,16,"S");
    if (game->view_mode == VIEW_TYPED_CARD) {
        const CardCatalogEntry *entry = card_catalog_get(game->typed_card_index);
        con_printf("\x1b[18;1HTYPED CARD: %02d/55", game->typed_card_index + 1);
        if (entry) con_printf("\x1b[19;1H%s", entry->category);
        con_printf("\x1b[20;1HUP/DN Select A Details B Back");
    } else if (game->view_mode == VIEW_ANALYSIS) {
        CardMatchResult matches[8];
        int n = player_card_matches(game, matches);
        con_printf("\x1b[19;1HExact card matches: %d", n);
        con_printf("\x1b[20;1HX Card  B/Y Rack");
    } else {
        static const char *phase_names[] = {
            "CHARLESTON RIGHT","CHARLESTON ACROSS","CHARLESTON LEFT",
            "COURTESY COUNT","COURTESY SELECT","SECOND CHARLESTON?",
            "SECOND LEFT","SECOND ACROSS","SECOND RIGHT","EAST DISCARD",
            "YOUR DRAW","YOUR DISCARD","OPPONENTS TURN","HAND OVER","CLAIM WINDOW","MAH JONGG!"
        };
        con_printf("\x1b[18;1H%s", phase_names[game->phase]);
        con_printf("\x1b[19;1HWall: %d  Discards: %d", game->wall_count-game->wall_pos, game->discard_count);
        con_printf("\x1b[20;1H%s", game->status);
    }
}

static int tile_is_in_pass(const GameState *game, int index) {
    int i;
    for (i=0;i<game->pass_selected_count;i++)
        if (game->pass_selected[i] == index) return 1;
    return 0;
}

static void render_rack(const GameState *game) {
    int i;
    consoleSelect(&bottomConsole);
    consoleClear();
    con_printf("\x1b[1;4HMAHJ DS - YOUR RACK");
    if (game->phase == PHASE_CLAIM_WINDOW && game->claim_is_mahjongg)
        con_printf("\x1b[3;2HMAH JONGG available: press Y to claim the win.");
    else if (game->phase == PHASE_CLAIM_WINDOW)
        con_printf("\x1b[3;2HL/R group size; select %d matching tiles/Jokers.",game->claim_group_size-1);
    else if (game->phase == PHASE_HAND_WON)
        con_printf("\x1b[3;2H%s MAH JONGG! Press START for next hand.",
                game->winner_seat==0?"EAST":game->winner_seat==1?"SOUTH":
                game->winner_seat==2?"WEST":"NORTH");
    else if (game->phase == PHASE_CHARLESTON_RIGHT || game->phase == PHASE_CHARLESTON_ACROSS ||
        game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_SECOND_LEFT ||
        game->phase == PHASE_SECOND_ACROSS || game->phase == PHASE_SECOND_RIGHT)
        if ((game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_SECOND_RIGHT) && game->blind_config)
            con_printf("\x1b[3;2HChoose blind count; ^ marks incoming tiles.");
        else
            con_printf("\x1b[3;2HSelect 3 tiles to pass; * marks selection.");
    else if (game->phase == PHASE_COURTESY_SELECT)
        con_printf("\x1b[3;2HSelect courtesy tiles to pass.");
    else if (game->phase == PHASE_PLAYER_DRAW)
        con_printf("\x1b[3;2HPress A to draw from the wall.");
    else if (game->phase == PHASE_PLAYER_DISCARD && game->exchange_mode)
        con_printf("\x1b[3;2HJoker exchange mode: choose matching tile.");
    else if (game->phase == PHASE_PLAYER_DISCARD)
        con_printf("\x1b[3;2HSelect a tile, then press A to discard.");
    else
        con_printf("\x1b[3;2HTouch a tile to select.");
    for (i = 0; i < RACK_SIZE; ++i) {
        int row = i / 7, col = i % 7;
        char label[4] = "--";
        if (i < game->rack_count) tile_label(game->rack[i], label);
        /* Text cell (x,y) = pixel (8x,8y); input.c maps touches to the same cells. */
        con_printf("\x1b[%d;%dH", row == 0 ? 5 : 11, 2 + (col * 4));
        if (i < game->rack_count && game->phase == PHASE_CLAIM_WINDOW && tile_is_claim_selected(game,i)) con_printf("*%2s*", label);
        else if (i < game->rack_count && tile_is_in_pass(game,i)) con_printf("*%2s*", label);
        else if (i < game->rack_count && game->blind_eligible[1][i]) con_printf("^%2s^", label);
        else if (i < game->rack_count && i == game->selected) con_printf("[%2s]", label);
        else con_printf(" %2s ", label);
    }
    if (game->exposure_count[1] > 0) {
        int e, col=2, t;
        con_printf("\x1b[14;2HOPEN:");
        for (e=0;e<game->exposure_count[1] && col<30;e++) {
            con_printf("\x1b[14;%dH[",col); col++;
            for (t=0;t<game->exposures[1][e].count && col<31;t++) {
                char label[4]; tile_label(game->exposures[1][e].tiles[t],label);
                con_printf("\x1b[14;%dH%s",col,label); col+=(int)strlen(label);
            }
            con_printf("\x1b[14;%dH]",col++);
        }
    }
    con_printf("\x1b[16;2HSelected: %d / %d  Passing: %d", game->rack_count ? game->selected + 1 : 0, game->rack_count, game->pass_selected_count);
    if (game->phase == PHASE_CLAIM_WINDOW && game->claim_is_mahjongg)
        con_printf("\x1b[18;2HY: MAH JONGG  B: Pass");
    else if (game->phase == PHASE_CLAIM_WINDOW)
        con_printf("\x1b[18;2H%s %d: A select Y claim B pass", game->claim_group_size==3?"PUNG":game->claim_group_size==4?"KONG":game->claim_group_size==5?"QUINT":"SEXTET",game->claim_group_size);
    else if (game->phase == PHASE_COURTESY_COUNT)
        con_printf("\x1b[18;2HCourtesy tiles: %d  L/R adjust A confirm", game->courtesy_count);
    else if ((game->phase == PHASE_CHARLESTON_LEFT || game->phase == PHASE_SECOND_RIGHT) && game->blind_config)
        con_printf("\x1b[18;2HBlind tiles: %d  L/R adjust A confirm", game->blind_count);
    else if (game->phase == PHASE_SECOND_DECISION)
        con_printf("\x1b[18;2HSecond Charleston: %s", game->second_charleston ? "YES" : "NO");
    else if (game->phase == PHASE_PLAYER_DRAW)
        con_printf("\x1b[18;2HA: Draw");
    else if (game->phase == PHASE_PLAYER_DISCARD && game->exchange_mode)
        con_printf("\x1b[18;2H%s exp %d Joker %d: A exchange B exit",
                game->exchange_seat==0?"E":game->exchange_seat==1?"S":game->exchange_seat==2?"W":"N",
                game->exchange_exposure+1, game->exchange_joker_position+1);
    else if (game->phase == PHASE_PLAYER_DISCARD)
        con_printf("\x1b[18;2HA: Discard Y: Check win SELECT: Joker swap");
    else if (game->phase == PHASE_HAND_WON)
        con_printf("\x1b[18;2H%s  %d card points",game->winning_hand_id,game->winning_points);
    else
        con_printf("\x1b[18;2HX: Card  Y: Analyze  B: Clear pass");
    con_printf("\x1b[20;2HExposed groups: %d",game->exposure_count[1]);
}

static void render_analysis(const GameState *game) {
    CardMatchResult matches[8];
    int n = player_card_matches(game, matches);
    int i;
    consoleSelect(&bottomConsole);
    consoleClear();
    con_printf("\x1b[1;4H2026 CARD - HAND ANALYSIS");
    con_printf("\x1b[3;2HStrict card rows: %d/55", card_analyzer_supported_row_count());
    con_printf("\x1b[4;2HCompiled alternatives: %d", card_analyzer_supported_pattern_count());
    if (n == 0) {
        con_printf("\x1b[6;2HNo exact match in verified patterns.");
    } else {
        con_printf("\x1b[5;2HMatches:");
        for (i = 0; i < n && i < 5; ++i) {
            con_printf("\x1b[%d;2H%s %s (%d points)", 7 + (i * 2),
                matches[i].hand_id, matches[i].notation, matches[i].points);
        }
    }
    con_printf("\x1b[18;2HExact matches only - no guesses");
    if (n > 0 && game->phase == PHASE_PLAYER_DISCARD && game->self_draw_win_ready &&
        player_card_matches(game,matches) > 0)
        con_printf("\x1b[20;2HA: Declare Mah Jongg  B/Y: Rack");
    else
        con_printf("\x1b[20;2HB/Y: Rack   X: Card List");
}

static void render_typed_card(const GameState *game) {
    const CardCatalogEntry *entry;
    int i, start;
    consoleSelect(&bottomConsole);
    consoleClear();
    if (game->typed_card_detail) {
        entry = card_catalog_get(game->typed_card_index);
        con_printf("\x1b[1;2H2026 CARD - HAND DETAIL");
        if (!entry) {
            con_printf("\x1b[5;2HCard entry unavailable");
        } else {
            con_printf("\x1b[3;2H%s  %s", entry->id, entry->category);
            con_printf("\x1b[5;2H%s", entry->notation);
            if (entry->alternative)
                con_printf("\x1b[7;2HOR: %s", entry->alternative);
            con_printf("\x1b[10;2HValue: %d points", entry->points);
            con_printf("\x1b[11;2HExposure: %s", entry->concealed ? "CONCEALED" : "EXPOSED");
            con_printf("\x1b[13;2HRule:");
            con_printf("\x1b[14;2H%.30s", entry->printed_rule ? entry->printed_rule : "");
            if (entry->printed_rule && strlen(entry->printed_rule) > 30)
                con_printf("\x1b[15;2H%.30s", entry->printed_rule + 30);
            con_printf("\x1b[17;2HStrict matcher: %s", entry->semantics_verified ? "ENABLED" : "REFERENCE ONLY");
            con_printf("\x1b[18;2HColor relationships: see scan");
        }
        con_printf("\x1b[20;2HA: List  Y: Scan  B: Rack");
        return;
    }

    start = (game->typed_card_index / 6) * 6;
    con_printf("\x1b[1;3H2026 NMJL CARD - HAND LIST");
    con_printf("\x1b[2;2HEntries %d-%d of 55", start + 1,
            (start + 6 < 55) ? start + 6 : 55);
    for (i = 0; i < 6; ++i) {
        int index = start + i;
        int row = 5 + i * 2;
        entry = card_catalog_get(index);
        if (!entry) continue;
        if (index == game->typed_card_index)
            con_printf("\x1b[%d;1H>", row);
        con_printf("\x1b[%d;2H%02d %-12.12s %2d", row, index + 1,
                entry->category, entry->points);
        con_printf("\x1b[%d;2H%.28s", row + 1, entry->notation);
    }
    con_printf("\x1b[18;2HSelected %02d/55  %s", game->typed_card_index + 1,
            entry && entry->concealed ? "CONCEALED" : "EXPOSED");
    con_printf("\x1b[20;2HUP/DN Select  L/R Page  A Detail");
    /* Printed color groups are relative suits; this text view deliberately
       does not label them as fixed Bams/Craks/Dots. */
}

void render_game(const GameState *game) {
    render_table(game);
    if (game->view_mode == VIEW_TYPED_CARD) render_typed_card(game);
    else if (game->view_mode == VIEW_ANALYSIS) render_analysis(game);
    else render_rack(game);
}
