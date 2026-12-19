#define _DEFAULT_SOURCE 1   /* for the fat stub: mkdtemp, chdir */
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
#include "gfx.h"

u16 BG_PALETTE[256];
u16 BG_PALETTE_SUB[256];
u16 SPRITE_PALETTE_SUB[256];
OamState oamSub;
static u16 sprite_vram[64 * 1024];
static int sprite_vram_used = 0;
void vramSetBankD(int bank) { (void)bank; }
void oamInit(OamState *oam, SpriteMapping mapping, bool extPalette) { (void)mapping; (void)extPalette; memset(oam, 0, sizeof *oam); }
u16 *oamAllocateGfx(OamState *oam, SpriteSize size, SpriteColorFormat format) {
    int words = size == SpriteSize_32x64 ? 32 * 64 / 4 : 8 * 16 / 4;
    u16 *p = &sprite_vram[sprite_vram_used];
    (void)oam; (void)format;
    sprite_vram_used += words;
    if (sprite_vram_used > (int)(sizeof sprite_vram / sizeof sprite_vram[0])) { fprintf(stderr, "FAIL: sprite VRAM\n"); exit(1); }
    return p;
}
void oamSet(OamState *oam, int id, int x, int y, int priority, int palette_alpha, SpriteSize size,
            SpriteColorFormat format, const void *gfxOffset, int affineIndex, bool sizeDouble,
            bool hide, bool hflip, bool vflip, bool mosaic) {
    (void)format; (void)affineIndex; (void)sizeDouble; (void)hflip; (void)vflip; (void)mosaic;
    if (id < 0 || id >= 128 || !gfxOffset) { fprintf(stderr, "FAIL: bad sprite %d\n", id); exit(1); }
    oam->sprite[id] = (StubSprite){x, y, priority, palette_alpha, (int)size, hide, gfxOffset};
}
void oamClear(OamState *oam, int start, int count) {
    int i;
    for (i = start; i < start + count && i < 128; ++i) oam->sprite[i].hidden = 1;
}
void oamUpdate(OamState *oam) { ++oam->updates; }
static int scroll_x[8], scroll_y[8];
void bgSetScroll(int id, int x, int y) { scroll_x[id & 7] = x; scroll_y[id & 7] = y; }
void bgUpdate(void) {}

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
    c->screen = mainDisplay ? 0 : 1; c->x = 0; c->y = 0; c->bgId = mainDisplay ? 6 : 7;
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

/* ---- emulated background layers: 8 slots of tile data + map ---- */
static u16 bg_gfx[8][32 * 1024];
static u16 bg_map[8][32 * 32];
static int bg_count = 0, bg_priority[8];
static int new_bg(int layer, int mapBase, int tileBase, int sub) {
    if (bg_count >= 8 || layer < 0 || layer > 3 || mapBase < 0 || mapBase > 31 || tileBase < 0 || tileBase > 15) {
        fprintf(stderr, "FAIL: bad background setup (layer %d map %d tiles %d)\n", layer, mapBase, tileBase);
        exit(1);
    }
    (void)sub;
    return bg_count++;
}
int bgInit(int layer, int type, int size, int mapBase, int tileBase) {
    (void)type; (void)size; return new_bg(layer, mapBase, tileBase, 0);
}
int bgInitSub(int layer, int type, int size, int mapBase, int tileBase) {
    (void)type; (void)size; return new_bg(layer, mapBase, tileBase, 1);
}
void bgSetPriority(int id, unsigned int priority) { bg_priority[id & 7] = (int)priority; }
u16 *bgGetGfxPtr(int id) { return bg_gfx[id & 7]; }
u16 *bgGetMapPtr(int id) { return bg_map[id & 7]; }

/* Tiles and text must never overlap, and every tile-map entry must name a
   real art cell in an art palette bank. */
void stub_check_layers(const char *what) {
    int screen, row, col;
    for (screen = 0; screen < 2; ++screen) {
        const TextScreen *text = render_debug_screen(screen);
        const u16 *map = gfx_debug_map((GfxScreen)screen);
        for (row = 0; row < 24; ++row)
            for (col = 0; col < 32; ++col) {
                u16 e = map[row * 32 + col];
                int cell = e & 0x3FF, pal = e >> 12;
                if (e == 0) continue;
                if (cell >= gfx_debug_cell_count((GfxScreen)screen) || (pal > 6 && pal != 15)) {
                    fprintf(stderr, "FAIL (%s): %s screen cell (%d,%d) has bad tile entry 0x%04X\n",
                            what, screen ? "bottom" : "top", col, row, e);
                    exit(1);
                }
                if (row < SCR_ROWS && text->cell[row][col] != ' ') {
                    fprintf(stderr, "FAIL (%s): %s screen text '%c' covers a tile at column %d row %d\n"
                            "  text row: '%.32s'\n", what, screen ? "bottom" : "top",
                            text->cell[row][col], col, row, text->cell[row]);
                    exit(1);
                }
            }
    }
}

/* ---- screens reached, for the summary ---- */
static const char *const markers[] = {"START GAME", "HOW MANY PLAYERS?", "PICK YOUR", "1ST CHARLESTON", "BLIND PASS", "2ND CHARLESTON?",
    "COURTESY PASS", "TURN: DRAW", "TURN: DISCARD", "IS PLAYING",
    "CALL THE DISCARD?", "ANYONE CALLING?", "WALL GAME", "MAH JONGG!", "2026 CARD", "HAND CHECK"};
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
        stub_check_layers("random play");
    }
    if (frames_left == 0) {
        int i;
        if (scr_overflow_count || scroll_events) {
            fprintf(stderr, "FAIL: %lu text overflows past the screen edge, %lu console scrolls\n",
                    scr_overflow_count, scroll_events);
            exit(1);
        }
        printf("PASS: full DS main loop ran %lu frames of random input; screens always matched, "
               "no text overflow, no scrolling, text never covered a tile.\n", frames_run);
        printf("      frames per screen:");
        for (i = 0; i < MARKER_COUNT; ++i) printf(" %s=%lu", markers[i], marker_frames[i]);
        printf("\n");
        if (stub_sound_starts == 0) { fprintf(stderr, "FAIL: no music played in the main loop\n"); exit(1); }
        printf("      music: %d sounds started, %d sound messages, only channels 0-3 used.\n",
               stub_sound_starts, stub_sound_messages);
        exit(0);
    }
    {
        int ch;
        for (ch = 4; ch < 16; ++ch)
            if (stub_sound[ch].playing) { fprintf(stderr, "FAIL: music used sound channel %d\n", ch); exit(1); }
    }
    --frames_left; ++frames_run;
}

/* ---- random input ---- */
static u32 next_rand(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
/* Tests can force the keys for the next scanKeys() (then random again). */
static int forced = 0;
static u32 forced_keys = 0, forced_held = 0;
static int forced_x = 0, forced_y = 0;
static u32 held_now = 0;
void stub_force_input(u32 keys, int x, int y) { forced = 1; forced_keys = keys; forced_held = keys; forced_x = x; forced_y = y; }
/* Keys newly pressed this frame (down) and all keys held, e.g. a stylus
   still on the screen: down 0, held KEY_TOUCH. */
void stub_force_input2(u32 down, u32 held, int x, int y) { forced = 1; forced_keys = down; forced_held = held; forced_x = x; forced_y = y; }
void scanKeys(void) {
    static const u32 keys[] = {KEY_A, KEY_A, KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R,
                               KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_START,
                               KEY_SELECT, KEY_TOUCH, KEY_TOUCH, KEY_TOUCH};
    u32 r;
    if (forced) {
        forced = 0; down_now = forced_keys; held_now = forced_held; touch_x = forced_x; touch_y = forced_y;
        return;
    }
    r = next_rand();
    down_now = (r % 3u == 0) ? keys[(r >> 4) % (sizeof keys / sizeof keys[0])] : 0;
    held_now = down_now;
    touch_x = (int)(next_rand() % 256u);
    touch_y = (int)(next_rand() % 192u);
}
u32 keysDown(void) { return down_now; }
u32 keysHeld(void) { return held_now; }
void touchRead(touchPosition *t) { t->px = touch_x; t->py = touch_y; }

void videoSetMode(int mode) { (void)mode; }
void videoSetModeSub(int mode) { (void)mode; }
void vramSetBankA(int bank) { (void)bank; }
void vramSetBankC(int bank) { (void)bank; }

/* ------------------------------------------------------------------ sound */
StubSoundChannel stub_sound[16];
int stub_sound_enabled = 0, stub_sound_messages = 0, stub_sound_starts = 0;
static void sound_fail(const char *what) { fprintf(stderr, "FAIL: sound: %s\n", what); exit(1); }
void soundEnable(void) { stub_sound_enabled = 1; ++stub_sound_messages; }
int soundPlaySampleChannel(int channel, const void *data, SoundFormat format, u32 dataSize, u16 freq,
                           u8 volume, u8 pan, bool loop, u16 loopPoint) {
    if (!stub_sound_enabled) sound_fail("played before soundEnable");
    if (channel < 0 || channel > 15) sound_fail("bad channel");
    if (!data || ((uintptr_t)data & 3)) sound_fail("sample data must be 4-byte aligned");
    if (format != SoundFormat_8Bit) sound_fail("expected 8-bit samples");
    if (dataSize < 16 || dataSize % 4) sound_fail("a looped sample must be 16+ bytes, whole words");
    if (freq < 1000) sound_fail("sample rate too low");
    if (volume > 127 || pan > 127) sound_fail("volume and pan are 0-127");
    if (!loop || loopPoint != 0) sound_fail("music waves loop from the start");
    stub_sound[channel].playing = 1; stub_sound[channel].data = data; stub_sound[channel].bytes = dataSize;
    stub_sound[channel].rate = freq; stub_sound[channel].volume = volume; stub_sound[channel].pan = pan;
    ++stub_sound_messages; ++stub_sound_starts;
    return channel;
}
static StubSoundChannel *live(int id, const char *what) {
    if (id < 0 || id > 15 || !stub_sound[id].playing) sound_fail(what);
    ++stub_sound_messages;
    return &stub_sound[id];
}
void soundSetVolume(int soundId, u8 volume) {
    if (volume > 127) sound_fail("volume above 127");
    live(soundId, "volume of a sound that is not playing")->volume = volume;
}
void soundSetFreq(int soundId, u16 freq) {
    if (freq < 1000) sound_fail("sample rate too low");
    live(soundId, "frequency of a sound that is not playing")->rate = freq;
}
void soundKill(int soundId) { live(soundId, "kill of a sound that is not playing")->playing = 0; }

/* fat.h stand-in (also built alone by test_record.c). */
#include "fat_stub.c"
