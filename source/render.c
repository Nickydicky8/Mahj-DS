#include "render.h"
#include "card_catalog.h"
#include "card_analyzer.h"
#include "screen.h"
#include <nds.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Text prototype display. Each frame both screens are drawn into RAM
   buffers (screen.c) and only the characters that changed are sent to the
   libnds consoles, so nothing flickers, tears or wraps.
   Top screen: the table. Bottom (touch) screen: your rack or the card. */

/* Background colours behind the text (15-bit RGB, 0-31 per channel). */
#define TABLE_BACKDROP RGB15(1, 9, 5)   /* top screen: mahjong-table green */
#define RACK_BACKDROP  RGB15(3, 4, 12)  /* touch screen: deep blue */

static PrintConsole topConsole;
static PrintConsole bottomConsole;
static TextScreen topWant, topShown, bottomWant, bottomShown;

static const char *const seat_names[PLAYER_COUNT] = {"EAST", "SOUTH", "WEST", "NORTH"};
static const char *const seat_short[PLAYER_COUNT] = {"E", "S", "W", "N"};

/* ---------------------------------------------------------------- output */

static void emit_to_console(void *ctx, int row, int col, const char *text) {
    PrintConsole *console = (PrintConsole *)ctx;
    consoleSelect(console);
    consoleSetCursor(console, col, row);
    consolePrintString(text);
}

void render_init(void) {
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    /* libnds: the 7th argument is mainDisplay. The main engine drives the top
       screen, the sub engine drives the bottom (touch) screen. */
    consoleInit(&topConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomConsole, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    /* Palette entry 0 is the backdrop seen behind the text on each screen. */
    BG_PALETTE[0] = TABLE_BACKDROP;
    BG_PALETTE_SUB[0] = RACK_BACKDROP;
    consoleSelect(&topConsole);    consoleClear();
    consoleSelect(&bottomConsole); consoleClear();
    scr_clear(&topShown);
    scr_clear(&bottomShown);
}

/* ---------------------------------------------------------------- helpers */

static void label_of(Tile t, char out[4]) { tile_label(t, out); }

static int player_card_matches(const GameState *game, CardMatchResult matches[8]) {
    CardExposureGroup groups[MAX_EXPOSURES];
    int i, j, count = 0, exposed_tiles = 0;
    if (!game) return 0;
    for (i = 0; i < game->exposure_count[1] && i < MAX_EXPOSURES; ++i) {
        const Exposure *source = &game->exposures[1][i];
        CardExposureGroup *target = &groups[count++];
        if (source->count > 6) return 0;
        target->count = source->count;
        target->represented_tile = source->represented_tile;
        exposed_tiles += source->count;
        for (j = 0; j < source->count; ++j) target->tiles[j] = source->tiles[j];
    }
    if (game->rack_count + exposed_tiles != RACK_SIZE) return 0;
    return card_analyze_exact_exposed(game->rack, game->rack_count, groups, count, matches, 8);
}

static int seat_tile_count(const GameState *g, int seat) {
    return seat == 1 ? g->rack_count : g->opponent_counts[seat];
}

/* Exposures in compact form, e.g. "5Bx3 RDx4(J1)". */
static void exposures_text(const GameState *g, int seat, char *out, int size) {
    int e, t, used = 0;
    out[0] = '\0';
    for (e = 0; e < g->exposure_count[seat] && e < MAX_EXPOSURES; ++e) {
        const Exposure *x = &g->exposures[seat][e];
        char name[4]; int jokers = 0;
        for (t = 0; t < x->count; ++t) if (x->tiles[t].suit == SUIT_JOKER) ++jokers;
        label_of(x->represented_tile, name);
        if (jokers)
            used += snprintf(out + used, (size_t)(size - used), "%s%sx%d(J%d)", used ? " " : "", name, x->count, jokers);
        else
            used += snprintf(out + used, (size_t)(size - used), "%s%sx%d", used ? " " : "", name, x->count);
        if (used >= size - 1) break;
    }
}

static int phase_is_pass(int phase) {
    return phase == PHASE_CHARLESTON_RIGHT || phase == PHASE_CHARLESTON_ACROSS ||
           phase == PHASE_CHARLESTON_LEFT || phase == PHASE_SECOND_LEFT ||
           phase == PHASE_SECOND_ACROSS || phase == PHASE_SECOND_RIGHT;
}

static const char *pass_direction(int phase) {
    switch (phase) {
    case PHASE_CHARLESTON_RIGHT: case PHASE_SECOND_RIGHT: return "RIGHT";
    case PHASE_CHARLESTON_ACROSS: case PHASE_SECOND_ACROSS: return "ACROSS";
    default: return "LEFT";
    }
}

static int is_blind_phase(int phase) {
    return phase == PHASE_CHARLESTON_LEFT || phase == PHASE_SECOND_RIGHT;
}

static const char *group_name(int size) {
    return size == 3 ? "PUNG" : size == 4 ? "KONG" : size == 5 ? "QUINT" : "SEXTET";
}

/* ------------------------------------------------------------ top screen */

static void draw_table(const GameState *g) {
    TextScreen *s = &topWant;
    char line[64], name[4];
    int i, seat, first, rows;
    static const int order[3] = {3, 2, 0};   /* North, West, East */

    scr_clear(s);
    scr_center(s, 0, "MAHJ DS - AMERICAN MAH JONGG");
    scr_center(s, 1, "Hand %d   Wall %d", g->hand_number, g->wall_count - g->wall_pos);

    /* Opponents: name, tile count, exposures. '>' marks whose turn it is. */
    for (i = 0; i < 3; ++i) {
        seat = order[i];
        scr_text(s, 3 + i * 2, 0, "%c%-5s %2d tiles",
                 (g->ai_next_seat == seat && g->phase == PHASE_AI_TURN) ? '>' : ' ',
                 seat_names[seat], seat_tile_count(g, seat));
        exposures_text(g, seat, line, sizeof line);
        scr_fit(s, 4 + i * 2, 2, 30, line[0] ? line : "-");
    }

    /* Discards: newest at the end, 7 per row, last 28 shown. */
    if (g->discard_count > 0) {
        label_of(g->discards[g->discard_count - 1], name);
        scr_text(s, 10, 0, " DISCARDS %3d   last %s (%s)", g->discard_count, name,
                 seat_short[g->discard_owner[g->discard_count - 1] % PLAYER_COUNT]);
    } else {
        scr_text(s, 10, 0, " DISCARDS   0");
    }
    first = g->discard_count > 28 ? g->discard_count - 28 : 0;
    rows = 0;
    for (i = first; i < g->discard_count; ++i) {
        int k = i - first;
        label_of(g->discards[i], name);
        scr_text(s, 11 + k / 7, 2 + (k % 7) * 4, "%s", name);
        rows = k / 7 + 1;
    }
    (void)rows;

    /* You. */
    scr_text(s, 16, 0, "%cSOUTH (you) %2d tiles",
             (g->phase == PHASE_PLAYER_DRAW || g->phase == PHASE_PLAYER_DISCARD) ? '>' : ' ',
             g->rack_count);
    exposures_text(g, 1, line, sizeof line);
    scr_fit(s, 17, 2, 30, line[0] ? line : "-");

    /* Phase banner and the latest game message. */
    scr_rule(s, 19, '-');
    if (g->view_mode == VIEW_TYPED_CARD)      scr_center(s, 20, "CARD OPEN - B: back to rack");
    else if (g->view_mode == VIEW_ANALYSIS)   scr_center(s, 20, "HAND CHECK - B: back to rack");
    else {
        switch (g->phase) {
        case PHASE_CHARLESTON_RIGHT: case PHASE_CHARLESTON_ACROSS: case PHASE_CHARLESTON_LEFT:
            scr_center(s, 20, "1ST CHARLESTON: PASS %s", pass_direction(g->phase)); break;
        case PHASE_SECOND_LEFT: case PHASE_SECOND_ACROSS: case PHASE_SECOND_RIGHT:
            scr_center(s, 20, "2ND CHARLESTON: PASS %s", pass_direction(g->phase)); break;
        case PHASE_SECOND_DECISION:  scr_center(s, 20, "2ND CHARLESTON?"); break;
        case PHASE_COURTESY_COUNT: case PHASE_COURTESY_SELECT:
                                     scr_center(s, 20, "COURTESY PASS"); break;
        case PHASE_PLAYER_DRAW:      scr_center(s, 20, "YOUR TURN: DRAW"); break;
        case PHASE_PLAYER_DISCARD:   scr_center(s, 20, "YOUR TURN: DISCARD"); break;
        case PHASE_AI_TURN:          scr_center(s, 20, "%s IS PLAYING", seat_names[g->ai_next_seat % PLAYER_COUNT]); break;
        case PHASE_CLAIM_WINDOW:     scr_center(s, 20, "CALL THE DISCARD?"); break;
        case PHASE_HAND_WON:         scr_center(s, 20, "MAH JONGG!"); break;
        case PHASE_HAND_OVER:        scr_center(s, 20, "WALL GAME - NO WINNER"); break;
        default:                     scr_center(s, 20, "MAHJ DS"); break;
        }
    }
    scr_wrap(s, 21, 1, 30, 2, g->status);
}

/* --------------------------------------------------------- bottom: rack */

static int in_list(const u8 *list, int count, int index) {
    int i;
    for (i = 0; i < count; ++i) if (list[i] == index) return 1;
    return 0;
}

static void draw_rack_tiles(TextScreen *s, const GameState *g) {
    int i;
    for (i = 0; i < RACK_SIZE; ++i) {
        int row = i < 7 ? RACK_TEXT_ROW0 : RACK_TEXT_ROW1;
        int col = RACK_TEXT_COL0 + (i % 7) * RACK_CELL_W;
        char name[4] = "--";
        int chosen = 0;
        if (i < g->rack_count) {
            label_of(g->rack[i], name);
            chosen = (g->phase == PHASE_CLAIM_WINDOW)
                ? in_list(g->claim_selected, g->claim_selected_count, i)
                : in_list(g->pass_selected, g->pass_selected_count, i);
        } else {
            name[0] = '.'; name[1] = '.'; name[2] = '\0';
        }
        scr_text(s, row, col, chosen ? "*%-2s*" : " %-2s ", name);
        if (i == g->selected && i < g->rack_count)
            scr_text(s, row + 1, col + 1, "^^");
    }
}

static void draw_rack(const GameState *g) {
    TextScreen *s = &bottomWant;
    char line[64], name[4];
    int target;

    scr_clear(s);
    scr_text(s, 0, 1, "YOUR RACK");
    scr_text(s, 0, 20, "%2d tiles", g->rack_count);
    scr_rule(s, 1, '-');
    draw_rack_tiles(s, g);

    exposures_text(g, 1, line, sizeof line);
    if (line[0]) { scr_text(s, 12, 1, "Exposed:"); scr_fit(s, 12, 10, 21, line); }

    target = game_pass_target(g);
    if (phase_is_pass(g->phase) && is_blind_phase(g->phase) && g->blind_config) {
        scr_text(s, 2, 1, "BLIND PASS (optional)");
        scr_wrap(s, 3, 1, 30, 2, "Pass incoming tiles on unseen?");
        scr_center(s, 14, "<  blind tiles: %d  >", g->blind_count);
        scr_text(s, 17, 1, "LEFT/RIGHT: change number");
        scr_text(s, 18, 1, "A: confirm  (0 = no blind)");
    } else if (phase_is_pass(g->phase)) {
        scr_text(s, 2, 1, "PASS %s: choose %d tile%s", pass_direction(g->phase), target, target == 1 ? "" : "s");
        if (is_blind_phase(g->phase) && g->blind_count)
            scr_text(s, 3, 1, "(+%d blind)  chosen %d/%d", g->blind_count, g->pass_selected_count, target);
        else
            scr_text(s, 3, 1, "chosen %d/%d", g->pass_selected_count, target);
        scr_text(s, 17, 1, "Tap a tile, or D-pad + A");
        scr_text(s, 18, 1, "B: clear choices  X: card");
        scr_text(s, 19, 1, "Y: check hand  START: sort");
    } else if (g->phase == PHASE_SECOND_DECISION) {
        scr_text(s, 2, 1, "SECOND CHARLESTON?");
        scr_wrap(s, 3, 1, 30, 1, "Optional: Left, Across, Right");
        scr_center(s, 14, g->second_charleston ? "[YES]   no " : " yes   [NO]");
        scr_text(s, 17, 1, "LEFT/RIGHT: change");
        scr_text(s, 18, 1, "A: confirm");
    } else if (g->phase == PHASE_COURTESY_COUNT) {
        scr_text(s, 2, 1, "COURTESY PASS (optional)");
        scr_wrap(s, 3, 1, 30, 1, "Swap 0-3 tiles with ACROSS");
        scr_center(s, 14, "<  tiles: %d  >", g->courtesy_count);
        scr_text(s, 17, 1, "LEFT/RIGHT: change number");
        scr_text(s, 18, 1, "A: confirm");
    } else if (g->phase == PHASE_COURTESY_SELECT) {
        scr_text(s, 2, 1, "COURTESY: choose %d tile%s", target, target == 1 ? "" : "s");
        scr_text(s, 3, 1, "chosen %d/%d", g->pass_selected_count, target);
        scr_text(s, 17, 1, "Tap a tile, or D-pad + A");
        scr_text(s, 18, 1, "B: clear choices");
    } else if (g->phase == PHASE_PLAYER_DRAW) {
        scr_text(s, 2, 1, "YOUR TURN");
        scr_text(s, 3, 1, "Press A to draw a tile");
        scr_text(s, 17, 1, "A: draw   X: card");
        scr_text(s, 18, 1, "Y: check hand  START: sort");
    } else if (g->phase == PHASE_PLAYER_DISCARD && g->exchange_mode) {
        scr_text(s, 2, 1, "JOKER SWAP");
        scr_text(s, 3, 1, "%s exposure %d, Joker %d",
                 seat_names[g->exchange_seat % PLAYER_COUNT], g->exchange_exposure + 1,
                 g->exchange_joker_position + 1);
        scr_text(s, 17, 1, "L/R: exposure  X: Joker");
        scr_text(s, 18, 1, "Pick your matching tile");
        scr_text(s, 19, 1, "A: swap   B: done");
    } else if (g->phase == PHASE_PLAYER_DISCARD) {
        scr_text(s, 2, 1, "YOUR TURN: DISCARD");
        scr_text(s, 3, 1, "Choose a tile to throw away");
        scr_text(s, 17, 1, "A: discard   Y: Mah Jongg?");
        scr_text(s, 18, 1, "SELECT: Joker swap");
        scr_text(s, 19, 1, "X: card   START: sort rack");
    } else if (g->phase == PHASE_CLAIM_WINDOW && g->claim_is_mahjongg) {
        label_of(g->pending_discard, name);
        scr_text(s, 2, 1, "%s discarded %s", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        scr_text(s, 3, 1, "It completes your hand!");
        scr_text(s, 17, 1, "Y: MAH JONGG!");
        scr_text(s, 18, 1, "B: let it go");
    } else if (g->phase == PHASE_CLAIM_WINDOW) {
        label_of(g->pending_discard, name);
        scr_text(s, 2, 1, "%s discarded %s. Call it?", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        scr_text(s, 3, 1, "%s: choose %d more %s/Joker", group_name(g->claim_group_size),
                 g->claim_group_size - 1, name);
        scr_text(s, 17, 1, "L/R: pung/kong/quint");
        scr_text(s, 18, 1, "Tap or D-pad + A: choose");
        scr_text(s, 19, 1, "Y: call it   B: let it go");
    } else if (g->phase == PHASE_AI_TURN) {
        scr_text(s, 2, 1, "Opponents are playing...");
        scr_text(s, 17, 1, "X: card   Y: check hand");
    } else if (g->phase == PHASE_HAND_WON) {
        scr_text(s, 2, 1, "%s WINS - MAH JONGG!", seat_names[g->winner_seat % PLAYER_COUNT]);
        scr_fit(s, 3, 1, 30, g->winning_notation);
        scr_text(s, 14, 1, "Hand value: %d points", g->winning_points);
        scr_text(s, 17, 1, "START: next hand");
    } else if (g->phase == PHASE_HAND_OVER) {
        scr_text(s, 2, 1, "WALL GAME");
        scr_text(s, 3, 1, "The wall ran out. No winner.");
        scr_text(s, 17, 1, "START: next hand");
    }
    scr_rule(s, 21, '-');
    scr_text(s, 22, 1, "Wall %2d  Discards %3d", g->wall_count - g->wall_pos, g->discard_count);
}

/* ----------------------------------------------------- bottom: hand check */

static void draw_analysis(const GameState *g) {
    TextScreen *s = &bottomWant;
    CardMatchResult matches[8];
    int n = player_card_matches(g, matches), i, exposed = 0;

    for (i = 0; i < g->exposure_count[1] && i < MAX_EXPOSURES; ++i) exposed += g->exposures[1][i].count;
    scr_clear(s);
    scr_text(s, 0, 1, "HAND CHECK");
    scr_rule(s, 1, '-');
    scr_text(s, 2, 1, "%d in rack + %d exposed = %d", g->rack_count, exposed, g->rack_count + exposed);
    if (n == 0) {
        scr_text(s, 4, 1, "Not a winning hand yet.");
        scr_wrap(s, 6, 1, 30, 3, "Mah Jongg needs all 14 tiles to match one hand on the 2026 card exactly.");
    } else {
        scr_text(s, 4, 1, "WINNING HAND%s:", n > 1 ? "S" : "");
        for (i = 0; i < n && i < 5; ++i) {
            scr_fit(s, 6 + i * 2, 1, 24, matches[i].notation);
            scr_text(s, 6 + i * 2, 26, "%c%d", matches[i].concealed ? 'C' : 'X', matches[i].points);
        }
    }
    scr_rule(s, 18, '-');
    if (n > 0 && g->phase == PHASE_PLAYER_DISCARD && g->self_draw_win_ready)
        scr_text(s, 19, 1, "A: declare MAH JONGG!");
    scr_text(s, 20, 1, "B: back    X: card list");
}

/* ------------------------------------------------------ bottom: the card */

static void draw_card(const GameState *g) {
    TextScreen *s = &bottomWant;
    const CardCatalogEntry *sel = card_catalog_get(g->typed_card_index), *e;
    int start, i;

    scr_clear(s);
    scr_text(s, 0, 1, "2026 CARD");
    scr_text(s, 0, 24, "%2d/55", g->typed_card_index + 1);
    scr_rule(s, 1, '-');

    if (g->typed_card_detail && sel) {
        scr_fit(s, 2, 1, 30, sel->category);
        scr_fit(s, 4, 1, 30, sel->notation);
        if (sel->alternative) { scr_text(s, 5, 1, "or"); scr_fit(s, 6, 1, 30, sel->alternative); }
        scr_text(s, 8, 1, "Value %d  %s", sel->points, sel->concealed ? "CONCEALED (C)" : "EXPOSED (X)");
        scr_wrap(s, 10, 1, 30, 4, sel->printed_rule);
        scr_wrap(s, 15, 1, 30, 2, "Jokers only in groups of 3 or more, never singles or pairs.");
        scr_rule(s, 20, '-');
        scr_text(s, 21, 1, "A: back to list   B: rack");
        scr_text(s, 22, 1, "UP/DOWN: other hands");
        return;
    }

    if (sel) scr_fit(s, 2, 1, 30, sel->category);
    start = (g->typed_card_index / CARD_PAGE_SIZE) * CARD_PAGE_SIZE;
    for (i = 0; i < CARD_PAGE_SIZE; ++i) {
        int index = start + i;
        e = card_catalog_get(index);
        if (!e) break;
        scr_text(s, 3 + i, 0, "%c%2d", index == g->typed_card_index ? '>' : ' ', index + 1);
        scr_fit(s, 3 + i, 4, 23, e->notation);
        scr_text(s, 3 + i, 28, "%c%d", e->concealed ? 'C' : 'X', e->points);
    }
    if (sel) {
        if (sel->alternative) { scr_text(s, 16, 1, "or"); scr_fit(s, 16, 4, 27, sel->alternative); }
        scr_wrap(s, 17, 1, 30, 2, sel->printed_rule);
    }
    scr_rule(s, 20, '-');
    scr_text(s, 21, 1, "UP/DOWN: hand  L/R: page");
    scr_text(s, 22, 1, "A: details   B: back");
}

/* Read-only access to the drawn text, for the PC test harness. */
const TextScreen *render_debug_screen(int bottom) { return bottom ? &bottomWant : &topWant; }

/* ------------------------------------------------------------------ frame */

void render_game(const GameState *game) {
    draw_table(game);
    if (game->view_mode == VIEW_TYPED_CARD) draw_card(game);
    else if (game->view_mode == VIEW_ANALYSIS) draw_analysis(game);
    else draw_rack(game);
    scr_present(&topWant, &topShown, emit_to_console, &topConsole);
    scr_present(&bottomWant, &bottomShown, emit_to_console, &bottomConsole);
}
