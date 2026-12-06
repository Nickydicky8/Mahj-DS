#ifndef TEST_NDS_STUB_H
#define TEST_NDS_STUB_H
/* Minimal PC stand-in for the parts of libnds (BlocksDS) Mahj DS uses.
   Not the real API: just enough to compile, link and run the game on a PC. */
#include <stdint.h>
#include <stdbool.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
#define RGB15(r,g,b) ((u16)((r) | ((g) << 5) | ((b) << 10)))
extern u16 BG_PALETTE[256];
extern u16 BG_PALETTE_SUB[256];
typedef struct { int screen; int x, y; int bgId; } PrintConsole;
extern u16 SPRITE_PALETTE_SUB[256];
#define VRAM_D_SUB_SPRITE 4
void vramSetBankD(int bank);
typedef enum { SpriteMapping_1D_32 = 0 } SpriteMapping;
typedef enum { SpriteSize_8x16 = 1, SpriteSize_32x64 = 2 } SpriteSize;
typedef enum { SpriteColorFormat_16Color = 1 } SpriteColorFormat;
typedef struct { int x, y, priority, palette, size, hidden; const void *gfx; } StubSprite;
typedef struct { StubSprite sprite[128]; int updates; } OamState;
extern OamState oamSub;
void oamInit(OamState *oam, SpriteMapping mapping, bool extPalette);
u16 *oamAllocateGfx(OamState *oam, SpriteSize size, SpriteColorFormat format);
void oamSet(OamState *oam, int id, int x, int y, int priority, int palette_alpha, SpriteSize size,
            SpriteColorFormat format, const void *gfxOffset, int affineIndex, bool sizeDouble,
            bool hide, bool hflip, bool vflip, bool mosaic);
void oamClear(OamState *oam, int start, int count);
void oamUpdate(OamState *oam);
void bgSetScroll(int id, int x, int y);
void bgUpdate(void);
typedef struct { int px, py; } touchPosition;
#define MODE_0_2D 0
#define VRAM_A_MAIN_BG 0
#define VRAM_C_SUB_BG 1
#define BgType_Text4bpp 0
#define BgSize_T_256x256 0
#define KEY_A (1u<<0)
#define KEY_B (1u<<1)
#define KEY_X (1u<<2)
#define KEY_Y (1u<<3)
#define KEY_L (1u<<4)
#define KEY_R (1u<<5)
#define KEY_LEFT (1u<<6)
#define KEY_RIGHT (1u<<7)
#define KEY_UP (1u<<8)
#define KEY_DOWN (1u<<9)
#define KEY_START (1u<<10)
#define KEY_SELECT (1u<<12)
#define KEY_TOUCH (1u<<11)
void videoSetMode(int mode);
void videoSetModeSub(int mode);
void vramSetBankA(int bank);
void vramSetBankC(int bank);
PrintConsole *consoleInit(PrintConsole *c, int layer, int type, int size, int mapBase, int tileBase, bool mainDisplay, bool loadGraphics);
PrintConsole *consoleSelect(PrintConsole *c);
void consoleClear(void);
void consoleSetCursor(PrintConsole *c, int x, int y);
void consolePrintString(const char *str);
int bgInit(int layer, int type, int size, int mapBase, int tileBase);
int bgInitSub(int layer, int type, int size, int mapBase, int tileBase);
void bgSetPriority(int id, unsigned int priority);
u16 *bgGetGfxPtr(int id);
u16 *bgGetMapPtr(int id);
void scanKeys(void);
u32 keysDown(void);
u32 keysHeld(void);
void touchRead(touchPosition *t);
void swiWaitForVBlank(void);
/* Sound (libnds sound.h). The stub checks every argument and keeps the state
   of the 16 channels for the tests (stub_sound_*). */
typedef enum { SoundFormat_16Bit = 1, SoundFormat_8Bit = 0, SoundFormat_PSG = 3, SoundFormat_ADPCM = 2 } SoundFormat;
void soundEnable(void);
int soundPlaySampleChannel(int channel, const void *data, SoundFormat format, u32 dataSize, u16 freq,
                           u8 volume, u8 pan, bool loop, u16 loopPoint);
void soundSetVolume(int soundId, u8 volume);
void soundSetFreq(int soundId, u16 freq);
void soundKill(int soundId);
typedef struct { int playing; const void *data; u32 bytes; u16 rate; u8 volume, pan; } StubSoundChannel;
extern StubSoundChannel stub_sound[16];
extern int stub_sound_enabled, stub_sound_messages, stub_sound_starts;
#endif
