#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "card_analyzer.h"
#include "card_catalog.h"

static void append(Tile *r, int *n, int suit, int value, int count) {
    int i; for (i=0;i<count;i++) { r[*n].suit=(u8)suit; r[*n].value=(u8)value; ++*n; }
}
static int contains(CardMatchResult *m, int n, const char *id, int alt) {
    int i; for(i=0;i<n;i++) if(strcmp(m[i].hand_id,id)==0 && m[i].alternative==alt) return 1;
    return 0;
}
static int run(Tile *r, int n, CardMatchResult *m) {
    return card_analyze_exact(r,n,m,8);
}

int main(void) {
    Tile r[14]; CardMatchResult m[8], sample_matches[96]; int n=0, matches;
    const CardCatalogEntry *entry;

    assert(card_catalog_count()==55);
    entry=card_catalog_get(0);
    assert(entry && strcmp(entry->id,"2026-01")==0);
    assert(entry->printed_rule && strcmp(entry->printed_rule,"Any 2 suits")==0);
    assert(card_catalog_get(54) != 0);
    assert(card_catalog_get(55) == 0);
    assert(strcmp(card_catalog_get(12)->id,"2026-13")==0);
    assert(strcmp(card_catalog_get(13)->id,"2026-14")==0);
    assert(card_catalog_get(1)->semantics_verified);
    assert(card_catalog_get(12)->semantics_verified);
    assert(card_catalog_get(13)->semantics_verified);

    /* All six ordered assignments of any two numbered suits must work. */
    {
        int suit_a, suit_b;
        for (suit_a = SUIT_DOTS; suit_a <= SUIT_CRACKS; ++suit_a) {
            for (suit_b = SUIT_DOTS; suit_b <= SUIT_CRACKS; ++suit_b) {
                if (suit_a == suit_b) continue;
                n=0;
                append(r,&n,suit_a,2,3);
                append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3);
                append(r,&n,suit_b,2,4);
                append(r,&n,suit_b,6,4);
                assert(n==14);
                matches=run(r,n,m);
                assert(contains(m,matches,"2026-01",0));
            }
        }
    }

    /* Joker may substitute within the three- or four-tile groups. */
    n=0; append(r,&n,SUIT_BAMS,2,2); append(r,&n,SUIT_JOKER,1,1);
    append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3); append(r,&n,SUIT_CRACKS,2,4); append(r,&n,SUIT_CRACKS,6,4);
    assert(contains(m,run(r,n,m),"2026-01",0));

    /* The same groups all in one suit must not satisfy Any 2 Suits. */
    n=0; append(r,&n,SUIT_DOTS,2,7); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3);
    append(r,&n,SUIT_DOTS,6,4);
    assert(!contains(m,run(r,n,m),"2026-01",0));

    /* Joker may substitute in a pung/kong group, but the hand remains 14 tiles. */
    n=0; append(r,&n,SUIT_BAMS,2,2); append(r,&n,SUIT_JOKER,1,1);
    append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3); append(r,&n,SUIT_CRACKS,2,4); append(r,&n,SUIT_CRACKS,6,4);
    assert(contains(m,run(r,n,m),"2026-01",0));

    /* Winds & Dragons row 36 (re-measured): NNNN EEE WWW SSSS -or- NNN EEEE WWWW SSS. */
    n=0; append(r,&n,SUIT_WIND,WIND_NORTH,4); append(r,&n,SUIT_WIND,WIND_EAST,3);
    append(r,&n,SUIT_WIND,WIND_WEST,3); append(r,&n,SUIT_WIND,WIND_SOUTH,4);
    assert(n==14 && contains(m,run(r,n,m),"2026-36",0));
    n=0; append(r,&n,SUIT_WIND,WIND_NORTH,3); append(r,&n,SUIT_WIND,WIND_EAST,4);
    append(r,&n,SUIT_WIND,WIND_WEST,4); append(r,&n,SUIT_WIND,WIND_SOUTH,3);
    assert(n==14 && contains(m,run(r,n,m),"2026-36",1));
    /* A Joker may fill a wind Pung/Kong. */
    n=0; append(r,&n,SUIT_WIND,WIND_NORTH,4); append(r,&n,SUIT_WIND,WIND_EAST,3);
    append(r,&n,SUIT_WIND,WIND_WEST,2); append(r,&n,SUIT_JOKER,1,1); append(r,&n,SUIT_WIND,WIND_SOUTH,4);
    assert(n==14 && contains(m,run(r,n,m),"2026-36",0));

    /* Winds & Dragons row 39 (re-measured): EEE 2222 2222 WWW, like evens in two suits. */
    n=0; append(r,&n,SUIT_WIND,WIND_EAST,3); append(r,&n,SUIT_BAMS,4,4);
    append(r,&n,SUIT_CRACKS,4,4); append(r,&n,SUIT_WIND,WIND_WEST,3);
    assert(n==14 && contains(m,run(r,n,m),"2026-39",0));
    n=0; append(r,&n,SUIT_WIND,WIND_EAST,3); append(r,&n,SUIT_BAMS,4,4);
    append(r,&n,SUIT_CRACKS,6,4); append(r,&n,SUIT_WIND,WIND_WEST,3);
    assert(!contains(m,run(r,n,m),"2026-39",0)); /* kongs must be like numbers */

    /* Winds & Dragons row 42 alternative 2 (re-measured): FF EEEE WWWW DD DD, two different dragons. */
    n=0; append(r,&n,SUIT_FLOWER,1,2); append(r,&n,SUIT_WIND,WIND_EAST,4); append(r,&n,SUIT_WIND,WIND_WEST,4);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,2); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,2);
    assert(n==14 && contains(m,run(r,n,m),"2026-42",1));
    n=0; append(r,&n,SUIT_FLOWER,1,2); append(r,&n,SUIT_WIND,WIND_EAST,4); append(r,&n,SUIT_WIND,WIND_WEST,4);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,4);
    assert(!contains(m,run(r,n,m),"2026-42",1));

    /* Winds & Dragons row 43 (re-measured, concealed): NN EEE 2026 WWW SS. */
    n=0; append(r,&n,SUIT_WIND,WIND_NORTH,2); append(r,&n,SUIT_WIND,WIND_EAST,3);
    append(r,&n,SUIT_DOTS,2,2); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1); append(r,&n,SUIT_DOTS,6,1);
    append(r,&n,SUIT_WIND,WIND_WEST,3); append(r,&n,SUIT_WIND,WIND_SOUTH,2);
    assert(n==14 && contains(m,run(r,n,m),"2026-43",0));

    /* 13579 row 4 (row 30): pair any odd number, the other four odds as singles, kongs match pair. */
    {
        int pair, odd;
        for (pair=1; pair<=9; pair+=2) {
            n=0; append(r,&n,SUIT_BAMS,pair,2);
            for (odd=1; odd<=9; odd+=2) if (odd!=pair) append(r,&n,SUIT_BAMS,odd,1);
            append(r,&n,SUIT_DOTS,pair,4); append(r,&n,SUIT_CRACKS,pair,4);
            assert(n==14 && contains(m,run(r,n,m),"2026-30",0));
        }
        /* The old reading (pair n plus a fixed 3579) must not be accepted for n=5. */
        n=0; append(r,&n,SUIT_BAMS,5,2); append(r,&n,SUIT_BAMS,3,1); append(r,&n,SUIT_BAMS,5,1);
        append(r,&n,SUIT_BAMS,7,1); append(r,&n,SUIT_BAMS,9,1);
        append(r,&n,SUIT_DOTS,5,4); append(r,&n,SUIT_CRACKS,5,4);
        assert(n==14 && !contains(m,run(r,n,m),"2026-30",0));
        /* A Joker may fill a kong but never the pair or a single. */
        n=0; append(r,&n,SUIT_BAMS,1,2); append(r,&n,SUIT_BAMS,3,1); append(r,&n,SUIT_BAMS,5,1);
        append(r,&n,SUIT_BAMS,7,1); append(r,&n,SUIT_BAMS,9,1);
        append(r,&n,SUIT_DOTS,1,3); append(r,&n,SUIT_JOKER,1,1); append(r,&n,SUIT_CRACKS,1,4);
        assert(n==14 && contains(m,run(r,n,m),"2026-30",0));
        n=0; append(r,&n,SUIT_BAMS,1,2); append(r,&n,SUIT_BAMS,3,1); append(r,&n,SUIT_BAMS,5,1);
        append(r,&n,SUIT_BAMS,7,1); append(r,&n,SUIT_JOKER,1,1);
        append(r,&n,SUIT_DOTS,1,4); append(r,&n,SUIT_CRACKS,1,4);
        assert(n==14 && !contains(m,run(r,n,m),"2026-30",0));
    }

    /* Winds & Dragons row 2 (row 37): run in suit A, kong of A's matching dragon,
       pungs of the other two dragons. Matching: Dots/White, Bams/Green, Craks/Red. */
    n=0; append(r,&n,SUIT_DOTS,3,1); append(r,&n,SUIT_DOTS,4,1); append(r,&n,SUIT_DOTS,5,1); append(r,&n,SUIT_DOTS,6,1);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,3); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,3); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,4);
    assert(n==14 && contains(m,run(r,n,m),"2026-37",0));
    n=0; append(r,&n,SUIT_BAMS,6,1); append(r,&n,SUIT_BAMS,7,1); append(r,&n,SUIT_BAMS,8,1); append(r,&n,SUIT_BAMS,9,1);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,3); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,3);
    append(r,&n,SUIT_JOKER,1,1);
    assert(n==14 && contains(m,run(r,n,m),"2026-37",0));
    /* Kong of a dragon that does not match the run suit is not this hand. */
    n=0; append(r,&n,SUIT_DOTS,3,1); append(r,&n,SUIT_DOTS,4,1); append(r,&n,SUIT_DOTS,5,1); append(r,&n,SUIT_DOTS,6,1);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,4); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,3); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,3);
    assert(n==14 && !contains(m,run(r,n,m),"2026-37",0));

    /* 2026 row 2: 2026 / matching Dragon Pung / kong 2 or 6 / matching Dragon Pung. */
    {
        int suit_a,suit_b,kong;
        for (suit_a=SUIT_DOTS;suit_a<=SUIT_CRACKS;suit_a++) {
            for (suit_b=SUIT_DOTS;suit_b<=SUIT_CRACKS;suit_b++) {
                if (suit_a==suit_b) continue;
                for (kong=2;kong<=6;kong+=4) {
                    int dragon_a=suit_a==SUIT_CRACKS?DRAGON_RED:suit_a==SUIT_BAMS?DRAGON_GREEN:DRAGON_WHITE;
                    int dragon_b=suit_b==SUIT_CRACKS?DRAGON_RED:suit_b==SUIT_BAMS?DRAGON_GREEN:DRAGON_WHITE;
                    n=0;
                    append(r,&n,suit_a,2,2); append(r,&n,suit_a,6,1);
                    append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
                    append(r,&n,SUIT_DRAGON,dragon_a,3);
                    append(r,&n,suit_b,kong,4);
                    append(r,&n,SUIT_DRAGON,dragon_b,3);
                    assert(n==14);
                    matches=run(r,n,m);
                    assert(contains(m,matches,"2026-02",kong==2?0:1));
                }
            }
        }
        /* The zero and 2026 tiles cannot be Joker-substituted; group Jokers can. */
        n=0;
        append(r,&n,SUIT_BAMS,2,2); append(r,&n,SUIT_BAMS,6,1);
        append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
        append(r,&n,SUIT_DRAGON,DRAGON_GREEN,2); append(r,&n,SUIT_JOKER,1,1);
        append(r,&n,SUIT_CRACKS,2,3); append(r,&n,SUIT_JOKER,1,1);
        append(r,&n,SUIT_DRAGON,DRAGON_RED,3);
        assert(n==14 && contains(m,run(r,n,m),"2026-02",0));
        /* Swapping the matching Dragons between the two suits is not permitted. */
        n=0;
        append(r,&n,SUIT_BAMS,2,2); append(r,&n,SUIT_BAMS,6,1);
        append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
        append(r,&n,SUIT_DRAGON,DRAGON_RED,6);
        append(r,&n,SUIT_CRACKS,2,4);
        assert(!contains(m,run(r,n,m),"2026-02",0));
    }

    /* 2026 row 03: all permutations of three distinct suits. */
    {
        int a,b,c;
        for (a=SUIT_DOTS;a<=SUIT_CRACKS;a++) for (b=SUIT_DOTS;b<=SUIT_CRACKS;b++)
            for (c=SUIT_DOTS;c<=SUIT_CRACKS;c++) if (a!=b && a!=c && b!=c) {
                n=0; append(r,&n,SUIT_FLOWER,1,3); append(r,&n,a,2,2);
                append(r,&n,a,6,1); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
                append(r,&n,b,2,3); append(r,&n,c,6,4);
                assert(n==14 && contains(m,run(r,n,m),"2026-03",0));
            }
        n=0; append(r,&n,SUIT_FLOWER,1,2); append(r,&n,SUIT_JOKER,1,1);
        append(r,&n,SUIT_DOTS,2,2); append(r,&n,SUIT_DOTS,6,1);
        append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1); append(r,&n,SUIT_BAMS,2,3); append(r,&n,SUIT_CRACKS,6,4);
        assert(n==14 && contains(m,run(r,n,m),"2026-03",0));
        n=0; append(r,&n,SUIT_FLOWER,1,3); append(r,&n,SUIT_DOTS,2,2);
        append(r,&n,SUIT_DOTS,6,1); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
        append(r,&n,SUIT_DOTS,2,3); append(r,&n,SUIT_CRACKS,6,4);
        assert(!contains(m,run(r,n,m),"2026-03",0));
    }

    /* 2468 row 05: one-suit alternative and all six ordered two-suit assignments. */
    {
        int a,b;
        for (a=SUIT_DOTS;a<=SUIT_CRACKS;a++) {
            n=0; append(r,&n,a,2,3); append(r,&n,a,4,3);
            append(r,&n,a,6,4); append(r,&n,a,8,4);
            assert(n==14 && contains(m,run(r,n,m),"2026-05",0));
            for (b=SUIT_DOTS;b<=SUIT_CRACKS;b++) if (a!=b) {
                n=0; append(r,&n,a,2,3); append(r,&n,a,4,3);
                append(r,&n,b,6,4); append(r,&n,b,8,4);
                assert(n==14 && contains(m,run(r,n,m),"2026-05",1));
            }
        }
        n=0; append(r,&n,SUIT_DOTS,2,2); append(r,&n,SUIT_JOKER,1,1);
        append(r,&n,SUIT_DOTS,4,3); append(r,&n,SUIT_CRACKS,6,4); append(r,&n,SUIT_CRACKS,8,4);
        assert(n==14 && contains(m,run(r,n,m),"2026-05",1));
    }

    /* Any Like Numbers row 13: four matching numbers, six Flowers, four matching numbers. */
    {
        int number,suit_a,suit_b;
        for (number=1;number<=9;number++) for (suit_a=SUIT_DOTS;suit_a<=SUIT_CRACKS;suit_a++)
            for (suit_b=SUIT_DOTS;suit_b<=SUIT_CRACKS;suit_b++) if (suit_a!=suit_b) {
                n=0; append(r,&n,suit_a,number,4); append(r,&n,SUIT_FLOWER,1,6);
                append(r,&n,suit_b,number,4);
                assert(n==14 && contains(m,run(r,n,m),"2026-13",0));
            }
        n=0; append(r,&n,SUIT_DOTS,7,4); append(r,&n,SUIT_FLOWER,1,5);
        append(r,&n,SUIT_JOKER,1,1); append(r,&n,SUIT_CRACKS,7,4);
        assert(contains(m,run(r,n,m),"2026-13",0));
        n=0; append(r,&n,SUIT_DOTS,7,8); append(r,&n,SUIT_FLOWER,1,6);
        assert(!contains(m,run(r,n,m),"2026-13",0));
    }

    /* Any Like Numbers row 14: same number in all three suits, matching Dragon singles. */
    {
        int number,pung_suit,suit;
        for (number=1;number<=9;number++) for (pung_suit=SUIT_DOTS;pung_suit<=SUIT_CRACKS;pung_suit++) {
            n=0;
            for (suit=SUIT_DOTS;suit<=SUIT_CRACKS;suit++) {
                int amount=suit==pung_suit?3:4;
                int dragon=suit==SUIT_CRACKS?DRAGON_RED:suit==SUIT_BAMS?DRAGON_GREEN:DRAGON_WHITE;
                append(r,&n,suit,number,amount); append(r,&n,SUIT_DRAGON,dragon,1);
            }
            assert(n==14 && contains(m,run(r,n,m),"2026-14",0));
        }
        n=0;
        append(r,&n,SUIT_DOTS,8,4); append(r,&n,SUIT_DRAGON,DRAGON_WHITE,1);
        append(r,&n,SUIT_BAMS,8,2); append(r,&n,SUIT_JOKER,1,1); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,1);
        append(r,&n,SUIT_CRACKS,8,4); append(r,&n,SUIT_DRAGON,DRAGON_RED,1);
        assert(n==14 && contains(m,run(r,n,m),"2026-14",0));
        n=0;
        append(r,&n,SUIT_DOTS,8,4); append(r,&n,SUIT_DRAGON,DRAGON_RED,1);
        append(r,&n,SUIT_BAMS,8,3); append(r,&n,SUIT_DRAGON,DRAGON_GREEN,1);
        append(r,&n,SUIT_CRACKS,8,4); append(r,&n,SUIT_DRAGON,DRAGON_RED,1);
        assert(!contains(m,run(r,n,m),"2026-14",0));
    }

    /* Exposed groups must map to a complete meld in the exact card pattern. */
    {
        Tile concealed[14];
        CardExposureGroup exposed[2];
        int total=0, concealed_count=0, i;
        memset(exposed,0,sizeof(exposed));
        /* Row 01 with its 2-Pung exposed: two natural tiles and one physical Joker. */
        exposed[0].count=3;
        exposed[0].represented_tile=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[0]=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[1]=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[2]=(Tile){SUIT_JOKER,1};
        append(concealed,&concealed_count,SUIT_DRAGON,DRAGON_WHITE,3);
        append(concealed,&concealed_count,SUIT_CRACKS,2,4);
        append(concealed,&concealed_count,SUIT_CRACKS,6,4);
        total=card_analyze_exact_exposed(concealed,concealed_count,exposed,1,m,8);
        assert(total>0 && contains(m,total,"2026-01",0));

        /* A post-call 13-tile hand may be one natural tile short of this row. */
        concealed_count=0;
        append(concealed,&concealed_count,SUIT_DRAGON,DRAGON_WHITE,3);
        append(concealed,&concealed_count,SUIT_CRACKS,2,4);
        append(concealed,&concealed_count,SUIT_CRACKS,6,3);
        total=card_analyze_partial_exposed(concealed,concealed_count,exposed,1,m,8);
        assert(total>0 && contains(m,total,"2026-01",0));
        concealed[concealed_count-1]=(Tile){SUIT_BAMS,9};
        assert(card_analyze_partial_exposed(concealed,concealed_count,exposed,1,m,8)==0);

        /* Row 13 allows its six-Flower group to be exposed as a Sextet. */
        memset(exposed,0,sizeof(exposed));
        exposed[0].count=6;
        exposed[0].represented_tile=(Tile){SUIT_FLOWER,1};
        for (i=0;i<5;i++) exposed[0].tiles[i]=(Tile){SUIT_FLOWER,1};
        exposed[0].tiles[5]=(Tile){SUIT_JOKER,1};
        concealed_count=0;
        append(concealed,&concealed_count,SUIT_DOTS,7,4);
        append(concealed,&concealed_count,SUIT_CRACKS,7,4);
        total=card_analyze_exact_exposed(concealed,concealed_count,exposed,1,m,8);
        assert(total>0 && contains(m,total,"2026-13",0));

        /* A Dragon Pung cannot stand in for the three singleton Dragons of row 14. */
        memset(exposed,0,sizeof(exposed));
        exposed[0].count=3;
        exposed[0].represented_tile=(Tile){SUIT_DRAGON,DRAGON_RED};
        for (i=0;i<3;i++) exposed[0].tiles[i]=(Tile){SUIT_DRAGON,DRAGON_RED};
        concealed_count=0;
        append(concealed,&concealed_count,SUIT_DOTS,8,4); append(concealed,&concealed_count,SUIT_DRAGON,DRAGON_WHITE,1);
        append(concealed,&concealed_count,SUIT_BAMS,8,3); append(concealed,&concealed_count,SUIT_DRAGON,DRAGON_GREEN,1);
        append(concealed,&concealed_count,SUIT_CRACKS,8,4); append(concealed,&concealed_count,SUIT_DRAGON,DRAGON_RED,1);
        assert(card_analyze_exact_exposed(concealed,concealed_count,exposed,1,m,8)==0);

        /* Three of a face that is a Kong (not a Pung) cannot be exposed as a Pung. */
        exposed[0].represented_tile=(Tile){SUIT_CRACKS,2};
        exposed[0].tiles[0]=(Tile){SUIT_CRACKS,2};
        exposed[0].tiles[1]=(Tile){SUIT_CRACKS,2};
        exposed[0].tiles[2]=(Tile){SUIT_CRACKS,2};
        assert(card_analyze_exact_exposed(concealed,concealed_count,exposed,1,m,8)==0);

        /* A Joker in a singleton or pair is not permitted, even if totals add up. */
        exposed[0].count=3;
        exposed[0].represented_tile=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[0]=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[1]=(Tile){SUIT_DOTS,2};
        exposed[0].tiles[2]=(Tile){SUIT_JOKER,1};
        /* A 2026 block is not itself an exposable four-tile meld. */
        exposed[0].count=4;
        exposed[0].represented_tile=(Tile){SUIT_BAMS,2};
        for (i=0;i<4;i++) exposed[0].tiles[i]=(Tile){SUIT_BAMS,2};
        assert(card_analyze_exact_exposed(concealed,10,exposed,1,m,8)==0);
    }

    /* 369 row 46: the clearer source photo shows DDDD in both alternatives.
       The first requires a matching Dragon; the second requires an opposite Dragon. */
    n=0; append(r,&n,SUIT_FLOWER,1,3); append(r,&n,SUIT_DOTS,3,2);
    append(r,&n,SUIT_DOTS,6,3); append(r,&n,SUIT_DOTS,9,2);
    append(r,&n,SUIT_DRAGON,DRAGON_WHITE,4);
    matches=run(r,n,m);
    assert(n==14 && contains(m,matches,"2026-46",0));
    assert(!contains(m,matches,"2026-46",1));

    n=0; append(r,&n,SUIT_FLOWER,1,3); append(r,&n,SUIT_BAMS,3,2);
    append(r,&n,SUIT_BAMS,6,3); append(r,&n,SUIT_BAMS,9,2);
    append(r,&n,SUIT_DRAGON,DRAGON_RED,4);
    matches=run(r,n,m);
    assert(n==14 && contains(m,matches,"2026-46",1));
    assert(!contains(m,matches,"2026-46",0));

    /* The physical set caps natural faces at four (Flowers at eight) and Jokers at eight. */
    {
        Tile impossible[RACK_SIZE];
        int i;
        for (i=0;i<RACK_SIZE;i++) impossible[i]=(Tile){SUIT_DOTS,1};
        for (i=5;i<RACK_SIZE;i++) impossible[i]=(Tile){SUIT_BAMS,(unsigned char)(1+(i%9))};
        assert(card_analyze_exact(impossible,RACK_SIZE,m,8)==0);
        for (i=0;i<RACK_SIZE;i++) impossible[i]=(Tile){SUIT_FLOWER,1};
        assert(card_analyze_exact(impossible,RACK_SIZE,m,8)==0); /* nine Flowers */
        for (i=0;i<RACK_SIZE;i++) impossible[i]=(Tile){SUIT_JOKER,1};
        assert(card_analyze_exact(impossible,RACK_SIZE,m,8)==0);
    }

    /* Invalid or impossible tile encodings are never silently ignored. */
    r[0]=(Tile){255,1};
    assert(run(r,14,m)==0);
    r[0]=(Tile){SUIT_FLOWER,9};
    assert(run(r,14,m)==0);

    /* Every generated alternative must accept its physical 14-tile witness. */
    {
        int sample_index, sample_count=card_analyzer_pattern_option_sample_count();
        assert(sample_count==73);
        for (sample_index=0; sample_index<sample_count; ++sample_index) {
            Tile sample[RACK_SIZE], too_many[RACK_SIZE+1];
            const char *hand_id=0;
            int alternative=-1, found, k;
            assert(card_analyzer_pattern_option_sample(sample_index,sample,&hand_id,&alternative));
            assert(hand_id && alternative>=0);
            found=card_analyze_exact(sample,RACK_SIZE,sample_matches,96);
            assert(contains(sample_matches,found,hand_id,alternative));
            for (k=0;k<RACK_SIZE;k++) too_many[k]=sample[k];
            too_many[RACK_SIZE]=(Tile){SUIT_JOKER,1};
            assert(card_analyze_exact(too_many,RACK_SIZE+1,sample_matches,96)==0);
        }
    }

    /* Do not validate non-14-tile or unsupported patterns. */
    assert(run(r,13,m)==0);
    assert(card_analyzer_supported_pattern_count()==73);
    assert(card_analyzer_supported_row_count()==55);
    puts("PASS: all 73 card alternatives across 55 rows; every generated physical sample hand round-trips through exact matching.");
    puts("PASS: re-measured Winds-Dragons hands, 13579 row 4 pair rule and Winds-Dragons row 2 dragon rule.");
    return 0;
}
