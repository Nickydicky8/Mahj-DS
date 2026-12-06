#ifndef AMERICAN_MAHJONGG_CARD_CATALOG_H
#define AMERICAN_MAHJONGG_CARD_CATALOG_H
#define CARD_CATALOG_COUNT 55
#define CARD_LINE_COUNT 72
#define CARD_CATEGORY_COUNT 9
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
    unsigned char alternative;  /* pattern option of an a/b line; 255 = all of the row */
    unsigned char category;     /* section of the card: card_category_name() */
    const char *notation;
    const char *colors;         /* as notation_colors */
    const char *rule;           /* printed rule, made specific for a/b lines */
} CardLine;
const CardLine *card_line_get(int index);
int card_line_count(void);
int card_line_find(int row, int alternative);
/* The card's sections in order (2026, 2468, Any Like Numbers, ...). */
int card_category_count(void);
const char *card_category_name(int category);
int card_category_first_line(int category);
int card_category_line_count(int category);
const CardCatalogEntry *card_catalog_get(int index);
int card_catalog_count(void);
#endif
