/* PC stand-ins for the libnds (BlocksDS) functions Mahj DS uses, so the whole
   game (main.c, input.c, render.c, the engine) can be LINKED and RUN on a PC
   with random button presses and taps. The two text consoles are emulated
   (32 x 24 cells, cursor wraps at the right edge, the bottom row scrolls), and
   every frame the emulated screens must equal what render.c meant to draw.
   It is not an emulator: nothing is shown. */
#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "screen.h"
#include "render.h"

u16 BG_PALETTE[256];
u16 BG_PALETTE_SUB[256];

static unsigned long frames_left = 60000, frames_run = 0;
static u32 rng = 0x2026u;
static u32 down_now = 0;
static int touch_x = 0, touch_y = 0;

/* ---- emulated consoles ---- */
static char screen_grid[2][24][32];
static PrintConsole *current = 0;
static unsigned long scroll_events = 0;

PrintConsole *consoleInit(PrintConsole *c, int layer, int type, int size, int mapBase,
                          int tileBase, bool mainDisplay, bool loadGraphics) {
    (void)layer; (void)type; (void)size; (void)mapBase; (void)tileBase; (void)loadGraphics;
    c->screen = mainDisplay ? 0 : 1; c->x = 0; c->y = 0;
    memset(screen_grid[c->screen], ' ', sizeof screen_grid[c->screen]);
    current = c;
    return c;
}
PrintConsole *consoleSelect(PrintConsole *c) { PrintConsole *old = current; current = c; return old; }
void consoleClear(void) {
    if (!current) return;
    memset(screen_grid[current->screen], ' ', sizeof screen_grid[current->screen]);
    current->x = current->y = 0;
}
void consoleSetCursor(PrintConsole *c, int x, int y) { c->x = x; c->y = y; }
void consolePrintString(const char *str) {
    if (!current) { fprintf(stderr, "FAIL: printed with no console selected\n"); exit(1); }
    for (; *str; ++str) {
        if (current->x >= 32) { current->x = 0; current->y++; }
        if (current->y >= 24) {             /* the real console would scroll */
            ++scroll_events;
            memmove(screen_grid[current->screen][0], screen_grid[current->screen][1], 23 * 32);
            memset(screen_grid[current->screen][23], ' ', 32);
            current->y = 23;
        }
        screen_grid[current->screen][current->y][current->x++] = *str;
    }
}

/* ---- screens reached, for the summary ---- */
static const char *const markers[] = {"1ST CHARLESTON", "BLIND PASS", "2ND CHARLESTON?",
    "COURTESY PASS", "YOUR TURN: DRAW", "YOUR TURN: DISCARD", "IS PLAYING",
    "CALL THE DISCARD?", "WALL GAME", "MAH JONGG!", "2026 CARD", "HAND CHECK"};
#define MARKER_COUNT (int)(sizeof markers / sizeof markers[0])
static unsigned long marker_frames[MARKER_COUNT];

static void check_frame(void) {
    int screen, row, i;
    for (screen = 0; screen < 2; ++screen) {
        const TextScreen *want = render_debug_screen(screen);
        for (row = 0; row < SCR_ROWS; ++row) {
            if (memcmp(want->cell[row], screen_grid[screen][row], 32) != 0) {
                fprintf(stderr, "FAIL: %s screen row %d shows\n  '%.32s'\nbut should show\n  '%.32s'\n",
                        screen ? "bottom" : "top", row, screen_grid[screen][row], want->cell[row]);
                exit(1);
            }
            for (i = 0; i < MARKER_COUNT; ++i) {
                char line[33]; memcpy(line, want->cell[row], 32); line[32] = 0;
                if (strstr(line, markers[i])) ++marker_frames[i];
            }
        }
    }
}

void swiWaitForVBlank(void) {
    if (frames_run == 0) {
        const char *env = getenv("MAHJDS_FRAMES");
        if (env) frames_left = strtoul(env, 0, 10);
        if (BG_PALETTE[0] == 0 || BG_PALETTE_SUB[0] == 0) {
            fprintf(stderr, "FAIL: boot did not set the screen backdrop colours\n");
            exit(1);
        }
    } else {
        check_frame();
    }
    if (frames_left == 0) {
        int i;
        if (scr_overflow_count || scroll_events) {
            fprintf(stderr, "FAIL: %lu text overflows past the screen edge, %lu console scrolls\n",
                    scr_overflow_count, scroll_events);
            exit(1);
        }
        printf("PASS: full DS main loop ran %lu frames of random input; screens always matched, "
               "no text overflow, no scrolling.\n", frames_run);
        printf("      frames per screen:");
        for (i = 0; i < MARKER_COUNT; ++i) printf(" %s=%lu", markers[i], marker_frames[i]);
        printf("\n");
        exit(0);
    }
    --frames_left; ++frames_run;
}

/* ---- random input ---- */
static u32 next_rand(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
void scanKeys(void) {
    static const u32 keys[] = {KEY_A, KEY_A, KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R,
                               KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_START,
                               KEY_SELECT, KEY_TOUCH, KEY_TOUCH, KEY_TOUCH};
    u32 r = next_rand();
    down_now = (r % 3u == 0) ? keys[(r >> 4) % (sizeof keys / sizeof keys[0])] : 0;
    touch_x = (int)(next_rand() % 256u);
    touch_y = (int)(next_rand() % 192u);
}
u32 keysDown(void) { return down_now; }
u32 keysHeld(void) { return down_now; }
void touchRead(touchPosition *t) { t->px = touch_x; t->py = touch_y; }

void videoSetMode(int mode) { (void)mode; }
void videoSetModeSub(int mode) { (void)mode; }
void vramSetBankA(int bank) { (void)bank; }
void vramSetBankC(int bank) { (void)bank; }
