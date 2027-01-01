/* Erzeugt von erzeuge.mjs aus LISTEN.md. Nicht von Hand aendern. */
#include "level.h"
#if ST_PROFIL == ST_PROFIL_N64

/* ---- Level 1: Auf vier Beinen ---- */
static const LvKasten haus1[] = {
  {1, 4, 5, 0, 4, 2, 4}, {1, 10, 11, 0, 4, 2, 4}, {1, 4, 5, 0, 4, 7, 9}, {1, 10, 11, 0, 4, 7, 9}, {3, 3, 12, 5, 5, 2, 9},
  {LV_WAND | 2, 3, 12, 6, 9, 2, 9}, {2, 3, 12, 10, 10, 2, 9}, {2, 3, 12, 11, 11, 3, 8}, {2, 3, 12, 12, 12, 5, 6}};
static const LvKasten nachbar1[] = {
  {LV_WAND | 1, 15, 21, 0, 7, 2, 10}, {3, 15, 21, 3, 3, 2, 10}, {2, 15, 21, 7, 7, 2, 10}};
static const LvSand sand1[] = {{0, 14, -12, 1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w1A[] = {{LV_HAMMER, 4, 1, 2, 3, 2}, {LV_HAMMER, 5, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2},
  {LV_HAMMER, 4, 1, 3, 3, 2}, {LV_HAMMER, 11, 1, 3, 3, 2}};
static const LvSchritt w1B[] = {{LV_KANONE, 4, 1, 2, 3, 1}, {LV_KANONE, 11, 1, 2, 3, 1}, {LV_HAMMER, 5, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}};
static const LvSchritt w1X[] = {{LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 3, 3, 2}, {LV_HAMMER, 11, 1, 3, 3, 2},
  {LV_HAMMER, 10, 1, 4, 3, 2}, {LV_HAMMER, 11, 1, 4, 3, 2}, {LV_HAMMER, 11, 1, 7, 3, 2}, {LV_HAMMER, 11, 1, 8, 3, 2},
  {LV_HAMMER, 11, 1, 9, 3, 2}, {LV_HAMMER, 10, 1, 7, 3, 2}, {LV_HAMMER, 10, 1, 8, 3, 2}, {LV_HAMMER, 10, 1, 9, 3, 2}};
static const LvWeg weg1[] = {{'A', 6, w1A}, {'B', 4, w1B}, {'X', 12, w1X}};
#endif

/* ---- Level 2: Laden ---- */
static const LvKasten haus2[] = {
  {1, 2, 3, 0, 3, 2, 11}, {LV_WAND | 1, 2, 11, 0, 3, 2, 11}, {0, 5, 6, 0, 3, 2, 2}, {0, 8, 9, 0, 3, 2, 2},
  {4, 5, 6, 0, 2, 2, 2}, {4, 8, 9, 0, 2, 2, 2}, {3, 2, 11, 4, 4, 2, 11}, {LV_WAND | 2, 2, 11, 5, 9, 2, 11},
  {4, 4, 5, 6, 6, 2, 2}, {4, 8, 9, 6, 6, 2, 2}, {4, 11, 11, 6, 6, 6, 7}, {2, 2, 11, 10, 10, 2, 11}, {2, 2, 11, 11, 11, 5, 8}};
static const LvKasten nachbar2[] = {
  {LV_WAND | 1, 15, 21, 0, 8, 2, 13}, {3, 15, 21, 3, 3, 2, 13}, {2, 15, 21, 8, 8, 2, 13}};
static const LvSand sand2[] = {{-1, 14, -11, 1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w2A[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_LADUNG, 11, 1, 5, 3, 1},
  {LV_LADUNG, 2, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2B[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_LADUNG, 2, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2P[] = {{LV_HAMMER, 2, 1, 2, 3, 2}, {LV_HAMMER, 3, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2},
  {LV_HAMMER, 7, 1, 2, 3, 2}};
static const LvSchritt w2X[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_HAMMER, 7, 1, 11, 3, 2},
  {LV_HAMMER, 11, 1, 7, 3, 2}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg2[] = {{'A', 6, w2A}, {'B', 4, w2B}, {'P', 5, w2P}, {'X', 8, w2X}};
#endif

/* ---- Level 3: Schornstein ---- */
static const LvKasten haus3[] = {
  {LV_WAND | 1, 10, 14, 0, 15, 11, 15}};
static const LvKasten nachbar3[] = {
  {LV_WAND | 1, 18, 23, 0, 9, 6, 15}, {3, 18, 23, 3, 3, 6, 15}, {3, 18, 23, 7, 7, 6, 15}, {2, 18, 23, 9, 9, 6, 15},
  {LV_WAND | 1, 8, 16, 0, 4, 0, 4}, {3, 8, 16, 4, 4, 0, 4}};
static const LvSand sand3[] = {{-7, 9, 8, 18}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w3A[] = {{LV_LADUNG, 10, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3B[] = {{LV_HAMMER, 10, 1, 11, 3, 2}, {LV_LADUNG, 10, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3X[] = {{LV_LADUNG, 14, 1, 11, 3, 1}, {LV_LADUNG, 14, 1, 15, 3, 1}, {LV_HAMMER, 14, 1, 13, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3Y[] = {{LV_LADUNG, 10, 1, 11, 3, 1}, {LV_LADUNG, 14, 1, 11, 3, 1}, {LV_HAMMER, 12, 1, 11, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg3[] = {{'A', 2, w3A}, {'B', 3, w3B}, {'X', 4, w3X}, {'Y', 4, w3Y}};
#endif

/* ---- Level 4: Luecke ---- */
static const LvKasten haus4[] = {
  {1, 7, 9, 0, 3, 6, 7}, {1, 12, 14, 0, 3, 6, 7}, {1, 7, 9, 0, 3, 10, 11}, {1, 12, 14, 0, 3, 10, 11}, {3, 7, 14, 4, 4, 6, 11},
  {LV_WAND | 2, 7, 14, 5, 9, 6, 11}, {2, 7, 14, 10, 10, 6, 11}};
static const LvKasten nachbar4[] = {
  {LV_WAND | 1, 17, 20, 0, 7, 6, 14}, {3, 17, 20, 3, 3, 6, 14}, {2, 17, 20, 7, 7, 6, 14}, {1, 7, 14, 0, 7, 14, 14},
  {LV_WAND | 1, 2, 4, 0, 7, 6, 11}, {3, 2, 4, 3, 3, 6, 11}, {2, 2, 4, 7, 7, 6, 11}, {1, 7, 14, 0, 2, 3, 3}};
static const LvSand sand4[] = {{7, 14, 6, 11}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w4A[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 13, 1, 6, 3, 1}, {LV_LADUNG, 8, 1, 10, 3, 1}, {LV_LADUNG, 13, 1, 10, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4B[] = {{LV_LADUNG, 9, 2, 6, 3, 1}, {LV_LADUNG, 12, 0, 6, 3, 1}, {LV_LADUNG, 9, 0, 10, 3, 1}, {LV_LADUNG, 12, 2, 10, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4X[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 13, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4Y[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 13, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4Z[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 13, 1, 6, 3, 1}, {LV_LADUNG, 8, 1, 10, 3, 3}, {LV_LADUNG, 13, 1, 10, 3, 3},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg4[] = {{'A', 5, w4A}, {'B', 5, w4B}, {'X', 3, w4X}, {'Y', 3, w4Y}, {'Z', 5, w4Z}};
#endif

/* ---- Level 5: Pfeiler ---- */
static const LvKasten haus5[] = {
  {3, 2, 3, 0, 3, 1, 3}, {3, 12, 13, 0, 3, 1, 3}, {LV_WAND | 3, 2, 13, 0, 3, 7, 10}, {3, 2, 13, 4, 4, 1, 10},
  {LV_WAND | 3, 2, 13, 5, 6, 1, 10}, {4, 4, 5, 6, 6, 1, 1}, {4, 10, 11, 6, 6, 1, 1}, {4, 13, 13, 6, 6, 5, 6},
  {2, 2, 13, 7, 7, 1, 10}, {2, 2, 13, 8, 8, 5, 6}};
static const LvKasten nachbar5[] = {
  {LV_WAND | 1, 17, 23, 0, 8, 2, 11}, {3, 17, 23, 3, 3, 2, 11}, {2, 17, 23, 8, 8, 2, 11}};
static const LvSand sand5[] = {{-1, 16, -9, 0}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w5X[] = {{LV_LADUNG, 2, 1, 1, 3, 1}, {LV_LADUNG, 13, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w5A[] = {{LV_HAMMER, 2, 0, 1, 3, 2}, {LV_HAMMER, 3, 0, 1, 3, 2}, {LV_HAMMER, 12, 0, 1, 3, 2}, {LV_HAMMER, 13, 0, 1, 3, 2},
  {LV_LADUNG, 2, 0, 2, 3, 1}, {LV_LADUNG, 13, 0, 2, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w5B[] = {{LV_HAMMER, 3, 0, 1, 3, 2}, {LV_HAMMER, 12, 0, 1, 3, 2}, {LV_LADUNG, 2, 0, 1, 3, 1}, {LV_LADUNG, 13, 0, 1, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg5[] = {{'X', 3, w5X}, {'A', 7, w5A}, {'B', 5, w5B}};
#endif

/* ---- Level 6: Falten ---- */
static const LvKasten haus6[] = {
  {LV_WAND | 1, 9, 14, 0, 11, 9, 13}, {3, 9, 14, 10, 11, 9, 13}, {3, 9, 9, 0, 2, 9, 9}, {3, 14, 14, 0, 2, 9, 9}};
static const LvKasten nachbar6[] = {
  {LV_WAND | 1, 19, 23, 0, 8, 7, 20}, {3, 19, 23, 3, 3, 7, 20}, {2, 19, 23, 8, 8, 7, 20}, {LV_WAND | 1, 6, 16, 0, 8, 16, 18},
  {3, 6, 16, 3, 3, 16, 18}, {2, 6, 16, 8, 8, 16, 18}, {LV_WAND | 1, 2, 4, 0, 6, 7, 15}, {3, 2, 4, 3, 3, 7, 15},
  {2, 2, 4, 6, 6, 7, 15}, {LV_WAND | 1, 9, 14, 0, 3, 4, 6}, {3, 9, 14, 3, 3, 4, 6}};
static const LvSand sand6[] = {{5, 8, 9, 13}, {15, 18, 9, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w6A[] = {{LV_LADUNG, 9, 7, 9, 3, 1}, {LV_LADUNG, 9, 7, 13, 3, 1}, {LV_LADUNG, 14, 2, 11, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6B[] = {{LV_LADUNG, 14, 7, 9, 3, 1}, {LV_LADUNG, 14, 7, 13, 3, 1}, {LV_LADUNG, 9, 2, 11, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6V[] = {{LV_LADUNG, 9, 7, 10, 3, 1}, {LV_LADUNG, 9, 7, 12, 3, 1}, {LV_LADUNG, 14, 1, 10, 3, 2}, {LV_LADUNG, 14, 1, 12, 3, 2},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6X[] = {{LV_LADUNG, 9, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Y[] = {{LV_LADUNG, 9, 7, 10, 3, 1}, {LV_LADUNG, 9, 7, 12, 3, 1}, {LV_LADUNG, 14, 1, 10, 3, 1}, {LV_LADUNG, 14, 1, 12, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Z[] = {{LV_LADUNG, 14, 1, 10, 3, 1}, {LV_LADUNG, 14, 1, 12, 3, 1}, {LV_LADUNG, 9, 7, 10, 3, 3}, {LV_LADUNG, 9, 7, 12, 3, 3},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6W[] = {{LV_LADUNG, 9, 1, 13, 3, 1}, {LV_LADUNG, 12, 1, 13, 3, 1}, {LV_LADUNG, 14, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg6[] = {{'A', 4, w6A}, {'B', 4, w6B}, {'V', 5, w6V}, {'X', 3, w6X}, {'Y', 5, w6Y}, {'Z', 5, w6Z}, {'W', 4, w6W}};
#endif

/* ---- Level 7: Speicher ---- */
static const LvKasten haus7[] = {
  {LV_WAND | 3, 2, 13, 0, 3, 8, 9}, {2, 2, 3, 0, 3, 1, 2}, {2, 7, 8, 0, 3, 1, 1}, {2, 12, 13, 0, 3, 1, 2},
  {3, 2, 13, 4, 4, 1, 9}, {LV_WAND | 3, 2, 13, 5, 6, 1, 9}, {2, 2, 13, 7, 7, 1, 9}, {2, 2, 13, 8, 8, 4, 6}};
static const LvKasten nachbar7[] = {
  {LV_WAND | 1, 18, 23, 0, 7, 3, 12}, {3, 18, 23, 3, 3, 3, 12}, {2, 18, 23, 7, 7, 3, 12}};
static const LvSand sand7[] = {{-1, 16, -9, 0}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w7A[] = {{LV_LADUNG, 2, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7B[] = {{LV_HAMMER, 12, 0, 1, 3, 2}, {LV_LADUNG, 2, 2, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7C[] = {{LV_HAMMER, 7, 1, 1, 3, 2}, {LV_LADUNG, 2, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7D[] = {{LV_LADUNG, 13, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7X[] = {{LV_HAMMER, 2, 1, 1, 3, 2}, {LV_HAMMER, 3, 1, 1, 3, 2}, {LV_HAMMER, 12, 1, 1, 3, 2}, {LV_HAMMER, 13, 1, 1, 3, 2}};
static const LvWeg weg7[] = {{'A', 2, w7A}, {'B', 3, w7B}, {'C', 3, w7C}, {'D', 2, w7D}, {'X', 4, w7X}};
#endif

/* ---- Level 8: Hotel ---- */
static const LvKasten haus8[] = {
  {1, 0, 2, 0, 2, 0, 1}, {1, 7, 9, 0, 2, 0, 1}, {1, 0, 2, 0, 2, 4, 5}, {1, 7, 9, 0, 2, 4, 5}, {LV_WAND | 3, 0, 9, 0, 2, 9, 11},
  {3, 0, 9, 3, 3, 0, 11}, {LV_WAND | 2, 0, 9, 4, 6, 0, 11}, {2, 0, 9, 7, 7, 0, 11}, {LV_WAND | 2, 0, 9, 8, 9, 0, 11},
  {LV_WAND | 2, 0, 9, 10, 11, 0, 11}, {2, 0, 9, 12, 12, 0, 11}, {4, 2, 3, 5, 5, 0, 0}, {4, 6, 7, 5, 5, 0, 0},
  {4, 9, 9, 5, 5, 3, 4}, {4, 9, 9, 5, 5, 7, 8}};
static const LvKasten nachbar8[] = {
  {LV_WAND | 1, 14, 20, 0, 9, 2, 14}, {3, 14, 20, 3, 3, 2, 14}, {3, 14, 20, 7, 7, 2, 14}, {2, 14, 20, 9, 9, 2, 14}};
static const LvSand sand8[] = {{-3, 12, -14, -1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w8A[] = {{LV_KANONE, 0, 0, 4, 1, 1}, {LV_KANONE, 0, 0, 5, 1, 1}, {LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1},
  {LV_LADUNG, 8, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8B[] = {{LV_KANONE, 9, 0, 4, 0, 1}, {LV_KANONE, 9, 0, 5, 0, 1}, {LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1},
  {LV_LADUNG, 1, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8C[] = {{LV_HAMMER, 0, 1, 0, 3, 2}, {LV_HAMMER, 1, 1, 0, 3, 2}, {LV_HAMMER, 2, 1, 0, 3, 2}, {LV_HAMMER, 0, 1, 1, 3, 2},
  {LV_HAMMER, 1, 1, 1, 3, 2}, {LV_HAMMER, 2, 1, 1, 3, 2}, {LV_LADUNG, 8, 1, 0, 3, 1}, {LV_LADUNG, 1, 1, 4, 3, 1},
  {LV_LADUNG, 8, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8V[] = {{LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8X[] = {{LV_LADUNG, 8, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 4, 3, 1}, {LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg8[] = {{'A', 6, w8A}, {'B', 6, w8B}, {'C', 10, w8C}, {'V', 3, w8V}, {'X', 4, w8X}};
#endif

#include "level_neu_n64.h"
#include "stahl_level.h"
#include "birne_level.h"
#ifndef LV_OHNE_WEGE
#define WEGE(nr, n) n
#define WEG(nr) weg##nr
#else
#define WEGE(nr, n) 0
#define WEG(nr) 0
#endif
const LvLevel LV[LV_ANZAHL] = {
  {9, 3, 1, WEGE(1, 3), haus1, nachbar1, sand1, WEG(1), 0, 0, 24, 6, 0, 0, 5, 0, 70, 14, 4, 1, 2, -400, 100, 29, 21, 12, 12, 0, 488, 4672, 294},
  {13, 3, 1, WEGE(2, 4), haus2, nachbar2, sand2, WEG(2), 0, 0, 28, 0, 2, 0, 5, 0, 70, 18, 7, 1, 2, -400, 100, 29, 19, 11, 14, 0, 592, 5852, 406},
  {1, 6, 1, WEGE(3, 4), haus3, nachbar3, sand3, WEG(3), 0, 0, 20, 0, 2, 0, 5, 0, 75, 9, 14, 1, 11, -400, 100, 32, 30, 14, 27, 0, 256, 4096, 517},
  {7, 8, 1, WEGE(4, 5), haus4, nachbar4, sand4, WEG(4), 0, 0, 12, 0, 4, 0, 5, 0, 90, 24, 8, 1, 6, -400, 230, 25, 25, 10, 18, 0, 312, 3168, 412},
  {10, 3, 1, WEGE(5, 3), haus5, nachbar5, sand5, WEG(5), 0, 0, 36, 0, 2, 0, 5, 0, 70, 20, 2, 0, 1, -400, 100, 26, 21, 8, 12, 0, 504, 7668, 350},
  {4, 11, 2, WEGE(6, 7), haus6, nachbar6, sand6, WEG(6), 0, 0, 0, 0, 4, 1, 5, 0, 70, 18, 11, 1, 9, -400, 100, 25, 29, 11, 23, 0, 240, 4104, 826},
  {8, 3, 1, WEGE(7, 5), haus7, nachbar7, sand7, WEG(7), 0, 0, 4, 0, 1, 0, 5, 1, 60, 9, 7, 5, 1, -400, 100, 25, 21, 8, 11, 0, 464, 6336, 288},
  {15, 4, 1, WEGE(8, 5), haus8, nachbar8, sand8, WEG(8), 0, 0, 20, 2, 3, 0, 5, 0, 80, 26, 5, 5, 0, -400, 100, 32, 16, 12, 12, 0, 778, 6936, 525},
  LV_NEU
  STAHL_LEVEL
  BIRNE_LEVEL
};
#endif
