#!/usr/bin/env python3
"""Generate Mahj DS's in-game music as C data (source/music_data.c/.h).

All five songs are original, written for Mahj DS in December 2026. They are
chiptunes in the style of 8- and 16-bit consoles; no melody is taken from any
game or other piece of music. Each song has four voices:

  lead     the tune (square wave)
  harmony  arpeggios / chord stabs from the chord chart (square wave)
  bass     from the chord chart (triangle wave)
  drums    kick (falling triangle), snare and hi-hats (noise)

Notation (kept simple so the songs are easy to edit):
  melody  tokens NOTE:steps, e.g. "A5:3 G5:1 r:2" - a step is a 16th note,
          r is a rest, "~:2" holds the previous note. Bars are split by "|"
          and every bar must add up to 16 steps (checked).
  chords  one or two chords per bar, e.g. "Fmaj7 | Gm7 C7 |"
  bass / harmony / drums patterns: 16 characters per bar
          bass:    R root, 3 third, 5 fifth, 8 octave, . hold, - off
          harmony: 1-4 chord tone (root, 3rd, 5th, 7th or octave), . hold, - off
          drums:   k kick, s snare, h hat, o open hat, . nothing
          In a two-chord bar the second chord starts at step 8.

    python3 tools/build_music.py            # regenerate
    python3 tools/build_music.py --check    # fail if out of date
    python3 tools/build_music.py --wav DIR  # also render every song to WAV (preview)
"""
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
from themes import THEMES  # noqa: E402

STEPS_PER_BAR = 16
WAVE_LEN = 32                 # samples per cycle of the square / triangle waves
NOISE_LEN = 4096              # bytes of noise
MAX_RATE = 65535              # soundPlaySample's freq is a u16 (Hz)
HOLD, OFF, KICK, SNARE, HAT, OPEN_HAT = 0, 1, 2, 3, 4, 5
WAVES = ["square50", "square25", "square12", "triangle", "noise"]

NOTE_INDEX = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
QUALITY = {  # semitones above the root: root, third, fifth, seventh/octave
    "": (0, 4, 7, 12), "m": (0, 3, 7, 12), "7": (0, 4, 7, 10), "maj7": (0, 4, 7, 11),
    "m7": (0, 3, 7, 10), "sus4": (0, 5, 7, 12), "m6": (0, 3, 7, 9), "6": (0, 4, 7, 9),
}


def midi(name):
    """'C5' -> 72, 'F#4' -> 66, 'Bb3' -> 58 (C4 = 60, A4 = 440 Hz)."""
    n, i = NOTE_INDEX[name[0]], 1
    while i < len(name) and name[i] in "#b":
        n += 1 if name[i] == "#" else -1
        i += 1
    return n + 12 * (int(name[i:]) + 1)


def chord(name):
    i = 1
    while i < len(name) and name[i] in "#b":
        i += 1
    return NOTE_INDEX[name[0]] + sum(1 if c == "#" else -1 for c in name[1:i]), QUALITY[name[i:]]


def note_rate(n):
    return round(440.0 * 2 ** ((n - 69) / 12) * WAVE_LEN)


# --------------------------------------------------------------------- songs
# frames: frames per 16th note at 60 frames a second (9 = 100 beats a minute).
# v_lead, v_harmony, v_bass, v_drums: (wave, volume 0-127, sustain level,
# decay per frame in 1/16ths, pan)
SONGS = [
    dict(key="parlor", name="Parlor Breeze", frames=9,
         about="A relaxed lounge tune in F for the parlour themes and the title screen.",
         v_lead=("square25", 46, 30, 20, 60), v_harmony=("square12", 22, 0, 10, 40),
         v_bass=("triangle", 70, 40, 16, 64), v_drums=("noise", 34, 0, 0, 84),
         chords="Fmaj7 | Dm7 | Gm7 | C7 | Fmaj7 | Dm7 | Gm7 C7 | Fmaj7 |"
                "Bbmaj7 | Am7 | Gm7 | C7 | Am7 D7 | Gm7 | C7 | Fmaj7 C7 |",
         melody="A5:3 G5:1 F5:2 E5:2 F5:4 C5:4 | D5:2 F5:2 A5:2 C6:4 A5:2 G5:4 |"
                "Bb5:3 A5:1 G5:2 F5:2 G5:4 D5:4 | E5:2 G5:2 Bb5:2 A5:2 G5:6 r:2 |"
                "A5:3 G5:1 F5:2 A5:2 C6:4 E6:4 | D6:2 C6:2 A5:2 F5:2 A5:6 r:2 |"
                "G5:2 Bb5:2 D6:2 C6:2 Bb5:2 A5:2 G5:2 E5:2 | F5:10 r:2 C5:2 D5:2 |"
                "F5:3 D5:1 Bb4:2 D5:2 F5:4 A5:4 | G5:2 E5:2 C5:2 E5:2 G5:8 |"
                "F5:3 D5:1 Bb4:2 D5:2 F5:4 G5:4 | E5:4 G5:2 C6:2 Bb5:6 r:2 |"
                "C6:2 A5:2 E5:2 G5:2 F#5:2 A5:2 C6:2 D6:2 | Bb5:6 A5:2 G5:4 D5:4 |"
                "E5:2 F5:2 G5:2 A5:2 Bb5:2 C6:2 D6:2 E6:2 | F6:6 r:2 E5:2 G5:2 Bb5:2 G5:2 |",
         bass_octave=2, bass=["R...5...8...5..."],
         harmony_octave=4, harmony=["--3-2---4-3---2-"],
         drums=["k.h.s.h.k.hks.h."], fill="k.h.s.h.k.s.s.ss"),

    dict(key="sakura", name="Sakura Dusk", frames=11,
         about="A slow, gentle evening piece on a Japanese-style hirajoshi scale.",
         v_lead=("square50", 44, 30, 6, 64), v_harmony=("square12", 20, 0, 12, 36),
         v_bass=("triangle", 64, 44, 6, 64), v_drums=("noise", 22, 0, 0, 90),
         chords="Am | Fmaj7 | Am | Esus4 E | Am | Fmaj7 | Dm7 | E |"
                "F | G | Am | Am | F | E | Am | Am |",
         melody="E5:6 F5:2 E5:4 C5:4 | A4:4 C5:4 A4:8 | A4:2 C5:2 E5:4 A5:6 B5:2 |"
                "A5:4 F5:4 E5:8 | E5:6 F5:2 A5:4 B5:4 | C6:6 B5:2 A5:8 |"
                "F5:4 E5:2 C5:2 A4:4 C5:4 | B4:12 r:4 | C5:2 E5:2 F5:4 A5:4 C6:4 |"
                "B5:6 A5:2 F5:4 E5:4 | E5:8 C6:4 B5:4 | A5:12 r:4 |"
                "F5:4 A5:4 C6:4 E6:4 | E6:6 F6:2 E6:4 B5:4 | C6:4 B5:2 A5:2 E5:4 C5:4 | A4:12 r:4 |",
         bass_octave=2, bass=["R.......5......."],
         harmony_octave=3, harmony=["1.3.4.3.1.3.4.3."],
         drums=["k.......h.......", "k.......h...h..."], fill="k.......h.h.h.h."),

    dict(key="skyhop", name="Sky Hopper", frames=7,
         about="A bouncy, bright platform-game romp in G.",
         v_lead=("square50", 50, 0, 18, 64), v_harmony=("square25", 22, 0, 22, 40),
         v_bass=("triangle", 76, 30, 20, 64), v_drums=("noise", 40, 0, 0, 88),
         chords="G | Em | C | D | G | Em | Am D | G |"
                "C | D | Bm | Em | C | D | Em A7 | D |",
         melody="D5:2 G5:2 B5:2 G5:1 A5:1 B5:2 D6:4 r:2 | B5:2 A5:2 G5:2 E5:2 G5:3 B4:1 E5:4 |"
                "C5:2 E5:2 G5:2 C6:2 B5:2 G5:2 E5:4 | F#5:3 G5:1 A5:2 D5:2 F#5:4 r:4 |"
                "D5:2 G5:2 B5:2 G5:1 A5:1 B5:2 D6:2 G6:2 r:2 | E6:2 D6:2 B5:2 G5:2 B5:4 E5:4 |"
                "C6:2 B5:2 A5:2 E5:2 D5:2 F#5:2 A5:2 C6:2 | B5:4 G5:2 D5:2 G5:4 r:4 |"
                "E5:1 F#5:1 G5:2 C6:2 G5:2 E5:2 G5:2 C6:4 | F#5:1 G5:1 A5:2 D6:2 A5:2 F#5:2 A5:2 D6:4 |"
                "D6:3 C#6:1 B5:2 F#5:2 D5:2 F#5:2 B5:4 | G5:3 F#5:1 E5:2 B4:2 E5:2 G5:2 B5:4 |"
                "C6:2 r:2 C6:2 B5:2 C6:2 E6:2 G5:4 | D6:2 r:2 D6:2 C6:2 D6:2 F#6:2 A5:4 |"
                "E6:2 D6:2 B5:2 G5:2 A5:2 C#6:2 E6:2 G6:2 | F#6:4 E6:2 D6:2 A5:2 F#5:2 D5:4 |",
         bass_octave=2, bass=["R.8.5.8.R.8.5.8."],
         harmony_octave=4, harmony=["--3---2---3---4-"],
         drums=["k.h.s.h.k.k.s.h."], fill="k.s.k.s.s.s.ssss"),

    dict(key="meadow", name="Meadow Route", frames=8,
         about="A cheerful walking tune in D for a stroll down a sunny route.",
         v_lead=("square25", 48, 34, 12, 64), v_harmony=("square12", 20, 0, 14, 40),
         v_bass=("triangle", 72, 36, 14, 64), v_drums=("noise", 34, 0, 0, 88),
         chords="D | Bm | G | A | D | F#m | G A | D |"
                "G | A | F#m | Bm | Em | A | G | A7 |",
         melody="A4:2 D5:2 F#5:2 A5:4 F#5:2 E5:2 D5:2 | F#5:6 D5:2 B4:4 D5:4 |"
                "G5:3 F#5:1 E5:2 D5:2 B4:2 D5:2 G5:4 | A5:6 r:2 E5:2 F#5:2 G5:2 A5:2 |"
                "A5:4 D6:4 C#6:2 B5:2 A5:4 | F#5:4 A5:2 C#6:2 B5:2 A5:2 F#5:4 |"
                "G5:2 B5:2 D6:2 B5:2 A5:2 C#6:2 E6:2 C#6:2 | D6:8 r:4 A5:2 B5:2 |"
                "B5:4 A5:2 G5:2 D5:4 G5:4 | C#6:4 B5:2 A5:2 E5:4 A5:4 |"
                "A5:2 F#5:2 C#5:2 F#5:2 A5:4 C#6:4 | D6:6 C#6:2 B5:4 F#5:4 |"
                "E5:2 G5:2 B5:2 E6:4 D6:2 B5:2 G5:2 | A5:6 G5:2 F#5:2 E5:2 C#5:4 |"
                "D5:2 G5:2 B5:2 D6:2 G6:4 F#6:2 E6:2 | E6:4 C#6:2 A5:2 G5:4 E5:4 |",
         bass_octave=2, bass=["R.R.5.5.8.8.5.5."],
         harmony_octave=4, harmony=["1.3.4.3.1.3.4.3."],
         drums=["k.h.s.h.k.h.s.hh"], fill="k.h.s.h.s.s.ssss"),

    dict(key="forest", name="Forest Quest", frames=7,
         about="A brave marching adventure in D minor.",
         v_lead=("square50", 48, 34, 10, 64), v_harmony=("square25", 20, 0, 16, 40),
         v_bass=("triangle", 78, 34, 16, 64), v_drums=("noise", 40, 0, 0, 88),
         chords="Dm | C | Bb | C | Dm | C | Bb | A |"
                "F | C | Dm | Bb | Gm | A | Bb | A7 |",
         melody="D5:3 A4:1 D5:2 F5:2 A5:6 G5:1 F5:1 | E5:3 C5:1 E5:2 G5:2 C6:6 Bb5:1 A5:1 |"
                "Bb5:4 F5:2 D5:2 F5:2 Bb5:2 D6:4 | C6:6 r:2 G5:2 A5:2 Bb5:2 C6:2 |"
                "D6:4 A5:2 F5:2 D5:4 A5:4 | G5:4 E5:2 C5:2 E5:2 G5:2 C6:4 |"
                "D6:3 C6:1 Bb5:2 F5:2 D6:3 C6:1 Bb5:2 F5:2 | E5:2 A5:2 C#6:2 E6:6 r:4 |"
                "F6:6 E6:1 D6:1 C6:4 A5:4 | G5:3 A5:1 G5:2 E5:2 C6:6 r:2 |"
                "A5:3 Bb5:1 A5:2 F5:2 D6:6 r:2 | D6:2 C6:2 Bb5:2 A5:2 Bb5:4 F5:4 |"
                "G5:2 Bb5:2 D6:2 G6:6 F6:2 D6:2 | E6:4 C#6:2 A5:2 E5:4 C#6:4 |"
                "D6:2 F6:2 D6:2 Bb5:2 F5:2 Bb5:2 D6:4 | C#6:2 E6:2 G6:2 E6:2 C#6:2 A5:2 E5:2 C#5:2 |",
         bass_octave=2, bass=["R.R.R.RRR.R.5.5."],
         harmony_octave=4, harmony=["1.3.2.3.1.3.2.3."],
         drums=["k.s.k.ssk.s.k.s."], fill="k.s.k.s.s.s.ssss"),
    dict(key="espresso", name="Latte Hour", frames=10,
         about="A relaxed café bossa in D minor for a cappuccino and a long chat.",
         v_lead=("square25", 42, 28, 14, 60), v_harmony=("square12", 20, 0, 12, 40),
         v_bass=("triangle", 72, 38, 14, 64), v_drums=("noise", 24, 0, 0, 84),
         chords="Dm7 | G7 | Cmaj7 | Am7 | Dm7 | G7 | Em7 A7 | Dm7 |"
                "Fmaj7 | Em7 | Dm7 | G7 | Cmaj7 | Am7 D7 | Gm7 C7 | Fmaj7 A7 |",
         melody="F5:3 A5:1 D6:4 C6:2 A5:2 F5:4 | G5:2 B5:2 D6:3 B5:1 G5:4 r:4 |"
                "E5:3 G5:1 C6:4 B5:2 G5:2 E5:4 | A5:2 C6:2 E6:4 D6:2 C6:2 A5:4 |"
                "F5:3 A5:1 D6:4 E6:2 F6:2 D6:4 | D6:2 B5:2 G5:4 F5:2 G5:2 B5:4 |"
                "G5:2 B5:2 E6:4 C#6:2 E6:2 A5:4 | D6:8 r:4 A5:2 C6:2 |"
                "A5:3 C6:1 F6:4 E6:2 C6:2 A5:4 | G5:3 B5:1 E6:4 D6:2 B5:2 G5:4 |"
                "F5:2 A5:2 D6:4 F6:4 E6:2 D6:2 | B5:4 D6:2 F6:2 E6:2 D6:2 B5:2 G5:2 |"
                "E6:3 D6:1 C6:4 G5:4 E5:4 | C6:2 E6:2 A5:4 D6:2 F#6:2 A5:4 |"
                "Bb5:2 D6:2 G6:4 E6:2 C6:2 G5:4 | A5:4 F5:2 A5:2 C6:4 r:4 |",
         bass_octave=2, bass=["R..5..R.5..R..5."],
         harmony_octave=4, harmony=["--3---2---3---2-"],
         drums=["k..hs..hk..hs.h."], fill="k..hs..hk.k.s.ss"),

    dict(key="matcha", name="Matcha Morning", frames=12,
         about="A slow, calm morning piece on a pentatonic scale for the tea house.",
         v_lead=("triangle", 66, 38, 6, 64), v_harmony=("square12", 18, 0, 12, 36),
         v_bass=("triangle", 60, 40, 6, 64), v_drums=("noise", 18, 0, 0, 90),
         chords="Cmaj7 | Am7 | Fmaj7 | Gsus4 G | Cmaj7 | Em7 | Fmaj7 | G6 |"
                "Am7 | Em7 | Fmaj7 | G | Am7 | Dm7 | Fmaj7 G | Cmaj7 |",
         melody="E5:6 G5:2 A5:4 G5:4 | E5:4 C5:4 A4:4 C5:4 | A5:6 G5:2 E5:4 C5:4 | D5:4 G5:4 B5:4 D6:4 |"
                "E5:6 G5:2 C6:4 B5:4 | G5:4 B5:4 E6:6 D6:2 | C6:4 A5:4 G5:4 F5:4 | E5:4 D5:4 G5:8 |"
                "C6:6 B5:2 A5:4 E5:4 | E5:4 G5:4 B5:6 A5:2 | A5:4 C6:4 E6:4 C6:4 | D6:6 B5:2 G5:8 |"
                "A5:4 C6:4 E6:4 D6:4 | F5:4 A5:4 D6:4 C6:4 | A5:4 C6:4 B5:4 D6:4 | E6:6 D6:2 C6:8 |",
         bass_octave=2, bass=["R.......5......."],
         harmony_octave=3, harmony=["1.3.4.3.1.3.4.3."],
         drums=["k.......h.......", "k.......h...h..."], fill="k.......h.h.h.h."),
]


def song_order():
    """Song 0 plays with every felt theme; then one song per deluxe scene, in
    the order tools/build_tile_art.py numbers the scenes."""
    keys = ["parlor"]
    for th in THEMES:
        if th.get("scene") and th["scene"] not in keys:
            keys.append(th["scene"])
    by_key = {s["key"]: s for s in SONGS}
    missing = [k for k in keys if k not in by_key]
    if missing:
        raise SystemExit("no song for deluxe scene(s): " + ", ".join(missing))
    return [by_key[k] for k in keys]


def bars_of(text):
    return [b.strip() for b in text.split("|") if b.strip()]


def compile_song(s):
    chords = [b.split() for b in bars_of(s["chords"])]
    melody = bars_of(s["melody"])
    n = len(chords)
    if len(melody) != n:
        raise SystemExit(f"{s['name']}: {len(melody)} melody bars but {n} chord bars")
    steps = n * STEPS_PER_BAR
    lead, harm, bass, drum = ([HOLD] * steps for _ in range(4))
    # melody
    for b, bar in enumerate(melody):
        pos = 0
        for tok in bar.split():
            name, dur = tok.split(":")
            dur = int(dur)
            at = b * STEPS_PER_BAR + pos
            if name == "r":
                lead[at] = OFF
            elif name != "~":
                m = midi(name)
                if not 36 <= m <= 95:
                    raise SystemExit(f"{s['name']} bar {b + 1}: {name} is out of range (C2-B6)")
                lead[at] = m
            pos += dur
        if pos != STEPS_PER_BAR:
            raise SystemExit(f"{s['name']} bar {b + 1}: melody has {pos} steps, not {STEPS_PER_BAR}")

    def chord_at(b, i):
        names = chords[b]
        return chord(names[0] if i < 8 or len(names) == 1 else names[1])

    def fill_pattern(track, patterns, octave, pick):
        for b in range(n):
            pat = patterns[b % len(patterns)]
            if len(pat) != STEPS_PER_BAR:
                raise SystemExit(f"{s['name']}: pattern '{pat}' is not 16 steps")
            for i, ch in enumerate(pat):
                at = b * STEPS_PER_BAR + i
                if ch == ".":
                    continue
                if ch == "-":
                    track[at] = OFF
                    continue
                root, q = chord_at(b, i)
                track[at] = 12 * (octave + 1) + root + pick(ch, q)

    fill_pattern(bass, s["bass"], s["bass_octave"],
                 lambda ch, q: {"R": 0, "3": q[1], "5": q[2], "8": 12}[ch])
    fill_pattern(harm, s["harmony"], s["harmony_octave"], lambda ch, q: q["1234".index(ch)])
    for b in range(n):
        pat = s["fill"] if b == n - 1 else s["drums"][b % len(s["drums"])]
        for i, ch in enumerate(pat):
            drum[b * STEPS_PER_BAR + i] = {".": HOLD, "k": KICK, "s": SNARE, "h": HAT, "o": OPEN_HAT}[ch]
    for t in (lead, harm, bass):
        for v in t:
            if v > 1 and note_rate(v) > MAX_RATE:
                raise SystemExit(f"{s['name']}: note {v} is too high")
    return steps, [lead, harm, bass, drum]


# -------------------------------------------------------------------- waves
def waves():
    def square(high):
        return [72 if i < high else -72 for i in range(WAVE_LEN)]
    tri = [round(-100 + 200 * (i / 16)) if i < 16 else round(100 - 200 * ((i - 16) / 16)) for i in range(WAVE_LEN)]
    lfsr, noise = 0x7FFF, []
    for _ in range(NOISE_LEN):          # 15-bit LFSR, like the consoles' noise channels
        bit = (lfsr ^ (lfsr >> 1)) & 1
        lfsr = (lfsr >> 1) | (bit << 14)
        noise.append(64 if lfsr & 1 else -64)
    return [square(16), square(8), square(4), tri, noise]


# --------------------------------------------------------------------- output
def c_bytes(name, values, ctype="u8", attr=""):
    lines = ["    " + ", ".join(str(v) for v in values[i:i + 16]) + "," for i in range(0, len(values), 16)]
    return f"{'static ' if attr != 'extern' else ''}const {ctype} {name}[{len(values)}]" + \
        (" __attribute__((aligned(4)))" if ctype == "s8" else "") + " = {\n" + "\n".join(lines) + "\n};\n"


def generate():
    songs = song_order()
    header = f"""#ifndef MAHJDS_MUSIC_DATA_H
#define MAHJDS_MUSIC_DATA_H
/* Generated by tools/build_music.py - do not edit by hand. Original chiptunes
   written for Mahj DS; see the tool for the notes, chords and patterns. */
#include <nds.h>

#define MUSIC_TRACKS 4             /* 0 lead, 1 harmony, 2 bass, 3 drums */
#define MUSIC_SONG_COUNT {len(songs)}
""" + "".join(f"#define MUSIC_SONG_{s['key'].upper():<8} {i}   /* {s['name']} */\n" for i, s in enumerate(songs)) + f"""
/* Track bytes, one per 16th-note step: */
#define MUSIC_HOLD     {HOLD}           /* nothing new: the voice keeps sounding (or stays quiet) */
#define MUSIC_OFF      {OFF}           /* silence the voice */
#define MUSIC_KICK     {KICK}           /* drums track only */
#define MUSIC_SNARE    {SNARE}
#define MUSIC_HAT      {HAT}
#define MUSIC_OPEN_HAT {OPEN_HAT}
/* any other value: a MIDI note number (60 = middle C), at most 95 (B6) */

/* Waveforms (8-bit signed PCM, looped): square waves with 50%, 25% and 12.5%
   duty, a triangle (32 samples per cycle) and {NOISE_LEN} bytes of noise. */
""" + "".join(f"#define MUSIC_WAVE_{w.upper():<9} {i}\n" for i, w in enumerate(WAVES)) + f"""#define MUSIC_WAVE_COUNT {len(WAVES)}
#define MUSIC_WAVE_CYCLE {WAVE_LEN}       /* samples per cycle of the pitched waves */
extern const s8 *const music_wave[MUSIC_WAVE_COUNT];
extern const u16 music_wave_bytes[MUSIC_WAVE_COUNT];
/* Sample rate (Hz) that plays MIDI note n on a 32-sample wave; 0 = out of range. */
extern const u16 music_note_rate[96];

typedef struct {{
    u8 wave;      /* MUSIC_WAVE_* (drums: the noise is used for snare and hats) */
    u8 volume;    /* 0-127 when a note starts */
    u8 sustain;   /* the level it decays to (0 = dies away) */
    u8 decay;     /* volume lost per frame, in 1/16ths */
    u8 pan;       /* 0 left, 64 centre, 127 right */
}} MusicVoice;

typedef struct {{
    const char *key;               /* "parlor", or the deluxe scene it goes with */
    const char *name;
    u8 frames_per_step;            /* frames per 16th note (60 frames a second) */
    u16 steps;                     /* the song loops after this many steps */
    MusicVoice voice[MUSIC_TRACKS];
    const u8 *track[MUSIC_TRACKS];
}} MusicSong;
extern const MusicSong music_song[MUSIC_SONG_COUNT];

#endif
"""
    body = ["/* Generated by tools/build_music.py - do not edit by hand. */\n#include \"music_data.h\"\n\n"]
    ws = waves()
    for w, data in zip(WAVES, ws):
        body.append(c_bytes(f"wave_{w}", data, "s8"))
    body.append("const s8 *const music_wave[MUSIC_WAVE_COUNT] = {" + ", ".join(f"wave_{w}" for w in WAVES) + "};\n")
    body.append("const u16 music_wave_bytes[MUSIC_WAVE_COUNT] = {" + ", ".join(str(len(d)) for d in ws) + "};\n\n")
    rates = [note_rate(n) if 24 <= n <= 95 and note_rate(n) <= MAX_RATE else 0 for n in range(96)]
    body.append(c_bytes("music_note_rate", rates, "u16", "extern") + "\n")
    rows = []
    for s in songs:
        steps, tracks = compile_song(s)
        for t, name in zip(tracks, ("lead", "harmony", "bass", "drums")):
            body.append(c_bytes(f"{s['key']}_{name}", t))
        vs = []
        for part in ("lead", "harmony", "bass", "drums"):
            wave, vol, sus, dec, pan = s["v_" + part]
            vs.append(f"{{MUSIC_WAVE_{wave.upper()}, {vol}, {sus}, {dec}, {pan}}}")
        rows.append(f"    {{\"{s['key']}\", \"{s['name']}\", {s['frames']}, {steps},\n"
                    f"     {{{', '.join(vs)}}},\n"
                    f"     {{{s['key']}_lead, {s['key']}_harmony, {s['key']}_bass, {s['key']}_drums}}}},")
    body.append("\nconst MusicSong music_song[MUSIC_SONG_COUNT] = {\n" + "\n".join(rows) + "\n};\n")
    return header, "".join(body)


# ----------------------------------------------------------- WAV preview
def render_wav(song, path, loops=1):
    """Plays a song the way source/music.c does (same envelopes and drums), at
    32768 Hz, for listening on a PC."""
    import struct
    import wave as wavmod
    rate_out = 32768
    steps, tracks = compile_song(song)
    ws = waves()
    voices = [song["v_" + p] for p in ("lead", "harmony", "bass", "drums")]
    state = [dict(on=False) for _ in range(4)]
    out = []
    frame_samples = rate_out // 60
    for _ in range(loops):
        for step in range(steps):
            for t in range(4):
                ev = tracks[t][step]
                st = state[t]
                wave, vol, sus, dec, pan = voices[t]
                if ev == OFF:
                    st["on"] = False
                elif t == 3 and ev in (KICK, SNARE, HAT, OPEN_HAT):
                    st.update(DRUMS[ev](vol))
                    st["on"] = True
                elif ev > OFF:
                    st.update(on=True, wave=WAVES.index(wave), rate=note_rate(ev), vol16=vol * 16,
                              sus16=sus * 16, dec=dec, kick=False)
            for _f in range(song["frames"]):
                for i in range(frame_samples):
                    mix = 0.0
                    for st in state:
                        if not st["on"]:
                            continue
                        data = ws[st["wave"]]
                        st["phase"] = st.get("phase", 0.0) + st["rate"] / rate_out
                        mix += data[int(st["phase"]) % len(data)] * (st["vol16"] / 16) / 127
                    out.append(max(-32767, min(32767, int(mix * 120))))
                for st in state:
                    if st["on"]:
                        st["vol16"] = max(st["sus16"], st["vol16"] - st["dec"])
                        if st["vol16"] <= 0:
                            st["on"] = False
                        if st.get("kick"):
                            st["rate"] = max(KICK_LOW, st["rate"] * 7 // 8)
    with wavmod.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate_out)
        w.writeframes(b"".join(struct.pack("<h", v) for v in out))


# Drum sounds (also in source/music.c - keep them the same).
KICK_HIGH, KICK_LOW = 140 * WAVE_LEN, 40 * WAVE_LEN
DRUMS = {
    KICK: lambda v: dict(wave=WAVES.index("triangle"), rate=KICK_HIGH, vol16=min(127, v * 2) * 16, sus16=0, dec=160, kick=True),
    SNARE: lambda v: dict(wave=WAVES.index("noise"), rate=12000, vol16=v * 16, sus16=0, dec=96, kick=False),
    HAT: lambda v: dict(wave=WAVES.index("noise"), rate=32000, vol16=(v * 2 // 3) * 16, sus16=0, dec=160, kick=False),
    OPEN_HAT: lambda v: dict(wave=WAVES.index("noise"), rate=32000, vol16=(v * 2 // 3) * 16, sus16=0, dec=40, kick=False),
}


def main():
    header, body = generate()
    targets = {ROOT / "source/music_data.h": header, ROOT / "source/music_data.c": body}
    if "--check" in sys.argv:
        stale = [p.name for p, text in targets.items() if not p.exists() or p.read_text() != text]
        if stale:
            sys.exit("music is out of date: run python3 tools/build_music.py (" + ", ".join(stale) + ")")
        print(f"PASS: source/music_data.c/.h match tools/build_music.py ({len(song_order())} songs).")
        return
    for p, text in targets.items():
        p.write_text(text)
    if "--wav" in sys.argv:
        out = Path(sys.argv[sys.argv.index("--wav") + 1])
        out.mkdir(parents=True, exist_ok=True)
        for s in song_order():
            render_wav(s, out / f"{s['key']}.wav")
    songs = song_order()
    print(f"Wrote {len(songs)} songs to source/music_data.c/.h: " +
          ", ".join(f"{s['name']} ({len(bars_of(s['chords']))} bars, "
                    f"{len(bars_of(s['chords'])) * 16 * s['frames'] / 60:.0f} s)" for s in songs) + ".")


if __name__ == "__main__":
    main()
