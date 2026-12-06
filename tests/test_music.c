/* Music: song data, the engine's timing and envelopes, theme songs and the
   on/off switch, against the stub sound API (which checks every argument). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "music.h"
#include "music_data.h"
#include "gfx.h"
#include "tile_art.h"

static int playing_channels(void) {
    int ch, n = 0;
    for (ch = 0; ch < 16; ++ch) {
        if (!stub_sound[ch].playing) continue;
        assert(ch >= MUSIC_CHANNEL_FIRST && ch < MUSIC_CHANNEL_FIRST + MUSIC_TRACKS);
        ++n;
    }
    return n;
}

/* Every byte of every track is a known event; songs are whole bars; the song
   list matches the deluxe scenes (song 0 is for the felt themes). */
static void test_data(void) {
    int s, t, i, notes = 0;
    assert(MUSIC_SONG_COUNT == TILEART_SCENE_COUNT + 1);
    assert(strcmp(music_song[MUSIC_SONG_PARLOR].key, "parlor") == 0);
    for (s = 1; s < MUSIC_SONG_COUNT; ++s) assert(strcmp(music_song[s].key, tileart_scene[s - 1].key) == 0);
    for (s = 0; s < MUSIC_SONG_COUNT; ++s) {
        const MusicSong *song = &music_song[s];
        assert(song->name && song->name[0] && strlen(song->name) <= 14);   /* fits the menu row */
        assert(song->steps > 0 && song->steps % 16 == 0);
        assert(song->frames_per_step >= 5 && song->frames_per_step <= 14);
        for (t = 0; t < MUSIC_TRACKS; ++t) {
            const MusicVoice *v = &song->voice[t];
            assert(v->volume > 0 && v->volume <= 127 && v->sustain <= v->volume && v->pan <= 127);
            assert(v->wave < MUSIC_WAVE_COUNT);
            for (i = 0; i < song->steps; ++i) {
                u8 e = song->track[t][i];
                if (e == MUSIC_HOLD || e == MUSIC_OFF) continue;
                if (t == MUSIC_TRACKS - 1) assert(e >= MUSIC_KICK && e <= MUSIC_OPEN_HAT);
                else { assert(e >= 24 && e < 96 && music_note_rate[e] >= 1000); ++notes; }
            }
        }
        assert(song->track[0][0] > MUSIC_OFF);             /* every song starts with its tune */
    }
    /* A4 = 440 Hz: 32 samples a cycle -> 14080 Hz; an octave doubles it. */
    assert(music_note_rate[69] == 14080 && music_note_rate[81] == 28160);
    for (i = 0; i < MUSIC_WAVE_COUNT; ++i) assert(music_wave_bytes[i] >= 16 && music_wave_bytes[i] % 4 == 0);
    printf("PASS: %d original songs (%d notes): whole bars, notes in range, one song per deluxe scene plus"
           " Parlor Breeze.\n", MUSIC_SONG_COUNT, notes);
}

static void test_playback(void) {
    int s, t, f;
    music_init();
    assert(stub_sound_enabled && music_current() == -1);
    for (s = 0; s < MUSIC_SONG_COUNT; ++s) {
        const MusicSong *song = &music_song[s];
        int loop_frames = song->steps * song->frames_per_step, starts = stub_sound_starts, max_on = 0;
        music_play(s);
        assert(music_current() == s && music_debug_step() == 0);
        music_update();                                    /* step 0: the first note */
        assert(stub_sound[MUSIC_CHANNEL_FIRST].playing &&
               stub_sound[MUSIC_CHANNEL_FIRST].rate == music_note_rate[song->track[0][0]] &&
               stub_sound[MUSIC_CHANNEL_FIRST].volume == song->voice[0].volume);
        for (f = 1; f < song->frames_per_step; ++f) music_update();
        assert(music_debug_step() == 1);
        /* Two full loops: the song wraps to step 0 and keeps playing. */
        for (f = song->frames_per_step; f < 2 * loop_frames; ++f) {
            int on;
            music_update();
            on = playing_channels();
            if (on > max_on) max_on = on;
            for (t = 0; t < MUSIC_TRACKS; ++t)
                assert(music_debug_volume(t) <= 127);
            if (f == loop_frames - 1) assert(music_debug_step() == 0);
        }
        assert(music_debug_step() == 0 && max_on >= 3 && stub_sound_starts > starts + song->steps / 4);
        /* Asking for the same song again does not restart it. */
        music_update();
        music_play(s);
        assert(music_current() == s);
    }
    /* Music off: silent at once, and play requests wait until it is on again. */
    music_play(MUSIC_SONG_FOREST);
    for (f = 0; f < 30; ++f) music_update();
    assert(playing_channels() > 0);
    music_set_enabled(0);
    assert(!music_enabled() && music_current() == -1 && playing_channels() == 0);
    music_play(MUSIC_SONG_SKYHOP);
    for (f = 0; f < 60; ++f) music_update();
    assert(music_current() == -1 && playing_channels() == 0);
    music_set_enabled(1);
    music_play(MUSIC_SONG_SKYHOP);
    music_update();
    assert(music_current() == MUSIC_SONG_SKYHOP && playing_channels() > 0);
    music_stop();
    assert(playing_channels() == 0);
    puts("PASS: music plays every song on channels 0-3, loops seamlessly, keeps volumes in range;"
         " Music OFF silences it at once.");
}

/* The kick drum's pitch falls; snares and hats use the noise wave. */
static void test_drums(void) {
    const MusicSong *song = &music_song[MUSIC_SONG_SKYHOP];
    int i, ch = MUSIC_CHANNEL_FIRST + 3, kick = -1, f;
    for (i = 0; i < song->steps && kick < 0; ++i) if (song->track[3][i] == MUSIC_KICK) kick = i;
    assert(kick >= 0);
    music_play(MUSIC_SONG_SKYHOP);
    for (f = 0; f < kick * song->frames_per_step; ++f) music_update();
    music_update();
    assert(stub_sound[ch].playing && stub_sound[ch].data == music_wave[MUSIC_WAVE_TRIANGLE]);
    {
        u16 start = stub_sound[ch].rate;
        music_update(); music_update();
        assert(stub_sound[ch].rate < start);
    }
    music_stop();
    for (i = 0; i < song->steps; ++i) if (song->track[3][i] == MUSIC_SNARE) break;
    music_play(MUSIC_SONG_SKYHOP);
    for (f = 0; f <= i * song->frames_per_step; ++f) music_update();
    assert(stub_sound[ch].playing && stub_sound[ch].data == music_wave[MUSIC_WAVE_NOISE]);
    music_stop();
    puts("PASS: drums: the kick is a falling triangle, the snare is noise.");
}

static void test_theme_songs(void) {
    int t, deluxe = 0;
    for (t = 0; t < GFX_THEME_COUNT; ++t) {
        int song = music_song_for_theme(t);
        assert(song == gfx_theme_scene(t));
        if (song) ++deluxe;
    }
    assert(deluxe == TILEART_SCENE_COUNT);
    assert(strcmp(music_song_name(MUSIC_SONG_PARLOR), "Parlor Breeze") == 0 && music_song_name(-1)[0] == 0);
    puts("PASS: felt themes play Parlor Breeze; each deluxe theme plays its own song.");
}

int main(void) {
    test_data();
    test_playback();
    test_drums();
    test_theme_songs();
    return 0;
}
