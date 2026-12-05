#include "render.h"
#include "card_catalog.h"
#include "card_analyzer.h"
#include "screen.h"
#include "gfx.h"
#include "tile_art.h"
#include <nds.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Display. Each frame both screens are drawn into RAM: text into TextScreen
   buffers (screen.c, sent to the libnds consoles as changed characters only)
   and pixel-art tiles into tile maps (gfx.c, copied only when changed).
   Top screen: the table. Bottom (touch) screen: your rack or the card. */

static PrintConsole topConsole;
static PrintConsole bottomConsole;
static TextScreen topWant, topShown, bottomWant, bottomShown;

static const char *const seat_names[PLAYER_COUNT] = {"EAST", "SOUTH", "WEST", "NORTH"};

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
    consoleSelect(&topConsole);    consoleClear();
    consoleSelect(&bottomConsole); consoleClear();
    /* Tile and felt layers under the text, coloured by the default theme
       (Midnight Brass); gfx_set_theme also sets the backdrops and text colour. */
    gfx_init(0);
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

/* Exposed groups as small tiles from (row, col0), at most `width` cells wide.
   A one-cell gap separates groups when there is room. */
static int draw_exposures(const GameState *g, int seat, int row, int col0, int width) {
    int e, t, total = 0, groups = g->exposure_count[seat], col = col0, gap, hidden = 0;
    for (e = 0; e < groups && e < MAX_EXPOSURES; ++e) total += g->exposures[seat][e].count;
    if (total == 0) return 0;
    gap = (total * GFX_SMALL_W + (groups - 1) <= width) ? 1 : 0;
    for (e = 0; e < groups && e < MAX_EXPOSURES; ++e) {
        const Exposure *x = &g->exposures[seat][e];
        int chosen = g->exchange_mode && g->exchange_seat == seat && g->exchange_exposure == e;
        for (t = 0; t < x->count; ++t) {
            int pal = GFX_PAL_NORMAL;
            if (chosen) pal = (t == g->exchange_joker_position) ? GFX_PAL_CURSOR : GFX_PAL_LIT;
            if (col + GFX_SMALL_W > col0 + width) { ++hidden; continue; }
            gfx_small_tile(col, row, gfx_face_of(x->tiles[t]), pal);
            col += GFX_SMALL_W;
        }
        col += gap;
    }
    return hidden;
}

/* One player's band on the top screen (3 rows from `row`): a badge (the
   seat's wind tile, or a portrait in the deluxe theme), the name with '>'
   when it is their turn, the tile count, and their exposed groups. */
static void draw_player_band(const GameState *g, int seat, int row, int count, int active) {
    TextScreen *s = &topWant;
    int hidden;
    if (gfx_theme_is_deluxe() && seat != 1)
        gfx_portrait(0, row, seat == 3 ? TILEART_PORTRAIT_NORTH : seat == 2 ? TILEART_PORTRAIT_WEST
                                                                             : TILEART_PORTRAIT_EAST);
    else
        gfx_small_tile(0, row, TILEART_FACE_EAST + seat, active ? GFX_PAL_LIT : GFX_PAL_NORMAL);
    scr_text(s, row, 2, "%c%s", active ? '>' : ' ', seat == 1 ? "YOU" : seat_names[seat]);
    scr_text(s, row + 1, 3, "%d", count);
    hidden = draw_exposures(g, seat, row, TOP_TILES_COL, 32 - TOP_TILES_COL);
    if (hidden) scr_text(s, row + 2, 3, "+%d", hidden);
    else scr_text(s, row + 2, 3, "tiles");
}

static void draw_table(const GameState *g) {
    TextScreen *s = &topWant;
    char name[4];
    int i, seat, first;
    static const int order[3] = {3, 2, 0};   /* North, West, East */

    scr_clear(s);
    scr_center(s, 0, "MAHJ DS   Hand %d   Wall %d", g->hand_number, g->wall_count - g->wall_pos);

    /* Opponents: name and hand size on the left, exposed tiles on the right.
       '>' marks whose turn it is. */
    for (i = 0; i < 3; ++i) {
        seat = order[i];
        draw_player_band(g, seat, TOP_SEAT_ROW0 + i * GFX_SMALL_H, seat_tile_count(g, seat),
                         g->ai_next_seat == seat && g->phase == PHASE_AI_TURN);
    }

    /* Discards: the newest 28, 14 per row; the latest is highlighted. */
    if (g->discard_count > 0) {
        label_of(g->discards[g->discard_count - 1], name);
        scr_text(s, TOP_DISCARD_ROW - 1, 1, "DISCARDS %d  last %s (%s)", g->discard_count, name,
                 seat_names[g->discard_owner[g->discard_count - 1] % PLAYER_COUNT]);
    } else {
        scr_text(s, TOP_DISCARD_ROW - 1, 1, "DISCARDS 0");
    }
    first = g->discard_count > TOP_DISCARDS_SHOWN ? g->discard_count - TOP_DISCARDS_SHOWN : 0;
    for (i = first; i < g->discard_count; ++i) {
        int k = i - first;
        gfx_small_tile(2 + (k % 14) * GFX_SMALL_W, TOP_DISCARD_ROW + (k / 14) * GFX_SMALL_H,
                       gfx_face_of(g->discards[i]),
                       i == g->discard_count - 1 ? GFX_PAL_LIT : GFX_PAL_NORMAL);
    }

    /* You: exposures only (your rack is on the touch screen). */
    draw_player_band(g, 1, TOP_YOU_ROW, g->rack_count,
                     g->phase == PHASE_PLAYER_DRAW || g->phase == PHASE_PLAYER_DISCARD);

    /* Phase banner and the latest game message. */
    if (g->view_mode == VIEW_ANALYSIS)   scr_center(s, 20, "HAND CHECK - B: back to rack");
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

/* Your rack as big tiles: two rows of 7 on wooden ledges. Chosen tiles are
   raised one cell; the cursor tile is yellow with an arrow on the ledge. */
static void draw_rack_tiles(const GameState *g) {
    int i, arrow[2] = {-1, -1};
    for (i = 0; i < RACK_SIZE; ++i) {
        int r = i < 7 ? 0 : 1;
        int row = r == 0 ? RACK_TILE_ROW0 : RACK_TILE_ROW1;
        int col = RACK_TILE_COL0 + (i % 7) * RACK_TILE_W;
        int chosen = 0;
        if (i >= g->rack_count) { gfx_big_tile(col, row, TILEART_FACE_EMPTY, GFX_PAL_NORMAL); continue; }
        chosen = (g->phase == PHASE_CLAIM_WINDOW)
            ? in_list(g->claim_selected, g->claim_selected_count, i)
            : in_list(g->pass_selected, g->pass_selected_count, i);
        gfx_big_tile(col, row - (chosen ? 1 : 0), gfx_face_of(g->rack[i]),
                     i == g->selected ? GFX_PAL_CURSOR : GFX_PAL_NORMAL);
        if (i == g->selected) arrow[r] = col + 1;
    }
    gfx_ledge(RACK_TILE_ROW0 + RACK_TILE_H, 1, 30, arrow[0]);
    gfx_ledge(RACK_TILE_ROW1 + RACK_TILE_H, 1, 30, arrow[1]);
}

static void draw_rack(const GameState *g) {
    TextScreen *s = &bottomWant;
    char name[4];
    int target;

    scr_clear(s);
    scr_text(s, 0, 1, "YOUR RACK");
    scr_text(s, 0, 22, "%2d tiles", g->rack_count);
    draw_rack_tiles(g);

    if (g->view_mode == VIEW_TYPED_CARD) {
        /* The card is on the top screen; the rack stays here to compare. */
        scr_text(s, 1, 1, "THE 2026 CARD is on top.");
        scr_text(s, 2, 1, "Compare it with your rack.");
        scr_text(s, 19, 1, "UP/DOWN: hand  L/R: page");
        scr_text(s, 20, 1, "A: hand details");
        scr_text(s, 21, 1, "B: close the card");
        scr_text(s, 22, 1, "Wall %2d  Discards %3d", g->wall_count - g->wall_pos, g->discard_count);
        return;
    }

    /* Rows 1-2: what to do now. Rows 19-21: the buttons that apply. */
    target = game_pass_target(g);
    if (phase_is_pass(g->phase) && is_blind_phase(g->phase) && g->blind_config) {
        scr_text(s, 1, 1, "BLIND PASS? Pass incoming");
        scr_text(s, 2, 1, "tiles on unseen:  < %d >", g->blind_count);
        scr_text(s, 19, 1, "LEFT/RIGHT: number of tiles");
        scr_text(s, 20, 1, "A: confirm  (0 = no blind)");
    } else if (phase_is_pass(g->phase)) {
        scr_text(s, 1, 1, "PASS %s: choose %d tile%s", pass_direction(g->phase), target, target == 1 ? "" : "s");
        if (is_blind_phase(g->phase) && g->blind_count)
            scr_text(s, 2, 1, "+%d blind   chosen %d/%d", g->blind_count, g->pass_selected_count, target);
        else
            scr_text(s, 2, 1, "chosen %d/%d", g->pass_selected_count, target);
        scr_text(s, 19, 1, "Tap a tile, or D-pad + A");
        scr_text(s, 20, 1, "B: clear   X: card   Y: check");
        scr_text(s, 21, 1, "START: sort   Jokers stay");
    } else if (g->phase == PHASE_SECOND_DECISION) {
        scr_text(s, 1, 1, "SECOND CHARLESTON? (optional)");
        scr_text(s, 2, 1, g->second_charleston ? "    [YES]    no" : "     yes    [NO]");
        scr_text(s, 19, 1, "LEFT/RIGHT: change");
        scr_text(s, 20, 1, "A: confirm");
    } else if (g->phase == PHASE_COURTESY_COUNT) {
        scr_text(s, 1, 1, "COURTESY PASS with ACROSS");
        scr_text(s, 2, 1, "tiles to swap:  < %d >", g->courtesy_count);
        scr_text(s, 19, 1, "LEFT/RIGHT: change number");
        scr_text(s, 20, 1, "A: confirm");
    } else if (g->phase == PHASE_COURTESY_SELECT) {
        scr_text(s, 1, 1, "COURTESY: choose %d tile%s", target, target == 1 ? "" : "s");
        scr_text(s, 2, 1, "chosen %d/%d", g->pass_selected_count, target);
        scr_text(s, 19, 1, "Tap a tile, or D-pad + A");
        scr_text(s, 20, 1, "B: clear choices");
    } else if (g->phase == PHASE_PLAYER_DRAW) {
        scr_text(s, 1, 1, "YOUR TURN");
        scr_text(s, 2, 1, "Press A to draw a tile");
        scr_text(s, 19, 1, "A: draw   X: card");
        scr_text(s, 20, 1, "Y: check hand  START: sort");
    } else if (g->phase == PHASE_PLAYER_DISCARD && g->exchange_mode) {
        scr_text(s, 1, 1, "JOKER SWAP  (see top screen)");
        scr_text(s, 2, 1, "%s group %d, Joker %d",
                 seat_names[g->exchange_seat % PLAYER_COUNT], g->exchange_exposure + 1,
                 g->exchange_joker_position + 1);
        scr_text(s, 19, 1, "L/R: group   X: Joker");
        scr_text(s, 20, 1, "Pick your matching tile");
        scr_text(s, 21, 1, "A: swap   B: done");
    } else if (g->phase == PHASE_PLAYER_DISCARD) {
        scr_text(s, 1, 1, "YOUR TURN: DISCARD");
        scr_text(s, 2, 1, "Choose a tile to throw away");
        scr_text(s, 19, 1, "A: discard   Y: Mah Jongg?");
        scr_text(s, 20, 1, "SELECT: Joker swap  X: card");
        scr_text(s, 21, 1, "START: sort rack");
    } else if (g->phase == PHASE_CLAIM_WINDOW && g->claim_is_mahjongg) {
        label_of(g->pending_discard, name);
        scr_text(s, 1, 1, "%s discarded %s", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        scr_text(s, 2, 1, "It completes your hand!");
        scr_text(s, 19, 1, "Y: MAH JONGG!");
        scr_text(s, 20, 1, "B: let it go");
    } else if (g->phase == PHASE_CLAIM_WINDOW) {
        label_of(g->pending_discard, name);
        scr_text(s, 1, 1, "%s discarded %s. Call it?", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        scr_text(s, 2, 1, "%s: choose %d more %s/Joker", group_name(g->claim_group_size),
                 g->claim_group_size - 1, name);
        scr_text(s, 19, 1, "L/R: pung/kong/quint");
        scr_text(s, 20, 1, "Tap or D-pad + A: choose");
        scr_text(s, 21, 1, "Y: call it   B: let it go");
    } else if (g->phase == PHASE_AI_TURN) {
        scr_text(s, 1, 1, "Opponents are playing...");
        scr_text(s, 19, 1, "X: card   Y: check hand");
        scr_text(s, 20, 1, "START: sort rack");
    } else if (g->phase == PHASE_HAND_WON) {
        scr_text(s, 1, 1, "%s WINS - MAH JONGG!", seat_names[g->winner_seat % PLAYER_COUNT]);
        scr_fit(s, 2, 1, 30, g->winning_notation);
        scr_text(s, 19, 1, "Hand value: %d points", g->winning_points);
        scr_text(s, 20, 1, "START: next hand");
        scr_text(s, 21, 1, "B: main menu");
    } else if (g->phase == PHASE_HAND_OVER) {
        scr_text(s, 1, 1, "WALL GAME");
        scr_text(s, 2, 1, "The wall ran out. No winner.");
        scr_text(s, 19, 1, "START: next hand");
        scr_text(s, 20, 1, "B: main menu");
    }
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

/* ------------------------------------------------------- top: the card */

/* The 2026 card on the top screen, so your rack stays visible below. Each hand
   is printed like the real card: characters on a cream strip in up to three
   colours (same colour = same suit; the theme's Bam, Crak and Dot colours),
   with its rule ("Any 2 suits ...") underneath. */
static void draw_card(const GameState *g) {
    TextScreen *s = &topWant;
    const CardCatalogEntry *sel = card_catalog_get(g->typed_card_index), *e;
    int start, i;

    scr_clear(s);
    scr_text(s, 0, 1, "THE 2026 CARD");
    scr_text(s, 0, 25, "%2d/55", g->typed_card_index + 1);

    if (g->typed_card_detail && sel) {
        scr_fit(s, 2, 1, 30, sel->category);
        gfx_card_strip(1, 4, 30, sel->notation, sel->notation_colors, 1);
        if (sel->alternative) {
            scr_text(s, 6, 1, "or");
            if (!sel->alternative_colors ||
                !gfx_card_strip(4, 6, 27, sel->alternative, sel->alternative_colors, 0))
                scr_wrap(s, 7, 1, 30, 2, sel->alternative);
        }
        scr_text(s, 10, 1, "Value %d  %s", sel->points, sel->concealed ? "CONCEALED (C)" : "EXPOSED (X)");
        scr_wrap(s, 12, 1, 30, 4, sel->printed_rule);
        scr_wrap(s, 17, 1, 30, 2, "Jokers only in groups of 3 or more, never singles or pairs.");
        scr_text(s, 20, 1, "Same colour = same suit.");
        scr_text(s, 21, 1, "Dragons: colour of their suit.");
        return;
    }

    if (sel) scr_fit(s, 1, 1, 30, sel->category);
    start = (g->typed_card_index / CARD_PAGE_SIZE) * CARD_PAGE_SIZE;
    for (i = 0; i < CARD_PAGE_SIZE; ++i) {
        int index = start + i, row = CARD_LIST_ROW0 + i * 2;
        e = card_catalog_get(index);
        if (!e) break;
        scr_text(s, row, 0, "%c%2d", index == g->typed_card_index ? '>' : ' ', index + 1);
        if (!gfx_card_strip(3, row, 24, e->notation, e->notation_colors, index == g->typed_card_index))
            scr_fit(s, row, 4, 23, e->notation);
        scr_text(s, row, 28, "%c%d", e->concealed ? 'C' : 'X', e->points);
        scr_fit(s, row + 1, 4, 27, e->printed_rule);
    }
    if (sel) scr_wrap(s, 21, 1, 30, 2, sel->printed_rule);
}

/* ------------------------------------------------------- title and menu */

static void draw_title_top(const TitleMenu *m) {
    TextScreen *s = &topWant;
    /* Flower, 1 Dot, 2 Bam, 3 Crak, East, the three Dragons, Joker. */
    static const int row_faces[] = {TILEART_FACE_FLOWER, 0, 10, 20, TILEART_FACE_EAST,
        TILEART_FACE_RED_DRAGON, TILEART_FACE_RED_DRAGON + 1, TILEART_FACE_RED_DRAGON + 2,
        TILEART_FACE_JOKER};
    int i, n = (int)(sizeof row_faces / sizeof row_faces[0]);
    scr_clear(s);
    gfx_logo((32 - TILEART_LOGO_W_CELLS) / 2, 2);
    scr_center(s, 8, "AMERICAN MAH JONGG");
    for (i = 0; i < n; ++i)
        gfx_small_tile((32 - (n * 3 - 1)) / 2 + i * 3, 10, row_faces[i], GFX_PAL_NORMAL);
    scr_center(s, 14, "Plays the 2026 card");
    scr_center(s, 15, "You vs. 3 computer players");
    if ((m->frame / 30) % 2 == 0) scr_center(s, 18, "PRESS START");
    scr_center(s, 21, "Theme: %s", gfx_theme_name(gfx_theme()));
}

static void draw_title_menu(const TitleMenu *m) {
    TextScreen *s = &bottomWant;
    /* Sample tiles in the theme's colours: plain, cursor and lit faces. */
    static const int faces[] = {TILEART_FACE_JOKER, 4, TILEART_FACE_RED_DRAGON,
                                TILEART_FACE_EAST, 16, TILEART_FACE_FLOWER};
    static const int pals[] = {GFX_PAL_NORMAL, GFX_PAL_CURSOR, GFX_PAL_NORMAL,
                               GFX_PAL_LIT, GFX_PAL_NORMAL, GFX_PAL_NORMAL};
    int i;
    scr_clear(s);
    scr_center(s, 0, "MAIN MENU");
    scr_rule(s, 1, '-');
    scr_text(s, TITLE_ROW_START, 2, "%c START GAME", m->item == TITLE_ITEM_START ? '>' : ' ');
    scr_text(s, TITLE_ROW_THEME, 2, "%c THEME", m->item == TITLE_ITEM_THEME ? '>' : ' ');
    if (m->theme_choice == TITLE_SHUFFLE) scr_center(s, TITLE_ROW_THEME + 1, "< Shuffle: new each hand >");
    else scr_center(s, TITLE_ROW_THEME + 1, "< %s >", gfx_theme_name(m->theme_choice));
    scr_text(s, TITLE_ROW_BLIND, 2, "%c Blind pass: %s", m->item == TITLE_ITEM_BLIND ? '>' : ' ',
             m->blind_pass ? "ON" : "OFF");
    scr_text(s, TITLE_ROW_BLIND + 1, 4, "%s", m->blind_pass ? "Asks on 1st LEFT, 2nd RIGHT"
                                                             : "No blind-pass question");
    for (i = 0; i < 6; ++i) gfx_big_tile(4 + i * 4, TITLE_PREVIEW_ROW, faces[i], pals[i]);
    gfx_ledge(TITLE_PREVIEW_ROW + 6, 3, 28, 9);
    scr_text(s, 21, 1, "UP/DOWN: choose  L/R: change");
    scr_text(s, 22, 1, "A or START: play  Touch: tap");
}

void render_title(const TitleMenu *m) {
    gfx_begin();
    gfx_scene_view(GFX_SCENE_PLAIN);
    draw_title_top(m);
    draw_title_menu(m);
    gfx_end();
    scr_present(&topWant, &topShown, emit_to_console, &topConsole);
    scr_present(&bottomWant, &bottomShown, emit_to_console, &bottomConsole);
}

/* Read-only access to the drawn text, for the PC test harness. */
const TextScreen *render_debug_screen(int bottom) { return bottom ? &bottomWant : &topWant; }

/* ------------------------------------------------------------------ frame */

void render_game(const GameState *game) {
    gfx_begin();
    if (game->view_mode == VIEW_TYPED_CARD) {
        gfx_scene_view(GFX_SCENE_DIM);   /* deluxe theme: calm the scene behind the card */
        draw_card(game);
        draw_rack(game);
    } else {
        gfx_scene_view(GFX_SCENE_GAME);
        draw_table(game);
        if (game->view_mode == VIEW_ANALYSIS) draw_analysis(game);
        else draw_rack(game);
    }
    gfx_end();
    scr_present(&topWant, &topShown, emit_to_console, &topConsole);
    scr_present(&bottomWant, &bottomShown, emit_to_console, &bottomConsole);
}
