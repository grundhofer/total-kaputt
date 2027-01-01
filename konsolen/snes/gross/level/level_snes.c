/* Erzeugt von erzeuge.mjs aus LISTEN.md. Nicht von Hand aendern. */
#include "level.h"
#if ST_PROFIL == ST_PROFIL_SNES

/* ---- Level 1: Auf vier Beinen ---- */
static const LvKasten haus1[] = {
  {1, 2, 3, 0, 2, 9, 10}, {1, 6, 7, 0, 2, 9, 10}, {1, 2, 3, 0, 2, 13, 14}, {1, 6, 7, 0, 2, 13, 14}, {3, 2, 7, 3, 3, 9, 14},
  {LV_WAND | 1, 2, 7, 4, 6, 9, 14}, {2, 2, 7, 7, 7, 9, 14}};
static const LvKasten nachbar1[] = {
  {LV_WAND | 1, 11, 14, 0, 4, 10, 14}, {3, 11, 14, 4, 4, 10, 14}};
static const LvSand sand1[] = {{-1, 10, 0, 8}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w1A[] = {{LV_HAMMER, 2, 1, 9, 3, 2}, {LV_HAMMER, 3, 1, 9, 3, 2}, {LV_HAMMER, 2, 1, 10, 3, 2}, {LV_HAMMER, 3, 1, 10, 3, 2},
  {LV_HAMMER, 6, 1, 9, 3, 2}, {LV_HAMMER, 7, 1, 9, 3, 2}, {LV_HAMMER, 7, 1, 10, 3, 2}};
static const LvSchritt w1B[] = {{LV_KANONE, 2, 1, 9, 3, 1}, {LV_KANONE, 3, 1, 9, 3, 1}, {LV_HAMMER, 6, 1, 9, 3, 2}, {LV_HAMMER, 7, 1, 9, 3, 2},
  {LV_HAMMER, 7, 1, 10, 3, 2}};
static const LvSchritt w1X[] = {{LV_HAMMER, 6, 1, 9, 3, 2}, {LV_HAMMER, 7, 1, 9, 3, 2}, {LV_HAMMER, 6, 1, 10, 3, 2}, {LV_HAMMER, 7, 1, 10, 3, 2},
  {LV_HAMMER, 6, 1, 13, 3, 2}, {LV_HAMMER, 7, 1, 13, 3, 2}, {LV_HAMMER, 6, 1, 14, 3, 2}, {LV_HAMMER, 7, 1, 14, 3, 2}};
static const LvWeg weg1[] = {{'A', 7, w1A}, {'B', 5, w1B}, {'X', 8, w1X}};
#endif

/* ---- Level 2: Laden ---- */
static const LvKasten haus2[] = {
  {LV_WAND | 1, 1, 8, 0, 2, 7, 14}, {0, 2, 3, 0, 2, 7, 7}, {0, 6, 7, 0, 2, 7, 7}, {4, 2, 3, 0, 2, 7, 7},
  {4, 6, 7, 0, 2, 7, 7}, {2, 1, 8, 3, 3, 7, 14}, {LV_WAND | 2, 1, 8, 4, 6, 7, 14}, {4, 2, 3, 5, 5, 7, 7},
  {4, 6, 7, 5, 5, 7, 7}, {4, 8, 8, 5, 5, 10, 11}, {2, 1, 8, 7, 7, 7, 14}};
static const LvKasten nachbar2[] = {
  {LV_WAND | 1, 11, 14, 0, 4, 9, 13}, {3, 11, 14, 4, 4, 9, 13}};
static const LvSand sand2[] = {{-2, 10, -2, 6}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w2A[] = {{LV_LADUNG, 1, 1, 9, 3, 1}, {LV_LADUNG, 8, 1, 9, 3, 1}, {LV_HAMMER, 4, 1, 7, 3, 2}, {LV_HAMMER, 5, 1, 7, 3, 2},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2B[] = {{LV_HAMMER, 4, 1, 7, 3, 2}, {LV_HAMMER, 5, 1, 7, 3, 2}, {LV_HAMMER, 1, 1, 7, 3, 2}, {LV_LADUNG, 1, 1, 10, 3, 1},
  {LV_LADUNG, 8, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2P[] = {{LV_HAMMER, 1, 1, 7, 3, 2}, {LV_HAMMER, 8, 1, 7, 3, 2}, {LV_HAMMER, 4, 1, 7, 3, 2}, {LV_HAMMER, 5, 1, 7, 3, 2}};
static const LvSchritt w2X[] = {{LV_LADUNG, 8, 1, 9, 3, 1}, {LV_LADUNG, 8, 1, 13, 3, 1}, {LV_LADUNG, 7, 1, 14, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2Q[] = {{LV_LADUNG, 1, 1, 8, 3, 1}, {LV_LADUNG, 8, 1, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg2[] = {{'A', 5, w2A}, {'B', 6, w2B}, {'P', 4, w2P}, {'X', 4, w2X}, {'Q', 3, w2Q}};
#endif

/* ---- Level 3: Schornstein ---- */
static const LvKasten haus3[] = {
  {LV_WAND | 1, 6, 9, 0, 7, 10, 13}};
static const LvKasten nachbar3[] = {
  {LV_WAND | 1, 11, 13, 0, 4, 9, 14}, {3, 11, 13, 4, 4, 9, 14}, {1, 4, 9, 0, 1, 5, 6}};
static const LvSand sand3[] = {{-3, 5, 7, 16}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w3A[] = {{LV_LADUNG, 6, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3B[] = {{LV_HAMMER, 6, 1, 10, 3, 2}, {LV_LADUNG, 6, 1, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3X[] = {{LV_LADUNG, 9, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3Y[] = {{LV_LADUNG, 6, 1, 10, 3, 1}, {LV_LADUNG, 9, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg3[] = {{'A', 2, w3A}, {'B', 3, w3B}, {'X', 3, w3X}, {'Y', 3, w3Y}};
#endif

/* ---- Level 4: Luecke ---- */
static const LvKasten haus4[] = {
  {1, 3, 4, 0, 2, 7, 8}, {1, 8, 9, 0, 2, 7, 8}, {1, 5, 7, 0, 2, 10, 11}, {2, 3, 9, 3, 3, 6, 11}, {LV_WAND | 2, 3, 9, 4, 6, 6, 11},
  {2, 3, 9, 7, 7, 6, 11}};
static const LvKasten nachbar4[] = {
  {LV_WAND | 1, 12, 14, 0, 4, 6, 12}, {3, 12, 14, 4, 4, 6, 12}, {1, 3, 9, 0, 2, 14, 14}, {1, 0, 0, 0, 2, 6, 11},
  {1, 3, 9, 0, 1, 3, 3}};
static const LvSand sand4[] = {{3, 9, 6, 11}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w4A[] = {{LV_LADUNG, 3, 1, 7, 3, 1}, {LV_LADUNG, 9, 1, 7, 3, 1}, {LV_LADUNG, 6, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4B[] = {{LV_LADUNG, 4, 0, 7, 3, 1}, {LV_LADUNG, 7, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4X[] = {{LV_LADUNG, 3, 1, 7, 3, 1}, {LV_LADUNG, 9, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4W[] = {{LV_LADUNG, 6, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4Y[] = {{LV_LADUNG, 3, 1, 7, 3, 1}, {LV_LADUNG, 6, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4V[] = {{LV_LADUNG, 3, 1, 7, 3, 1}, {LV_LADUNG, 9, 1, 7, 3, 1}, {LV_LADUNG, 6, 1, 11, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg4[] = {{'A', 4, w4A}, {'B', 3, w4B}, {'X', 3, w4X}, {'W', 2, w4W}, {'Y', 3, w4Y}, {'V', 4, w4V}};
#endif

/* ---- Level 5: Pfeiler ---- */
static const LvKasten haus5[] = {
  {3, 1, 2, 0, 2, 7, 8}, {3, 7, 8, 0, 2, 7, 8}, {LV_WAND | 3, 1, 8, 0, 2, 12, 14}, {3, 1, 8, 3, 3, 7, 14},
  {LV_WAND | 3, 1, 8, 4, 5, 7, 14}, {4, 2, 3, 5, 5, 7, 7}, {4, 6, 7, 5, 5, 7, 7}, {4, 8, 8, 5, 5, 10, 11},
  {2, 1, 8, 6, 6, 7, 14}};
static const LvKasten nachbar5[] = {
  {LV_WAND | 1, 11, 14, 0, 4, 9, 13}, {3, 11, 14, 4, 4, 9, 13}};
static const LvSand sand5[] = {{-2, 10, -1, 6}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w5X[] = {{LV_LADUNG, 1, 1, 7, 3, 1}, {LV_LADUNG, 8, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w5A[] = {{LV_HAMMER, 2, 0, 7, 3, 2}, {LV_HAMMER, 1, 0, 8, 3, 2}, {LV_HAMMER, 7, 0, 7, 3, 2}, {LV_HAMMER, 8, 0, 8, 3, 2},
  {LV_LADUNG, 1, 0, 7, 3, 1}, {LV_LADUNG, 8, 0, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w5B[] = {{LV_HAMMER, 2, 0, 7, 3, 2}, {LV_HAMMER, 7, 0, 7, 3, 2}, {LV_LADUNG, 1, 0, 7, 3, 1}, {LV_LADUNG, 8, 0, 7, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg5[] = {{'X', 3, w5X}, {'A', 7, w5A}, {'B', 5, w5B}};
#endif

/* ---- Level 6: Falten ---- */
static const LvKasten haus6[] = {
  {LV_WAND | 1, 4, 7, 0, 7, 7, 10}, {3, 4, 7, 6, 7, 7, 10}};
static const LvKasten nachbar6[] = {
  {LV_WAND | 1, 11, 14, 0, 4, 8, 14}, {3, 11, 14, 4, 4, 8, 14}, {1, 2, 9, 0, 4, 13, 14}, {1, 0, 1, 0, 2, 6, 11},
  {1, 4, 7, 0, 1, 3, 4}};
static const LvSand sand6[] = {{2, 3, 7, 10}, {8, 10, 7, 10}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w6A[] = {{LV_LADUNG, 4, 4, 9, 3, 1}, {LV_LADUNG, 6, 0, 7, 3, 3}, {LV_LADUNG, 7, 0, 10, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6B[] = {{LV_LADUNG, 5, 3, 10, 3, 1}, {LV_LADUNG, 4, 1, 7, 3, 3}, {LV_LADUNG, 7, 1, 8, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6V[] = {{LV_LADUNG, 4, 5, 8, 3, 1}, {LV_LADUNG, 4, 5, 9, 3, 1}, {LV_LADUNG, 7, 1, 8, 3, 2}, {LV_LADUNG, 7, 1, 9, 3, 2},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6X[] = {{LV_LADUNG, 4, 1, 8, 3, 1}, {LV_LADUNG, 4, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Y[] = {{LV_LADUNG, 4, 5, 8, 3, 1}, {LV_LADUNG, 4, 5, 9, 3, 1}, {LV_LADUNG, 7, 1, 8, 3, 1}, {LV_LADUNG, 7, 1, 9, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Z[] = {{LV_LADUNG, 7, 1, 8, 3, 1}, {LV_LADUNG, 7, 1, 9, 3, 1}, {LV_LADUNG, 4, 5, 8, 3, 3}, {LV_LADUNG, 4, 5, 9, 3, 3},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6W[] = {{LV_LADUNG, 4, 1, 10, 3, 1}, {LV_LADUNG, 7, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg6[] = {{'A', 4, w6A}, {'B', 4, w6B}, {'V', 5, w6V}, {'X', 3, w6X}, {'Y', 5, w6Y}, {'Z', 5, w6Z}, {'W', 3, w6W}};
#endif

/* ---- Level 7: Speicher ---- */
static const LvKasten haus7[] = {
  {LV_WAND | 3, 1, 8, 0, 2, 13, 14}, {2, 1, 2, 0, 2, 7, 7}, {2, 4, 5, 0, 2, 7, 7}, {2, 7, 8, 0, 2, 7, 7},
  {3, 1, 8, 3, 3, 7, 14}, {LV_WAND | 3, 1, 8, 4, 5, 7, 14}, {2, 1, 8, 6, 6, 7, 14}};
static const LvKasten nachbar7[] = {
  {LV_WAND | 1, 11, 14, 0, 4, 9, 13}, {3, 11, 14, 4, 4, 9, 13}};
static const LvSand sand7[] = {{-2, 10, -1, 6}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w7A[] = {{LV_LADUNG, 4, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7B[] = {{LV_HAMMER, 1, 1, 7, 3, 2}, {LV_LADUNG, 5, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7C[] = {{LV_LADUNG, 2, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7X[] = {{LV_HAMMER, 1, 1, 7, 3, 2}, {LV_HAMMER, 2, 1, 7, 3, 2}, {LV_HAMMER, 7, 1, 7, 3, 2}, {LV_HAMMER, 8, 1, 7, 3, 2}};
static const LvWeg weg7[] = {{'A', 2, w7A}, {'B', 3, w7B}, {'C', 2, w7C}, {'X', 4, w7X}};
#endif

/* ---- Level 8: Hotel ---- */
static const LvKasten haus8[] = {
  {1, 0, 1, 0, 2, 5, 6}, {1, 4, 5, 0, 2, 5, 5}, {1, 8, 9, 0, 2, 5, 6}, {1, 0, 1, 0, 2, 9, 10}, {1, 8, 9, 0, 2, 9, 10},
  {LV_WAND | 3, 0, 9, 0, 2, 13, 14}, {3, 0, 9, 3, 3, 5, 14}, {LV_WAND | 2, 0, 9, 4, 5, 5, 14}, {2, 0, 9, 6, 6, 5, 14},
  {4, 1, 2, 5, 5, 5, 5}, {4, 4, 5, 5, 5, 5, 5}, {4, 7, 8, 5, 5, 5, 5}, {4, 9, 9, 5, 5, 7, 8}};
static const LvKasten nachbar8[] = {
  {LV_WAND | 1, 11, 13, 0, 4, 11, 14}, {3, 11, 13, 4, 4, 11, 14}};
static const LvSand sand8[] = {{-3, 10, -3, 4}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w8A[] = {{LV_KANONE, 0, 0, 9, 3, 1}, {LV_HAMMER, 1, 0, 9, 3, 2}, {LV_LADUNG, 2, 3, 5, 3, 1}, {LV_LADUNG, 7, 3, 5, 3, 1},
  {LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8B[] = {{LV_KANONE, 9, 0, 9, 3, 1}, {LV_HAMMER, 8, 0, 9, 3, 2}, {LV_LADUNG, 2, 3, 5, 3, 1}, {LV_LADUNG, 7, 3, 5, 3, 1},
  {LV_LADUNG, 0, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8V[] = {{LV_LADUNG, 0, 1, 5, 3, 1}, {LV_LADUNG, 5, 1, 5, 3, 1}, {LV_LADUNG, 9, 1, 5, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8X[] = {{LV_LADUNG, 9, 1, 5, 3, 1}, {LV_LADUNG, 9, 1, 9, 3, 1}, {LV_LADUNG, 9, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg8[] = {{'A', 6, w8A}, {'B', 6, w8B}, {'V', 4, w8V}, {'X', 4, w8X}};
#endif

/* ---- Level 9: Bruecke ---- */
static const LvKasten haus9[] = {
  {3, 2, 3, 0, 3, 7, 11}, {3, 0, 8, 4, 4, 8, 10}, {1, 0, 1, 5, 7, 8, 10}, {1, 7, 8, 5, 5, 8, 10}};
static const LvKasten nachbar9[] = {
  {1, 1, 3, 0, 0, 6, 6}, {1, 1, 3, 0, 0, 12, 12}, {1, 1, 1, 0, 0, 7, 11}, {1, 4, 9, 0, 1, 14, 14}};
static const LvSand sand9[] = {{9, 17, 6, 12}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w9A[] = {{LV_LADUNG, 0, 6, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9B[] = {{LV_LADUNG, 1, 5, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9X[] = {{LV_LADUNG, 7, 4, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Y[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg9[] = {{'A', 2, w9A}, {'B', 2, w9B}, {'X', 2, w9X}, {'Y', 2, w9Y}};
#endif

/* ---- Level 10: Wasserturm ---- */
static const LvKasten haus10[] = {
  {1, 2, 3, 0, 2, 8, 8}, {1, 6, 7, 0, 2, 8, 8}, {1, 2, 3, 0, 2, 13, 13}, {1, 6, 7, 0, 2, 13, 13}, {3, 2, 7, 3, 3, 8, 13},
  {2, 2, 7, 4, 6, 8, 13}, {1, 4, 5, 4, 5, 10, 11}, {2, 3, 6, 7, 7, 9, 12}};
static const LvKasten nachbar10[] = {
  {LV_WAND | 1, 11, 13, 0, 4, 10, 14}, {3, 11, 13, 4, 4, 10, 14}};
static const LvSand sand10[] = {{-7, 7, -1, 7}, {-7, 1, 8, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w10A[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_HAMMER, 2, 1, 13, 3, 2}, {LV_HAMMER, 6, 1, 8, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10B[] = {{LV_HAMMER, 2, 2, 8, 3, 2}, {LV_LADUNG, 3, 0, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10X[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_LADUNG, 2, 1, 13, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10Y[] = {{LV_LADUNG, 2, 1, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg10[] = {{'A', 4, w10A}, {'B', 3, w10B}, {'X', 3, w10X}, {'Y', 2, w10Y}};
#endif

/* ---- Level 11: Kirche ---- */
static const LvKasten haus11[] = {
  {LV_WAND | 1, 0, 3, 0, 6, 8, 11}, {3, 0, 3, 5, 6, 8, 11}, {2, 0, 3, 7, 7, 8, 11}, {LV_WAND | 1, 5, 9, 0, 2, 7, 12},
  {4, 6, 6, 0, 2, 7, 7}, {4, 8, 8, 0, 2, 7, 7}, {4, 6, 6, 0, 2, 12, 12}, {4, 8, 8, 0, 2, 12, 12}, {2, 5, 9, 3, 3, 7, 12},
  {3, 5, 9, 4, 4, 8, 11}};
static const LvKasten nachbar11[] = {
  {1, 0, 3, 0, 2, 14, 14}};
static const LvSand sand11[] = {{0, 9, 7, 12}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w11A[] = {{LV_LADUNG, 3, 1, 8, 3, 1}, {LV_HAMMER, 3, 1, 11, 3, 2}, {LV_HAMMER, 2, 1, 11, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11B[] = {{LV_LADUNG, 3, 1, 8, 3, 1}, {LV_LADUNG, 3, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11X[] = {{LV_LADUNG, 0, 1, 8, 3, 1}, {LV_LADUNG, 0, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11Y[] = {{LV_LADUNG, 5, 1, 7, 3, 1}, {LV_LADUNG, 9, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg11[] = {{'A', 4, w11A}, {'B', 3, w11B}, {'X', 3, w11X}, {'Y', 3, w11Y}};
#endif

/* ---- Level 12: Silo ---- */
static const LvKasten haus12[] = {
  {1, 1, 2, 0, 1, 10, 13}, {1, 7, 8, 0, 1, 10, 13}, {1, 5, 5, 0, 1, 10, 13}, {2, 1, 8, 2, 2, 10, 13}, {LV_WAND | 2, 1, 4, 3, 6, 10, 13},
  {LV_WAND | 2, 5, 8, 3, 6, 10, 13}, {1, 2, 2, 3, 6, 11, 12}, {2, 1, 8, 7, 7, 10, 13}};
static const LvKasten nachbar12[] = {
  {LV_WAND | 1, 11, 13, 0, 4, 9, 14}, {3, 11, 13, 4, 4, 9, 14}};
static const LvSand sand12[] = {{-8, 0, 7, 16}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w12A[] = {{LV_LADUNG, 1, 1, 11, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12B[] = {{LV_LADUNG, 1, 0, 12, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12X[] = {{LV_LADUNG, 8, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12Y[] = {{LV_LADUNG, 5, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg12[] = {{'A', 2, w12A}, {'B', 2, w12B}, {'X', 2, w12X}, {'Y', 2, w12Y}};
#endif

#ifndef LV_OHNE_WEGE
#define WEGE(nr, n) n
#define WEG(nr) weg##nr
#else
#define WEGE(nr, n) 0
#define WEG(nr) 0
#endif
const LvLevel LV[LV_ANZAHL] = {
  {7, 2, 1, WEGE(1, 3), haus1, nachbar1, sand1, WEG(1), 0, 7, 24, 6, 0, 0, 5, 0, 70, 14, 2, 1, 9, -400, 100, 19, 14, 7, 24, 0, 180, 2592, 76},
  {11, 2, 1, WEGE(2, 5), haus2, nachbar2, sand2, WEG(2), 0, 5, 28, 0, 2, 0, 5, 0, 70, 18, 4, 1, 7, -400, 100, 21, 13, 7, 22, 0, 296, 2012, 76},
  {1, 3, 1, WEGE(3, 4), haus3, nachbar3, sand3, WEG(3), 0, 7, 14, 0, 2, 0, 5, 0, 75, 9, 9, 1, 10, -400, 100, 17, 18, 7, 24, 0, 96, 1536, 98},
  {6, 5, 1, WEGE(4, 6), haus4, nachbar4, sand4, WEG(4), 0, 5, 20, 0, 4, 0, 5, 0, 90, 18, 3, 1, 7, -400, 100, 19, 16, 7, 18, 0, 192, 1272, 138},
  {9, 2, 1, WEGE(5, 3), haus5, nachbar5, sand5, WEG(5), 0, 5, 36, 0, 2, 0, 5, 0, 70, 20, 1, 0, 7, -400, 100, 20, 13, 6, 22, 0, 262, 4108, 76},
  {2, 5, 2, WEGE(6, 7), haus6, nachbar6, sand6, WEG(6), 0, 5, 0, 0, 4, 1, 3, 0, 80, 18, 5, 1, 7, -400, 100, 17, 16, 7, 18, 0, 104, 1792, 232},
  {7, 2, 1, WEGE(7, 4), haus7, nachbar7, sand7, WEG(7), 0, 5, 4, 0, 1, 0, 5, 1, 60, 9, 4, 5, 7, -400, 100, 20, 13, 6, 22, 0, 250, 3688, 76},
  {13, 2, 1, WEGE(8, 4), haus8, nachbar8, sand8, WEG(8), 0, 5, 20, 1, 3, 0, 5, 0, 80, 24, 4, 1, 5, -400, 100, 21, 12, 6, 20, 0, 386, 4736, 52},
  {4, 4, 1, WEGE(9, 4), haus9, nachbar9, sand9, WEG(9), 0, 5, 20, 2, 1, 0, 5, 0, 70, 6, 5, 4, 8, -400, 100, 18, 9, 7, 19, 0, 91, 1724, 23},
  {8, 2, 2, WEGE(10, 4), haus10, nachbar10, sand10, WEG(10), 0, 6, 4, 0, 2, 0, 5, 0, 75, 10, 4, 4, 8, -400, 100, 19, 13, 7, 22, 0, 184, 1696, 63},
  {10, 1, 1, WEGE(11, 4), haus11, nachbar11, sand11, WEG(11), 0, 5, 4, 0, 2, 0, 5, 0, 59, 12, 0, 1, 8, -400, 100, 19, 10, 7, 20, 0, 212, 2880, 12},
  {8, 2, 1, WEGE(12, 4), haus12, nachbar12, sand12, WEG(12), 0, 7, 20, 1, 1, 0, 5, 0, 70, 6, 5, 1, 10, -400, 100, 18, 13, 7, 24, 0, 208, 1408, 74},
};
#endif
