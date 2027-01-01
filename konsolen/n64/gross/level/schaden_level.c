/* Erzeugt von werkzeuge/karten.mjs aus level/schaden_karten.txt. Nicht von Hand aendern. */
#include "schaden.h"

/* ---- Marktplatz: 999 Bloecke ---- */
static const LvKasten bau0[] = {{129,2,5,0,13,9,12}, {3,2,5,12,13,9,12}, {3,2,5,0,4,9,12}, {2,2,5,14,14,9,12}, {1,7,7,0,2,7,14}, {1,10,10,0,2,7,7}, {1,13,13,0,2,7,7},
  {1,10,10,0,2,14,14}, {1,13,13,0,2,14,14}, {1,15,15,0,2,7,14}, {4,8,9,0,2,7,7}, {4,11,12,0,2,7,7}, {4,14,14,0,2,7,7}, {4,8,9,0,2,14,14},
  {4,11,12,0,2,14,14}, {4,14,14,0,2,14,14}, {4,15,15,0,2,9,12}, {2,7,15,3,3,7,14}, {129,7,15,4,6,7,14}, {4,8,9,5,6,7,7}, {4,11,12,5,6,7,7},
  {4,8,9,5,6,14,14}, {4,11,12,5,6,14,14}, {2,7,15,7,7,7,14}, {2,7,15,8,8,8,13}, {2,15,15,0,1,10,11}, {1,17,17,0,5,8,9}, {1,22,22,0,5,8,9},
  {1,17,17,0,5,12,13}, {1,22,22,0,5,12,13}, {3,17,22,6,6,8,13}, {2,17,22,7,9,8,13}, {1,19,20,7,8,10,11}, {2,18,21,10,10,9,12},
  {2,19,20,11,11,10,11}, {1,1,1,0,2,14,20}, {1,4,4,0,2,14,14}, {1,6,6,0,2,14,20}, {1,4,4,0,2,20,20}, {4,2,3,0,2,14,14}, {4,5,5,0,2,14,14},
  {4,2,3,0,2,20,20}, {2,1,6,3,3,14,20}, {129,1,6,4,5,14,20}, {2,1,6,6,6,14,20}, {2,16,16,0,1,8,9}, {2,11,12,0,0,4,4}};
static const ShDing ding0[] = {
  {SH_GAS, 0, 15, 15, 0, 1, 10, 11, 0, 400, 0, SN_GASTANK},
  {SH_ZIEL, 0, 2, 5, 0, 14, 9, 12, 1, 0, 0, SN_TURM},
  {SH_BAU, 4, 7, 15, 0, 6, 7, 14, 40, 0, 300, SN_SCHAUFENSTER},
  {SH_BAU, 0, 7, 15, 0, 8, 7, 14, 12, 2000, 0, SN_KAUFHAUS},
  {SH_TANK, 0, 17, 22, 6, 11, 8, 13, 10, 1200, 0, SN_WASSERTANK},
  {SH_BAU, 0, 17, 22, 0, 5, 8, 13, 10, 500, 0, SN_WASSERTURM},
  {SH_ROT, 0, 16, 16, 0, 1, 8, 9, 0, 250, 0, SN_TANKWAGEN},
  {SH_AUTO, 0, 11, 12, 0, 0, 4, 4, 0, 3000, 0, SN_SPORTWAGEN},
  {SH_BAU, 4, 1, 6, 0, 2, 14, 20, 15, 0, 0, SN_FENSTER},
  {SH_BAU, 0, 1, 6, 0, 6, 14, 20, 8, 1500, 0, SN_WOHNHAUS},
};
static const LvSchritt p0A[] = {{LV_LADUNG, 5, 1, 9, 0, 1}, {LV_LADUNG, 5, 1, 12, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0B[] = {{LV_LADUNG, 5, 1, 9, 0, 1}, {LV_LADUNG, 5, 1, 12, 0, 1}, {LV_LADUNG, 5, 8, 10, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0C[] = {{LV_LADUNG, 5, 2, 9, 0, 1}, {LV_LADUNG, 5, 2, 12, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0D[] = {{LV_LADUNG, 5, 1, 9, 0, 1}, {LV_LADUNG, 5, 1, 12, 0, 1}, {LV_LADUNG, 5, 1, 10, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0X[] = {{LV_LADUNG, 2, 1, 9, 0, 1}, {LV_LADUNG, 2, 1, 12, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0Y[] = {{LV_LADUNG, 3, 1, 9, 0, 1}, {LV_LADUNG, 4, 1, 12, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0E[] = {{LV_LADUNG, 5, 1, 9, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0W[] = {{LV_LADUNG, 5, 5, 12, 0, 1}, {LV_LADUNG, 5, 5, 9, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p0Z[] = {{LV_LADUNG, 2, 1, 9, 0, 1}, {LV_LADUNG, 5, 1, 9, 0, 1}, {LV_ZUENDEN}};
static const LvWeg weg0[] = {{'A', 3, p0A}, {'B', 4, p0B}, {'C', 3, p0C}, {'D', 4, p0D}, {'X', 3, p0X}, {'Y', 3, p0Y}, {'E', 2, p0E}, {'W', 3, p0W}, {'Z', 3, p0Z}};

/* ---- Hafen: 758 Bloecke ---- */
static const LvKasten bau1[] = {{129,2,5,0,13,10,13}, {3,2,5,9,13,10,13}, {3,2,5,0,4,10,13}, {2,0,10,14,14,11,12}, {1,7,7,0,2,7,16}, {1,14,14,0,2,7,16}, {1,10,11,0,2,7,7},
  {1,10,11,0,2,16,16}, {4,8,9,0,2,7,7}, {4,12,13,0,2,7,7}, {4,8,9,0,2,16,16}, {4,12,13,0,2,16,16}, {2,14,14,0,1,11,12}, {3,7,14,3,3,7,16},
  {130,7,14,4,6,7,16}, {3,7,14,7,7,7,16}, {2,16,17,0,1,6,7}, {2,16,17,0,1,9,10}, {2,16,17,0,1,13,14}, {2,16,17,0,1,16,17}, {1,18,18,0,2,10,10},
  {1,18,18,0,2,13,13}, {1,21,21,0,2,10,10}, {1,21,21,0,2,13,13}, {129,18,21,3,9,10,13}, {3,18,21,10,10,10,13}, {132,18,21,11,11,10,13},
  {2,18,21,12,12,10,13}, {2,15,15,0,0,11,12}, {2,11,12,0,0,4,4}};
static const ShDing ding1[] = {
  {SH_ROT, 0, 16, 17, 0, 1, 6, 7, 0, 400, 0, SN_TANK},
  {SH_ROT, 0, 16, 17, 0, 1, 9, 10, 0, 400, 0, SN_TANK},
  {SH_ROT, 0, 16, 17, 0, 1, 13, 14, 0, 400, 0, SN_TANK},
  {SH_ROT, 0, 16, 17, 0, 1, 16, 17, 0, 400, 0, SN_TANK},
  {SH_GAS, 0, 14, 14, 0, 1, 11, 12, 0, 300, 0, SN_ROHRLEITUNG},
  {SH_ROT, 0, 15, 15, 0, 0, 11, 12, 0, 250, 0, SN_STAPLER},
  {SH_BAU, 0, 7, 14, 0, 7, 7, 16, 8, 2000, 0, SN_LAGERHAUS},
  {SH_ZIEL, 0, 2, 5, 0, 13, 10, 13, 1, 0, 0, SN_KRAN},
  {SH_BAU, 0, 0, 10, 14, 14, 11, 12, 1, 0, 0, SN_AUSLEGER},
  {SH_BAU, 0, 18, 21, 0, 12, 10, 13, 10, 3000, 0, SN_LEUCHTTURM},
  {SH_AUTO, 0, 11, 12, 0, 0, 4, 4, 0, 3000, 0, SN_SPORTWAGEN},
};
static const LvSchritt p1A[] = {{LV_LADUNG, 5, 1, 10, 0, 1}, {LV_LADUNG, 5, 1, 13, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1B[] = {{LV_LADUNG, 5, 1, 10, 0, 1}, {LV_LADUNG, 5, 1, 13, 0, 1}, {LV_LADUNG, 5, 8, 11, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1C[] = {{LV_LADUNG, 5, 2, 10, 0, 1}, {LV_LADUNG, 5, 2, 13, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1X[] = {{LV_LADUNG, 2, 1, 10, 0, 1}, {LV_LADUNG, 2, 1, 13, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1Y[] = {{LV_LADUNG, 3, 1, 10, 0, 1}, {LV_LADUNG, 4, 1, 13, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1E[] = {{LV_LADUNG, 5, 1, 10, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1W[] = {{LV_LADUNG, 5, 1, 13, 0, 1}, {LV_LADUNG, 5, 0, 10, 0, 1}, {LV_ZUENDEN}};
static const LvSchritt p1V[] = {{LV_LADUNG, 5, 1, 11, 0, 2}, {LV_LADUNG, 4, 0, 13, 0, 1}, {LV_ZUENDEN}};
static const LvWeg weg1[] = {{'A', 3, p1A}, {'B', 4, p1B}, {'C', 3, p1C}, {'X', 3, p1X}, {'Y', 3, p1Y}, {'E', 2, p1E}, {'W', 3, p1W}, {'V', 3, p1V}};

const LvLevel SH_LV[SH_KARTEN] = {
  {47, 0, 0, 9, bau0, 0, 0, weg0, 0, 0, 0, 0, 3, 1, 5, 1, 200, 99, 5, 1, 9, -430, 150, 38, 23, 11, 23, 0, 999, 10474, 0},
  {30, 0, 0, 8, bau1, 0, 0, weg1, 0, 0, 0, 0, 3, 1, 5, 1, 200, 99, 5, 1, 10, -430, 150, 38, 22, 11, 23, 0, 758, 10880, 0},
};
const ShKarte SH_KARTE[SH_KARTEN] = {
  {ding0, 10, 3, {500,9000,15000}},
  {ding1, 11, 3, {350,9000,12500}},
};
