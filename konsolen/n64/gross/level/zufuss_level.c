/* Erzeugt von werkzeuge/zufuss_level.mjs. Nicht von Hand aendern. Haeuser zum Hineingehen: eigene Liste neben LV[], damit sich beide Listen nicht in die Quere kommen */
#include "zufuss_level.h"
#ifndef LV_OHNE_WEGE
#define WEGE(nr, n) n
#define WEG(nr) weg##nr
#else
#define WEGE(nr, n) 0
#define WEG(nr) 0
#endif

/* ---- das erste Haus ---- */
static const LvKasten haus1[] = {
  /* Erdgeschoss: Aussenwaende, Sturz vorn aus Beton */
  {LV_WAND | 1, 3, 18, 0, 4, 5, 19}, {3, 3, 18, 4, 4, 5, 5},
  {0, 10, 11, 0, 3, 5, 5}, {0, 5, 7, 1, 3, 5, 5}, {0, 14, 16, 1, 3, 5, 5},                     /* Haustuer, zwei Fenster */
  {3, 18, 18, 4, 4, 7, 17}, {0, 18, 18, 1, 3, 8, 10}, {0, 18, 18, 1, 3, 15, 16},              /* rechts */
  {3, 8, 11, 4, 4, 19, 19}, {0, 9, 10, 0, 3, 19, 19},                                           /* Hintertuer */
  /* Innenwand mit Tuer und breitem Durchgang */
  {1, 6, 17, 0, 3, 12, 12}, {3, 6, 17, 4, 4, 12, 12}, {0, 7, 8, 0, 3, 12, 12}, {0, 13, 15, 0, 3, 12, 12},
  {1, 8, 9, 0, 4, 8, 9}, {1, 13, 14, 0, 4, 8, 9},                                              /* zwei Pfeiler in der Halle */
  /* Decke mit Treppenauge und einem Loch */
  {3, 3, 18, 5, 5, 5, 19}, {0, 4, 5, 5, 5, 9, 12}, {0, 12, 13, 5, 5, 15, 16},
  /* Treppe an der linken Wand, steigt nach hinten */
  {2, 4, 5, 0, 0, 8, 8}, {2, 4, 5, 0, 1, 9, 9}, {2, 4, 5, 0, 2, 10, 10}, {2, 4, 5, 0, 3, 11, 11}, {2, 4, 5, 0, 4, 12, 12}, {2, 4, 5, 0, 5, 13, 13},
  /* Obergeschoss mit Ringbalken */
  {LV_WAND | 1, 3, 18, 6, 9, 5, 19}, {LV_WAND | 3, 3, 18, 10, 10, 5, 19},
  {0, 5, 7, 7, 9, 5, 5}, {0, 10, 11, 7, 9, 5, 5}, {0, 14, 16, 7, 9, 5, 5}, {0, 18, 18, 7, 9, 8, 10}, {0, 18, 18, 7, 9, 15, 16},
  {4, 3, 3, 7, 9, 9, 10}, {4, 7, 8, 7, 9, 19, 19}, {4, 14, 15, 7, 9, 19, 19},
  {1, 9, 17, 6, 9, 12, 12}, {3, 9, 17, 10, 10, 12, 12}, {0, 11, 12, 6, 9, 12, 12},
  {2, 3, 18, 11, 11, 5, 19}, {0, 13, 15, 11, 11, 8, 10}};                                       /* Dach mit Loch: Sonne faellt ins Obergeschoss */
static const LvKasten nachbar1[] = {{LV_WAND | 1, 21, 23, 0, 7, 6, 17}, {3, 21, 23, 3, 3, 6, 17}, {2, 21, 23, 7, 7, 6, 17}};
static const LvSand sand1[] = {{2, 19, -11, 4}};
#ifndef LV_OHNE_WEGE
#define L(x, y, z, s) {LV_LADUNG, x, y, z, 3, s}
#define H(x, y, z) {LV_HAMMER, x, y, z, 3, 2}
#define ZU {LV_ZUENDEN, 0, 0, 0, 0, 0}
/* A: Vorderwand und beide Pfeiler. B: Pfeiler und Innenwand. C: Haustuer und Pfeiler. P, X: nur die Pfeiler, steht. R: Vorderwand zu spaet, halb. Y: nur Hammer */
static const LvSchritt w1A[] = {L(4, 1, 5, 1), L(9, 1, 5, 1), L(12, 1, 5, 1), L(17, 1, 5, 1), L(8, 1, 8, 1), L(13, 1, 8, 1), ZU};
static const LvSchritt w1B[] = {L(8, 1, 9, 1), L(13, 1, 9, 1), L(6, 1, 12, 1), L(10, 1, 12, 1), L(16, 1, 12, 1), L(12, 1, 12, 1), ZU};
static const LvSchritt w1C[] = {L(8, 1, 8, 1), L(13, 1, 8, 1), L(4, 1, 5, 2), L(9, 1, 5, 2), L(12, 1, 5, 2), L(17, 1, 5, 2), ZU};
static const LvSchritt w1D[] = {L(9, 1, 5, 1), L(12, 1, 5, 1), L(8, 1, 8, 1), L(13, 1, 8, 1), ZU};
static const LvSchritt w1P[] = {L(8, 1, 8, 1), L(13, 1, 8, 1), ZU};
static const LvSchritt w1X[] = {H(8, 1, 8), H(9, 1, 8), H(8, 1, 9), H(9, 1, 9), H(13, 1, 8), H(14, 1, 8), H(13, 1, 9), H(14, 1, 9)};
static const LvSchritt w1Y[] = {H(8, 1, 8), H(9, 1, 8), H(8, 1, 9), H(9, 1, 9), H(13, 1, 8), H(14, 1, 8), H(13, 1, 9), H(14, 1, 9), H(12, 1, 5), H(13, 1, 5), H(8, 1, 5), H(9, 1, 5)};
static const LvWeg weg1[] = {{'A', 7, w1A}, {'B', 7, w1B}, {'C', 5, w1D}, {'R', 7, w1C}, {'P', 3, w1P}, {'X', 8, w1X}, {'Y', 12, w1Y}};
#undef L
#undef H
#undef ZU
#endif

/* ---- Level 24: Lagerhaus ---- */
static const LvKasten haus24[] = {
  {LV_WAND | 2, 2, 17, 0, 5, 5, 18}, {0, 8, 10, 0, 3, 5, 5}, {0, 15, 16, 0, 3, 18, 18}, {2, 6, 7, 0, 5, 9, 9},
  {2, 6, 7, 0, 5, 14, 14}, {2, 9, 10, 0, 5, 9, 9}, {2, 9, 10, 0, 5, 14, 14}, {2, 13, 14, 0, 5, 9, 9}, {2, 13, 14, 0, 5, 14, 14},
  {2, 2, 17, 6, 6, 5, 18}, {1, 5, 10, 7, 8, 8, 15}, {2, 6, 7, 7, 8, 9, 9}, {2, 6, 7, 7, 8, 14, 14}, {2, 9, 10, 7, 8, 9, 9},
  {2, 9, 10, 7, 8, 14, 14}, {2, 13, 14, 7, 8, 9, 9}, {2, 13, 14, 7, 8, 14, 14}, {LV_WAND | 2, 2, 17, 7, 8, 5, 18},
  {2, 2, 17, 9, 9, 5, 18}};
static const LvKasten nachbar24[] = {
  {LV_WAND | 1, 20, 23, 0, 8, 7, 16}, {3, 20, 23, 3, 3, 7, 16}, {2, 20, 23, 8, 8, 7, 16}};
static const LvSand sand24[] = {{2, 17, 5, 18}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w24A[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w24B[] = {{LV_LADUNG, 9, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w24X[] = {{LV_LADUNG, 6, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w24Y[] = {{LV_LADUNG, 13, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg24[] = {{'A', 2, w24A}, {'B', 2, w24B}, {'X', 2, w24X}, {'Y', 2, w24Y}};
#endif

/* ---- Level 21: Eckladen mit Keller ---- */
static const LvKasten haus21[] = {
  {LV_WAND | 1, 2, 17, 0, 3, 5, 18}, {0, 13, 14, 0, 3, 18, 18}, {2, 2, 17, 4, 4, 5, 18}, {LV_WAND | 2, 2, 17, 5, 9, 5, 18},
  {4, 4, 7, 6, 7, 5, 5}, {4, 12, 15, 6, 7, 5, 5}, {4, 17, 17, 6, 7, 8, 10}, {4, 17, 17, 6, 7, 13, 15}, {4, 2, 2, 6, 7, 8, 10},
  {1, 7, 8, 0, 3, 9, 10}, {1, 11, 12, 0, 3, 9, 10}, {1, 7, 8, 0, 3, 13, 14}, {1, 11, 12, 0, 3, 13, 14}, {3, 7, 8, 4, 9, 9, 10},
  {3, 11, 12, 4, 9, 9, 10}, {3, 7, 8, 4, 9, 13, 14}, {3, 11, 12, 4, 9, 13, 14}, {0, 9, 10, 5, 8, 5, 5}, {0, 3, 4, 4, 4, 9, 13},
  {2, 3, 4, 0, 0, 13, 13}, {2, 3, 4, 0, 1, 12, 12}, {2, 3, 4, 0, 2, 11, 11}, {2, 3, 4, 0, 3, 10, 10}, {2, 3, 4, 0, 4, 9, 9},
  {2, 2, 17, 10, 10, 5, 18}, {1, 6, 13, 11, 12, 8, 15}, {2, 7, 12, 13, 13, 9, 14}, {2, 5, 14, 14, 14, 7, 16},
  {2, 9, 10, 0, 4, 4, 4}, {2, 9, 10, 0, 3, 3, 3}, {2, 9, 10, 0, 2, 2, 2}, {2, 9, 10, 0, 1, 1, 1}, {2, 9, 10, 0, 0, 0, 0}};
static const LvKasten nachbar21[] = {
  {LV_WAND | 1, 19, 22, 0, 8, 7, 16}, {3, 19, 22, 3, 3, 7, 16}, {2, 19, 22, 8, 8, 7, 16}};
static const LvSand sand21[] = {{2, 17, 0, 18}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w21A[] = {{LV_LADUNG, 12, 1, 9, 3, 1}, {LV_LADUNG, 12, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w21B[] = {{LV_LADUNG, 7, 1, 9, 3, 1}, {LV_LADUNG, 7, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w21C[] = {{LV_LADUNG, 7, 1, 9, 3, 1}, {LV_LADUNG, 12, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w21X[] = {{LV_LADUNG, 12, 6, 9, 3, 1}, {LV_LADUNG, 12, 6, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w21Y[] = {{LV_LADUNG, 17, 1, 10, 3, 1}, {LV_LADUNG, 17, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg21[] = {{'A', 3, w21A}, {'B', 3, w21B}, {'C', 3, w21C}, {'X', 3, w21X}, {'Y', 3, w21Y}};
#endif

/* ---- Level 23: Hotelflur ---- */
static const LvKasten haus23[] = {
  {2, 1, 18, 5, 5, 5, 19}, {2, 1, 18, 11, 11, 5, 19}, {LV_WAND | 2, 1, 18, 0, 4, 5, 19}, {4, 3, 4, 1, 3, 5, 5},
  {4, 7, 8, 1, 3, 5, 5}, {4, 11, 12, 1, 3, 5, 5}, {4, 15, 16, 1, 3, 5, 5}, {LV_WAND | 2, 1, 18, 6, 10, 5, 19},
  {4, 3, 4, 7, 8, 5, 5}, {4, 7, 8, 7, 8, 5, 5}, {4, 11, 12, 7, 8, 5, 5}, {4, 15, 16, 7, 8, 5, 5}, {1, 3, 16, 6, 10, 10, 10},
  {1, 3, 16, 6, 10, 14, 14}, {0, 9, 10, 6, 9, 10, 10}, {0, 9, 10, 6, 9, 14, 14}, {1, 3, 5, 0, 4, 10, 10},
  {1, 9, 11, 0, 4, 10, 10}, {1, 14, 16, 0, 4, 10, 10}, {1, 3, 5, 0, 4, 14, 14}, {1, 8, 10, 0, 4, 14, 14},
  {1, 14, 16, 0, 4, 14, 14}, {2, 6, 6, 0, 3, 10, 10}, {2, 12, 13, 0, 3, 10, 10}, {2, 11, 12, 0, 3, 14, 14},
  {2, 13, 13, 0, 3, 14, 14}, {0, 1, 1, 0, 3, 11, 13}, {0, 18, 18, 0, 3, 11, 13}};
static const LvKasten nachbar23[] = {
  {LV_WAND | 1, 20, 23, 0, 8, 7, 17}, {3, 20, 23, 3, 3, 7, 17}, {2, 20, 23, 8, 8, 7, 17}};
static const LvSand sand23[] = {{1, 18, 5, 19}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w23A[] = {{LV_LADUNG, 10, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w23B[] = {{LV_LADUNG, 10, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 14, 3, 1}, {LV_LADUNG, 15, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w23C[] = {{LV_LADUNG, 10, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 14, 3, 1}, {LV_LADUNG, 15, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w23X[] = {{LV_LADUNG, 15, 1, 10, 3, 1}, {LV_LADUNG, 4, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w23Y[] = {{LV_LADUNG, 4, 1, 10, 3, 1}, {LV_LADUNG, 15, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg23[] = {{'A', 3, w23A}, {'B', 4, w23B}, {'C', 4, w23C}, {'X', 3, w23X}, {'Y', 3, w23Y}};
#endif

/* ---- Level 22: Kirche mit Turmtreppe ---- */
static const LvKasten haus22[] = {
  {LV_WAND | 2, 6, 13, 0, 13, 1, 7}, {0, 9, 10, 0, 3, 1, 1}, {2, 6, 13, 14, 14, 1, 7}, {2, 8, 11, 15, 15, 3, 5},
  {LV_WAND | 1, 3, 16, 0, 3, 7, 21}, {LV_WAND | 2, 3, 16, 4, 9, 7, 21}, {2, 6, 13, 0, 4, 7, 7}, {0, 9, 10, 0, 3, 7, 7},
  {4, 3, 3, 2, 3, 11, 12}, {4, 3, 3, 2, 3, 15, 16}, {4, 16, 16, 2, 3, 11, 12}, {4, 16, 16, 2, 3, 15, 16},
  {2, 4, 15, 5, 5, 8, 9}, {2, 4, 6, 5, 5, 10, 20}, {2, 13, 15, 5, 5, 10, 20}, {3, 7, 8, 0, 5, 12, 13}, {3, 11, 12, 0, 5, 12, 13},
  {3, 7, 8, 0, 5, 16, 17}, {3, 11, 12, 0, 5, 16, 17}, {1, 7, 8, 6, 9, 12, 13}, {1, 11, 12, 6, 9, 12, 13},
  {1, 7, 8, 6, 9, 16, 17}, {1, 11, 12, 6, 9, 16, 17}, {2, 3, 16, 10, 10, 7, 21}, {3, 7, 12, 10, 10, 11, 18},
  {1, 7, 12, 11, 13, 11, 18}, {2, 8, 11, 14, 14, 11, 18}, {2, 7, 8, 0, 0, 2, 2}, {2, 7, 8, 0, 1, 3, 3}, {2, 7, 8, 0, 2, 4, 4},
  {2, 7, 8, 1, 3, 5, 5}, {2, 7, 8, 2, 4, 6, 6}, {0, 7, 8, 6, 9, 7, 7}, {2, 7, 8, 5, 5, 7, 7}};
static const LvKasten nachbar22[] = {
  {1, 0, 1, 0, 5, 1, 5}};
static const LvSand sand22[] = {{3, 16, 1, 21}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w22A[] = {{LV_LADUNG, 7, 7, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w22B[] = {{LV_LADUNG, 12, 7, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w22C[] = {{LV_LADUNG, 7, 7, 16, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w22X[] = {{LV_LADUNG, 8, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w22Y[] = {{LV_LADUNG, 3, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg22[] = {{'A', 2, w22A}, {'B', 2, w22B}, {'C', 2, w22C}, {'X', 2, w22X}, {'Y', 2, w22Y}};
#endif

/* ---- Level 25: Wasserturm mit Podest ---- */
static const LvKasten haus25[] = {
  {LV_WAND | 3, 8, 14, 0, 6, 8, 14}, {LV_WAND | 3, 9, 13, 0, 6, 9, 13}, {3, 11, 11, 0, 6, 8, 14}, {3, 8, 14, 0, 6, 11, 11},
  {3, 8, 14, 7, 7, 8, 14}, {3, 8, 9, 8, 9, 8, 9}, {1, 8, 9, 10, 11, 8, 9}, {3, 13, 14, 8, 9, 8, 9}, {1, 13, 14, 10, 11, 8, 9},
  {3, 8, 9, 8, 9, 13, 14}, {1, 8, 9, 10, 11, 13, 14}, {3, 13, 14, 8, 9, 13, 14}, {1, 13, 14, 10, 11, 13, 14},
  {2, 7, 15, 12, 12, 6, 14}, {3, 8, 14, 12, 12, 6, 14}, {2, 7, 15, 13, 14, 6, 14}, {1, 8, 14, 13, 13, 7, 11},
  {2, 9, 13, 15, 15, 8, 12}, {2, 15, 16, 0, 0, 7, 7}, {2, 15, 16, 0, 1, 8, 8}, {2, 15, 16, 0, 2, 9, 9}, {2, 15, 16, 0, 3, 10, 10},
  {2, 15, 16, 3, 4, 11, 11}, {2, 15, 16, 4, 5, 12, 12}, {2, 15, 16, 5, 6, 13, 13}, {2, 15, 16, 6, 6, 14, 15},
  {2, 13, 14, 6, 7, 15, 16}, {2, 10, 12, 7, 7, 15, 16}};
static const LvKasten nachbar25[] = {
  {LV_WAND | 1, 1, 4, 0, 9, 11, 19}, {3, 1, 4, 3, 3, 11, 19}, {3, 1, 4, 7, 7, 11, 19}, {2, 1, 4, 9, 9, 11, 19},
  {LV_WAND | 1, 18, 22, 0, 9, 3, 11}, {3, 18, 22, 3, 3, 3, 11}, {3, 18, 22, 7, 7, 3, 11}, {2, 18, 22, 9, 9, 3, 11}};
static const LvSand sand25[] = {{-10, 16, -11, 5}, {-10, 6, 6, 16}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w25A[] = {{LV_LADUNG, 9, 10, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w25B[] = {{LV_LADUNG, 13, 10, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w25X[] = {{LV_LADUNG, 9, 10, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w25V[] = {{LV_LADUNG, 13, 10, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w25Y[] = {{LV_LADUNG, 14, 1, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg25[] = {{'A', 2, w25A}, {'B', 2, w25B}, {'X', 2, w25X}, {'V', 2, w25V}, {'Y', 2, w25Y}};
#endif

const LvLevel ZF_LV[ZF_ANZAHL] = {
  {19, 3, 1, WEGE(24, 4), haus24, nachbar24, sand24, WEG(24), 0, 0, 6, 0, 1, 0, 5, 0, 31, 10, 9, 1, 9, -400, 100, 31, 23, 9, 24, 0, 1052, 5168, 248},
  {sizeof haus1 / sizeof *haus1, 3, 1, WEGE(1, 7), haus1, nachbar1, sand1, WEG(1), 0, 0, 24, 0, 6, 0, 5, 0, 70, 40, 10, 1, 5, -420, 110, 34, 22, 11, 22, 0, 1108, 15544, 228},
  {33, 3, 1, WEGE(21, 5), haus21, nachbar21, sand21, WEG(21), 0, 0, 8, 0, 2, 0, 5, 0, 32, 14, 12, 1, 9, -400, 100, 40, 23, 14, 19, 0, 1394, 11940, 248},
  {28, 3, 1, WEGE(23, 5), haus23, nachbar23, sand23, WEG(23), 0, 0, 6, 0, 3, 0, 5, 0, 44, 18, 10, 1, 10, -400, 100, 35, 23, 11, 25, 0, 1374, 7984, 270},
  {34, 1, 1, WEGE(22, 5), haus22, nachbar22, sand22, WEG(22), 0, 0, 4, 0, 1, 0, 5, 0, 30, 8, 7, 7, 12, -400, 100, 41, 20, 14, 23, 0, 1520, 12864, 60},
  {28, 8, 2, WEGE(25, 5), haus25, nachbar25, sand25, WEG(25), 0, 0, 8, 0, 1, 0, 5, 0, 20, 8, 9, 10, 9, -400, 100, 35, 27, 14, 23, 0, 746, 11132, 565},
};
const ZfRegel ZF_REGEL[ZF_ANZAHL] = {      /* Quelle, Start x z, Deckung x z in 1/4 Block, Lunte in Sekunden */
  {24, 36, -28, -12, -20, 12},
  {0, 44, -34, -10, -26, 14},
  {21, 44, -36, 8, -36, 14},
  {23, -24, 8, 16, -24, 12},
  {22, 38, -28, 68, -20, 16},
  {25, 48, -16, 24, -16, 14},
};
