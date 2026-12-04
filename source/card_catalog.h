#ifndef AMERICAN_MAHJONGG_CARD_CATALOG_H
#define AMERICAN_MAHJONGG_CARD_CATALOG_H
#define CARD_CATALOG_COUNT 55
typedef struct {
    const char *id;
    const char *category;
    const char *notation;
    const char *alternative;
    const char *printed_rule;
    unsigned char points;
    unsigned char concealed;
    unsigned char semantics_verified;
} CardCatalogEntry;
const CardCatalogEntry *card_catalog_get(int index);
int card_catalog_count(void);
#endif
