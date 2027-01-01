/* Erzeugt von erzeuge.mjs aus kern2/level/LISTEN.md. Nicht von Hand aendern. */
#include "level.h"
#if ST_PROFIL == ST_PROFIL_N64

#if LV_ANZAHL >= 1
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
#endif

#if LV_ANZAHL >= 2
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
  {LV_LADUNG, 3, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2B[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_LADUNG, 2, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2P[] = {{LV_HAMMER, 2, 1, 2, 3, 2}, {LV_HAMMER, 3, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2},
  {LV_HAMMER, 7, 1, 2, 3, 2}};
static const LvSchritt w2X[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_HAMMER, 7, 1, 11, 3, 2},
  {LV_HAMMER, 11, 1, 7, 3, 2}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg2[] = {{'A', 6, w2A}, {'B', 4, w2B}, {'P', 5, w2P}, {'X', 8, w2X}};
#endif
#endif

#if LV_ANZAHL >= 3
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
#endif

#if LV_ANZAHL >= 4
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
#endif

#if LV_ANZAHL >= 5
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
#endif

#if LV_ANZAHL >= 6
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
#endif

#if LV_ANZAHL >= 7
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
#endif

#if LV_ANZAHL >= 8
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
#endif

#if LV_ANZAHL >= 9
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
#ifndef LV_OHNE_WEGE
static const LvSchritt w9A[] = {{LV_LADUNG, 1, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9B[] = {{LV_LADUNG, 22, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9X[] = {{LV_LADUNG, 11, 9, 10, 3, 1}, {LV_LADUNG, 12, 9, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Y[] = {{LV_LADUNG, 4, 1, 9, 3, 1}, {LV_LADUNG, 19, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Z[] = {{LV_LADUNG, 1, 11, 10, 3, 1}, {LV_LADUNG, 22, 11, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg9[] = {{'A', 2, w9A}, {'B', 2, w9B}, {'X', 3, w9X}, {'Y', 3, w9Y}, {'Z', 3, w9Z}};
#endif
#endif

#if LV_ANZAHL >= 10
/* ---- Level 10: Wasserturm ---- */
static const LvKasten haus10[] = {
  {1, 9, 10, 0, 7, 9, 10}, {1, 13, 14, 0, 7, 9, 10}, {1, 9, 10, 0, 7, 13, 14}, {1, 13, 14, 0, 7, 13, 14},
  {3, 9, 14, 8, 8, 8, 15}, {3, 8, 15, 8, 8, 9, 14}, {2, 9, 14, 9, 11, 8, 15}, {2, 8, 15, 9, 11, 9, 14}, {1, 10, 13, 9, 9, 10, 13},
  {2, 9, 14, 12, 12, 9, 14}, {2, 10, 13, 13, 13, 10, 13}, {2, 11, 12, 14, 14, 11, 12}};
static const LvKasten nachbar10[] = {
  {LV_WAND | 1, 19, 23, 0, 9, 9, 18}, {3, 19, 23, 3, 3, 9, 18}, {3, 19, 23, 7, 7, 9, 18}, {2, 19, 23, 9, 9, 9, 18},
  {LV_WAND | 1, 0, 4, 0, 8, 14, 20}, {3, 0, 4, 3, 3, 14, 20}, {2, 0, 4, 8, 8, 14, 20}, {LV_WAND | 1, 12, 20, 0, 4, 2, 4},
  {3, 12, 20, 4, 4, 2, 4}};
static const LvSand sand10[] = {{-8, 15, -8, 7}, {-8, 7, 8, 15}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w10A[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_HAMMER, 9, 1, 13, 3, 2}, {LV_HAMMER, 13, 1, 9, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10B[] = {{LV_HAMMER, 9, 1, 13, 3, 2}, {LV_HAMMER, 13, 1, 9, 3, 2}, {LV_KANONE, 9, 1, 9, 3, 1}};
static const LvSchritt w10X[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_LADUNG, 9, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10V[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_LADUNG, 13, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10Y[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg10[] = {{'A', 4, w10A}, {'B', 3, w10B}, {'X', 3, w10X}, {'V', 3, w10V}, {'Y', 2, w10Y}};
#endif
#endif

#if LV_ANZAHL >= 11
/* ---- Level 11: Kirche ---- */
static const LvKasten haus11[] = {
  {LV_WAND | 1, 2, 5, 0, 11, 8, 11}, {3, 2, 5, 10, 11, 8, 11}, {2, 2, 5, 12, 12, 8, 11}, {2, 3, 4, 13, 15, 9, 10},
  {LV_WAND | 1, 7, 20, 0, 4, 6, 13}, {4, 8, 9, 1, 4, 6, 6}, {4, 11, 12, 1, 4, 6, 6}, {4, 14, 15, 1, 4, 6, 6},
  {4, 17, 18, 1, 4, 6, 6}, {4, 8, 9, 1, 4, 13, 13}, {4, 11, 12, 1, 4, 13, 13}, {4, 14, 15, 1, 4, 13, 13},
  {4, 17, 18, 1, 4, 13, 13}, {0, 7, 7, 0, 3, 9, 10}, {4, 20, 20, 1, 4, 8, 11}, {2, 7, 20, 5, 5, 6, 13}, {2, 7, 20, 6, 6, 7, 12},
  {2, 7, 20, 7, 7, 8, 11}, {2, 7, 20, 8, 8, 9, 10}};
static const LvKasten nachbar11[] = {
  {1, 0, 1, 0, 5, 15, 20}};
static const LvSand sand11[] = {{2, 20, 6, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w11A[] = {{LV_LADUNG, 5, 1, 8, 3, 1}, {LV_LADUNG, 5, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11B[] = {{LV_LADUNG, 5, 2, 8, 3, 1}, {LV_LADUNG, 5, 2, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11C[] = {{LV_LADUNG, 5, 5, 8, 3, 1}, {LV_LADUNG, 5, 5, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11X[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_LADUNG, 2, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11Y[] = {{LV_LADUNG, 8, 1, 6, 3, 1}, {LV_LADUNG, 17, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg11[] = {{'A', 3, w11A}, {'B', 3, w11B}, {'C', 3, w11C}, {'X', 3, w11X}, {'Y', 3, w11Y}};
#endif
#endif

#if LV_ANZAHL >= 12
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
static const LvSchritt w12A[] = {{LV_LADUNG, 5, 1, 9, 3, 1}, {LV_LADUNG, 5, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12B[] = {{LV_LADUNG, 5, 1, 9, 3, 1}, {LV_HAMMER, 5, 1, 13, 3, 2}, {LV_HAMMER, 5, 1, 14, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12X[] = {{LV_LADUNG, 18, 1, 9, 3, 1}, {LV_LADUNG, 18, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12Y[] = {{LV_LADUNG, 11, 1, 9, 3, 1}, {LV_LADUNG, 11, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg12[] = {{'A', 3, w12A}, {'B', 4, w12B}, {'X', 3, w12X}, {'Y', 3, w12Y}};
#endif
#endif

#if LV_ANZAHL >= 13
/* ---- Level 13: Marktplatz ---- */
static const LvKasten haus13[] = {
  {LV_WAND | 1, 2, 5, 0, 13, 9, 12}, {3, 2, 5, 12, 13, 9, 12}, {2, 2, 5, 14, 14, 9, 12}, {1, 7, 7, 0, 2, 7, 14},
  {1, 10, 10, 0, 2, 7, 7}, {1, 13, 13, 0, 2, 7, 7}, {1, 10, 10, 0, 2, 14, 14}, {1, 13, 13, 0, 2, 14, 14},
  {1, 15, 15, 0, 2, 7, 14}, {4, 8, 9, 0, 2, 7, 7}, {4, 11, 12, 0, 2, 7, 7}, {4, 14, 14, 0, 2, 7, 7}, {4, 8, 9, 0, 2, 14, 14},
  {4, 11, 12, 0, 2, 14, 14}, {4, 14, 14, 0, 2, 14, 14}, {4, 15, 15, 0, 2, 9, 12}, {2, 7, 15, 3, 3, 7, 14},
  {LV_WAND | 1, 7, 15, 4, 6, 7, 14}, {4, 8, 9, 5, 6, 7, 7}, {4, 11, 12, 5, 6, 7, 7}, {4, 8, 9, 5, 6, 14, 14},
  {4, 11, 12, 5, 6, 14, 14}, {2, 7, 15, 7, 7, 7, 14}, {2, 7, 15, 8, 8, 8, 13}, {2, 15, 15, 0, 1, 10, 11},
  {1, 17, 17, 0, 5, 8, 9}, {1, 22, 22, 0, 5, 8, 9}, {1, 17, 17, 0, 5, 12, 13}, {1, 22, 22, 0, 5, 12, 13},
  {3, 17, 22, 6, 6, 8, 13}, {2, 17, 22, 7, 9, 8, 13}, {1, 19, 20, 7, 8, 10, 11}, {2, 18, 21, 10, 10, 9, 12},
  {2, 19, 20, 11, 11, 10, 11}, {1, 1, 1, 0, 2, 14, 20}, {1, 4, 4, 0, 2, 14, 14}, {1, 6, 6, 0, 2, 14, 20},
  {1, 4, 4, 0, 2, 20, 20}, {4, 2, 3, 0, 2, 14, 14}, {4, 5, 5, 0, 2, 14, 14}, {4, 2, 3, 0, 2, 20, 20}, {2, 1, 6, 3, 3, 14, 20},
  {LV_WAND | 1, 1, 6, 4, 5, 14, 20}, {2, 1, 6, 6, 6, 14, 20}, {2, 8, 9, 0, 0, 5, 5}, {2, 11, 12, 0, 0, 5, 5},
  {2, 19, 20, 0, 0, 10, 10}, {2, 0, 1, 0, 0, 10, 10}};
static const LvKasten nachbar13[] = {
  };
static const LvSand sand13[] = {{0, 22, 5, 20}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w13A[] = {{LV_LADUNG, 5, 1, 9, 3, 1}, {LV_LADUNG, 5, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13B[] = {{LV_LADUNG, 2, 1, 12, 3, 1}, {LV_LADUNG, 5, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13C[] = {{LV_LADUNG, 5, 2, 9, 3, 1}, {LV_LADUNG, 5, 2, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13X[] = {{LV_LADUNG, 2, 1, 9, 3, 1}, {LV_LADUNG, 2, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13Y[] = {{LV_LADUNG, 3, 1, 9, 3, 1}, {LV_LADUNG, 4, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13Z[] = {{LV_LADUNG, 2, 1, 9, 3, 1}, {LV_LADUNG, 5, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg13[] = {{'A', 3, w13A}, {'B', 3, w13B}, {'C', 3, w13C}, {'X', 3, w13X}, {'Y', 3, w13Y}, {'Z', 3, w13Z}};
#endif
#endif

#if LV_ANZAHL >= 14
/* ---- Level 14: Der Wasserturm ---- */
static const LvKasten haus14[] = {
  {5, 9, 9, 0, 7, 11, 11}, {5, 14, 14, 0, 7, 11, 11}, {5, 9, 9, 0, 7, 16, 16}, {5, 14, 14, 0, 7, 16, 16},
  {3, 8, 15, 8, 8, 10, 17}, {LV_WAND | 1, 8, 15, 9, 10, 10, 17}, {2, 8, 15, 11, 11, 10, 17}};
static const LvKasten nachbar14[] = {
  {LV_WAND | 1, 19, 23, 0, 7, 10, 17}, {3, 19, 23, 3, 3, 10, 17}, {2, 19, 23, 7, 7, 10, 17}, {LV_WAND | 4, 2, 15, 0, 2, 3, 5},
  {4, 2, 15, 2, 2, 3, 5}};
static const LvSand sand14[] = {{-5, 7, 7, 20}};
static const LvStab stab14[] = {
  {1, 9, 4, 11, 14, 0, 11}, {1, 14, 4, 11, 9, 0, 11}, {1, 9, 4, 16, 14, 0, 16}, {1, 14, 4, 16, 9, 0, 16},
  {1, 9, 4, 11, 9, 0, 16}, {1, 9, 4, 16, 9, 0, 11}, {1, 14, 4, 11, 14, 0, 16}, {1, 14, 4, 16, 14, 0, 11},
  {1, 9, 7, 11, 14, 4, 11}, {1, 14, 7, 11, 9, 4, 11}, {1, 9, 7, 16, 14, 4, 16}, {1, 14, 7, 16, 9, 4, 16},
  {1, 9, 7, 11, 9, 4, 16}, {1, 9, 7, 16, 9, 4, 11}, {1, 14, 7, 11, 14, 4, 16}, {1, 14, 7, 16, 14, 4, 11}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w14A[] = {{LV_SCHNITT, 9, 7, 11, 12, 1}, {LV_SCHNITT, 9, 7, 16, 13, 1}, {LV_SCHNITT, 9, 4, 11, 4, 1}, {LV_SCHNITT, 9, 4, 16, 5, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14X[] = {{LV_BRENNER, 9, 1, 11, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14Y[] = {{LV_SCHNITT, 9, 4, 11, 4, 1}, {LV_SCHNITT, 9, 4, 16, 5, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14Z[] = {{LV_SCHNITT, 9, 7, 11, 8, 1}, {LV_SCHNITT, 14, 7, 11, 9, 1}, {LV_SCHNITT, 9, 4, 11, 0, 1}, {LV_SCHNITT, 14, 4, 11, 1, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14W[] = {{LV_SCHNITT, 14, 7, 11, 14, 1}, {LV_SCHNITT, 14, 7, 16, 15, 1}, {LV_SCHNITT, 14, 4, 11, 6, 1}, {LV_SCHNITT, 14, 4, 16, 7, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg14[] = {{'A', 5, w14A}, {'X', 2, w14X}, {'Y', 3, w14Y}, {'Z', 5, w14Z}, {'W', 5, w14W}};
#endif
#endif

#if LV_ANZAHL >= 15
/* ---- Level 15: Die Winde ---- */
static const LvKasten haus15[] = {
  {3, 6, 16, 5, 5, 9, 14}, {3, 6, 16, 10, 10, 9, 14}, {5, 6, 6, 0, 10, 9, 9}, {5, 11, 11, 0, 10, 9, 9}, {5, 16, 16, 0, 10, 9, 9},
  {5, 6, 6, 0, 10, 14, 14}, {5, 11, 11, 0, 10, 14, 14}, {5, 16, 16, 0, 10, 14, 14}, {5, 6, 16, 5, 5, 9, 9},
  {5, 6, 16, 5, 5, 14, 14}, {5, 6, 16, 10, 10, 9, 9}, {5, 6, 16, 10, 10, 14, 14}, {5, 6, 6, 10, 10, 9, 14},
  {5, 16, 16, 10, 10, 9, 14}, {LV_WAND | 1, 6, 16, 11, 11, 9, 14}};
static const LvKasten nachbar15[] = {
  {LV_WAND | 1, 19, 23, 0, 7, 9, 14}, {3, 19, 23, 3, 3, 9, 14}, {2, 19, 23, 7, 7, 9, 14}};
static const LvSand sand15[] = {{-7, 5, 6, 17}};
static const LvStab stab15[] = {
  {1, 6, 5, 9, 11, 0, 9}, {1, 11, 5, 9, 6, 0, 9}, {1, 6, 5, 14, 11, 0, 14}, {1, 11, 5, 14, 6, 0, 14}, {1, 6, 10, 9, 11, 5, 9},
  {1, 11, 10, 9, 6, 5, 9}, {1, 6, 10, 14, 11, 5, 14}, {1, 11, 10, 14, 6, 5, 14}, {1, 6, 5, 9, 6, 0, 14},
  {1, 6, 5, 14, 6, 0, 9}, {1, 16, 5, 9, 16, 0, 14}, {1, 16, 5, 14, 16, 0, 9}, {1, 6, 10, 9, 6, 5, 14}, {1, 6, 10, 14, 6, 5, 9},
  {1, 16, 10, 9, 16, 5, 14}, {1, 16, 10, 14, 16, 5, 9}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w15A[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15B[] = {{LV_SCHNITT, 6, 5, 9, 0, 1}, {LV_SCHNITT, 6, 5, 14, 2, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15X[] = {{LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15Y[] = {{LV_SCHNITT, 11, 10, 9, 5, 1}, {LV_SCHNITT, 11, 10, 14, 7, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15Z[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15W[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 6, 11, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15V[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 16, 10, 11, 1, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg15[] = {{'A', 4, w15A}, {'B', 4, w15B}, {'X', 2, w15X}, {'Y', 4, w15Y}, {'Z', 3, w15Z}, {'W', 4, w15W}, {'V', 4, w15V}};
#endif
#endif

#if LV_ANZAHL >= 16
/* ---- Level 16: Das Haengedach ---- */
static const LvKasten haus16[] = {
  {5, 7, 7, 0, 7, 9, 9}, {5, 7, 7, 0, 7, 14, 14}, {5, 11, 11, 0, 7, 9, 9}, {5, 11, 11, 0, 7, 14, 14}, {3, 6, 12, 8, 8, 9, 14},
  {5, 7, 14, 8, 8, 9, 9}, {5, 7, 14, 8, 8, 14, 14}, {LV_WAND | 1, 6, 11, 9, 11, 9, 14}, {1, 19, 19, 0, 4, 9, 14},
  {3, 13, 19, 5, 5, 9, 14}};
static const LvKasten nachbar16[] = {
  };
static const LvSand sand16[] = {{-7, 5, 6, 17}};
static const LvStab stab16[] = {
  {1, 7, 7, 9, 11, 3, 9}, {1, 11, 7, 9, 7, 3, 9}, {1, 7, 7, 14, 11, 3, 14}, {1, 11, 7, 14, 7, 3, 14}, {1, 7, 3, 9, 11, 0, 9},
  {1, 11, 3, 9, 7, 0, 9}, {1, 7, 3, 14, 11, 0, 14}, {1, 11, 3, 14, 7, 0, 14}, {1, 7, 7, 9, 7, 3, 14}, {1, 7, 7, 14, 7, 3, 9},
  {1, 11, 7, 9, 11, 3, 14}, {1, 11, 7, 14, 11, 3, 9}, {1, 7, 3, 9, 7, 0, 14}, {1, 7, 3, 14, 7, 0, 9}, {1, 11, 3, 9, 11, 0, 14},
  {1, 11, 3, 14, 11, 0, 9}, {0, 14, 8, 9, 14, 5, 9}, {0, 14, 8, 14, 14, 5, 14}};
static const LvKasten rette16[] = {{1, 13, 19, 5, 5, 9, 14}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w16A[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16B[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_SCHNITT, 14, 8, 14, 17, 1},
  {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16X[] = {{LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16Y[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16Z[] = {{LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_SCHNITT, 14, 8, 14, 17, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16W[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0},
  {LV_FORT, 14, 5, 9, 0, 1}, {LV_FORT, 14, 5, 14, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16V[] = {{LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg16[] = {{'A', 4, w16A}, {'B', 6, w16B}, {'X', 2, w16X}, {'Y', 3, w16Y}, {'Z', 4, w16Z}, {'W', 7, w16W}, {'V', 2, w16V}};
#endif
#endif

#if LV_ANZAHL >= 17
/* ---- Level 17: Die haengende Halle ---- */
static const LvKasten haus17[] = {
  {5, 6, 6, 0, 8, 8, 8}, {5, 11, 11, 0, 8, 8, 8}, {5, 16, 16, 0, 8, 8, 8}, {5, 6, 6, 0, 8, 15, 15}, {5, 11, 11, 0, 8, 15, 15},
  {5, 16, 16, 0, 8, 15, 15}, {5, 6, 16, 9, 9, 8, 8}, {5, 6, 16, 9, 9, 15, 15}, {5, 8, 8, 9, 9, 9, 14}, {5, 11, 11, 9, 9, 9, 14},
  {5, 14, 14, 9, 9, 9, 14}, {3, 8, 14, 4, 4, 10, 13}, {LV_WAND | 1, 8, 14, 5, 6, 10, 13}};
static const LvKasten nachbar17[] = {
  {LV_WAND | 1, 18, 22, 0, 3, 9, 14}, {3, 18, 22, 3, 3, 9, 14}};
static const LvSand sand17[] = {{-5, 5, 5, 18}};
static const LvStab stab17[] = {
  {1, 6, 8, 8, 6, 4, 15}, {1, 6, 4, 8, 6, 0, 15}, {1, 6, 8, 15, 6, 4, 8}, {1, 6, 4, 15, 6, 0, 8}, {1, 16, 8, 8, 16, 4, 15},
  {1, 16, 4, 8, 16, 0, 15}, {1, 16, 8, 15, 16, 4, 8}, {1, 16, 4, 15, 16, 0, 8}, {1, 6, 8, 8, 11, 4, 8}, {1, 6, 4, 8, 11, 0, 8},
  {1, 11, 8, 8, 6, 4, 8}, {1, 11, 4, 8, 6, 0, 8}, {1, 6, 8, 15, 11, 4, 15}, {1, 6, 4, 15, 11, 0, 15}, {1, 11, 8, 15, 6, 4, 15},
  {1, 11, 4, 15, 6, 0, 15}, {0, 8, 9, 10, 8, 4, 10}, {0, 8, 9, 13, 8, 4, 13}, {0, 11, 9, 10, 11, 4, 10},
  {0, 11, 9, 13, 11, 4, 13}, {0, 14, 9, 10, 14, 4, 10}, {0, 14, 9, 13, 14, 4, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w17A[] = {{LV_SCHNITT, 8, 9, 10, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17B[] = {{LV_SCHNITT, 14, 9, 13, 21, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17X[] = {{LV_SCHNITT, 11, 9, 10, 18, 1}, {LV_SCHNITT, 11, 9, 13, 19, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17Y[] = {{LV_SCHNITT, 6, 8, 8, 0, 1}, {LV_SCHNITT, 6, 8, 15, 2, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg17[] = {{'A', 2, w17A}, {'B', 2, w17B}, {'X', 3, w17X}, {'Y', 3, w17Y}};
#endif
#endif

#ifndef LV_OHNE_WEGE
#define WEGE(nr, n) n
#define WEG(nr) weg##nr
#else
#define WEGE(nr, n) 0
#define WEG(nr) 0
#endif
const LvLevel LV[LV_ANZAHL] = {
#if LV_ANZAHL >= 1
  {9, 3, 1, WEGE(1, 3), haus1, nachbar1, sand1, WEG(1), 0, 0, 24, 6, 0, 0, 5, 0, 70, 14, 4, 1, 2, -400, 100, 29, 21, 12, 12, 0, 488, 4672, 294, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 2
  {13, 3, 1, WEGE(2, 4), haus2, nachbar2, sand2, WEG(2), 0, 0, 28, 0, 2, 0, 5, 0, 70, 18, 7, 1, 2, -400, 100, 29, 19, 11, 14, 0, 592, 5852, 406, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 3
  {1, 6, 1, WEGE(3, 4), haus3, nachbar3, sand3, WEG(3), 0, 0, 20, 0, 2, 0, 5, 0, 75, 9, 14, 1, 11, -400, 100, 32, 30, 14, 27, 0, 256, 4096, 517, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 4
  {7, 8, 1, WEGE(4, 5), haus4, nachbar4, sand4, WEG(4), 0, 0, 12, 0, 4, 0, 5, 0, 90, 24, 8, 1, 6, -400, 230, 25, 25, 10, 18, 0, 312, 3168, 412, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 5
  {10, 3, 1, WEGE(5, 3), haus5, nachbar5, sand5, WEG(5), 0, 0, 36, 0, 2, 0, 5, 0, 70, 20, 2, 0, 1, -400, 100, 26, 21, 8, 12, 0, 504, 7668, 350, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 6
  {4, 11, 2, WEGE(6, 7), haus6, nachbar6, sand6, WEG(6), 0, 0, 0, 0, 4, 1, 5, 0, 70, 18, 11, 1, 9, -400, 100, 25, 29, 11, 23, 0, 240, 4104, 826, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 7
  {8, 3, 1, WEGE(7, 5), haus7, nachbar7, sand7, WEG(7), 0, 0, 4, 0, 1, 0, 5, 1, 60, 9, 7, 5, 1, -400, 100, 25, 21, 8, 11, 0, 464, 6336, 288, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 8
  {15, 4, 1, WEGE(8, 5), haus8, nachbar8, sand8, WEG(8), 0, 0, 20, 2, 3, 0, 5, 0, 80, 26, 5, 5, 0, -400, 100, 32, 16, 12, 12, 0, 778, 6936, 525, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 9
  {21, 2, 1, WEGE(9, 5), haus9, nachbar9, sand9, WEG(9), 0, 0, 20, 2, 2, 0, 5, 0, 70, 9, 11, 9, 10, -400, 100, 32, 24, 12, 23, 0, 470, 7760, 72, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 10
  {12, 9, 2, WEGE(10, 5), haus10, nachbar10, sand10, WEG(10), 0, 0, 20, 2, 2, 0, 5, 0, 75, 10, 10, 9, 8, -400, 100, 31, 28, 14, 24, 0, 424, 4384, 649, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 11
  {19, 1, 1, WEGE(11, 5), haus11, nachbar11, sand11, WEG(11), 0, 0, 20, 2, 2, 0, 5, 0, 70, 12, 2, 1, 8, -400, 100, 35, 23, 14, 20, 0, 652, 5744, 72, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 12
  {15, 3, 1, WEGE(12, 4), haus12, nachbar12, sand12, WEG(12), 0, 0, 20, 0, 2, 0, 5, 0, 75, 12, 12, 1, 9, -400, 100, 32, 27, 14, 24, 0, 776, 4640, 274, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 13
  {48, 0, 1, WEGE(13, 6), haus13, nachbar13, sand13, WEG(13), 0, 0, 0, 0, 3, 0, 5, 0, 70, 18, 5, 1, 9, -400, 100, 40, 23, 14, 26, 0, 981, 9842, 0, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 14
  {7, 5, 1, WEGE(14, 5), haus14, nachbar14, sand14, WEG(14), 0, 0, 0, 0, 0, 0, 5, 0, 70, 8, 9, 7, 11, -400, 100, 27, 28, 11, 28, 0, 216, 2624, 314, stab14, 16, 0, 0},
#endif
#if LV_ANZAHL >= 15
  {15, 3, 1, WEGE(15, 7), haus15, nachbar15, sand15, WEG(15), 0, 0, 0, 0, 0, 0, 5, 0, 60, 12, 11, 5, 9, -400, 100, 27, 27, 11, 24, 0, 216, 2716, 168, stab15, 16, 0, 0},
#endif
#if LV_ANZAHL >= 16
  {10, 0, 1, WEGE(16, 7), haus16, nachbar16, sand16, WEG(16), 0, 0, 0, 0, 0, 0, 5, 0, 50, 22, 14, 5, 9, -400, 100, 26, 26, 11, 24, 0, 210, 3168, 0, stab16, 18, rette16, 1},
#endif
#if LV_ANZAHL >= 17
  {13, 2, 1, WEGE(17, 4), haus17, nachbar17, sand17, WEG(17), 0, 0, 0, 0, 0, 0, 5, 0, 60, 2, 8, 9, 10, -400, 100, 25, 26, 9, 24, 0, 158, 1700, 84, stab17, 22, 0, 0},
#endif
};
#endif
