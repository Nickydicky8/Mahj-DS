/* The Record: counting finished hands, the saved file (round trip, damaged
   files, no storage, a failing disk) and which card line a win is credited to. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "record.h"
#include "fat.h"

static GameState g;

static void finished(int phase, int winner, int by_discard, const char *id, int alt, int points) {
    memset(&g, 0, sizeof g);
    g.phase = (u8)phase; g.winner_seat = (u8)winner; g.win_by_discard = (u8)by_discard;
    snprintf(g.winning_hand_id, sizeof g.winning_hand_id, "%s", id);
    g.winning_alt = (u8)alt; g.winning_points = (u8)points;
}

static void test_counting(void) {
    Record r;
    int lines[CARD_LINE_COUNT], n, res, line, pts, k;
    record_init(&r);
    assert(r.storage == RECORD_STORAGE_OFF && !r.saving && r.hands == 0);
    record_add_hand(&r, RECORD_RESULT_SELF, 4, 25);
    record_add_hand(&r, RECORD_RESULT_DISCARD, 4, 30);
    record_add_hand(&r, RECORD_RESULT_SELF, 9, 50);
    record_add_hand(&r, RECORD_RESULT_LOST, -1, 0);
    record_add_hand(&r, RECORD_RESULT_WALL, -1, 0);
    record_add_hand(&r, 0, 1, 1);                     /* ignored */
    record_add_hand(&r, 9, 1, 1);                     /* ignored */
    assert(r.hands == 5 && r.wins == 3 && r.wins_self == 2 && r.wins_discard == 1 && r.lost == 1 && r.wall == 1);
    assert(r.points_total == 105 && r.best_points == 50 && r.line_wins[4] == 2 && r.line_wins[9] == 1);
    n = record_top_lines(&r, lines, CARD_LINE_COUNT);
    assert(n == 2 && lines[0] == 4 && lines[1] == 9);   /* most wins first */
    assert(record_top_lines(&r, lines, 1) == 1 && lines[0] == 4);
    assert(record_recent(&r, 0, &res, &line, &pts) && res == RECORD_RESULT_WALL && line == -1 && pts == 0);
    assert(record_recent(&r, 4, &res, &line, &pts) && res == RECORD_RESULT_SELF && line == 4 && pts == 25);
    assert(!record_recent(&r, 5, &res, &line, &pts));
    /* The history keeps the newest RECORD_HISTORY results. */
    for (k = 0; k < RECORD_HISTORY + 7; ++k) record_add_hand(&r, RECORD_RESULT_SELF, k % CARD_LINE_COUNT, 25);
    assert(r.hist_count == RECORD_HISTORY);
    assert(record_recent(&r, 0, &res, &line, &pts) && line == (RECORD_HISTORY + 6) % CARD_LINE_COUNT);
    assert(record_recent(&r, RECORD_HISTORY - 1, &res, &line, &pts) && line == 7 % CARD_LINE_COUNT);
    assert(!record_recent(&r, RECORD_HISTORY, &res, &line, &pts));
    /* Counters stop at their limit instead of wrapping. */
    r.line_wins[3] = 65535;
    record_add_hand(&r, RECORD_RESULT_SELF, 3, 25);
    assert(r.line_wins[3] == 65535);
    printf("PASS: record counts wins (draw / discard), losses and wall games per card line; keeps the last %d results.\n", RECORD_HISTORY);
}

static void test_encoding(void) {
    Record a, b;
    u8 buf[RECORD_FILE_MAX], bad[RECORD_FILE_MAX];
    int n, i;
    record_init(&a);
    for (i = 0; i < 31; ++i) record_add_hand(&a, i % 5 ? RECORD_RESULT_SELF : RECORD_RESULT_DISCARD, (i * 5) % CARD_LINE_COUNT, 25 + i);
    record_add_hand(&a, RECORD_RESULT_LOST, -1, 0);
    n = record_encode(&a, buf, sizeof buf);
    assert(n > 100 && n < RECORD_FILE_MAX);
    assert(record_encode(&a, buf, 20) == 0);             /* too small a buffer */
    record_init(&b);
    assert(record_decode(&b, buf, n));
    b.storage = a.storage;
    assert(memcmp(&a, &b, sizeof a) == 0);
    /* Any single changed byte, or any cut-off or extension, is noticed. */
    for (i = 0; i < n; ++i) {
        memcpy(bad, buf, (size_t)n); bad[i] ^= 0x01;
        record_init(&b);
        assert(!record_decode(&b, bad, n));
        assert(b.hands == 0);                            /* a refused file changes nothing */
    }
    for (i = 0; i < n; ++i) { record_init(&b); assert(!record_decode(&b, buf, i)); }
    memcpy(bad, buf, (size_t)n); bad[n] = 0;
    assert(!record_decode(&b, bad, n + 1));
    assert(!record_decode(&b, buf, 0));
    /* A file that is internally inconsistent is refused even with a good checksum. */
    {
        Record c = a;
        u8 out[RECORD_FILE_MAX];
        int m;
        c.wins += 1;                                     /* wins != self + discard */
        m = record_encode(&c, out, sizeof out);
        assert(m > 0 && !record_decode(&b, out, m));
        c = a; c.hist_next = RECORD_HISTORY;
        m = record_encode(&c, out, sizeof out);
        assert(m > 0 && !record_decode(&b, out, m));
        c = a; c.hist_line[0] = 200;
        m = record_encode(&c, out, sizeof out);
        assert(m > 0 && !record_decode(&b, out, m));
    }
    printf("PASS: record file encoding round-trips; every flipped byte, truncation and impossible value is refused.\n");
}

static void test_file(void) {
    Record a, b;
    FILE *f;
    char path[96];
    u8 junk[40];
    snprintf(path, sizeof path, "record-test-%d.dat", (int)getpid());
    record_set_path(path);
    stub_fat_present = 1;
    /* First start: no file yet. */
    record_open(&a);
    assert(a.storage == RECORD_STORAGE_NEW && a.hands == 0);
    /* A single-player win is recorded and saved by record_note_game. */
    finished(PHASE_HAND_WON, 1, 0, "2026-07", 0, 30);
    assert(record_note_game(&a, &g) && a.hands == 1 && a.wins_self == 1 && a.storage == RECORD_STORAGE_SAVED);
    assert(g.hand_recorded && !record_note_game(&a, &g) && a.hands == 1);     /* only once per hand */
    record_open(&b);                                                         /* next start */
    assert(b.storage == RECORD_STORAGE_LOADED && b.hands == 1 && b.best_points == 30);
    assert(b.line_wins[card_line_find(6, 0)] == 1);                          /* 2026-07 -> printed line */
    /* Win from a discard, a loss and a wall game. */
    finished(PHASE_HAND_WON, 1, 1, "2026-30", 0, 25);
    assert(record_note_game(&b, &g) && b.wins_discard == 1);
    finished(PHASE_HAND_WON, 2, 0, "2026-30", 0, 25);                       /* West won */
    assert(record_note_game(&b, &g) && b.lost == 1 && b.wins == 2);
    finished(PHASE_HAND_OVER, 0, 0, "", 0, 0);
    assert(record_note_game(&b, &g) && b.wall == 1 && b.hands == 4);
    record_open(&a);
    assert(a.hands == 4 && a.wall == 1 && a.lost == 1 && a.wins_discard == 1);
    /* Hands still being played, and pass and play hands, are not counted. */
    finished(PHASE_PLAYER_DISCARD, 0, 0, "", 0, 0);
    assert(!record_note_game(&a, &g) && !g.hand_recorded);
    finished(PHASE_HAND_WON, 1, 0, "2026-07", 0, 30);
    g.human_mask = 0x06;
    assert(!record_note_game(&a, &g) && g.hand_recorded && a.hands == 4);
    /* A damaged file is ignored (and replaced at the next save). */
    f = fopen(path, "r+b"); assert(f); fseek(f, 20, SEEK_SET); fputc(0x55, f); fclose(f);
    record_open(&b);
    assert(b.storage == RECORD_STORAGE_DAMAGED && b.hands == 0);
    record_add_hand(&b, RECORD_RESULT_SELF, 2, 25);
    assert(record_save(&b) && b.storage == RECORD_STORAGE_SAVED);
    record_open(&a); assert(a.storage == RECORD_STORAGE_LOADED && a.hands == 1);
    /* Garbage and an empty file are damaged files too. */
    memset(junk, 0xA5, sizeof junk);
    f = fopen(path, "wb"); fwrite(junk, 1, sizeof junk, f); fclose(f);
    record_open(&a); assert(a.storage == RECORD_STORAGE_DAMAGED && a.hands == 0);
    f = fopen(path, "wb"); fclose(f);
    record_open(&a); assert(a.storage == RECORD_STORAGE_DAMAGED && a.hands == 0);
    /* Erasing wipes the numbers and the file. */
    record_add_hand(&a, RECORD_RESULT_SELF, 2, 25);
    record_erase(&a);
    assert(a.hands == 0 && a.storage == RECORD_STORAGE_SAVED);
    record_open(&b); assert(b.storage == RECORD_STORAGE_LOADED && b.hands == 0);
    /* A disk that cannot be written: the record still counts in memory. */
    record_set_path("/nonexistent-folder/record.dat");
    record_open(&a);                                   /* filesystem is there, the file is not */
    assert(a.storage == RECORD_STORAGE_NEW);
    record_add_hand(&b, RECORD_RESULT_SELF, 2, 25);
    assert(!record_save(&b) && b.storage == RECORD_STORAGE_FAILED && b.hands == 1);
    finished(PHASE_HAND_WON, 1, 0, "2026-07", 0, 30);
    assert(record_note_game(&b, &g) && b.hands == 2 && b.storage == RECORD_STORAGE_FAILED);
    /* Saving OFF (the start-up state): hands count, nothing is written. */
    record_set_path(path);
    remove(path);
    record_init(&a);
    assert(a.storage == RECORD_STORAGE_OFF && !a.saving);
    finished(PHASE_HAND_WON, 1, 0, "2026-07", 0, 30);
    assert(record_note_game(&a, &g) && a.hands == 1 && !record_save(&a) && access(path, F_OK) != 0);
    /* Turning saving ON keeps this session's hands and writes them. */
    assert(record_set_saving(&a, 1) && a.saving && a.hands == 1 && a.storage == RECORD_STORAGE_SAVED && access(path, F_OK) == 0);
    /* OFF again: later hands are not written. */
    assert(!record_set_saving(&a, 0) && !a.saving && a.storage == RECORD_STORAGE_OFF);
    record_add_hand(&a, RECORD_RESULT_SELF, 2, 25);
    assert(!record_save(&a));
    record_init(&b); record_set_saving(&b, 1);
    assert(b.hands == 1 && b.storage == RECORD_STORAGE_LOADED);       /* the file still has 1 */
    /* Turning ON replaces this session's hands with the saved record. */
    assert(record_set_saving(&a, 1) && a.hands == 1 && a.saving);
    /* Erase while OFF does not touch the file. */
    record_set_saving(&a, 0); record_erase(&a);
    record_init(&b); record_set_saving(&b, 1); assert(b.hands == 1);
    remove(path);
    printf("PASS: record file: first start, save and load, only once per hand, damaged files ignored, erase, failing disk keeps counting.\n");
}

int main(void) {
    Record r;
    test_counting();
    test_encoding();
    test_file();
    /* No filesystem (for example DraStic without an SD image): works, says so.
       This must be the last test: the stub's filesystem state is checked once. */
    stub_fat_present = 0;
    record_set_path("never-written.dat");
    {
        static int first = 1;
        (void)first;
    }
    record_open(&r);
    assert(r.storage == RECORD_STORAGE_NONE && !r.saving);
    record_add_hand(&r, RECORD_RESULT_SELF, 2, 25);
    assert(!record_save(&r) && r.storage == RECORD_STORAGE_NONE && r.hands == 1);
    assert(!record_set_saving(&r, 1) && !r.saving && r.storage == RECORD_STORAGE_NONE);   /* switch refuses */
    assert(access("never-written.dat", F_OK) != 0);
    printf("PASS: with no filesystem the record still counts and reports NOT SAVED.\n");
    return 0;
}
