#ifndef AMERICAN_MAHJONGG_CARD_CATALOG_H
#define AMERICAN_MAHJONGG_CARD_CATALOG_H
#define CARD_CATALOG_COUNT 55
typedef struct {
    const char *id;
    const char *category;
    const char *notation;
    const char *alternative;
    const char *printed_rule;
    /* One code per notation character: '1' '2' '3' = the three printed suit
       colours (same colour = same suit), '0' = no suit, ' ' = space. */
    const char *notation_colors;
    const char *alternative_colors;   /* NULL when the alternative is prose */
    unsigned char points;
    unsigned char concealed;
    unsigned char semantics_verified;
} CardCatalogEntry;
const CardCatalogEntry *card_catalog_get(int index);
int card_catalog_count(void);
#endif
