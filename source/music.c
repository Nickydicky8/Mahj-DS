#include "music.h"
#include "gfx.h"

/* Drum sounds (tools/build_music.py previews them the same way). The kick is
   a triangle whose pitch falls quickly; snare and hats are noise. */
#define KICK_HIGH   (140 * MUSIC_WAVE_CYCLE)
#define KICK_LOW    (40 * MUSIC_WAVE_CYCLE)
#define SNARE_RATE  12000
#define HAT_RATE    32000

typedef struct {
    int id;          /* libnds sound id, -1 = silent */
    int vol16;       /* volume x 16 */
    int sustain16;
    int decay;       /* lost per frame, x 16 */
    int shown;       /* volume last sent to the sound hardware */
    int rate;        /* sample rate (Hz) */
    int kick;        /* 1 = pitch falling (kick drum) */
    int fresh;       /* started this frame: full volume until the next frame */
} Voice;

static Voice voice[MUSIC_TRACKS];
static int ready = 0, enabled = 1, current = -1, step = 0, frame = 0;

static void silence(int v) {
    if (voice[v].id >= 0) soundKill(voice[v].id);
    voice[v].id = -1;
    voice[v].vol16 = 0;
    voice[v].shown = 0;
    voice[v].kick = 0;
}

void music_init(void) {
    int v;
    soundEnable();
    for (v = 0; v < MUSIC_TRACKS; ++v) voice[v].id = -1;
    ready = 1;
}

void music_stop(void) {
    int v;
    if (ready) for (v = 0; v < MUSIC_TRACKS; ++v) silence(v);
    current = -1;
}

void music_play(int song) {
    if (!ready || !enabled || song == current) return;
    music_stop();
    if (song < 0 || song >= MUSIC_SONG_COUNT) return;
    current = song;
    step = 0;
    frame = 0;
}

void music_set_enabled(int on) {
    on = on ? 1 : 0;
    if (on == enabled) return;
    enabled = on;
    if (!on) music_stop();
}

int music_enabled(void) { return enabled; }
int music_current(void) { return current; }

int music_song_for_theme(int theme) {
    int scene = gfx_theme_scene(theme);
    return (scene > 0 && scene < MUSIC_SONG_COUNT) ? scene : MUSIC_SONG_PARLOR;
}

const char *music_song_name(int song) {
    return (song >= 0 && song < MUSIC_SONG_COUNT) ? music_song[song].name : "";
}

/* Start a sound on voice v's own channel (it replaces what was playing). */
static void start(int v, int wave, int rate, int volume, int sustain, int decay, int pan) {
    if (rate <= 0 || volume <= 0) { silence(v); return; }
    if (volume > 127) volume = 127;
    voice[v].id = soundPlaySampleChannel(MUSIC_CHANNEL_FIRST + v, music_wave[wave], SoundFormat_8Bit,
                                         music_wave_bytes[wave], (u16)rate, (u8)volume, (u8)pan, true, 0);
    voice[v].vol16 = volume * 16;
    voice[v].sustain16 = sustain * 16;
    voice[v].decay = decay;
    voice[v].shown = volume;
    voice[v].rate = rate;
    voice[v].kick = 0;
    voice[v].fresh = 1;
}

static void event(const MusicSong *song, int v, u8 e) {
    const MusicVoice *mv = &song->voice[v];
    if (e == MUSIC_HOLD) return;
    if (e == MUSIC_OFF) { silence(v); return; }
    if (v == MUSIC_TRACKS - 1) {                       /* drums */
        switch (e) {
        case MUSIC_KICK:
            start(v, MUSIC_WAVE_TRIANGLE, KICK_HIGH, mv->volume * 2, 0, 160, mv->pan);
            voice[v].kick = 1;
            return;
        case MUSIC_SNARE:    start(v, MUSIC_WAVE_NOISE, SNARE_RATE, mv->volume, 0, 96, mv->pan); return;
        case MUSIC_HAT:      start(v, MUSIC_WAVE_NOISE, HAT_RATE, mv->volume * 2 / 3, 0, 160, mv->pan); return;
        case MUSIC_OPEN_HAT: start(v, MUSIC_WAVE_NOISE, HAT_RATE, mv->volume * 2 / 3, 0, 40, mv->pan); return;
        default: return;
        }
    }
    if (e < 96) start(v, mv->wave, music_note_rate[e], mv->volume, mv->sustain, mv->decay, mv->pan);
}

void music_update(void) {
    const MusicSong *song;
    int v;
    if (!ready || !enabled || current < 0) return;
    song = &music_song[current];
    if (frame == 0)
        for (v = 0; v < MUSIC_TRACKS; ++v) event(song, v, song->track[v][step]);
    /* Envelopes: each voice fades from its starting volume to its sustain
       level; a voice that fades to nothing is switched off. */
    for (v = 0; v < MUSIC_TRACKS; ++v) {
        Voice *s = &voice[v];
        int now;
        if (s->id < 0) continue;
        if (s->fresh) { s->fresh = 0; continue; }
        s->vol16 -= s->decay;
        if (s->vol16 < s->sustain16) s->vol16 = s->sustain16;
        now = s->vol16 >> 4;
        if (now <= 0) { silence(v); continue; }
        if (now != s->shown) { soundSetVolume(s->id, (u8)now); s->shown = now; }
        if (s->kick && s->rate > KICK_LOW) {
            s->rate = s->rate * 7 / 8;
            if (s->rate < KICK_LOW) s->rate = KICK_LOW;
            soundSetFreq(s->id, (u16)s->rate);
        }
    }
    if (++frame >= song->frames_per_step) {
        frame = 0;
        if (++step >= song->steps) step = 0;           /* loop */
    }
}

int music_debug_step(void) { return step; }
int music_debug_volume(int v) { return (v >= 0 && v < MUSIC_TRACKS && voice[v].id >= 0) ? voice[v].shown : 0; }
