#ifndef MAHJDS_RECORD_H
#define MAHJDS_RECORD_H
/* The Record: which card hands the player has won, and how the games went.
   Single player only (pass and play hands are not counted).

   It is saved in a small file ("MahjDS-record.dat", next to the ROM) on the
   FAT filesystem the DS offers through libnds (fatInitDefault): a flashcart's
   SD card, the DSi SD card, or an emulator's SD folder/image. Where there is
   no filesystem (for example DraStic without a DLDI image) the Record still
   works while the game is running; it just cannot be kept after switching
   off, and the Record screen says so. The file has a checksum, so a damaged
   file is detected and ignored instead of showing wrong numbers. */
#include <nds.h>
#include "card_catalog.h"
#include "game.h"

#define RECORD_HISTORY 20            /* the last results kept for the list */

/* How a hand ended for the player. */
#define RECORD_RESULT_NONE     0
#define RECORD_RESULT_SELF     1     /* won with a tile from the wall */
#define RECORD_RESULT_DISCARD  2     /* won with another player's discard */
#define RECORD_RESULT_LOST     3     /* an opponent won */
#define RECORD_RESULT_WALL     4     /* nobody won: the wall ran out */

/* Where the Record is kept (shown on the Record screen). */
#define RECORD_STORAGE_NONE     0    /* no filesystem: this game only */
#define RECORD_STORAGE_NEW      1    /* filesystem found, no file yet */
#define RECORD_STORAGE_LOADED   2    /* file read */
#define RECORD_STORAGE_SAVED    3    /* last save worked */
#define RECORD_STORAGE_DAMAGED  4    /* file was damaged: started fresh */
#define RECORD_STORAGE_FAILED   5    /* last save failed (disk full / read-only) */
#define RECORD_STORAGE_OFF      6    /* saving is switched off (the start-up state) */

typedef struct Record {
    u32 hands, wins, wins_self, wins_discard, lost, wall;
    u32 points_total;
    u16 best_points;
    u16 line_wins[CARD_LINE_COUNT];            /* wins per printed card line */
    u8 hist_result[RECORD_HISTORY];            /* ring buffer, oldest overwritten */
    u8 hist_line[RECORD_HISTORY];              /* card line, 255 = none */
    u8 hist_points[RECORD_HISTORY];
    u8 hist_count, hist_next;
    u8 storage;                                /* RECORD_STORAGE_*; not saved */
    u8 saving;                                 /* 1 = use the SD card; not saved */
} Record;

void record_init(Record *r);                   /* empty, saving OFF, the SD card is not touched */
/* Turns saving on or off. Turning it ON starts the filesystem (this is the
   only place the game touches the SD card, because on some emulators such as
   DraStic starting it can hang) and reads the file. Returns 1 if saving is on. */
int record_set_saving(Record *r, int on);
/* record_init + record_set_saving(1) (used by the tests). */
void record_open(Record *r);
/* Writes the file; returns 1 on success and sets r->storage. */
int record_save(Record *r);
/* Adds one finished hand (line = card line or -1). */
void record_add_hand(Record *r, int result, int line, int points);
/* Call every frame: when a single-player hand has just ended, adds it to the
   record and saves it. Returns 1 when something was recorded. */
int record_note_game(Record *r, GameState *g);
/* The k-th most recent result (0 = newest); returns 0 when there is none. */
int record_recent(const Record *r, int k, int *result, int *line, int *points);
/* Card lines with at least one win, most wins first. Returns the count
   written to `lines` (at most `capacity`). */
int record_top_lines(const Record *r, int *lines, int capacity);
void record_erase(Record *r);                  /* wipes the numbers and saves */
/* Another file name for tests (the default is next to the ROM). */
void record_set_path(const char *path);

/* Serialisation (exposed for tests). */
#define RECORD_FILE_MAX 512
int record_encode(const Record *r, u8 *out, int capacity);   /* bytes written or 0 */
int record_decode(Record *r, const u8 *data, int size);      /* 1 = good file */
#endif
