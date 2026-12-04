/* Host stand-ins for the libnds functions Mahj DS uses (render.c prints
   through con_printf, redirected here with -Dcon_printf=stub_con_printf), so the complete game
   (main.c, input.c, render.c and the engine) can be LINKED and RUN on a PC.
   This catches missing functions (link errors) before the real DS build, and
   drives the real main loop with random button presses and screen taps.
   It is not an emulator: nothing is drawn, the text is only formatted. */
#include <nds.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long frames_left = 60000;
static unsigned long frames_run = 0;
static u32 rng = 0x2026u;
static u32 down_now = 0;
static int touch_x = 0, touch_y = 0;
static unsigned long bad_cursor = 0;
/* Screen titles printed by render.c; counting them shows how far play got. */
static const char *const markers[] = {"CHARLESTON RIGHT", "SECOND CHARLESTON?",
    "COURTESY COUNT", "YOUR DRAW", "YOUR DISCARD", "OPPONENTS TURN", "CLAIM WINDOW",
    "HAND OVER", "MAH JONGG!", "TYPED CARD", "HAND ANALYSIS"};
#define MARKER_COUNT (int)(sizeof markers / sizeof markers[0])
static unsigned long marker_frames[MARKER_COUNT];

static u32 next_rand(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

u16 BG_PALETTE[256];
u16 BG_PALETTE_SUB[256];

/* The DS main loop never ends; the host run stops after a fixed number of
   frames from inside the vertical-blank wait, printing a summary. */
void swiWaitForVBlank(void) {
    if (frames_run == 0) {
        const char *env = getenv("MAHJDS_FRAMES");
        if (env) frames_left = strtoul(env, 0, 10);
        if (BG_PALETTE[0] == 0 || BG_PALETTE_SUB[0] == 0) {
            printf("FAIL: boot did not set the screen backdrop colours\n");
            exit(1);
        }
    }
    if (frames_left == 0) {
        int i;
        printf("PASS: full DS main loop ran %lu frames of random input "
               "(%lu off-screen cursor moves).\n", frames_run, bad_cursor);
        printf("      screens reached (frames):");
        for (i = 0; i < MARKER_COUNT; ++i) printf(" %s=%lu", markers[i], marker_frames[i]);
        printf("\n");
        exit(0);
    }
    --frames_left; ++frames_run;
}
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
void consoleInit(PrintConsole *c, int layer, int type, int size, int mapBase,
                 int tileBase, int mainDisplay, int loadGraphics) {
    (void)c; (void)layer; (void)type; (void)size; (void)mapBase; (void)tileBase;
    (void)mainDisplay; (void)loadGraphics;
}
void consoleSelect(PrintConsole *c) { (void)c; }
void consoleClear(void) {}

/* Format every string exactly as the DS would, and note cursor escapes that
   point outside the 32 x 24 text grid (informational only). */
int stub_con_printf(const char *fmt, ...) {
    char buf[512]; int n, row, col; const char *p;
    va_list ap; va_start(ap, fmt); n = vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    for (p = buf; *p; ++p)
        if (p[0] == '\x1b' && p[1] == '[' && sscanf(p + 2, "%d;%dH", &row, &col) == 2)
            if (row < 0 || row > 23 || col < 0 || col > 31) ++bad_cursor;
    {
        int i;
        for (i = 0; i < MARKER_COUNT; ++i) if (strstr(buf, markers[i])) ++marker_frames[i];
    }
    return n;
}
