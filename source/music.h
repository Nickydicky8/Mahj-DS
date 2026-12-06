#ifndef MAHJDS_MUSIC_H
#define MAHJDS_MUSIC_H
/* In-game music: four-voice chiptunes (source/music_data.c, made by
   tools/build_music.py) played on DS sound channels 0-3 with the libnds
   sound API. The voices play tiny looped waveforms (square, triangle and
   noise) whose sample rate sets the pitch, so pitch is exact in Hz.

   Call music_init() once, music_update() once per frame, and music_play()
   with the song you want (it does nothing if that song is already playing). */
#include <nds.h>
#include "music_data.h"

#define MUSIC_CHANNEL_FIRST 0      /* lead 0, harmony 1, bass 2, drums 3 */

void music_init(void);
void music_play(int song);         /* from the top; ignored while music is off */
void music_stop(void);
void music_set_enabled(int on);    /* off: silent now, and music_play waits */
int  music_enabled(void);
int  music_current(void);          /* the song playing, or -1 */
void music_update(void);           /* once per frame (60 a second) */
/* The song of a theme: Parlor Breeze for the felt themes, else the song of
   the theme's deluxe scene (Sakura Dusk, Sky Hopper, Meadow Route, Forest Quest). */
int  music_song_for_theme(int theme);
const char *music_song_name(int song);

/* For the PC tests: the step about to play and the voice volumes. */
int music_debug_step(void);
int music_debug_volume(int voice);

#endif
