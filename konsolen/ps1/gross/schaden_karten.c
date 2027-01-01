/* Wertetabellen der Schadenskarten, je 100 Euro. Kaesten in Kernzellen, passend zu level/schaden.txt. Reihenfolge zaehlt: Der erste passende Kasten gilt.
   Spalten: Art, nur dieser Stoff, x, y, z, je Block, einmal bei 70 % (Auto, Gastank: sofort), Wasserschaden, Name */
#include "schaden.h"
static const ShDing MARKT[] = {
    {SH_GAS,  0,        8, 8,  0, 1,  4, 5,   0,  400,   0, SN_GASTANK},
    {SH_ZIEL, 0,       10, 13, 0, 11, 3, 6,   1,    0,   0, SN_TURM},
    {SH_BAU,  ST_GLAS,  0, 8,  0, 6,  1, 8,  40,    0, 300, SN_SCHAUFENSTER},
    {SH_BAU,  0,        0, 8,  0, 6,  1, 8,  12, 2000,   0, SN_KAUFHAUS},
    {SH_TANK, 0,       17, 22, 4, 9,  2, 7,  10, 1200,   0, SN_WASSERTANK},
    {SH_BAU,  0,       17, 22, 0, 3,  2, 7,  10,  500,   0, SN_WASSERTURM},
    {SH_ROT,  0,       15, 15, 0, 1,  4, 5,   0,  250,   0, SN_TANKWAGEN},
    {SH_AUTO, 0,       11, 12, 0, 0,  0, 0,   0, 3000,   0, SN_SPORTWAGEN},
    {SH_BAU,  0,       10, 13, 0, 2,  9, 11, 20, 2500,   0, SN_PAVILLON},
    {SH_AUTO, 0,       23, 23, 0, 0,  5, 5,   0,   60,   0, SN_BAUWAGEN}};
static const ShDing HAFEN[] = {
    {SH_ROT,  0,       14, 15, 0, 1,  1, 2,   0,  500,   0, SN_TANK},
    {SH_ROT,  0,       14, 15, 0, 1,  4, 5,   0,  500,   0, SN_TANK},
    {SH_ROT,  0,       14, 15, 0, 1,  8, 9,   0,  500,   0, SN_TANK},
    {SH_ROT,  0,       16, 16, 0, 0,  4, 5,   0,  250,   0, SN_STAPLER},
    {SH_BAU,  0,        0, 7,  0, 6,  2, 8,  10, 2000,   0, SN_LAGERHAUS},
    {SH_ZIEL, 0,        9, 12, 0, 10, 3, 6,   1,    0,   0, SN_KRAN},
    {SH_BAU,  0,        5, 16, 11, 11, 4, 5,  1,    0,   0, SN_AUSLEGER},
    {SH_BAU,  0,       18, 20, 0, 10, 4, 6,  15, 3000,   0, SN_LEUCHTTURM},
    {SH_AUTO, 0,       10, 11, 0, 0,  0, 0,   0, 3000,   0, SN_SPORTWAGEN},
    {SH_BAU,  0,        9, 12, 0, 3,  9, 11, 15, 2500,   0, SN_HAFENAMT}};
const ShKarte SH_KARTE[SH_KARTEN] = {{MARKT, sizeof MARKT / sizeof *MARKT, 3, {3000, 8000, 14000}}, {HAFEN, sizeof HAFEN / sizeof *HAFEN, 3, {3000, 9000, 15000}}};
