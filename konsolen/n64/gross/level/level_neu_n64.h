/* Erzeugt von werkzeuge/level_neu.mjs aus level/neu_n64.txt. Nicht von Hand aendern. Eingebunden in level_n64.c, die Zeilen LV_NEU stehen dort am Ende von LV[] */
/* ---- Level 9: Bruecke ---- */
static const LvKasten haus9[] = {
  {1, 0, 1, 0, 7, 10, 12}, {1, 22, 23, 0, 7, 10, 12}, {2, 0, 1, 8, 8, 10, 12}, {2, 22, 23, 8, 8, 10, 12},
  {3, 3, 4, 0, 8, 9, 13}, {3, 19, 20, 0, 8, 9, 13}, {3, 0, 9, 9, 9, 10, 12}, {3, 14, 23, 9, 9, 10, 12}, {2, 10, 10, 9, 9, 10, 12},
  {2, 13, 13, 9, 9, 10, 12}, {3, 11, 12, 9, 9, 10, 12}, {2, 2, 2, 8, 8, 10, 12}, {2, 5, 5, 8, 8, 10, 12},
  {2, 18, 18, 8, 8, 10, 12}, {2, 21, 21, 8, 8, 10, 12}, {2, 3, 20, 10, 10, 10, 10}, {2, 3, 20, 10, 10, 12, 12},
  {2, 7, 16, 10, 10, 10, 10}, {1, 11, 12, 10, 11, 10, 12}, {1, 0, 2, 10, 12, 10, 12}, {1, 21, 23, 10, 12, 10, 12}};
static const LvKasten nachbar9[] = {
  {LV_WAND | 1, 8, 15, 0, 2, 17, 20}, {3, 8, 15, 2, 2, 17, 20}};
static const LvSand sand9[] = {{0, 23, 9, 13}};
/* ---- Level 10: Wasserturm ---- */
static const LvKasten haus10[] = {
  {1, 9, 10, 0, 7, 8, 10}, {1, 13, 14, 0, 7, 8, 10}, {1, 9, 10, 0, 7, 13, 15}, {1, 13, 14, 0, 7, 13, 15},
  {3, 9, 14, 8, 8, 8, 15}, {3, 8, 15, 8, 8, 9, 14}, {2, 9, 14, 9, 11, 8, 15}, {2, 8, 15, 9, 11, 9, 14}, {1, 10, 13, 9, 9, 10, 13},
  {2, 9, 14, 12, 12, 9, 14}, {2, 10, 13, 13, 13, 10, 13}, {2, 11, 12, 14, 14, 11, 12}};
static const LvKasten nachbar10[] = {
  {LV_WAND | 1, 19, 23, 0, 9, 9, 18}, {3, 19, 23, 3, 3, 9, 18}, {3, 19, 23, 7, 7, 9, 18}, {2, 19, 23, 9, 9, 9, 18},
  {LV_WAND | 1, 0, 4, 0, 8, 14, 20}, {3, 0, 4, 3, 3, 14, 20}, {2, 0, 4, 8, 8, 14, 20}, {LV_WAND | 1, 12, 20, 0, 4, 2, 4},
  {3, 12, 20, 4, 4, 2, 4}};
static const LvSand sand10[] = {{-8, 15, -8, 7}, {-8, 7, 8, 15}};
/* ---- Level 11: Kirche ---- */
static const LvKasten haus11[] = {
  {LV_WAND | 1, 2, 5, 0, 11, 8, 11}, {3, 2, 5, 10, 11, 8, 11}, {3, 5, 5, 0, 3, 8, 8}, {3, 5, 5, 0, 3, 11, 11},
  {2, 2, 5, 12, 12, 8, 11}, {2, 3, 4, 13, 15, 9, 10}, {LV_WAND | 1, 7, 20, 0, 4, 6, 13}, {4, 8, 9, 1, 4, 6, 6},
  {4, 11, 12, 1, 4, 6, 6}, {4, 14, 15, 1, 4, 6, 6}, {4, 17, 18, 1, 4, 6, 6}, {4, 8, 9, 1, 4, 13, 13}, {4, 11, 12, 1, 4, 13, 13},
  {4, 14, 15, 1, 4, 13, 13}, {4, 17, 18, 1, 4, 13, 13}, {0, 7, 7, 0, 3, 9, 10}, {4, 20, 20, 1, 4, 8, 11},
  {2, 7, 20, 5, 5, 6, 13}, {2, 7, 20, 6, 6, 7, 12}, {2, 7, 20, 7, 7, 8, 11}, {2, 7, 20, 8, 8, 9, 10}};
static const LvKasten nachbar11[] = {
  {1, 0, 1, 0, 5, 15, 20}};
static const LvSand sand11[] = {{2, 20, 6, 13}};
/* ---- Level 12: Silo ---- */
static const LvKasten haus12[] = {
  {1, 5, 6, 0, 2, 9, 10}, {1, 5, 6, 0, 2, 13, 14}, {1, 11, 12, 0, 2, 9, 10}, {1, 11, 12, 0, 2, 13, 14}, {1, 17, 18, 0, 2, 9, 10},
  {1, 17, 18, 0, 2, 13, 14}, {2, 5, 18, 3, 3, 9, 14}, {LV_WAND | 2, 5, 8, 4, 11, 9, 14}, {LV_WAND | 2, 10, 13, 4, 11, 9, 14},
  {LV_WAND | 2, 15, 18, 4, 11, 9, 14}, {2, 9, 9, 4, 11, 10, 13}, {2, 14, 14, 4, 11, 10, 13}, {1, 6, 7, 4, 10, 10, 13},
  {2, 5, 18, 12, 12, 9, 14}, {2, 10, 13, 13, 14, 10, 13}};
static const LvKasten nachbar12[] = {
  {LV_WAND | 1, 21, 23, 0, 8, 5, 17}, {3, 21, 23, 3, 3, 5, 17}, {2, 21, 23, 8, 8, 5, 17}};
static const LvSand sand12[] = {{-11, 4, 6, 17}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w9A[] = {{LV_LADUNG, 1, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9B[] = {{LV_LADUNG, 22, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9X[] = {{LV_LADUNG, 11, 9, 10, 3, 1}, {LV_LADUNG, 12, 9, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Y[] = {{LV_LADUNG, 4, 1, 9, 3, 1}, {LV_LADUNG, 19, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Z[] = {{LV_LADUNG, 1, 11, 10, 3, 1}, {LV_LADUNG, 22, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg9[] = {{'A', 2, w9A}, {'B', 2, w9B}, {'X', 3, w9X}, {'Y', 3, w9Y}, {'Z', 3, w9Z}};
static const LvSchritt w10A[] = {{LV_LADUNG, 9, 3, 9, 3, 1}, {LV_LADUNG, 9, 3, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10B[] = {{LV_LADUNG, 9, 5, 9, 3, 1}, {LV_LADUNG, 13, 3, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10X[] = {{LV_LADUNG, 9, 0, 9, 3, 1}, {LV_LADUNG, 9, 0, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10Y[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg10[] = {{'A', 3, w10A}, {'B', 3, w10B}, {'X', 3, w10X}, {'Y', 2, w10Y}};
static const LvSchritt w11A[] = {{LV_LADUNG, 5, 1, 8, 3, 1}, {LV_LADUNG, 5, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11B[] = {{LV_LADUNG, 5, 2, 8, 3, 1}, {LV_LADUNG, 5, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11Z[] = {{LV_LADUNG, 5, 6, 8, 3, 1}, {LV_LADUNG, 5, 6, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11X[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_LADUNG, 2, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11Y[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 17, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg11[] = {{'A', 3, w11A}, {'B', 3, w11B}, {'Z', 3, w11Z}, {'X', 3, w11X}, {'Y', 3, w11Y}};
static const LvSchritt w12A[] = {{LV_LADUNG, 5, 1, 9, 3, 1}, {LV_LADUNG, 5, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12B[] = {{LV_LADUNG, 5, 0, 14, 3, 1}, {LV_HAMMER, 5, 1, 9, 3, 2}, {LV_HAMMER, 5, 1, 10, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12X[] = {{LV_LADUNG, 18, 1, 9, 3, 1}, {LV_LADUNG, 18, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12Y[] = {{LV_LADUNG, 11, 1, 9, 3, 1}, {LV_LADUNG, 11, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg12[] = {{'A', 3, w12A}, {'B', 4, w12B}, {'X', 3, w12X}, {'Y', 3, w12Y}};
#endif
#define LV_NEU \
  {21, 2, 1, WEGE(9, 5), haus9, nachbar9, sand9, WEG(9), 0, 0, 20, 2, 2, 0, 5, 0, 70, 9, 11, 9, 10, -400, 100, 32, 24, 12, 23, 0, 470, 7760, 72}, \
  {12, 9, 2, WEGE(10, 4), haus10, nachbar10, sand10, WEG(10), 0, 0, 20, 2, 2, 0, 5, 0, 75, 12, 10, 9, 8, -400, 100, 31, 28, 14, 24, 0, 488, 5408, 649}, \
  {21, 1, 1, WEGE(11, 5), haus11, nachbar11, sand11, WEG(11), 0, 0, 20, 2, 2, 0, 5, 0, 70, 12, 2, 1, 8, -400, 100, 35, 23, 14, 20, 0, 652, 5776, 72}, \
  {15, 3, 1, WEGE(12, 4), haus12, nachbar12, sand12, WEG(12), 0, 0, 20, 0, 2, 0, 5, 0, 75, 12, 12, 1, 9, -400, 100, 32, 27, 14, 24, 0, 776, 4640, 274}, \

