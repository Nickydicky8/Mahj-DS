#ifndef AMERICAN_MAHJONGG_CARD_ANALYZER_H
#define AMERICAN_MAHJONGG_CARD_ANALYZER_H
#include "tiles.h"

typedef struct {
    Tile tiles[6];
    Tile represented_tile;
    unsigned char count;
} CardExposureGroup;

typedef struct {
    const char *hand_id;
    const char *category;
    const char *notation;
    unsigned char points;
    unsigned char concealed;
    unsigned char alternative;
} CardMatchResult;

/* Analyze a completely concealed 14-tile rack. */
int card_analyze_exact(const Tile *rack, int rack_count, CardMatchResult *out, int capacity);

/*
 * Analyze a complete 14-tile hand split between the concealed rack and exposed
 * melds. Each exposed group must exactly match one meld-sized group in the
 * selected card pattern. Physical Jokers remain Jokers; represented_tile is
 * used only to validate their committed group identity.
 */
int card_analyze_exact_exposed(const Tile *rack, int rack_count,
                               const CardExposureGroup *exposures, int exposure_count,
                               CardMatchResult *out, int capacity);
/* Returns supported patterns whose remaining groups can accept this 13-tile partial hand. */
int card_analyze_partial_exposed(const Tile *rack, int rack_count,
                                 const CardExposureGroup *exposures, int exposure_count,
                                 CardMatchResult *out, int capacity);
/* Calling a discard: card lines that can still be made with these exposed
   groups (open X hands only - a concealed C hand can't call except for Mah
   Jongg), whatever else the rack holds. `score` is how many of the rack
   tiles (Jokers where the line allows them) the line could use. Results are
   one per printed row option, best score first. */
typedef struct {
    unsigned char row_index;
    unsigned char alternative;
    unsigned char score;
} CardFit;
int card_lines_for_exposures(const Tile *rack, int rack_count,
                             const CardExposureGroup *exposures, int exposure_count,
                             CardFit *out, int capacity);
int card_analyzer_supported_pattern_count(void);
int card_analyzer_supported_row_count(void);
int card_analyzer_pattern_option_sample_count(void);
int card_analyzer_pattern_option_sample(int index, Tile out[RACK_SIZE],
                                        const char **hand_id, int *alternative);
#endif
