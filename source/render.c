#include "render.h"
#include "card_catalog.h"
#include "card_analyzer.h"
#include "screen.h"
#include "gfx.h"
#include "tile_art.h"
#include "version.h"
#include "music.h"
#include "record.h"
#include <nds.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Display. Each frame both screens are drawn into RAM: text into TextScreen
   buffers (screen.c, sent to the libnds consoles as changed characters only),
   pixel-art tiles into tile maps (gfx.c, copied only when changed) and touch
   buttons as sprites. Top screen: the table, or the card. Bottom (touch)
   screen: the rack of the player holding the DS, with touch buttons. */

static PrintConsole topConsole;
static PrintConsole bottomConsole;
static TextScreen topWant, topShown, bottomWant, bottomShown;
static unsigned frame_counter;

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
    /* Text sits 1 pixel right and down: a little room from every edge and
       panel border (the letters still stay inside their own 8 x 8 cell). */
    if (topConsole.bgId >= 0 && topConsole.bgId < 8) bgSetScroll(topConsole.bgId, -1, -1);
    if (bottomConsole.bgId >= 0 && bottomConsole.bgId < 8) bgSetScroll(bottomConsole.bgId, -1, -1);
    bgUpdate();
    /* Tile and felt layers under the text, coloured by the default theme
       (Midnight Brass); gfx_set_theme also sets the backdrops and text colour. */
    gfx_init(0);
    scr_clear(&topShown);
    scr_clear(&bottomShown);
}

/* ---------------------------------------------------------- touch buttons */

#define MAX_BUTTONS 16
typedef struct { u32 key; short x, y, w, h; } Button;
static Button buttons[MAX_BUTTONS];
static int button_count, lit_button = -1, lit_frames;
static unsigned long buttons_dropped;     /* buttons that did not fit (tests check 0) */
typedef struct { u32 key; const char *label; } ButtonSpec;

/* A row of touch buttons on text row `row`, centred. Each shows its label
   ("A: draw") on a sprite background; touching it presses that key. */
static void button_row(int row, const ButtonSpec *specs, int n, unsigned on_mask) {
    TextScreen *s = &bottomWant;
    int i, total = 0, col;
    for (i = 0; i < n; ++i) total += (int)strlen(specs[i].label) + 2 + (i ? 1 : 0);
    col = (32 - total) / 2;
    if (col < 0) col = 0;
    for (i = 0; i < n && button_count < MAX_BUTTONS; ++i) {
        int w = (int)strlen(specs[i].label) + 2;
        Button *b = &buttons[button_count];
        if (col + w > 32) { buttons_dropped += (unsigned long)(n - i); break; }
        b->key = specs[i].key;
        b->x = (short)(col * 8); b->y = (short)(row * 8 - 2); b->w = (short)(w * 8); b->h = 13;
        gfx_button(b->x, b->y, b->w, ((on_mask >> i) & 1u) || (button_count == lit_button && lit_frames > 0));
        scr_text(s, row, col + 1, "%s", specs[i].label);
        ++button_count;
        col += w + 1;
    }
}
#define BUTTONS(row, ...) do { static const ButtonSpec spec_[] = { __VA_ARGS__ }; \
    button_row(row, spec_, (int)(sizeof spec_ / sizeof spec_[0]), 0); } while (0)

int render_button_at(int px, int py, u32 *key) {
    int i;
    for (i = 0; i < button_count; ++i) {
        const Button *b = &buttons[i];
        if (px >= b->x && px < b->x + b->w && py >= b->y - 1 && py < b->y + b->h + 1) {
            if (key) *key = b->key;
            lit_button = i; lit_frames = 8;
            return 1;
        }
    }
    return 0;
}
int render_button_count(void) { return button_count; }
unsigned long render_buttons_dropped(void) { return buttons_dropped; }

static void begin_frame(void) {
    gfx_begin();
    button_count = 0;
    ++frame_counter;
    if (lit_frames > 0) --lit_frames;
}
static void end_frame(void) {
    gfx_end();
    scr_present(&topWant, &topShown, emit_to_console, &topConsole);
    scr_present(&bottomWant, &bottomShown, emit_to_console, &bottomConsole);
}

/* ---------------------------------------------------------------- helpers */

static void label_of(Tile t, char out[4]) { tile_label(t, out); }

/* Text wider than `width` scrolls slowly (with a pause at each end). */
static void marquee(TextScreen *s, int row, int col, int width, const char *text, unsigned since) {
    int len = (int)strlen(text), over = len - width, off, t;
    if (over <= 0) { scr_fit(s, row, col, width, text); return; }
    t = (int)(((frame_counter - since) / 8) % (unsigned)(over + 24));
    off = t < 12 ? 0 : (t - 12 > over ? over : t - 12);
    scr_fit(s, row, col, width, text + off);
}
/* Text wider than `width` is cut at a word with ".." added. */
static void cropped(TextScreen *s, int row, int col, int width, const char *text) {
    char buf[64];
    int len = (int)strlen(text), cut;
    if (len <= width) { scr_fit(s, row, col, width, text); return; }
    cut = width - 2;
    {   /* back up to a word break if one is close, else cut mid-word */
        int k = cut;
        while (k > cut - 5 && text[k] != ' ') --k;
        if (text[k] == ' ') cut = k;
    }
    if (cut >= (int)sizeof buf - 3) cut = (int)sizeof buf - 3;
    memcpy(buf, text, (size_t)cut);
    while (cut > 0 && (buf[cut - 1] == ' ' || buf[cut - 1] == ';' || buf[cut - 1] == ',')) --cut;
    buf[cut] = '.'; buf[cut + 1] = '.'; buf[cut + 2] = '\0';
    scr_fit(s, row, col, width, buf);
}

static int viewer(const GameState *g) { return GAME_VIEWER(g); }

static int player_card_matches(const GameState *game, CardMatchResult matches[8]) {
    CardExposureGroup groups[MAX_EXPOSURES];
    int i, j, count = 0, exposed_tiles = 0, me = viewer(game);
    if (!game) return 0;
    for (i = 0; i < game->exposure_count[me] && i < MAX_EXPOSURES; ++i) {
        const Exposure *source = &game->exposures[me][i];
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
    return seat == viewer(g) ? g->rack_count : g->opponent_counts[seat];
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

/* "YOU" in single player; "P2" for people in pass and play; "CPU" otherwise. */
static void player_tag(const GameState *g, int seat, char out[4]) {
    if (!GAME_IS_HUMAN(g, seat)) snprintf(out, 4, "CPU");
    else if (game_human_count(g) == 1) snprintf(out, 4, "YOU");
    else { out[0] = 'P'; out[1] = (char)('0' + g->player_number[seat] % 10); out[2] = 0; }
}

/* ------------------------------------------------------------ top screen */

/* Exposed groups as small tiles from (row, col0), at most `width` cells wide.
   A one-cell gap separates groups when there is room. Returns how many
   tiles did not fit. */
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

/* One player's band (3 rows from `row`): their icon, seat name, a turn
   marker, the tile count with YOU / P2 / CPU, and their exposed groups. */
static void draw_player_band(const GameState *g, int seat, int row, int active) {
    TextScreen *s = &topWant;
    char tag[4];
    int hidden;
    gfx_icon(GFX_TOP, 0, row, g->player_icon[seat]);
    scr_text(s, row, 2, "%s", seat_names[seat]);
    if (active) gfx_misc(7, row, TILEART_MISC_TURN);
    player_tag(g, seat, tag);
    scr_text(s, row + 1, 2, "%2d", seat_tile_count(g, seat));
    gfx_misc(4, row + 1, TILEART_MISC_TILES);
    scr_text(s, row + 1, 5, "%s", tag);
    hidden = draw_exposures(g, seat, row, TOP_TILES_COL, 32 - TOP_TILES_COL);
    if (hidden) scr_text(s, row + 2, 2, "+%d", hidden);
}

/* A card line as a strip with its label and value: "5a  222 444 6666 8888  X25". */
static void star_strip(int col, int row, int line_index) {
    const CardLine *line = card_line_get(line_index);
    const CardCatalogEntry *row_info;
    char text[40], colours[40];
    int n;
    if (!line) return;
    row_info = card_catalog_get(line->row);
    n = snprintf(text, sizeof text, "%-3s %s %c%d", line->label, line->notation,
                 row_info && row_info->concealed ? 'C' : 'X', row_info ? row_info->points : 0);
    if (n <= 0 || n >= (int)sizeof text) return;
    memset(colours, '0', (size_t)n);
    colours[n] = '\0';
    memcpy(colours + 4, line->colors, strlen(line->colors));
    gfx_card_strip(col, row, 32 - col, text, colours, 0);
}

static void center_in(TextScreen *s, int row, int col0, int width, const char *text) {
    int len = (int)strlen(text);
    if (len > width) len = width;
    scr_fit(s, row, col0 + (width - len) / 2, width, text);
}

static void draw_table(const GameState *g) {
    TextScreen *s = &topWant;
    char name[4], banner[40];
    int i, first, me = viewer(g), stars = 0;
    static unsigned status_since;
    static char last_status[64];

    scr_clear(s);
    /* Banner (row 0, right of the first player's band). */
    switch (g->phase) {
    case PHASE_CHARLESTON_RIGHT: case PHASE_CHARLESTON_ACROSS: case PHASE_CHARLESTON_LEFT:
        snprintf(banner, sizeof banner, "1ST CHARLESTON: %s", pass_direction(g->phase)); break;
    case PHASE_SECOND_LEFT: case PHASE_SECOND_ACROSS: case PHASE_SECOND_RIGHT:
        snprintf(banner, sizeof banner, "2ND CHARLESTON: %s", pass_direction(g->phase)); break;
    case PHASE_SECOND_DECISION: snprintf(banner, sizeof banner, "2ND CHARLESTON?"); break;
    case PHASE_COURTESY_COUNT: case PHASE_COURTESY_SELECT: snprintf(banner, sizeof banner, "COURTESY PASS"); break;
    case PHASE_PLAYER_DRAW:    snprintf(banner, sizeof banner, "%s TURN: DRAW", game_human_count(g) > 1 ? seat_names[me] : "YOUR"); break;
    case PHASE_PLAYER_DISCARD: snprintf(banner, sizeof banner, "%s TURN: DISCARD", game_human_count(g) > 1 ? seat_names[me] : "YOUR"); break;
    case PHASE_AI_TURN:        snprintf(banner, sizeof banner, "%s IS PLAYING", seat_names[g->ai_next_seat % PLAYER_COUNT]); break;
    case PHASE_CLAIM_WINDOW:   snprintf(banner, sizeof banner, "CALL THE DISCARD?"); break;
    case PHASE_HAND_WON:       snprintf(banner, sizeof banner, "MAH JONGG!"); break;
    case PHASE_HAND_OVER:      snprintf(banner, sizeof banner, "WALL GAME - NO WINNER"); break;
    default:                   snprintf(banner, sizeof banner, "MAHJ DS"); break;
    }
    if (g->view_mode == VIEW_ANALYSIS) snprintf(banner, sizeof banner, "HAND CHECK");
    if (g->call_window) snprintf(banner, sizeof banner, "ANYONE CALLING?");
    center_in(s, 0, 9, 23, banner);

    /* The other players around you: across, on your right, on your left. */
    for (i = 0; i < 3; ++i) {
        static const int offset[3] = {2, 1, 3};
        int seat = (me + offset[i]) % PLAYER_COUNT;
        int active = (g->phase == PHASE_AI_TURN && g->ai_next_seat == seat) ||
                     ((g->phase == PHASE_PLAYER_DRAW || g->phase == PHASE_PLAYER_DISCARD) &&
                      g->current_player == seat);
        draw_player_band(g, seat, TOP_SEAT_ROW0 + i * GFX_SMALL_H, active);
    }

    /* Discards: the newest 28, 14 per row; the latest is highlighted. */
    scr_text(s, TOP_DISCARD_ROW - 1, 1, "DISCARDS %-3d last %-5s WALL %d", g->discard_count,
             g->discard_count ? seat_names[g->discard_owner[g->discard_count - 1] % PLAYER_COUNT] : "-",
             g->wall_count - g->wall_pos);
    first = g->discard_count > TOP_DISCARDS_SHOWN ? g->discard_count - TOP_DISCARDS_SHOWN : 0;
    for (i = first; i < g->discard_count; ++i) {
        int k = i - first;
        gfx_small_tile(2 + (k % 14) * GFX_SMALL_W, TOP_DISCARD_ROW + (k / 14) * GFX_SMALL_H,
                       gfx_face_of(g->discards[i]),
                       i == g->discard_count - 1 ? GFX_PAL_LIT : GFX_PAL_NORMAL);
    }

    /* You: icon and exposures (your rack is on the touch screen). */
    draw_player_band(g, me, TOP_YOU_ROW, game_viewer_is_human_turn(g));

    /* The latest message, then your starred card lines. */
    if (strcmp(last_status, g->status) != 0) {
        snprintf(last_status, sizeof last_status, "%s", g->status);
        status_since = frame_counter;
    }
    marquee(s, TOP_STATUS_ROW, 1, 30, g->status, status_since);
    for (i = 0; i < 3 && !g->handoff; ++i) {      /* stars stay hidden until the player is ready */
        int line = g->starred[me][i] - 1;
        if (line < 0) continue;
        gfx_misc(0, TOP_STAR_ROW + stars, TILEART_MISC_STAR);
        star_strip(1, TOP_STAR_ROW + stars, line);
        ++stars;
    }
    if (!stars && !g->handoff) scr_text(s, TOP_STAR_ROW, 1, "Star 3 card lines: X, SELECT");
    (void)name; (void)label_of;
}

/* --------------------------------------------------------- bottom: rack */

static int in_list(const u8 *list, int count, int index) {
    int i;
    for (i = 0; i < count; ++i) if (list[i] == index) return 1;
    return 0;
}

/* Your rack as big tiles: two rows of 7 on wooden ledges. Chosen tiles are
   raised one cell; the cursor tile is yellow with an arrow on the ledge.
   While the stylus drags a tile, the others close up around a gap where it
   will land, and the tile itself follows the stylus (a sprite). */
static void draw_rack_tiles(const GameState *g) {
    int order[RACK_SIZE], n = 0, i, slot, arrow[2] = {-1, -1};
    int dragging = g->drag_from < g->rack_count && g->drag_to < g->rack_count;
    for (i = 0; i < g->rack_count; ++i) if (!dragging || i != g->drag_from) order[n++] = i;
    if (dragging) {
        for (i = n; i > g->drag_to; --i) order[i] = order[i - 1];
        order[g->drag_to] = -1;                 /* the gap */
        ++n;
    }
    for (slot = 0; slot < RACK_SIZE; ++slot) {
        int r = slot < 7 ? 0 : 1;
        int row = r == 0 ? RACK_TILE_ROW0 : RACK_TILE_ROW1;
        int col = RACK_TILE_COL0 + (slot % 7) * RACK_TILE_W;
        int index = slot < n ? order[slot] : -2, chosen;
        if (index < 0) { gfx_big_tile(col, row, TILEART_FACE_EMPTY, GFX_PAL_NORMAL); continue; }
        chosen = (g->phase == PHASE_CLAIM_WINDOW)
            ? in_list(g->claim_selected, g->claim_selected_count, index)
            : in_list(g->pass_selected, g->pass_selected_count, index);
        gfx_big_tile(col, row - (chosen ? 1 : 0), gfx_face_of(g->rack[index]),
                     index == g->selected && !dragging ? GFX_PAL_CURSOR : GFX_PAL_NORMAL);
        if (index == g->selected && !dragging) arrow[r] = col + 1;
    }
    gfx_ledge(RACK_TILE_ROW0 + RACK_TILE_H, 1, 30, arrow[0]);
    gfx_ledge(RACK_TILE_ROW1 + RACK_TILE_H, 1, 30, arrow[1]);
    if (dragging)
        gfx_drag_tile(g->drag_x - 16, g->drag_y - 24, gfx_face_of(g->rack[g->drag_from]));
}

static void draw_rack(const GameState *g) {
    TextScreen *s = &bottomWant;
    char name[4];
    int target;

    scr_clear(s);                 /* (your tile count is on the top screen) */
    draw_rack_tiles(g);

    if (g->view_mode == VIEW_TYPED_CARD) {
        /* The card is on the top screen; the rack stays here to compare. */
        scr_text(s, 0, 1, "THE CARD is on top");
        scr_text(s, 1, 1, "Drag tiles to rearrange them.");
        BUTTONS(BUTTON_ROW0, {KEY_UP, "UP"}, {KEY_DOWN, "DOWN"}, {KEY_A, "A: info"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_L, "L:prev"}, {KEY_R, "R:next"}, {KEY_START, "START: sort"});
        BUTTONS(BUTTON_ROW0 + 4, {KEY_SELECT, "SELECT: star"}, {KEY_B, "B: close"});
        return;
    }

    /* Rows 0-1: what to do now. Rows 18-22: touch buttons (with keys). */
    target = game_pass_target(g);
    if (phase_is_pass(g->phase) && is_blind_phase(g->phase) && g->blind_config) {
        scr_text(s, 0, 1, "BLIND PASS?  < %d >", g->blind_count);
        scr_text(s, 1, 1, "Pass incoming tiles on unseen");
        BUTTONS(BUTTON_ROW0, {KEY_LEFT, "LEFT: fewer"}, {KEY_RIGHT, "RIGHT: more"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: confirm (0 = none)"});
    } else if (phase_is_pass(g->phase)) {
        scr_text(s, 0, 1, "PASS %s: choose %d", pass_direction(g->phase), target);
        if (is_blind_phase(g->phase) && g->blind_count)
            scr_text(s, 1, 1, "+%d blind, chosen %d/%d", g->blind_count, g->pass_selected_count, target);
        else
            scr_text(s, 1, 1, "Chosen %d/%d  (Jokers stay)", g->pass_selected_count, target);
        BUTTONS(BUTTON_ROW0, {KEY_B, "B: clear"}, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_START, "START: sort rack"});
    } else if (g->phase == PHASE_SECOND_DECISION) {
        scr_text(s, 0, 1, "SECOND CHARLESTON? (optional)");
        scr_text(s, 1, 1, g->second_charleston ? "   [YES]    no" : "    yes    [NO]");
        BUTTONS(BUTTON_ROW0, {KEY_LEFT, "LEFT: yes"}, {KEY_RIGHT, "RIGHT: no"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: OK"}, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
    } else if (g->phase == PHASE_COURTESY_COUNT) {
        scr_text(s, 0, 1, "COURTESY PASS with ACROSS");
        scr_text(s, 1, 1, "Tiles to swap:  < %d >", g->courtesy_count);
        BUTTONS(BUTTON_ROW0, {KEY_LEFT, "LEFT: fewer"}, {KEY_RIGHT, "RIGHT: more"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: OK"}, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
    } else if (g->phase == PHASE_COURTESY_SELECT) {
        scr_text(s, 0, 1, "COURTESY: choose %d tile%s", target, target == 1 ? "" : "s");
        scr_text(s, 1, 1, "Chosen %d/%d", g->pass_selected_count, target);
        BUTTONS(BUTTON_ROW0, {KEY_B, "B: clear"}, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_START, "START: sort rack"});
    } else if (g->phase == PHASE_PLAYER_DRAW) {
        scr_text(s, 0, 1, "YOUR TURN");
        scr_text(s, 1, 1, "Draw a tile from the wall.");
        BUTTONS(BUTTON_ROW0, {KEY_A, "A: draw"}, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_START, "START: sort rack"});
    } else if (g->phase == PHASE_PLAYER_DISCARD && g->exchange_mode) {
        scr_text(s, 0, 1, "JOKER SWAP: tap your tile");
        scr_text(s, 1, 1, "%s group %d, Joker %d",
                 seat_names[g->exchange_seat % PLAYER_COUNT], g->exchange_exposure + 1,
                 g->exchange_joker_position + 1);
        BUTTONS(BUTTON_ROW0, {KEY_L, "L: group"}, {KEY_R, "R: group"}, {KEY_X, "X: Joker"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: swap"}, {KEY_B, "B: done"});
    } else if (g->phase == PHASE_PLAYER_DISCARD) {
        scr_text(s, 0, 1, "YOUR TURN: DISCARD");
        scr_text(s, 1, 1, "Choose a tile to discard...");
        BUTTONS(BUTTON_ROW0, {KEY_A, "A: discard"}, {KEY_Y, "Y: Mah Jongg?"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_SELECT, "SELECT: Joker swap"}, {KEY_X, "X: card"});
        BUTTONS(BUTTON_ROW0 + 4, {KEY_START, "START: sort rack"});
    } else if (g->phase == PHASE_CLAIM_WINDOW && g->claim_is_mahjongg) {
        label_of(g->pending_discard, name);
        scr_text(s, 0, 1, "%s discarded %s", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        scr_text(s, 1, 1, "It completes your hand!");
        BUTTONS(BUTTON_ROW0, {KEY_Y, "Y: MAH JONGG!"}, {KEY_B, "B: let it go"});
    } else if (g->phase == PHASE_CLAIM_WINDOW) {
        /* Call it? The top screen says which card lines the group fits. */
        label_of(g->pending_discard, name);
        scr_text(s, 0, 1, "%s discarded %s. Call it?", seat_names[g->pending_discard_owner % PLAYER_COUNT], name);
        if (g->claim_timer)
            scr_text(s, 1, 1, "%s of %s?  passing in %d", group_name(g->claim_group_size), name,
                     (g->claim_timer + 59) / 60);
        else
            scr_text(s, 1, 1, "%s of %s: Y to call", group_name(g->claim_group_size), name);
        BUTTONS(BUTTON_ROW0, {KEY_Y, "Y: call it"}, {KEY_B, "B: let it go"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_L, "L: fewer"}, {KEY_R, "R: more"}, {KEY_A, "A: tiles"});
        BUTTONS(BUTTON_ROW0 + 4, {KEY_X, "X: card"});
    } else if (g->phase == PHASE_AI_TURN) {
        scr_text(s, 0, 1, "Opponents are playing...");
        BUTTONS(BUTTON_ROW0, {KEY_X, "X: card"}, {KEY_Y, "Y: check"});
        BUTTONS(BUTTON_ROW0 + 2, {KEY_START, "START: sort rack"});
    } else if (g->phase == PHASE_HAND_WON) {
        scr_text(s, 0, 1, "%s WINS - MAH JONGG!", seat_names[g->winner_seat % PLAYER_COUNT]);
        scr_fit(s, 1, 1, 30, g->winning_notation);
        scr_text(s, 2, 1, "Hand value: %d points", g->winning_points);
        BUTTONS(BUTTON_ROW0, {KEY_START, "START: next hand"}, {KEY_B, "B: menu"});
    } else if (g->phase == PHASE_HAND_OVER) {
        scr_text(s, 0, 1, "WALL GAME");
        scr_text(s, 1, 1, "The wall ran out. No winner.");
        BUTTONS(BUTTON_ROW0, {KEY_START, "START: next hand"}, {KEY_B, "B: menu"});
    }
}

/* Pass and play: after a discard anyone may call it. The rack is hidden
   (people lean in to tap); each person's button calls for them. */
static void draw_call_window(const GameState *g) {
    TextScreen *s = &bottomWant;
    char name[4];
    int seat, n = 0;
    unsigned on = 0;
    ButtonSpec callers[PLAYER_COUNT + 1];
    static char labels[PLAYER_COUNT][12];
    Tile t = g->discards[g->discard_count > 0 ? g->discard_count - 1 : 0];
    scr_clear(s);
    label_of(t, name);
    scr_text(s, 0, 1, "%s discarded %s", seat_names[g->claim_owner % PLAYER_COUNT], name);
    scr_text(s, 1, 1, "Anyone calling it?");
    gfx_big_tile(14, 3, gfx_face_of(t), GFX_PAL_LIT);
    scr_center(s, 11, "Call for a Pung, Kong, Quint");
    scr_center(s, 12, "or Mah Jongg: tap your name.");
    if (g->callers) {
        char who[32];
        int len = snprintf(who, sizeof who, "Calling:");
        for (seat = 0; seat < PLAYER_COUNT; ++seat)
            if (g->callers & (1u << seat))
                len += snprintf(who + len, sizeof who - (size_t)len, " P%d", g->player_number[seat] % 10);
        scr_center(s, 14, "%s", who);
    } else {
        if (g->call_window > 60 * 60) scr_center(s, 14, "Take your time");
        else scr_center(s, 14, "%d...", (g->call_window + 59) / 60);
    }
    for (seat = 0; seat < PLAYER_COUNT; ++seat) {
        int k = (g->claim_owner + 1 + seat) % PLAYER_COUNT;     /* in turn order */
        if (!GAME_IS_HUMAN(g, k) || k == g->claim_owner) continue;
        snprintf(labels[n], sizeof labels[n], "P%d %s", g->player_number[k] % 10, seat_names[k]);
        callers[n].key = GAME_CALL_KEY(k);
        callers[n].label = labels[n];
        if ((g->callers >> k) & 1u) on |= 1u << n;      /* called: drawn pressed */
        ++n;
    }
    button_row(BUTTON_ROW0, callers, n, on);
    BUTTONS(BUTTON_ROW0 + 4, {KEY_B, "B: no calls"});
}

/* Pass and play: the rack stays hidden until the next person has the DS. */
static void draw_handoff(const GameState *g) {
    TextScreen *s = &bottomWant;
    int me = viewer(g);
    scr_clear(s);
    scr_center(s, 2, "PASS THE DS TO");
    gfx_icon(GFX_BOTTOM, 15, 5, g->player_icon[me]);
    scr_center(s, 9, "PLAYER %d - %s", g->player_number[me], seat_names[me]);
    scr_center(s, 10, "%s", tileart_icon_name[g->player_icon[me] % TILEART_ICON_COUNT]);
    scr_center(s, 13, "Everyone else: no peeking!");
    BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: I'm ready"});
}

/* ----------------------------------------------------- bottom: hand check */

static void draw_analysis(const GameState *g) {
    TextScreen *s = &bottomWant;
    CardMatchResult matches[8];
    int n = player_card_matches(g, matches), i, exposed = 0, me = viewer(g);

    for (i = 0; i < g->exposure_count[me] && i < MAX_EXPOSURES; ++i) exposed += g->exposures[me][i].count;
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
    if (n > 0 && g->phase == PHASE_PLAYER_DISCARD && g->self_draw_win_ready)
        BUTTONS(BUTTON_ROW0, {KEY_A, "A: declare MAH JONGG!"});
    BUTTONS(BUTTON_ROW0 + 2, {KEY_B, "B: back"}, {KEY_X, "X: card list"});
}

/* ------------------------------------------------------- top: the card */

/* The 2026 card on the top screen, so your rack stays visible below. Each line
   is printed like the real card: characters on a cream strip in up to three
   colours (same colour = same suit; the theme's Bam, Crak and Dot colours),
   with its rule ("Any 2 suits ...") underneath. Rows printed with "-or-" are
   two lines, 5a and 5b. The selected line's rule scrolls if it is long. */
static void draw_card(const GameState *g) {
    TextScreen *s = &topWant;
    const CardLine *sel = card_line_get(g->typed_card_index), *e;
    const CardCatalogEntry *row = sel ? card_catalog_get(sel->row) : 0;
    static int last_index = -1;
    static unsigned since;
    int me = viewer(g);

    if (g->typed_card_index != last_index) { last_index = g->typed_card_index; since = frame_counter; }
    scr_clear(s);
    scr_text(s, 0, 1, "THE 2026 CARD");
    if (sel) scr_text(s, 0, 23, "%4s/55", sel->label);
    if (!sel || !row) return;

    if (g->typed_card_detail) {
        const CardLine *prev = card_line_get(g->typed_card_index - 1), *next = card_line_get(g->typed_card_index + 1);
        const CardLine *other = (prev && prev->row == sel->row) ? prev : (next && next->row == sel->row) ? next : 0;
        scr_fit(s, 2, 1, 30, row->category);
        gfx_card_strip(1, 4, 30, sel->notation, sel->colors, 1);
        if (other) {
            scr_text(s, 6, 1, "or %s:", other->label);
            gfx_card_strip(8, 6, 24, other->notation, other->colors, 0);
        }
        scr_text(s, 8, 1, "Value %d  %s", row->points, row->concealed ? "CONCEALED (C)" : "EXPOSED (X)");
        scr_wrap(s, 10, 1, 30, 3, sel->rule);
        if (strcmp(sel->rule, row->printed_rule) != 0) {
            scr_text(s, 13, 1, "Card says:");
            scr_wrap(s, 14, 1, 30, 2, row->printed_rule);
        }
        scr_wrap(s, 17, 1, 30, 2, "Jokers only in groups of 3 or more, never singles or pairs.");
        scr_text(s, 20, 1, "Same colour = same suit.");
        scr_text(s, 21, 1, "Dragons: colour of their suit.");
        return;
    }

    /* One section of the card at a time: "< 2468 >", L/R for the others. */
    {
        int cat = sel->category, first = card_category_first_line(cat), n = card_category_line_count(cat);
        int in_cat = g->typed_card_index - first, top = in_cat - 2, k;
        if (top > n - CARD_LINES_SHOWN) top = n - CARD_LINES_SHOWN;
        if (top < 0) top = 0;
        scr_center(s, 1, "< %s >", card_category_name(cat));
        for (k = 0; k < CARD_LINES_SHOWN && top + k < n; ++k) {
            int index = first + top + k, r = CARD_LIST_ROW0 + k * 3, selected = index == g->typed_card_index;
            const CardCatalogEntry *info;
            e = card_line_get(index);
            if (!e) break;
            info = card_catalog_get(e->row);
            scr_text(s, r, 0, "%c%s", selected ? '>' : ' ', e->label);
            if (!gfx_card_strip(4, r, 23, e->notation, e->colors, selected))
                scr_fit(s, r, 5, 21, e->notation);
            if (info) scr_text(s, r, 28, "%c%d", info->concealed ? 'C' : 'X', info->points);
            if (game_is_starred(g, me, index)) gfx_misc(27, r, TILEART_MISC_STAR);
            if (selected) marquee(s, r + 1, 4, 27, e->rule, since);
            else cropped(s, r + 1, 4, 27, e->rule);
        }
        if (n > CARD_LINES_SHOWN)
            scr_text(s, 21, 1, "%s line %d of %d %s", top > 0 ? "^" : " ", in_cat + 1, n,
                     top + CARD_LINES_SHOWN < n ? "v" : " ");
        else
            scr_text(s, 21, 1, "%d line%s", n, n == 1 ? "" : "s");
        scr_text(s, 21, 21, "stars %d/3", game_star_count(g, me));
    }
    {
        const CardLine *prev = card_line_get(g->typed_card_index - 1), *next = card_line_get(g->typed_card_index + 1);
        if ((prev && prev->row == sel->row) || (next && next->row == sel->row))
            scr_text(s, 22, 1, "Line %d: two versions, a and b", sel->row + 1);
    }
}

/* Read-only access to the drawn text, for the PC test harness. */
const TextScreen *render_debug_screen(int bottom) { return bottom ? &bottomWant : &topWant; }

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
    scr_center(s, 15, "1 player, or 2-4 pass and play");
    if ((m->frame / 30) % 2 == 0) scr_center(s, 18, "PRESS START");
    scr_center(s, 21, "Theme: %s", gfx_theme_name(gfx_theme()));
    scr_text(s, 22, 31 - (int)strlen(MAHJDS_VERSION), "%s", MAHJDS_VERSION);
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
    scr_text(s, 0, 31 - (int)strlen(MAHJDS_VERSION), "%s", MAHJDS_VERSION);
    scr_text(s, TITLE_ROW_START, 2, "%c START GAME", m->item == TITLE_ITEM_START ? '>' : ' ');
    scr_text(s, TITLE_ROW_THEME, 2, "%c THEME", m->item == TITLE_ITEM_THEME ? '>' : ' ');
    if (m->theme_choice == TITLE_SHUFFLE) scr_center(s, TITLE_ROW_THEME + 1, "< Shuffle: new each hand >");
    else scr_center(s, TITLE_ROW_THEME + 1, "< %s >", gfx_theme_name(m->theme_choice));
    scr_text(s, TITLE_ROW_BLIND, 2, "%c Blind pass: %s", m->item == TITLE_ITEM_BLIND ? '>' : ' ',
             m->blind_pass ? "ON" : "OFF");
    scr_text(s, TITLE_ROW_CALLS, 2, "%c Call time: %s", m->item == TITLE_ITEM_CALLS ? '>' : ' ',
             title_call_time_name(m->call_time));
    scr_text(s, TITLE_ROW_MUSIC, 2, "%c Music: %s", m->item == TITLE_ITEM_MUSIC ? '>' : ' ',
             m->music ? "ON" : "OFF");
    if (m->music) scr_text(s, TITLE_ROW_MUSIC, 17, "%s", music_song_name(title_song(m)));
    scr_text(s, TITLE_ROW_RECORD, 2, "%c RECORD", m->item == TITLE_ITEM_RECORD ? '>' : ' ');
    if (m->record && m->record->hands) scr_text(s, TITLE_ROW_RECORD, 12, "%u won of %u", (unsigned)m->record->wins, (unsigned)m->record->hands);
    /* A hint for the highlighted line. */
    switch (m->item) {
    case TITLE_ITEM_BLIND:  scr_center(s, TITLE_ROW_HINT, "%s", m->blind_pass ? "Solo: 1st LEFT, 2nd RIGHT" : "No blind-pass question"); break;
    case TITLE_ITEM_CALLS:  scr_center(s, TITLE_ROW_HINT, "%s", m->call_time == TITLE_CALL_TIME_COUNT - 1 ? "No timer: you decide" : "Time to call a tile"); break;
    case TITLE_ITEM_RECORD: scr_center(s, TITLE_ROW_HINT, "Your wins, saved on the card"); break;
    default: break;
    }
    for (i = 0; i < 6; ++i) gfx_big_tile(4 + i * 4, TITLE_PREVIEW_ROW, faces[i], pals[i]);
    gfx_ledge(TITLE_PREVIEW_ROW + 6, 3, 28, 9);
    scr_text(s, 22, 1, "UP/DOWN, L/R: set  START: play");
}

/* Setup, top screen: who sits where. */
static void draw_setup_top(const TitleMenu *m) {
    TextScreen *s = &topWant;
    int p;
    scr_clear(s);
    scr_center(s, 0, "PLAYERS");
    for (p = 0; p < 4; ++p) {
        int seat = TITLE_PLAYER_SEAT(p), row = 2 + p * 5;
        scr_text(s, row + 1, 4, "%s", seat_names[seat]);
        if (p < m->players && (m->screen != TITLE_SCREEN_ICONS || p < m->picking ||
                               (p == m->picking))) {
            int icon = p < m->picking || m->screen != TITLE_SCREEN_ICONS ? m->icons[p] : m->icon_cursor;
            gfx_icon(GFX_TOP, 1, row, icon);
            scr_text(s, row + 1, 11, "Player %d", p + 1);
            scr_text(s, row + 2, 11, "%s%s", tileart_icon_name[icon % TILEART_ICON_COUNT],
                     p == m->picking && m->screen == TITLE_SCREEN_ICONS ? "?" : "");
        } else if (p < m->players) {
            scr_text(s, row + 1, 11, "Player %d", p + 1);
        } else {
            scr_text(s, row + 1, 11, "Computer");
            scr_text(s, row + 2, 11, "(random icon)");
        }
    }
    scr_center(s, 22, "Play moves S - W - N - E");
}

static void draw_players_menu(const TitleMenu *m) {
    TextScreen *s = &bottomWant;
    static const char *const option[4] = {"1 PLAYER  (vs 3 computers)", "2 PLAYERS (+2 computers)",
                                          "3 PLAYERS (+1 computer)", "4 PLAYERS (pass and play)"};
    int i;
    scr_clear(s);
    scr_center(s, 0, "HOW MANY PLAYERS?");
    for (i = 0; i < 4; ++i)
        scr_text(s, TITLE_PLAYERS_ROW0 + i * 3, 1, "%c %s", m->players == i + 1 ? '>' : ' ', option[i]);
    scr_wrap(s, 15, 1, 30, 2, "Pass the DS on when it asks. Computers fill empty seats.");
    BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: choose"}, {KEY_B, "B: back"});
}

static void draw_icon_picker(const TitleMenu *m) {
    TextScreen *s = &bottomWant;
    int i, arrow[2] = {-1, -1};
    scr_clear(s);
    if (m->players > 1) scr_text(s, 0, 1, "PLAYER %d: PICK YOUR ICON", m->picking + 1);
    else scr_text(s, 0, 1, "PICK YOUR PLAYER ICON");
    scr_text(s, 1, 1, "%s", tileart_icon_name[m->icon_cursor % TILEART_ICON_COUNT]);
    for (i = 0; i < TILEART_ICON_COUNT; ++i) {
        int row = i < 7 ? TITLE_ICON_ROW0 : TITLE_ICON_ROW1, col = TITLE_ICON_COL(i);
        int taken = title_icon_taken(m, i, m->picking);
        if (taken) scr_text(s, row + 1, col, "P%d", taken);
        else gfx_icon(GFX_BOTTOM, col, row, i);
        if (i == m->icon_cursor) arrow[i < 7 ? 0 : 1] = col;
    }
    gfx_ledge(TITLE_ICON_ROW0 + 3, 1, 30, arrow[0]);
    gfx_ledge(TITLE_ICON_ROW1 + 3, 1, 30, arrow[1]);
    BUTTONS(BUTTON_ROW0, {KEY_LEFT, "LEFT"}, {KEY_RIGHT, "RIGHT"}, {KEY_UP, "UP"}, {KEY_DOWN, "DOWN"});
    BUTTONS(BUTTON_ROW0 + 2, {KEY_A, "A: choose"}, {KEY_B, "B: back"});
}

/* ------------------------------------------------------------- the Record */

static const char *record_storage_text(int storage) {
    switch (storage) {
    case RECORD_STORAGE_NEW:     return "Saves to MahjDS-record.dat after your first hand.";
    case RECORD_STORAGE_LOADED:  return "Saved in MahjDS-record.dat, next to the game.";
    case RECORD_STORAGE_SAVED:   return "Saved in MahjDS-record.dat, next to the game.";
    case RECORD_STORAGE_DAMAGED: return "The old record file was damaged and ignored. Starting fresh.";
    case RECORD_STORAGE_FAILED:  return "SAVE FAILED (card full or locked). Kept until you switch off.";
    case RECORD_STORAGE_NONE:    return "NOT SAVED: no SD card found. Kept until you switch off.";
    default:                     return "Saving is OFF: kept until you switch off. START turns it ON if you have an SD card or SD image (not DraStic).";
    }
}

static void draw_record_top(const TitleMenu *m) {
    TextScreen *s = &topWant;
    const Record *r = m->record;
    unsigned wins, hands;
    scr_clear(s);
    scr_center(s, 0, "YOUR RECORD");
    if (!r) { scr_center(s, 10, "No record yet"); return; }
    wins = (unsigned)r->wins; hands = (unsigned)r->hands;
    scr_text(s, 2, 2, "%-16s%u", "Hands played", hands);
    scr_text(s, 3, 2, "%-16s%u (%u%%)", "Won", wins, hands ? wins * 100u / hands : 0u);
    scr_text(s, 4, 4, "%-14s%u", "from the wall", (unsigned)r->wins_self);
    scr_text(s, 5, 4, "%-14s%u", "by discard", (unsigned)r->wins_discard);
    scr_text(s, 6, 2, "%-16s%u", "Lost to others", (unsigned)r->lost);
    scr_text(s, 7, 2, "%-16s%u", "Wall games", (unsigned)r->wall);
    scr_text(s, 9, 2, "%-16s%u pts", "Best hand", (unsigned)r->best_points);
    scr_text(s, 10, 2, "%-16s%u pts", "Average win", wins ? (unsigned)(r->points_total / wins) : 0u);
    scr_center(s, 12, "1 player games only");
    scr_text(s, 13, 2, "Saving: %s", r->saving ? "ON" : "OFF");
    scr_wrap(s, 15, 1, 30, 4, record_storage_text(r->storage));
    if (m->record_armed) scr_center(s, 20, "SELECT again: ERASE ALL");
}

static void draw_record_bottom(const TitleMenu *m) {
    TextScreen *s = &bottomWant;
    const Record *r = m->record;
    int i, n, shown = 0;
    static const char *const how[5] = {"", "draw", "discard", "LOST", "wall game"};
    scr_clear(s);
    scr_center(s, 0, m->record_view == 0 ? "HANDS YOU HAVE WON" : "RECENT RESULTS");
    n = title_record_list_count(m);
    if (!r || n == 0) {
        scr_center(s, 8, m->record_view == 0 ? "No wins yet." : "No hands yet.");
    } else if (m->record_view == 0) {
        int lines[CARD_LINE_COUNT];
        record_top_lines(r, lines, CARD_LINE_COUNT);
        for (i = m->record_scroll; i < n && shown < TITLE_RECORD_LINES; ++i, ++shown) {
            const CardLine *cl = card_line_get(lines[i]);
            int row = 2 + shown * 2;
            scr_text(s, row, 1, "%-3s x%-3u %s", cl->label, (unsigned)r->line_wins[lines[i]], card_category_name(cl->category));
            scr_fit(s, row + 1, 4, 27, cl->notation);
        }
    } else {
        for (i = m->record_scroll; i < n && shown < TITLE_RECORD_LINES * 2; ++i, ++shown) {
            int res = 0, line = -1, pts = 0;
            record_recent(r, i, &res, &line, &pts);
            if (res == RECORD_RESULT_SELF || res == RECORD_RESULT_DISCARD)
                scr_text(s, 2 + shown, 1, "%-3s WON %-8s %2d pts", line >= 0 ? card_line_get(line)->label : "?", how[res], pts);
            else
                scr_text(s, 2 + shown, 1, "    %s", how[res]);
        }
    }
    if (n > TITLE_RECORD_LINES) scr_text(s, 17, 1, "%d-%d of %d", m->record_scroll + 1, m->record_scroll + shown, n);
    BUTTONS(BUTTON_ROW0, {KEY_UP, "UP"}, {KEY_DOWN, "DOWN"}, {KEY_L, "L/R: list"});
    {
        ButtonSpec erase[3];
        erase[0].key = KEY_SELECT; erase[0].label = m->record_armed ? "SEL: YES" : "SEL: del";
        erase[1].key = KEY_START; erase[1].label = "START: SD";
        erase[2].key = KEY_B; erase[2].label = "B: back";
        button_row(BUTTON_ROW0 + 2, erase, 3, m->record_armed ? 1u : 0u);
    }
}

void render_title(const TitleMenu *m) {
    begin_frame();
    /* Deluxe theme: the scene (with panels under the title text) behind the
       logo, dimmed behind the setup screens' text. */
    gfx_scene_view(m->screen == TITLE_SCREEN_MENU ? GFX_SCENE_TITLE : GFX_SCENE_DIM);
    if (m->screen == TITLE_SCREEN_MENU) {
        draw_title_top(m);
        draw_title_menu(m);
    } else {
        if (m->screen == TITLE_SCREEN_RECORD) { draw_record_top(m); draw_record_bottom(m); }
        else {
            draw_setup_top(m);
            if (m->screen == TITLE_SCREEN_PLAYERS) draw_players_menu(m);
            else draw_icon_picker(m);
        }
    }
    end_frame();
}

/* ------------------------------------------------------------------ frame */

void render_game(const GameState *game) {
    begin_frame();
    if (game->view_mode == VIEW_TYPED_CARD && !game->handoff) {
        gfx_scene_view(GFX_SCENE_DIM);   /* deluxe theme: calm the scene behind the card */
        draw_card(game);
        draw_rack(game);
    } else {
        gfx_scene_view(GFX_SCENE_GAME);
        draw_table(game);
        if (game->handoff) draw_handoff(game);
        else if (game->call_window) draw_call_window(game);
        else if (game->view_mode == VIEW_ANALYSIS) draw_analysis(game);
        else draw_rack(game);
    }
    end_frame();
}
