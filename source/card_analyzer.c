#include "card_analyzer.h"
#include <string.h>
#include "card_patterns.h"

static int same_face(Tile a, Tile b) {
    return a.suit == b.suit && a.value == b.value;
}

static int valid_natural_tile(Tile t) {
    if (t.suit <= SUIT_CRACKS) return t.value >= 1 && t.value <= 9;
    if (t.suit == SUIT_WIND) return t.value >= WIND_EAST && t.value <= WIND_NORTH;
    if (t.suit == SUIT_DRAGON) return t.value >= DRAGON_RED && t.value <= DRAGON_WHITE;
    if (t.suit == SUIT_FLOWER) return t.value == 1;
    return 0;
}

static int count_tiles(const Tile *rack, int count, int counts[7][10], int *jokers) {
    int i;
    memset(counts, 0, sizeof(int) * 70);
    *jokers = 0;
    if (count < 0 || count > RACK_SIZE || (count > 0 && !rack)) return 0;
    for (i = 0; i < count; ++i) {
        Tile t = rack[i];
        if (t.suit == SUIT_JOKER) {
            if (t.value != 1 || ++(*jokers) > 8) return 0;
        } else {
            int physical_limit;
            if (!valid_natural_tile(t)) return 0;
            physical_limit = t.suit == SUIT_FLOWER ? 8 : 4;
            if (++counts[t.suit][t.value] > physical_limit) return 0;
        }
    }
    return 1;
}

static int pattern_total(const PatternGroup *groups, int group_count) {
    int i, total = 0;
    for (i = 0; i < group_count; ++i) total += groups[i].count;
    return total;
}

/*
 * Each exposure must consume one complete meld group from this exact card
 * alternative. Physical Jokers remain Jokers in the exposure and can only
 * occupy the Joker slots encoded for that group.
 */
static int match_pattern(const int counts[7][10], int jokers, int rack_count,
                         const CardPattern *pattern,
                         const CardExposureGroup *exposures, int exposure_count,
                         int partial) {
    unsigned char consumed[14] = {0};
    int i, j, s, v, missing = 0, required = 0;
    int exposed_tiles = 0, partial_joker_capacity = 0;
    int physical_jokers = jokers;
    int physical_counts[7][10];
    int need[7][10] = {{0}}, joker_slots[7][10] = {{0}};
    memcpy(physical_counts, counts, sizeof(physical_counts));
    const PatternGroup *groups = pattern->groups;
    const int group_count = pattern->group_count;

    if (!pattern || group_count == 0 || group_count > 14 || exposure_count < 0 ||
        exposure_count > 8 || (exposure_count > 0 && !exposures)) return 0;
    if (pattern_total(groups, group_count) != RACK_SIZE) return 0;

    for (i = 0; i < exposure_count; ++i) {
        const CardExposureGroup *e = &exposures[i];
        int natural_count = 0, joker_count = 0, match = -1;
        if (e->count < 3 || e->count > 6 || !valid_natural_tile(e->represented_tile)) return 0;
        for (j = 0; j < e->count; ++j) {
            Tile t = e->tiles[j];
            if (t.suit == SUIT_JOKER) {
                if (t.value != 1 || ++physical_jokers > 8) return 0;
                ++joker_count;
            } else {
                int physical_limit;
                if (!valid_natural_tile(t) || !same_face(t, e->represented_tile)) return 0;
                physical_limit = t.suit == SUIT_FLOWER ? 8 : 4;
                if (++physical_counts[t.suit][t.value] > physical_limit) return 0;
                ++natural_count;
            }
        }
        if (natural_count == 0) return 0;
        for (j = 0; j < group_count; ++j) {
            if (!consumed[j] && groups[j].count == e->count &&
                same_face(groups[j].face, e->represented_tile) &&
                joker_count <= groups[j].joker_slots) {
                match = j;
                break;
            }
        }
        if (match < 0) return 0;
        consumed[match] = 1;
        exposed_tiles += e->count;
    }

    if ((!partial && rack_count + exposed_tiles != RACK_SIZE) ||
        (partial && rack_count + exposed_tiles != RACK_SIZE - 1)) return 0;

    for (i = 0; i < group_count; ++i) {
        if (consumed[i]) continue;
        s = groups[i].face.suit;
        v = groups[i].face.value;
        if (s > SUIT_FLOWER || v > 9) return 0;
        need[s][v] += groups[i].count;
        joker_slots[s][v] += groups[i].joker_slots;
        required += groups[i].count;
    }
    if ((!partial && required != rack_count) ||
        (partial && required != rack_count + 1)) return 0;

    for (s = 0; s < 7; ++s) {
        for (v = 0; v < 10; ++v) {
            int absent, joker_capacity;
            if (counts[s][v] > need[s][v]) return 0;
            absent = need[s][v] - counts[s][v];
            if (!partial && absent > joker_slots[s][v]) return 0;
            joker_capacity = absent < joker_slots[s][v] ? absent : joker_slots[s][v];
            if (partial) partial_joker_capacity += joker_capacity;
            missing += absent;
        }
    }
    if (partial) return jokers <= partial_joker_capacity;
    return missing == jokers;
}

static int add_result(CardMatchResult *out, int capacity, int found,
                      const CardRowInfo *row, int alternative) {
    if (found >= capacity) return found;
    out[found].hand_id = row->id;
    out[found].category = row->category;
    out[found].notation = row->notation;
    out[found].points = row->points;
    out[found].concealed = row->concealed;
    out[found].alternative = (unsigned char)alternative;
    return found + 1;
}

static int analyze_patterns(const Tile *rack, int rack_count,
                            const CardExposureGroup *exposures, int exposure_count,
                            CardMatchResult *out, int capacity, int partial) {
    int counts[7][10], jokers, found = 0, i;
    unsigned char matched[55][8] = {{0}};
    if (!out || capacity <= 0 || !count_tiles(rack, rack_count, counts, &jokers)) return 0;
    if (exposure_count < 0 || exposure_count > 8) return 0;

    for (i = 0; i < CARD_PATTERN_CANDIDATE_COUNT; ++i) {
        const CardPattern *p = &card_patterns[i];
        const CardRowInfo *row;
        if (p->row_index >= 55 || p->alternative >= 8) continue;
        if (matched[p->row_index][p->alternative]) continue;
        row = &card_rows[p->row_index];
        if (row->concealed && exposure_count > 0) continue;
        if (match_pattern(counts, jokers, rack_count, p, exposures, exposure_count, partial)) {
            matched[p->row_index][p->alternative] = 1;
            found = add_result(out, capacity, found, row, p->alternative);
        }
    }
    return found;
}

int card_analyze_exact(const Tile *rack, int rack_count, CardMatchResult *out, int capacity) {
    return card_analyze_exact_exposed(rack, rack_count, 0, 0, out, capacity);
}

int card_analyze_exact_exposed(const Tile *rack, int rack_count,
                               const CardExposureGroup *exposures, int exposure_count,
                               CardMatchResult *out, int capacity) {
    if (rack_count < 0 || rack_count > RACK_SIZE) return 0;
    return analyze_patterns(rack, rack_count, exposures, exposure_count, out, capacity, 0);
}

int card_analyze_partial_exposed(const Tile *rack, int rack_count,
                                 const CardExposureGroup *exposures, int exposure_count,
                                 CardMatchResult *out, int capacity) {
    if (rack_count < 0 || rack_count > RACK_SIZE - 1) return 0;
    return analyze_patterns(rack, rack_count, exposures, exposure_count, out, capacity, 1);
}

/* Can each exposure take one complete group of this pattern? Returns the
   number of rack tiles the remaining groups could use, or -1. */
static int fit_pattern(const int counts[7][10], int jokers, const CardPattern *pattern,
                       const CardExposureGroup *exposures, int exposure_count) {
    unsigned char consumed[14] = {0};
    int need[7][10] = {{0}}, slots[7][10] = {{0}};
    int i, j, s, v, used = 0, joker_room = 0;
    const PatternGroup *groups = pattern->groups;
    for (i = 0; i < exposure_count; ++i) {
        const CardExposureGroup *e = &exposures[i];
        int joker_count = 0, natural_count = 0, match = -1;
        if (e->count < 3 || e->count > 6 || !valid_natural_tile(e->represented_tile)) return -1;
        for (j = 0; j < e->count; ++j) {
            if (e->tiles[j].suit == SUIT_JOKER) ++joker_count;
            else if (same_face(e->tiles[j], e->represented_tile)) ++natural_count;
            else return -1;
        }
        if (natural_count == 0) return -1;
        for (j = 0; j < pattern->group_count; ++j)
            if (!consumed[j] && groups[j].count == e->count &&
                same_face(groups[j].face, e->represented_tile) && joker_count <= groups[j].joker_slots) {
                match = j;
                break;
            }
        if (match < 0) return -1;
        consumed[match] = 1;
    }
    for (i = 0; i < pattern->group_count; ++i) {
        if (consumed[i]) continue;
        s = groups[i].face.suit; v = groups[i].face.value;
        if (s > SUIT_FLOWER || v > 9) return -1;
        need[s][v] += groups[i].count;
        slots[s][v] += groups[i].joker_slots;
    }
    for (s = 0; s < 7; ++s)
        for (v = 0; v < 10; ++v) {
            int have = counts[s][v] < need[s][v] ? counts[s][v] : need[s][v];
            int absent = need[s][v] - have;
            used += have;
            joker_room += absent < slots[s][v] ? absent : slots[s][v];
        }
    return used + (jokers < joker_room ? jokers : joker_room);
}

int card_lines_for_exposures(const Tile *rack, int rack_count,
                             const CardExposureGroup *exposures, int exposure_count,
                             CardFit *out, int capacity) {
    int counts[7][10], jokers, found = 0, i, j;
    signed char best[55][8];
    if (!out || capacity <= 0 || exposure_count < 0 || exposure_count > 8 ||
        (exposure_count > 0 && !exposures) || !count_tiles(rack, rack_count, counts, &jokers)) return 0;
    memset(best, -1, sizeof best);
    for (i = 0; i < CARD_PATTERN_CANDIDATE_COUNT; ++i) {
        const CardPattern *p = &card_patterns[i];
        int score;
        if (p->row_index >= 55 || p->alternative >= 8 || card_rows[p->row_index].concealed) continue;
        score = fit_pattern(counts, jokers, p, exposures, exposure_count);
        if (score > best[p->row_index][p->alternative]) best[p->row_index][p->alternative] = (signed char)score;
    }
    for (i = 0; i < 55; ++i)
        for (j = 0; j < 8; ++j) {
            int k;
            if (best[i][j] < 0) continue;
            /* insert sorted by score (best first), keeping card order on ties */
            k = found < capacity ? found : capacity - 1;
            if (found >= capacity && best[i][j] <= out[capacity - 1].score) continue;
            while (k > 0 && out[k - 1].score < best[i][j]) { out[k] = out[k - 1]; --k; }
            out[k].row_index = (unsigned char)i;
            out[k].alternative = (unsigned char)j;
            out[k].score = (unsigned char)best[i][j];
            if (found < capacity) ++found;
        }
    return found;
}

int card_analyzer_supported_pattern_count(void) {
    return CARD_PATTERN_ENABLED_OPTION_COUNT;
}

int card_analyzer_supported_row_count(void) {
    return CARD_PATTERN_ENABLED_ROW_COUNT;
}

int card_analyzer_pattern_option_sample_count(void) {
    return CARD_PATTERN_OPTION_SAMPLE_COUNT;
}

int card_analyzer_pattern_option_sample(int index, Tile out[RACK_SIZE],
                                        const char **hand_id, int *alternative) {
    int i;
    if (index < 0 || index >= CARD_PATTERN_OPTION_SAMPLE_COUNT || !out || !hand_id || !alternative) return 0;
    for (i = 0; i < RACK_SIZE; ++i) out[i] = card_pattern_samples[index].tiles[i];
    if (card_pattern_samples[index].row_index >= 55) return 0;
    *hand_id = card_rows[card_pattern_samples[index].row_index].id;
    *alternative = card_pattern_samples[index].alternative;
    return 1;
}
