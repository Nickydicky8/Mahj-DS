#ifndef AMERICAN_MAHJONGG_CARD_CATALOG_H
#define AMERICAN_MAHJONGG_CARD_CATALOG_H
#define CARD_CATALOG_COUNT 55
#define CARD_LINE_COUNT 72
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
/* One printed line of the card (rows joined by -or- give two: "5a", "5b"). */
typedef struct {
    const char *label;          /* "5", "5a", "5b" */
    unsigned char row;          /* index into card_catalog_get() */
    const char *notation;
    const char *colors;         /* as notation_colors */
    const char *rule;           /* printed rule, made specific for a/b lines */
} CardLine;
const CardLine *card_line_get(int index);
int card_line_count(void);
const CardCatalogEntry *card_catalog_get(int index);
int card_catalog_count(void);
#endif
