#include "card_catalog.h"
#include <stddef.h>

static const CardCatalogEntry g_card_entries[CARD_CATALOG_COUNT] = {
    {"2026-01", "2026", "222 000 2222 6666", NULL, "Any 2 suits", "111 000 2222 2222", NULL, 25, 0, 1},
    {"2026-02", "2026", "2026 DDD 2222 DDD", NULL, "Any 2 suits with matching dragons; Kong 2 or 6", "1011 111 2222 222", NULL, 25, 0, 1},
    {"2026-03", "2026", "FFF 2026 222 6666", NULL, "Any 3 suits", "000 1011 222 3333", NULL, 25, 0, 1},
    {"2026-04", "2026", "22 00 222 666 NEWS", NULL, "Any 2 suits", "11 00 222 222 0000", NULL, 30, 0, 0},
    {"2026-05", "2468", "222 444 6666 8888", "222 444 6666 8888", "Any 1 or 2 suits", "111 111 1111 1111", "111 111 2222 2222", 25, 0, 1},
    {"2026-06", "2468", "FF 2222 44 66 8888", NULL, "Any 2 suits", "00 1111 22 22 1111", NULL, 30, 0, 0},
    {"2026-07", "2468", "EE 22 444 666 88 WW", NULL, "Any 1 suit; East and West only", "00 11 111 111 11 00", NULL, 30, 0, 0},
    {"2026-08", "2468", "2222 DDD 8888 DDD", NULL, "Any 2 suits with matching dragons; these numbers only", "1111 111 2222 222", NULL, 25, 0, 0},
    {"2026-09", "2468", "FFF 22 44 666 8888", NULL, "Any 1 suit", "000 11 11 111 1111", NULL, 25, 0, 0},
    {"2026-10", "2468", "2468 2222 D 2222 D", NULL, "Any 3 suits; like kongs 2, 4, 6 or 8 with matching dragon", "1111 2222 2 3333 3", NULL, 25, 0, 0},
    {"2026-11", "2468", "FFF 2468 FFF 2222", NULL, "Any 2 suits; kong 2, 4, 6 or 8", "000 1111 000 2222", NULL, 30, 0, 0},
    {"2026-12", "2468", "FF 246 888 246 888", NULL, "Any 2 suits", "00 111 111 222 222", NULL, 30, 1, 0},
    {"2026-13", "Any Like Numbers", "1111 FFFFFF 1111", NULL, "Any 2 suits", "1111 000000 2222", NULL, 30, 0, 1},
    {"2026-14", "Any Like Numbers", "1111 D 111 D 1111 D", NULL, "Any 3 suits with matching dragon", "1111 1 222 2 3333 3", NULL, 25, 0, 1},
    {"2026-15", "Any Like Numbers", "FF 1111 11 1111 DD", NULL, "Any 3 suits with any dragon", "00 1111 22 3333 00", NULL, 25, 0, 0},
    {"2026-16", "Quints", "11111 1111 11111", NULL, "Any 3 suits; any like numbers", "11111 2222 33333", NULL, 40, 0, 0},
    {"2026-17", "Quints", "FF 11111 22 33333", NULL, "Any 1 suit; any 3 consecutive numbers", "00 11111 11 11111", NULL, 45, 0, 0},
    {"2026-18", "Quints", "11111 44444 DDDD", NULL, "Any 2 numbers in any 1 suit with opposite dragon", "11111 11111 2222", NULL, 40, 0, 0},
    {"2026-19", "Consecutive Run", "11 222 33 444 5555", "55 666 77 888 9999", "Any 1 suit; these numbers only", "11 111 11 111 1111", "11 111 11 111 1111", 25, 0, 0},
    {"2026-20", "Consecutive Run", "FFF 1111 234 5555", "FFF 1111 234 5555", "Any 1 or 2 suits; any 5 consecutive numbers", "000 1111 111 1111", "000 1111 222 1111", 25, 0, 0},
    {"2026-21", "Consecutive Run", "11 22 111 222 3333", NULL, "Any 3 suits; any 3 consecutive numbers", "11 11 222 222 3333", NULL, 25, 0, 0},
    {"2026-22", "Consecutive Run", "111 222 3333 4444", "111 222 3333 4444", "Any 1 or 2 suits; any 4 consecutive numbers", "111 111 1111 1111", "111 111 2222 2222", 25, 0, 0},
    {"2026-23", "Consecutive Run", "FFF 11 22 333 DDDD", "FFF 11 22 333 DDDD", "1 or 2 suits; any run; dragons match middle number", "000 11 11 111 1111", "000 11 22 111 2222", 25, 0, 0},
    {"2026-24", "Consecutive Run", "1111 FFFFFF 2222", NULL, "Any 1 suit; any 2 consecutive numbers", "1111 000000 1111", NULL, 30, 0, 0},
    {"2026-25", "Consecutive Run", "FF 1111 2222 3333", "FF 1111 2222 3333", "Any 1 or 3 suits; any 3 consecutive numbers", "00 1111 1111 1111", "00 1111 2222 3333", 25, 0, 0},
    {"2026-26", "Consecutive Run", "1 22 333 1 22 333 44", NULL, "Any 3 suits; any 4 consecutive numbers", "1 11 111 2 22 222 33", NULL, 35, 1, 0},
    {"2026-27", "13579", "11 333 55 777 9999", "11 333 55 777 9999", "Any 1 or 3 suits", "11 111 11 111 1111", "11 111 22 222 3333", 25, 0, 0},
    {"2026-28", "13579", "111 333 3333 5555", "555 777 7777 9999", "Any 2 suits", "111 111 2222 2222", "111 111 2222 2222", 25, 0, 0},
    {"2026-29", "13579", "NN 1111 33 5555 SS", "NN 5555 77 9999 SS", "Any 1 suit; North and South only", "00 1111 11 1111 00", "00 1111 11 1111 00", 30, 0, 0},
    {"2026-30", "13579", "11 3579 1111 1111", NULL, "Any 3 suits; pair any odd number; kongs match pair", "11 1111 2222 3333", NULL, 25, 0, 1},
    {"2026-31", "13579", "FFF 11 33 555 DDDD", "FFF 55 77 999 DDDD", "Any 1 suit with matching dragon", "000 11 11 111 1111", "000 11 11 111 1111", 25, 0, 0},
    {"2026-32", "13579", "11 33 111 333 5555", "55 77 555 777 9999", "Any 3 suits", "11 11 222 222 3333", "11 11 222 222 3333", 25, 0, 0},
    {"2026-33", "13579", "1111 33 55 77 9999", "1111 33 55 77 9999", "Any 1 or 2 suits", "1111 11 11 11 1111", "1111 22 22 22 1111", 30, 0, 0},
    {"2026-34", "13579", "FF 11 33 55 111 111", "FF 55 77 99 555 555", "Any 3 suits; these numbers only", "00 11 11 11 222 333", "00 11 11 11 222 333", 35, 1, 0},
    {"2026-35", "13579", "FF 135 777 999 DDD", NULL, "Any 1 suit with opposite dragon", "00 111 111 111 222", NULL, 30, 1, 0},
    {"2026-36", "Winds-Dragons", "NNNN EEE WWW SSSS", "NNN EEEE WWWW SSS", "Winds only", "0000 000 000 0000", "000 0000 0000 000", 25, 0, 1},
    {"2026-37", "Winds-Dragons", "1234 DDD DDD DDDD", NULL, "Any 4 consecutive numbers in any 1 suit; any 3 dragons (kong matches the run suit)", "1111 222 333 1111", NULL, 25, 0, 1},
    {"2026-38", "Winds-Dragons", "NNN 1111 1111 SSS", NULL, "Any like odd numbers in any 2 suits", "000 1111 2222 000", NULL, 25, 0, 0},
    {"2026-39", "Winds-Dragons", "EEE 2222 2222 WWW", NULL, "Any like even numbers in any 2 suits", "000 1111 2222 000", NULL, 25, 0, 1},
    {"2026-40", "Winds-Dragons", "FFF NNNN FFF DDDD", NULL, "Any wind; any dragon", "000 0000 000 0000", NULL, 25, 0, 0},
    {"2026-41", "Winds-Dragons", "1 N 2 EE 3 WWW 4 SSSS", NULL, "Any 1 suit; these numbers only", "1 0 1 00 1 000 1 0000", NULL, 25, 0, 0},
    {"2026-42", "Winds-Dragons", "FF NNNN SSSS DD DD", "FF EEEE WWWW DD DD", "Any 2 dragons", "00 0000 0000 00 00", "00 0000 0000 00 00", 25, 0, 1},
    {"2026-43", "Winds-Dragons", "NN EEE 2026 WWW SS", NULL, "2026; any 1 suit", "00 000 1011 000 00", NULL, 30, 1, 1},
    {"2026-44", "369", "333 666 6666 9999", "333 666 6666 9999", "Any 2 or 3 suits", "111 111 2222 2222", "111 111 2222 3333", 25, 0, 0},
    {"2026-45", "369", "33 66 333 666 9999", NULL, "Any 3 suits", "11 11 222 222 3333", NULL, 25, 0, 0},
    {"2026-46", "369", "FFF 33 666 99 DDDD", "FFF 33 666 99 DDDD", "One suit with matching or opposite Dragon", "000 11 111 11 1111", "000 11 111 11 2222", 25, 0, 1},
    {"2026-47", "369", "33 66 666 999 NEWS", NULL, "Any 2 suits", "11 11 222 222 0000", NULL, 30, 0, 0},
    {"2026-48", "369", "FF 3369 3333 3333", NULL, "Any 3 suits; pair 3, 6 or 9; kongs match pair", "00 1111 2222 3333", NULL, 25, 0, 0},
    {"2026-49", "369", "FF 333 666 999 369", NULL, "Any 2 suits", "00 111 111 111 222", NULL, 30, 1, 0},
    {"2026-50", "Singles and Pairs", "NN EE WW SS 1D 1D 1D", NULL, "Any 3 suits; any like number with matching dragon", "00 00 00 00 11 22 33", NULL, 50, 1, 0},
    {"2026-51", "Singles and Pairs", "2 4 66 88 2 4 66 88 88", NULL, "Any 3 suits; these numbers only", "1 1 11 11 2 2 22 22 33", NULL, 50, 1, 0},
    {"2026-52", "Singles and Pairs", "FF 3369 3669 3699", NULL, "Any 3 suits", "00 1111 2222 3333", NULL, 50, 1, 0},
    {"2026-53", "Singles and Pairs", "11 22 33 44 55 66 77", NULL, "Any 1 suit; any 7 consecutive numbers", "11 11 11 11 11 11 11", NULL, 50, 1, 0},
    {"2026-54", "Singles and Pairs", "11 357 99 11 357 99", NULL, "Any 2 suits", "11 111 11 22 222 22", NULL, 50, 1, 0},
    {"2026-55", "Singles and Pairs", "FF 2026 2026 2026", NULL, "Any 3 suits", "00 1011 2022 3033", NULL, 75, 1, 0},
};

/* The card as printed, one entry per line: rows joined by -or- are two
   lines (5a, 5b), each with its own colours and suit count. */
static const CardLine g_card_lines[CARD_LINE_COUNT] = {
    {"1", 0, 255, 0, "222 000 2222 6666", "111 000 2222 2222", "Any 2 suits"},
    {"2", 1, 255, 0, "2026 DDD 2222 DDD", "1011 111 2222 222", "Any 2 suits with matching dragons; Kong 2 or 6"},
    {"3", 2, 255, 0, "FFF 2026 222 6666", "000 1011 222 3333", "Any 3 suits"},
    {"4", 3, 255, 0, "22 00 222 666 NEWS", "11 00 222 222 0000", "Any 2 suits"},
    {"5a", 4, 0, 1, "222 444 6666 8888", "111 111 1111 1111", "Any 1 suit"},
    {"5b", 4, 1, 1, "222 444 6666 8888", "111 111 2222 2222", "Any 2 suits"},
    {"6", 5, 255, 1, "FF 2222 44 66 8888", "00 1111 22 22 1111", "Any 2 suits"},
    {"7", 6, 255, 1, "EE 22 444 666 88 WW", "00 11 111 111 11 00", "Any 1 suit; East and West only"},
    {"8", 7, 255, 1, "2222 DDD 8888 DDD", "1111 111 2222 222", "Any 2 suits with matching dragons; these numbers only"},
    {"9", 8, 255, 1, "FFF 22 44 666 8888", "000 11 11 111 1111", "Any 1 suit"},
    {"10", 9, 255, 1, "2468 2222 D 2222 D", "1111 2222 2 3333 3", "Any 3 suits; like kongs 2, 4, 6 or 8 with matching dragon"},
    {"11", 10, 255, 1, "FFF 2468 FFF 2222", "000 1111 000 2222", "Any 2 suits; kong 2, 4, 6 or 8"},
    {"12", 11, 255, 1, "FF 246 888 246 888", "00 111 111 222 222", "Any 2 suits"},
    {"13", 12, 255, 2, "1111 FFFFFF 1111", "1111 000000 2222", "Any 2 suits"},
    {"14", 13, 255, 2, "1111 D 111 D 1111 D", "1111 1 222 2 3333 3", "Any 3 suits with matching dragon"},
    {"15", 14, 255, 2, "FF 1111 11 1111 DD", "00 1111 22 3333 00", "Any 3 suits with any dragon"},
    {"16", 15, 255, 3, "11111 1111 11111", "11111 2222 33333", "Any 3 suits; any like numbers"},
    {"17", 16, 255, 3, "FF 11111 22 33333", "00 11111 11 11111", "Any 1 suit; any 3 consecutive numbers"},
    {"18", 17, 255, 3, "11111 44444 DDDD", "11111 11111 2222", "Any 2 numbers in any 1 suit with opposite dragon"},
    {"19a", 18, 0, 4, "11 222 33 444 5555", "11 111 11 111 1111", "Any 1 suit; these numbers only"},
    {"19b", 18, 1, 4, "55 666 77 888 9999", "11 111 11 111 1111", "Any 1 suit; these numbers only"},
    {"20a", 19, 0, 4, "FFF 1111 234 5555", "000 1111 111 1111", "Any 1 suit; any 5 consecutive numbers"},
    {"20b", 19, 1, 4, "FFF 1111 234 5555", "000 1111 222 1111", "Any 2 suits; any 5 consecutive numbers"},
    {"21", 20, 255, 4, "11 22 111 222 3333", "11 11 222 222 3333", "Any 3 suits; any 3 consecutive numbers"},
    {"22a", 21, 0, 4, "111 222 3333 4444", "111 111 1111 1111", "Any 1 suit; any 4 consecutive numbers"},
    {"22b", 21, 1, 4, "111 222 3333 4444", "111 111 2222 2222", "Any 2 suits; any 4 consecutive numbers"},
    {"23a", 22, 0, 4, "FFF 11 22 333 DDDD", "000 11 11 111 1111", "1 suit; any run; dragons match middle number"},
    {"23b", 22, 1, 4, "FFF 11 22 333 DDDD", "000 11 22 111 2222", "2 suits; any run; dragons match middle number"},
    {"24", 23, 255, 4, "1111 FFFFFF 2222", "1111 000000 1111", "Any 1 suit; any 2 consecutive numbers"},
    {"25a", 24, 0, 4, "FF 1111 2222 3333", "00 1111 1111 1111", "Any 1 suit; any 3 consecutive numbers"},
    {"25b", 24, 1, 4, "FF 1111 2222 3333", "00 1111 2222 3333", "Any 3 suits; any 3 consecutive numbers"},
    {"26", 25, 255, 4, "1 22 333 1 22 333 44", "1 11 111 2 22 222 33", "Any 3 suits; any 4 consecutive numbers"},
    {"27a", 26, 0, 5, "11 333 55 777 9999", "11 111 11 111 1111", "Any 1 suit"},
    {"27b", 26, 1, 5, "11 333 55 777 9999", "11 111 22 222 3333", "Any 3 suits"},
    {"28a", 27, 0, 5, "111 333 3333 5555", "111 111 2222 2222", "Any 2 suits"},
    {"28b", 27, 1, 5, "555 777 7777 9999", "111 111 2222 2222", "Any 2 suits"},
    {"29a", 28, 0, 5, "NN 1111 33 5555 SS", "00 1111 11 1111 00", "Any 1 suit; North and South only"},
    {"29b", 28, 1, 5, "NN 5555 77 9999 SS", "00 1111 11 1111 00", "Any 1 suit; North and South only"},
    {"30", 29, 255, 5, "11 3579 1111 1111", "11 1111 2222 3333", "Any 3 suits; pair any odd number; kongs match pair"},
    {"31a", 30, 0, 5, "FFF 11 33 555 DDDD", "000 11 11 111 1111", "Any 1 suit with matching dragon"},
    {"31b", 30, 1, 5, "FFF 55 77 999 DDDD", "000 11 11 111 1111", "Any 1 suit with matching dragon"},
    {"32a", 31, 0, 5, "11 33 111 333 5555", "11 11 222 222 3333", "Any 3 suits"},
    {"32b", 31, 1, 5, "55 77 555 777 9999", "11 11 222 222 3333", "Any 3 suits"},
    {"33a", 32, 0, 5, "1111 33 55 77 9999", "1111 11 11 11 1111", "Any 1 suit"},
    {"33b", 32, 1, 5, "1111 33 55 77 9999", "1111 22 22 22 1111", "Any 2 suits"},
    {"34a", 33, 0, 5, "FF 11 33 55 111 111", "00 11 11 11 222 333", "Any 3 suits; these numbers only"},
    {"34b", 33, 1, 5, "FF 55 77 99 555 555", "00 11 11 11 222 333", "Any 3 suits; these numbers only"},
    {"35", 34, 255, 5, "FF 135 777 999 DDD", "00 111 111 111 222", "Any 1 suit with opposite dragon"},
    {"36a", 35, 0, 6, "NNNN EEE WWW SSSS", "0000 000 000 0000", "Winds only"},
    {"36b", 35, 1, 6, "NNN EEEE WWWW SSS", "000 0000 0000 000", "Winds only"},
    {"37", 36, 255, 6, "1234 DDD DDD DDDD", "1111 222 333 1111", "Any 4 consecutive numbers in any 1 suit; any 3 dragons (kong matches the run suit)"},
    {"38", 37, 255, 6, "NNN 1111 1111 SSS", "000 1111 2222 000", "Any like odd numbers in any 2 suits"},
    {"39", 38, 255, 6, "EEE 2222 2222 WWW", "000 1111 2222 000", "Any like even numbers in any 2 suits"},
    {"40", 39, 255, 6, "FFF NNNN FFF DDDD", "000 0000 000 0000", "Any wind; any dragon"},
    {"41", 40, 255, 6, "1 N 2 EE 3 WWW 4 SSSS", "1 0 1 00 1 000 1 0000", "Any 1 suit; these numbers only"},
    {"42a", 41, 0, 6, "FF NNNN SSSS DD DD", "00 0000 0000 00 00", "Any 2 dragons"},
    {"42b", 41, 1, 6, "FF EEEE WWWW DD DD", "00 0000 0000 00 00", "Any 2 dragons"},
    {"43", 42, 255, 6, "NN EEE 2026 WWW SS", "00 000 1011 000 00", "2026; any 1 suit"},
    {"44a", 43, 0, 7, "333 666 6666 9999", "111 111 2222 2222", "Any 2 suits"},
    {"44b", 43, 1, 7, "333 666 6666 9999", "111 111 2222 3333", "Any 3 suits"},
    {"45", 44, 255, 7, "33 66 333 666 9999", "11 11 222 222 3333", "Any 3 suits"},
    {"46a", 45, 0, 7, "FFF 33 666 99 DDDD", "000 11 111 11 1111", "One suit with matching Dragon"},
    {"46b", 45, 1, 7, "FFF 33 666 99 DDDD", "000 11 111 11 2222", "One suit with opposite Dragon"},
    {"47", 46, 255, 7, "33 66 666 999 NEWS", "11 11 222 222 0000", "Any 2 suits"},
    {"48", 47, 255, 7, "FF 3369 3333 3333", "00 1111 2222 3333", "Any 3 suits; pair 3, 6 or 9; kongs match pair"},
    {"49", 48, 255, 7, "FF 333 666 999 369", "00 111 111 111 222", "Any 2 suits"},
    {"50", 49, 255, 8, "NN EE WW SS 1D 1D 1D", "00 00 00 00 11 22 33", "Any 3 suits; any like number with matching dragon"},
    {"51", 50, 255, 8, "2 4 66 88 2 4 66 88 88", "1 1 11 11 2 2 22 22 33", "Any 3 suits; these numbers only"},
    {"52", 51, 255, 8, "FF 3369 3669 3699", "00 1111 2222 3333", "Any 3 suits"},
    {"53", 52, 255, 8, "11 22 33 44 55 66 77", "11 11 11 11 11 11 11", "Any 1 suit; any 7 consecutive numbers"},
    {"54", 53, 255, 8, "11 357 99 11 357 99", "11 111 11 22 222 22", "Any 2 suits"},
    {"55", 54, 255, 8, "FF 2026 2026 2026", "00 1011 2022 3033", "Any 3 suits"},
};

/* The card's sections (2026, 2468, ...), in card order. */
static const char *const g_categories[CARD_CATEGORY_COUNT] = {"2026", "2468", "Any Like Numbers", "Quints", "Consecutive Run", "13579", "Winds-Dragons", "369", "Singles and Pairs"};
static const unsigned char g_category_first[CARD_CATEGORY_COUNT] = {0, 4, 13, 16, 19, 32, 48, 58, 66};
static const unsigned char g_category_lines[CARD_CATEGORY_COUNT] = {4, 9, 3, 3, 13, 16, 10, 8, 6};

const CardCatalogEntry *card_catalog_get(int index) {
    if (index < 0 || index >= CARD_CATALOG_COUNT) return 0;
    return &g_card_entries[index];
}

int card_catalog_count(void) { return CARD_CATALOG_COUNT; }

const CardLine *card_line_get(int index) {
    if (index < 0 || index >= CARD_LINE_COUNT) return 0;
    return &g_card_lines[index];
}

int card_line_count(void) { return CARD_LINE_COUNT; }

int card_category_count(void) { return CARD_CATEGORY_COUNT; }
const char *card_category_name(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_categories[k] : ""; }
int card_category_first_line(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_category_first[k] : 0; }
int card_category_line_count(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_category_lines[k] : 0; }

/* The printed line for one card pattern (row, alternative); -1 if none. */
int card_line_find(int row, int alternative) {
    int i;
    for (i = 0; i < CARD_LINE_COUNT; ++i)
        if (g_card_lines[i].row == row &&
            (g_card_lines[i].alternative == 255 || g_card_lines[i].alternative == alternative)) return i;
    return -1;
}
