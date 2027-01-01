/* Erzeugt von erzeuge.mjs aus kern2/level/LISTEN.md. Nicht von Hand aendern. */
#include "level.h"
#if ST_PROFIL == ST_PROFIL_PS1

#if LV_ANZAHL >= 1
/* ---- Level 1: Auf vier Beinen ---- */
static const LvKasten haus1[] = {
  {1, 5, 6, 0, 3, 2, 4}, {1, 9, 10, 0, 3, 2, 4}, {1, 5, 6, 0, 3, 7, 9}, {1, 9, 10, 0, 3, 7, 9}, {3, 4, 11, 4, 4, 2, 9},
  {LV_WAND | 2, 4, 11, 5, 8, 2, 9}, {2, 4, 11, 9, 9, 2, 9}, {4, 6, 6, 6, 6, 2, 2}, {4, 9, 9, 6, 6, 2, 2},
  {4, 4, 4, 6, 6, 5, 6}, {4, 11, 11, 6, 6, 5, 6}, {4, 6, 6, 6, 6, 9, 9}, {4, 9, 9, 6, 6, 9, 9}, {LV_WAND | 1, 4, 11, 5, 5, 2, 9}};
static const LvKasten nachbar1[] = {
  {LV_WAND | 1, 14, 20, 0, 6, 2, 9}, {3, 14, 20, 3, 3, 2, 9}, {2, 14, 20, 6, 6, 2, 9}};
static const LvSand sand1[] = {{1, 13, -9, 1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w1A[] = {{LV_HAMMER, 5, 0, 2, 3, 2}, {LV_HAMMER, 6, 0, 2, 3, 2}, {LV_HAMMER, 9, 0, 2, 3, 2}, {LV_HAMMER, 10, 0, 2, 3, 2},
  {LV_HAMMER, 5, 0, 3, 3, 2}, {LV_HAMMER, 10, 0, 3, 3, 2}, {LV_HAMMER, 6, 0, 3, 3, 2}};
static const LvSchritt w1B[] = {{LV_KANONE, 5, 0, 2, 3, 1}, {LV_KANONE, 10, 0, 2, 3, 1}, {LV_HAMMER, 6, 0, 2, 3, 2}, {LV_HAMMER, 9, 0, 2, 3, 2},
  {LV_HAMMER, 6, 0, 3, 3, 2}};
static const LvSchritt w1X[] = {{LV_HAMMER, 9, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 9, 1, 3, 3, 2}, {LV_HAMMER, 10, 1, 3, 3, 2},
  {LV_HAMMER, 9, 1, 4, 3, 2}, {LV_HAMMER, 10, 1, 4, 3, 2}, {LV_HAMMER, 9, 1, 7, 3, 2}, {LV_HAMMER, 10, 1, 7, 3, 2},
  {LV_HAMMER, 9, 1, 8, 3, 2}, {LV_HAMMER, 10, 1, 8, 3, 2}, {LV_HAMMER, 9, 1, 9, 3, 2}, {LV_HAMMER, 10, 1, 9, 3, 2}};
static const LvWeg weg1[] = {{'A', 7, w1A}, {'B', 5, w1B}, {'X', 12, w1X}};
#endif
#endif

#if LV_ANZAHL >= 2
/* ---- Level 2: Laden ---- */
static const LvKasten haus2[] = {
  {1, 2, 3, 0, 3, 2, 11}, {LV_WAND | 1, 2, 11, 0, 3, 2, 11}, {0, 5, 6, 0, 3, 2, 2}, {0, 8, 9, 0, 3, 2, 2},
  {4, 5, 6, 0, 2, 2, 2}, {4, 8, 9, 0, 2, 2, 2}, {3, 2, 11, 4, 4, 2, 11}, {LV_WAND | 2, 2, 11, 5, 9, 2, 11},
  {4, 4, 5, 6, 6, 2, 2}, {4, 8, 9, 6, 6, 2, 2}, {4, 11, 11, 6, 6, 6, 7}, {2, 2, 11, 10, 10, 2, 11}};
static const LvKasten nachbar2[] = {
  {LV_WAND | 1, 15, 21, 0, 7, 2, 11}, {3, 15, 21, 3, 3, 2, 11}, {2, 15, 21, 7, 7, 2, 11}};
static const LvSand sand2[] = {{-1, 14, -10, 1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w2A[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_LADUNG, 11, 1, 5, 3, 1},
  {LV_LADUNG, 2, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2B[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_LADUNG, 2, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w2P[] = {{LV_HAMMER, 2, 1, 2, 3, 2}, {LV_HAMMER, 3, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2},
  {LV_HAMMER, 7, 1, 2, 3, 2}};
static const LvSchritt w2X[] = {{LV_HAMMER, 7, 1, 2, 3, 2}, {LV_HAMMER, 10, 1, 2, 3, 2}, {LV_HAMMER, 11, 1, 2, 3, 2}, {LV_HAMMER, 6, 1, 11, 3, 2},
  {LV_HAMMER, 7, 1, 11, 3, 2}, {LV_LADUNG, 11, 1, 4, 3, 1}, {LV_LADUNG, 11, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg2[] = {{'A', 6, w2A}, {'B', 4, w2B}, {'P', 5, w2P}, {'X', 8, w2X}};
#endif
#endif

#if LV_ANZAHL >= 3
/* ---- Level 3: Schornstein ---- */
static const LvKasten haus3[] = {
  {LV_WAND | 1, 9, 12, 0, 11, 7, 10}};
static const LvKasten nachbar3[] = {
  {LV_WAND | 1, 14, 20, 0, 6, 4, 11}, {3, 14, 20, 3, 3, 4, 11}, {2, 14, 20, 6, 6, 4, 11}, {1, 8, 14, 0, 3, 0, 1}};
static const LvSand sand3[] = {{-4, 8, 4, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w3A[] = {{LV_LADUNG, 9, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3B[] = {{LV_HAMMER, 9, 0, 7, 3, 2}, {LV_HAMMER, 9, 0, 8, 3, 2}, {LV_HAMMER, 9, 0, 9, 3, 2}, {LV_HAMMER, 9, 0, 10, 3, 2}};
static const LvSchritt w3X[] = {{LV_LADUNG, 12, 1, 7, 3, 1}, {LV_LADUNG, 12, 1, 10, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w3Y[] = {{LV_LADUNG, 9, 1, 7, 3, 1}, {LV_LADUNG, 12, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg3[] = {{'A', 2, w3A}, {'B', 4, w3B}, {'X', 3, w3X}, {'Y', 3, w3Y}};
#endif
#endif

#if LV_ANZAHL >= 4
/* ---- Level 4: Luecke ---- */
static const LvKasten haus4[] = {
  {1, 5, 7, 0, 3, 3, 4}, {1, 10, 12, 0, 3, 3, 4}, {1, 5, 7, 0, 3, 7, 8}, {1, 10, 12, 0, 3, 7, 8}, {2, 5, 12, 4, 4, 3, 8},
  {LV_WAND | 2, 5, 12, 5, 9, 3, 8}, {2, 5, 12, 10, 10, 3, 8}};
static const LvKasten nachbar4[] = {
  {LV_WAND | 1, 15, 18, 0, 7, 3, 11}, {3, 15, 18, 3, 3, 3, 11}, {2, 15, 18, 7, 7, 3, 11}, {1, 5, 12, 0, 7, 11, 11},
  {LV_WAND | 1, 0, 2, 0, 7, 3, 8}, {3, 0, 2, 3, 3, 3, 8}, {2, 0, 2, 7, 7, 3, 8}, {1, 5, 12, 0, 2, 0, 0}};
static const LvSand sand4[] = {{5, 12, 3, 8}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w4A[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 3, 3, 1}, {LV_LADUNG, 6, 1, 7, 3, 1}, {LV_LADUNG, 11, 1, 7, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4B[] = {{LV_HAMMER, 5, 1, 3, 3, 2}, {LV_HAMMER, 6, 1, 3, 3, 2}, {LV_HAMMER, 7, 1, 3, 3, 2}, {LV_LADUNG, 11, 0, 3, 3, 1},
  {LV_LADUNG, 6, 0, 7, 3, 1}, {LV_LADUNG, 11, 0, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4X[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 3, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4Y[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w4Z[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 3, 3, 1}, {LV_LADUNG, 6, 1, 7, 3, 3}, {LV_LADUNG, 11, 1, 7, 3, 3},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg4[] = {{'A', 5, w4A}, {'B', 7, w4B}, {'X', 3, w4X}, {'Y', 3, w4Y}, {'Z', 5, w4Z}};
#endif
#endif

#if LV_ANZAHL >= 5
/* ---- Level 5: Pfeiler ---- */
static const LvKasten haus5[] = {
  {3, 2, 3, 0, 3, 1, 3}, {3, 12, 13, 0, 3, 1, 3}, {LV_WAND | 3, 2, 13, 0, 3, 7, 10}, {3, 2, 13, 4, 4, 1, 10},
  {LV_WAND | 3, 2, 13, 5, 6, 1, 10}, {4, 4, 5, 6, 6, 1, 1}, {4, 10, 11, 6, 6, 1, 1}, {4, 13, 13, 6, 6, 5, 6},
  {2, 2, 13, 7, 7, 1, 10}};
static const LvKasten nachbar5[] = {
  {LV_WAND | 1, 16, 22, 0, 6, 3, 9}, {3, 16, 22, 3, 3, 3, 9}, {2, 16, 22, 6, 6, 3, 9}};
static const LvSand sand5[] = {{-1, 15, -8, 0}};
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
  {LV_WAND | 1, 6, 11, 0, 11, 3, 7}, {3, 6, 11, 9, 11, 3, 7}, {3, 6, 6, 0, 2, 3, 3}, {3, 11, 11, 0, 2, 3, 3}};
static const LvKasten nachbar6[] = {
  {LV_WAND | 1, 16, 20, 0, 7, 1, 11}, {3, 16, 20, 3, 3, 1, 11}, {2, 16, 20, 7, 7, 1, 11}, {1, 3, 13, 0, 6, 10, 11},
  {1, 0, 1, 0, 5, 1, 9}, {1, 6, 11, 0, 2, 0, 0}};
static const LvSand sand6[] = {{2, 5, 3, 7}, {12, 15, 3, 7}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w6A[] = {{LV_LADUNG, 6, 7, 3, 3, 1}, {LV_LADUNG, 6, 7, 7, 3, 1}, {LV_LADUNG, 11, 2, 5, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6B[] = {{LV_LADUNG, 11, 7, 3, 3, 1}, {LV_LADUNG, 11, 7, 7, 3, 1}, {LV_LADUNG, 6, 2, 5, 3, 3}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6V[] = {{LV_LADUNG, 6, 7, 3, 3, 1}, {LV_LADUNG, 6, 7, 7, 3, 1}, {LV_LADUNG, 11, 1, 3, 3, 2}, {LV_LADUNG, 11, 1, 7, 3, 2},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6X[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 6, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Y[] = {{LV_LADUNG, 6, 7, 3, 3, 1}, {LV_LADUNG, 6, 7, 7, 3, 1}, {LV_LADUNG, 11, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 7, 3, 1},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6Z[] = {{LV_LADUNG, 11, 1, 3, 3, 1}, {LV_LADUNG, 11, 1, 7, 3, 1}, {LV_LADUNG, 6, 7, 3, 3, 3}, {LV_LADUNG, 6, 7, 7, 3, 3},
  {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w6W[] = {{LV_LADUNG, 6, 1, 7, 3, 1}, {LV_LADUNG, 9, 1, 7, 3, 1}, {LV_LADUNG, 11, 1, 7, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg6[] = {{'A', 4, w6A}, {'B', 4, w6B}, {'V', 5, w6V}, {'X', 3, w6X}, {'Y', 5, w6Y}, {'Z', 5, w6Z}, {'W', 4, w6W}};
#endif
#endif

#if LV_ANZAHL >= 7
/* ---- Level 7: Speicher ---- */
static const LvKasten haus7[] = {
  {LV_WAND | 3, 2, 13, 0, 3, 8, 9}, {2, 2, 3, 0, 3, 1, 2}, {2, 7, 8, 0, 3, 1, 1}, {2, 12, 13, 0, 3, 1, 2},
  {3, 2, 13, 4, 4, 1, 9}, {LV_WAND | 3, 2, 13, 5, 6, 1, 9}, {2, 2, 13, 7, 7, 1, 9}};
static const LvKasten nachbar7[] = {
  {LV_WAND | 1, 16, 22, 0, 6, 3, 9}, {3, 16, 22, 3, 3, 3, 9}, {2, 16, 22, 6, 6, 3, 9}};
static const LvSand sand7[] = {{-1, 15, -8, 0}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w7A[] = {{LV_LADUNG, 2, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7B[] = {{LV_HAMMER, 12, 0, 1, 3, 2}, {LV_LADUNG, 2, 2, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7C[] = {{LV_HAMMER, 7, 1, 1, 3, 2}, {LV_LADUNG, 2, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w7X[] = {{LV_HAMMER, 2, 1, 1, 3, 2}, {LV_HAMMER, 3, 1, 1, 3, 2}, {LV_HAMMER, 12, 1, 1, 3, 2}, {LV_HAMMER, 13, 1, 1, 3, 2}};
static const LvWeg weg7[] = {{'A', 2, w7A}, {'B', 3, w7B}, {'C', 3, w7C}, {'X', 4, w7X}};
#endif
#endif

#if LV_ANZAHL >= 8
/* ---- Level 8: Hotel ---- */
static const LvKasten haus8[] = {
  {1, 0, 2, 0, 2, 0, 1}, {1, 7, 9, 0, 2, 0, 1}, {1, 0, 2, 0, 2, 4, 5}, {1, 7, 9, 0, 2, 4, 5}, {LV_WAND | 3, 0, 9, 0, 2, 9, 11},
  {3, 0, 9, 3, 3, 0, 11}, {LV_WAND | 2, 0, 9, 4, 6, 0, 11}, {2, 0, 9, 7, 7, 0, 11}, {LV_WAND | 2, 0, 9, 8, 9, 0, 11},
  {2, 0, 9, 10, 10, 0, 11}, {4, 2, 3, 5, 5, 0, 0}, {4, 6, 7, 5, 5, 0, 0}, {4, 9, 9, 5, 5, 3, 4}, {4, 9, 9, 5, 5, 7, 8}};
static const LvKasten nachbar8[] = {
  {LV_WAND | 1, 13, 19, 0, 7, 3, 11}, {3, 13, 19, 3, 3, 3, 11}, {2, 13, 19, 7, 7, 3, 11}};
static const LvSand sand8[] = {{-3, 12, -12, -1}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w8A[] = {{LV_KANONE, 0, 0, 4, 1, 1}, {LV_KANONE, 0, 0, 5, 1, 1}, {LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1},
  {LV_LADUNG, 8, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8B[] = {{LV_KANONE, 9, 0, 4, 0, 1}, {LV_KANONE, 9, 0, 5, 0, 1}, {LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1},
  {LV_LADUNG, 1, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w8V[] = {{LV_LADUNG, 1, 1, 0, 3, 1}, {LV_LADUNG, 8, 1, 0, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg8[] = {{'A', 6, w8A}, {'B', 6, w8B}, {'V', 3, w8V}};
#endif
#endif

#if LV_ANZAHL >= 9
/* ---- Level 9: Bruecke ---- */
static const LvKasten haus9[] = {
  {1, 0, 1, 0, 5, 4, 6}, {1, 22, 23, 0, 5, 4, 6}, {2, 0, 1, 6, 6, 4, 6}, {2, 22, 23, 6, 6, 4, 6}, {3, 3, 4, 0, 6, 3, 7},
  {3, 19, 20, 0, 6, 3, 7}, {3, 0, 9, 7, 7, 4, 6}, {3, 14, 23, 7, 7, 4, 6}, {2, 10, 10, 7, 7, 4, 6}, {2, 13, 13, 7, 7, 4, 6},
  {3, 11, 12, 7, 7, 4, 6}, {3, 5, 5, 6, 6, 4, 6}, {3, 18, 18, 6, 6, 4, 6}, {2, 3, 20, 8, 8, 4, 4}, {2, 3, 20, 8, 8, 6, 6},
  {1, 11, 12, 8, 9, 4, 6}, {1, 0, 2, 8, 11, 4, 6}, {1, 21, 23, 8, 11, 4, 6}, {2, 7, 16, 8, 8, 4, 4}, {2, 5, 5, 6, 6, 4, 6},
  {2, 2, 2, 6, 6, 4, 6}, {2, 18, 18, 6, 6, 4, 6}, {2, 21, 21, 6, 6, 4, 6}};
static const LvKasten nachbar9[] = {
  {1, 8, 15, 0, 2, 10, 11}};
static const LvSand sand9[] = {{0, 23, 3, 7}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w9A[] = {{LV_LADUNG, 1, 9, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9B[] = {{LV_LADUNG, 22, 9, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9X[] = {{LV_LADUNG, 11, 7, 4, 3, 1}, {LV_LADUNG, 12, 7, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Y[] = {{LV_LADUNG, 4, 1, 4, 3, 1}, {LV_LADUNG, 19, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w9Z[] = {{LV_LADUNG, 1, 9, 4, 3, 1}, {LV_LADUNG, 22, 9, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg9[] = {{'A', 2, w9A}, {'B', 2, w9B}, {'X', 3, w9X}, {'Y', 3, w9Y}, {'Z', 3, w9Z}};
#endif
#endif

#if LV_ANZAHL >= 10
/* ---- Level 10: Wasserturm ---- */
static const LvKasten haus10[] = {
  {1, 9, 10, 0, 5, 4, 5}, {1, 13, 14, 0, 5, 4, 5}, {1, 9, 10, 0, 5, 8, 9}, {1, 13, 14, 0, 5, 8, 9}, {3, 9, 14, 6, 6, 3, 10},
  {3, 8, 15, 6, 6, 4, 9}, {2, 9, 14, 7, 9, 3, 10}, {2, 8, 15, 7, 9, 4, 9}, {1, 10, 13, 7, 8, 5, 8}, {2, 9, 14, 10, 10, 4, 9},
  {2, 10, 13, 11, 11, 5, 8}};
static const LvKasten nachbar10[] = {
  {LV_WAND | 1, 19, 23, 0, 7, 4, 11}, {3, 19, 23, 3, 3, 4, 11}, {2, 19, 23, 7, 7, 4, 11}, {LV_WAND | 1, 0, 3, 0, 6, 7, 11},
  {3, 0, 3, 3, 3, 7, 11}, {2, 0, 3, 6, 6, 7, 11}, {1, 16, 22, 0, 2, 0, 0}};
static const LvSand sand10[] = {{-5, 15, -10, 2}, {-5, 7, 3, 10}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w10A[] = {{LV_LADUNG, 9, 1, 4, 3, 1}, {LV_HAMMER, 9, 1, 8, 3, 2}, {LV_HAMMER, 13, 1, 4, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10B[] = {{LV_HAMMER, 9, 1, 8, 3, 2}, {LV_HAMMER, 13, 1, 4, 3, 2}, {LV_KANONE, 9, 1, 4, 3, 1}};
static const LvSchritt w10X[] = {{LV_LADUNG, 9, 1, 4, 3, 1}, {LV_LADUNG, 9, 1, 8, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10V[] = {{LV_LADUNG, 9, 1, 4, 3, 1}, {LV_LADUNG, 13, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w10Y[] = {{LV_LADUNG, 9, 1, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg10[] = {{'A', 4, w10A}, {'B', 3, w10B}, {'X', 3, w10X}, {'V', 3, w10V}, {'Y', 2, w10Y}};
#endif
#endif

#if LV_ANZAHL >= 11
/* ---- Level 11: Kirche ---- */
static const LvKasten haus11[] = {
  {LV_WAND | 1, 3, 6, 0, 9, 3, 6}, {3, 3, 6, 8, 9, 3, 6}, {2, 3, 6, 10, 10, 3, 6}, {2, 4, 5, 11, 11, 4, 5},
  {LV_WAND | 1, 8, 19, 0, 4, 1, 8}, {4, 9, 10, 1, 4, 1, 1}, {4, 12, 13, 1, 4, 1, 1}, {4, 15, 16, 1, 4, 1, 1},
  {4, 9, 10, 1, 4, 8, 8}, {4, 12, 13, 1, 4, 8, 8}, {4, 15, 16, 1, 4, 8, 8}, {0, 8, 8, 0, 3, 4, 5}, {4, 19, 19, 1, 4, 3, 6},
  {2, 8, 19, 5, 5, 1, 8}, {2, 8, 19, 6, 6, 2, 7}, {2, 8, 19, 7, 7, 3, 6}};
static const LvKasten nachbar11[] = {
  {1, 0, 1, 0, 4, 8, 11}};
static const LvSand sand11[] = {{3, 19, 1, 8}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w11A[] = {{LV_LADUNG, 6, 1, 3, 3, 1}, {LV_LADUNG, 6, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11B[] = {{LV_LADUNG, 6, 2, 3, 3, 1}, {LV_LADUNG, 6, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11C[] = {{LV_LADUNG, 6, 5, 3, 3, 1}, {LV_LADUNG, 6, 5, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11X[] = {{LV_LADUNG, 3, 1, 3, 3, 1}, {LV_LADUNG, 3, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w11Y[] = {{LV_LADUNG, 9, 1, 1, 3, 1}, {LV_LADUNG, 17, 1, 1, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg11[] = {{'A', 3, w11A}, {'B', 3, w11B}, {'C', 3, w11C}, {'X', 3, w11X}, {'Y', 3, w11Y}};
#endif
#endif

#if LV_ANZAHL >= 12
/* ---- Level 12: Silo ---- */
static const LvKasten haus12[] = {
  {1, 7, 8, 0, 2, 4, 5}, {1, 7, 8, 0, 2, 8, 9}, {1, 12, 13, 0, 2, 4, 5}, {1, 12, 13, 0, 2, 8, 9}, {1, 17, 18, 0, 2, 4, 5},
  {1, 17, 18, 0, 2, 8, 9}, {2, 7, 18, 3, 3, 4, 9}, {LV_WAND | 2, 7, 10, 4, 10, 4, 9}, {LV_WAND | 2, 11, 14, 4, 10, 4, 9},
  {LV_WAND | 2, 15, 18, 4, 10, 4, 9}, {1, 8, 9, 4, 10, 5, 8}, {2, 7, 18, 11, 11, 4, 9}};
static const LvKasten nachbar12[] = {
  {LV_WAND | 1, 21, 23, 0, 6, 2, 11}, {3, 21, 23, 3, 3, 2, 11}, {2, 21, 23, 6, 6, 2, 11}};
static const LvSand sand12[] = {{-6, 6, 1, 12}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w12A[] = {{LV_LADUNG, 7, 1, 4, 3, 1}, {LV_LADUNG, 7, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12B[] = {{LV_LADUNG, 7, 0, 4, 3, 1}, {LV_HAMMER, 7, 0, 8, 3, 2}, {LV_HAMMER, 7, 0, 9, 3, 2}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12X[] = {{LV_LADUNG, 18, 1, 4, 3, 1}, {LV_LADUNG, 18, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w12Y[] = {{LV_LADUNG, 12, 1, 4, 3, 1}, {LV_LADUNG, 12, 1, 9, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg12[] = {{'A', 3, w12A}, {'B', 4, w12B}, {'X', 3, w12X}, {'Y', 3, w12Y}};
#endif
#endif

#if LV_ANZAHL >= 13
/* ---- Level 13: Marktplatz ---- */
static const LvKasten haus13[] = {
  {LV_WAND | 1, 2, 5, 0, 10, 3, 6}, {3, 2, 5, 9, 10, 3, 6}, {2, 2, 5, 11, 11, 3, 6}, {1, 7, 7, 0, 2, 1, 8},
  {1, 10, 10, 0, 2, 1, 1}, {1, 13, 13, 0, 2, 1, 1}, {1, 10, 10, 0, 2, 8, 8}, {1, 13, 13, 0, 2, 8, 8}, {1, 15, 15, 0, 2, 1, 8},
  {4, 8, 9, 0, 2, 1, 1}, {4, 11, 12, 0, 2, 1, 1}, {4, 14, 14, 0, 2, 1, 1}, {4, 8, 9, 0, 2, 8, 8}, {4, 11, 12, 0, 2, 8, 8},
  {4, 14, 14, 0, 2, 8, 8}, {4, 15, 15, 0, 2, 3, 6}, {2, 7, 15, 3, 3, 1, 8}, {LV_WAND | 1, 7, 15, 4, 5, 1, 8},
  {4, 8, 9, 4, 4, 1, 1}, {4, 11, 12, 4, 4, 1, 1}, {2, 7, 15, 6, 6, 1, 8}, {2, 15, 15, 0, 1, 4, 5}, {1, 17, 17, 0, 3, 2, 3},
  {1, 22, 22, 0, 3, 2, 3}, {1, 17, 17, 0, 3, 6, 7}, {1, 22, 22, 0, 3, 6, 7}, {3, 17, 22, 4, 4, 2, 7}, {2, 17, 22, 5, 7, 2, 7},
  {1, 19, 20, 5, 6, 4, 5}, {2, 18, 21, 8, 8, 3, 6}, {2, 19, 20, 9, 9, 4, 5}, {2, 8, 9, 0, 0, 10, 10}, {2, 11, 12, 0, 0, 0, 0},
  {2, 19, 20, 0, 0, 4, 4}, {2, 0, 1, 0, 0, 5, 5}};
static const LvKasten nachbar13[] = {
  };
static const LvSand sand13[] = {{0, 22, 0, 10}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w13A[] = {{LV_LADUNG, 5, 1, 3, 3, 1}, {LV_LADUNG, 5, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13B[] = {{LV_LADUNG, 5, 1, 3, 3, 1}, {LV_LADUNG, 5, 1, 6, 3, 1}, {LV_LADUNG, 5, 8, 4, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13C[] = {{LV_LADUNG, 5, 2, 3, 3, 1}, {LV_LADUNG, 5, 2, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13X[] = {{LV_LADUNG, 2, 1, 3, 3, 1}, {LV_LADUNG, 2, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13Y[] = {{LV_LADUNG, 3, 1, 3, 3, 1}, {LV_LADUNG, 4, 1, 6, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvSchritt w13Z[] = {{LV_LADUNG, 3, 1, 3, 3, 1}, {LV_LADUNG, 5, 1, 3, 3, 1}, {LV_ZUENDEN, 0, 0, 0, 0, 0}};
static const LvWeg weg13[] = {{'A', 3, w13A}, {'B', 4, w13B}, {'C', 3, w13C}, {'X', 3, w13X}, {'Y', 3, w13Y}, {'Z', 3, w13Z}};
#endif
#endif

#if LV_ANZAHL >= 14
/* ---- Level 14: Der Wasserturm ---- */
static const LvKasten haus14[] = {
  {5, 7, 7, 0, 7, 5, 5}, {5, 12, 12, 0, 7, 5, 5}, {5, 7, 7, 0, 7, 10, 10}, {5, 12, 12, 0, 7, 10, 10}, {3, 6, 13, 8, 8, 4, 11},
  {LV_WAND | 1, 6, 13, 9, 10, 4, 11}, {2, 6, 13, 11, 11, 4, 11}};
static const LvKasten nachbar14[] = {
  {LV_WAND | 1, 17, 21, 0, 7, 4, 11}, {3, 17, 21, 3, 3, 4, 11}, {2, 17, 21, 7, 7, 4, 11}, {LV_WAND | 4, 0, 13, 0, 2, 0, 2},
  {4, 0, 13, 2, 2, 0, 2}};
static const LvSand sand14[] = {{-7, 5, 3, 14}};
static const LvStab stab14[] = {
  {1, 7, 4, 5, 12, 0, 5}, {1, 12, 4, 5, 7, 0, 5}, {1, 7, 4, 10, 12, 0, 10}, {1, 12, 4, 10, 7, 0, 10}, {1, 7, 4, 5, 7, 0, 10},
  {1, 7, 4, 10, 7, 0, 5}, {1, 12, 4, 5, 12, 0, 10}, {1, 12, 4, 10, 12, 0, 5}, {1, 7, 7, 5, 12, 4, 5}, {1, 12, 7, 5, 7, 4, 5},
  {1, 7, 7, 10, 12, 4, 10}, {1, 12, 7, 10, 7, 4, 10}, {1, 7, 7, 5, 7, 4, 10}, {1, 7, 7, 10, 7, 4, 5}, {1, 12, 7, 5, 12, 4, 10},
  {1, 12, 7, 10, 12, 4, 5}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w14A[] = {{LV_SCHNITT, 7, 7, 5, 12, 1}, {LV_SCHNITT, 7, 7, 10, 13, 1}, {LV_SCHNITT, 7, 4, 5, 4, 1}, {LV_SCHNITT, 7, 4, 10, 5, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14X[] = {{LV_BRENNER, 7, 1, 5, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14Y[] = {{LV_SCHNITT, 7, 4, 5, 4, 1}, {LV_SCHNITT, 7, 4, 10, 5, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14Z[] = {{LV_SCHNITT, 7, 7, 5, 8, 1}, {LV_SCHNITT, 12, 7, 5, 9, 1}, {LV_SCHNITT, 7, 4, 5, 0, 1}, {LV_SCHNITT, 12, 4, 5, 1, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w14W[] = {{LV_SCHNITT, 12, 7, 5, 14, 1}, {LV_SCHNITT, 12, 7, 10, 15, 1}, {LV_SCHNITT, 12, 4, 5, 6, 1}, {LV_SCHNITT, 12, 4, 10, 7, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg14[] = {{'A', 5, w14A}, {'X', 2, w14X}, {'Y', 3, w14Y}, {'Z', 5, w14Z}, {'W', 5, w14W}};
#endif
#endif

#if LV_ANZAHL >= 15
/* ---- Level 15: Die Winde ---- */
static const LvKasten haus15[] = {
  {3, 2, 12, 5, 5, 3, 8}, {3, 2, 12, 10, 10, 3, 8}, {5, 2, 2, 0, 10, 3, 3}, {5, 7, 7, 0, 10, 3, 3}, {5, 12, 12, 0, 10, 3, 3},
  {5, 2, 2, 0, 10, 8, 8}, {5, 7, 7, 0, 10, 8, 8}, {5, 12, 12, 0, 10, 8, 8}, {5, 2, 12, 5, 5, 3, 3}, {5, 2, 12, 5, 5, 8, 8},
  {5, 2, 12, 10, 10, 3, 3}, {5, 2, 12, 10, 10, 8, 8}, {5, 2, 2, 10, 10, 3, 8}, {5, 12, 12, 10, 10, 3, 8},
  {LV_WAND | 1, 2, 12, 11, 11, 3, 8}};
static const LvKasten nachbar15[] = {
  {LV_WAND | 1, 15, 19, 0, 7, 3, 8}, {3, 15, 19, 3, 3, 3, 8}, {2, 15, 19, 7, 7, 3, 8}};
static const LvSand sand15[] = {{-11, 1, 0, 11}};
static const LvStab stab15[] = {
  {1, 2, 5, 3, 7, 0, 3}, {1, 7, 5, 3, 2, 0, 3}, {1, 2, 5, 8, 7, 0, 8}, {1, 7, 5, 8, 2, 0, 8}, {1, 2, 10, 3, 7, 5, 3},
  {1, 7, 10, 3, 2, 5, 3}, {1, 2, 10, 8, 7, 5, 8}, {1, 7, 10, 8, 2, 5, 8}, {1, 2, 5, 3, 2, 0, 8}, {1, 2, 5, 8, 2, 0, 3},
  {1, 12, 5, 3, 12, 0, 8}, {1, 12, 5, 8, 12, 0, 3}, {1, 2, 10, 3, 2, 5, 8}, {1, 2, 10, 8, 2, 5, 3}, {1, 12, 10, 3, 12, 5, 8},
  {1, 12, 10, 8, 12, 5, 3}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w15A[] = {{LV_SCHNITT, 7, 5, 3, 1, 1}, {LV_SCHNITT, 7, 5, 8, 3, 1}, {LV_SEIL, 2, 10, 5, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15B[] = {{LV_SCHNITT, 2, 5, 3, 0, 1}, {LV_SCHNITT, 2, 5, 8, 2, 1}, {LV_SEIL, 2, 10, 5, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15X[] = {{LV_SEIL, 2, 10, 5, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15Y[] = {{LV_SCHNITT, 7, 10, 3, 5, 1}, {LV_SCHNITT, 7, 10, 8, 7, 1}, {LV_SEIL, 2, 10, 5, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15Z[] = {{LV_SCHNITT, 7, 5, 3, 1, 1}, {LV_SCHNITT, 7, 5, 8, 3, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15W[] = {{LV_SCHNITT, 7, 5, 3, 1, 1}, {LV_SCHNITT, 7, 5, 8, 3, 1}, {LV_SEIL, 2, 11, 5, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w15V[] = {{LV_SCHNITT, 7, 5, 3, 1, 1}, {LV_SCHNITT, 7, 5, 8, 3, 1}, {LV_SEIL, 12, 10, 5, 1, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg15[] = {{'A', 4, w15A}, {'B', 4, w15B}, {'X', 2, w15X}, {'Y', 4, w15Y}, {'Z', 3, w15Z}, {'W', 4, w15W}, {'V', 4, w15V}};
#endif
#endif

#if LV_ANZAHL >= 16
/* ---- Level 16: Das Haengedach ---- */
static const LvKasten haus16[] = {
  {5, 2, 2, 0, 7, 3, 3}, {5, 2, 2, 0, 7, 8, 8}, {5, 6, 6, 0, 7, 3, 3}, {5, 6, 6, 0, 7, 8, 8}, {3, 1, 7, 8, 8, 3, 8},
  {5, 2, 9, 8, 8, 3, 3}, {5, 2, 9, 8, 8, 8, 8}, {LV_WAND | 1, 1, 6, 9, 11, 3, 8}, {1, 14, 14, 0, 4, 3, 8},
  {3, 8, 14, 5, 5, 3, 8}};
static const LvKasten nachbar16[] = {
  };
static const LvSand sand16[] = {{-12, 0, 0, 11}};
static const LvStab stab16[] = {
  {1, 2, 7, 3, 6, 3, 3}, {1, 6, 7, 3, 2, 3, 3}, {1, 2, 7, 8, 6, 3, 8}, {1, 6, 7, 8, 2, 3, 8}, {1, 2, 3, 3, 6, 0, 3},
  {1, 6, 3, 3, 2, 0, 3}, {1, 2, 3, 8, 6, 0, 8}, {1, 6, 3, 8, 2, 0, 8}, {1, 2, 7, 3, 2, 3, 8}, {1, 2, 7, 8, 2, 3, 3},
  {1, 6, 7, 3, 6, 3, 8}, {1, 6, 7, 8, 6, 3, 3}, {1, 2, 3, 3, 2, 0, 8}, {1, 2, 3, 8, 2, 0, 3}, {1, 6, 3, 3, 6, 0, 8},
  {1, 6, 3, 8, 6, 0, 3}, {0, 9, 8, 3, 9, 5, 3}, {0, 9, 8, 8, 9, 5, 8}};
static const LvKasten rette16[] = {{1, 8, 14, 5, 5, 3, 8}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w16A[] = {{LV_STUETZE, 9, 5, 3, 0, 1}, {LV_STUETZE, 9, 5, 8, 0, 1}, {LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16B[] = {{LV_STUETZE, 9, 5, 3, 0, 1}, {LV_STUETZE, 9, 5, 8, 0, 1}, {LV_SCHNITT, 9, 8, 3, 16, 1}, {LV_SCHNITT, 9, 8, 8, 17, 1},
  {LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16X[] = {{LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16Y[] = {{LV_STUETZE, 9, 5, 3, 0, 1}, {LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16Z[] = {{LV_SCHNITT, 9, 8, 3, 16, 1}, {LV_SCHNITT, 9, 8, 8, 17, 1}, {LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16W[] = {{LV_STUETZE, 9, 5, 3, 0, 1}, {LV_STUETZE, 9, 5, 8, 0, 1}, {LV_BRENNER, 2, 1, 3, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0},
  {LV_FORT, 9, 5, 3, 0, 1}, {LV_FORT, 9, 5, 8, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w16V[] = {{LV_SCHNITT, 9, 8, 3, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg16[] = {{'A', 4, w16A}, {'B', 6, w16B}, {'X', 2, w16X}, {'Y', 3, w16Y}, {'Z', 4, w16Z}, {'W', 7, w16W}, {'V', 2, w16V}};
#endif
#endif

#if LV_ANZAHL >= 17
/* ---- Level 17: Die haengende Halle ---- */
static const LvKasten haus17[] = {
  {5, 2, 2, 0, 8, 2, 2}, {5, 7, 7, 0, 8, 2, 2}, {5, 12, 12, 0, 8, 2, 2}, {5, 2, 2, 0, 8, 9, 9}, {5, 7, 7, 0, 8, 9, 9},
  {5, 12, 12, 0, 8, 9, 9}, {5, 2, 12, 9, 9, 2, 2}, {5, 2, 12, 9, 9, 9, 9}, {5, 4, 4, 9, 9, 3, 8}, {5, 7, 7, 9, 9, 3, 8},
  {5, 10, 10, 9, 9, 3, 8}, {3, 4, 10, 4, 4, 4, 7}, {LV_WAND | 1, 4, 10, 5, 6, 4, 7}};
static const LvKasten nachbar17[] = {
  {LV_WAND | 1, 14, 18, 0, 3, 3, 8}, {3, 14, 18, 3, 3, 3, 8}};
static const LvSand sand17[] = {{-9, 1, -1, 12}};
static const LvStab stab17[] = {
  {1, 2, 8, 2, 2, 4, 9}, {1, 2, 4, 2, 2, 0, 9}, {1, 2, 8, 9, 2, 4, 2}, {1, 2, 4, 9, 2, 0, 2}, {1, 12, 8, 2, 12, 4, 9},
  {1, 12, 4, 2, 12, 0, 9}, {1, 12, 8, 9, 12, 4, 2}, {1, 12, 4, 9, 12, 0, 2}, {1, 2, 8, 2, 7, 4, 2}, {1, 2, 4, 2, 7, 0, 2},
  {1, 7, 8, 2, 2, 4, 2}, {1, 7, 4, 2, 2, 0, 2}, {1, 2, 8, 9, 7, 4, 9}, {1, 2, 4, 9, 7, 0, 9}, {1, 7, 8, 9, 2, 4, 9},
  {1, 7, 4, 9, 2, 0, 9}, {0, 4, 9, 4, 4, 4, 4}, {0, 4, 9, 7, 4, 4, 7}, {0, 7, 9, 4, 7, 4, 4}, {0, 7, 9, 7, 7, 4, 7},
  {0, 10, 9, 4, 10, 4, 4}, {0, 10, 9, 7, 10, 4, 7}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w17A[] = {{LV_SCHNITT, 4, 9, 4, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17B[] = {{LV_SCHNITT, 10, 9, 7, 21, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17X[] = {{LV_SCHNITT, 7, 9, 4, 18, 1}, {LV_SCHNITT, 7, 9, 7, 19, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w17Y[] = {{LV_SCHNITT, 2, 8, 2, 0, 1}, {LV_SCHNITT, 2, 8, 9, 2, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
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
  {14, 3, 1, WEGE(1, 3), haus1, nachbar1, sand1, WEG(1), 0, 0, 24, 6, 0, 0, 5, 0, 70, 14, 5, 0, 2, -400, 100, 24, 21, 9, 12, 0, 336, 3840, 242, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 2
  {12, 3, 1, WEGE(2, 4), haus2, nachbar2, sand2, WEG(2), 0, 0, 28, 0, 2, 0, 5, 0, 70, 18, 7, 1, 2, -400, 100, 28, 19, 10, 14, 0, 552, 5692, 320, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 3
  {1, 4, 1, WEGE(3, 4), haus3, nachbar3, sand3, WEG(3), 0, 0, 14, 0, 2, 0, 5, 0, 75, 9, 12, 1, 7, -400, 100, 24, 26, 11, 18, 0, 144, 2304, 298, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 4
  {7, 8, 1, WEGE(4, 5), haus4, nachbar4, sand4, WEG(4), 0, 0, 12, 0, 4, 0, 5, 0, 90, 24, 6, 1, 3, -400, 230, 25, 21, 10, 12, 0, 312, 2400, 412, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 5
  {9, 3, 1, WEGE(5, 3), haus5, nachbar5, sand5, WEG(5), 0, 0, 36, 0, 2, 0, 5, 0, 70, 20, 2, 0, 1, -400, 100, 25, 21, 7, 12, 0, 480, 7572, 218, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 6
  {4, 6, 2, WEGE(6, 7), haus6, nachbar6, sand6, WEG(6), 0, 0, 0, 0, 4, 1, 5, 0, 70, 18, 8, 1, 3, -400, 100, 25, 23, 11, 11, 0, 252, 4416, 558, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 7
  {7, 3, 1, WEGE(7, 4), haus7, nachbar7, sand7, WEG(7), 0, 0, 4, 0, 1, 0, 5, 1, 60, 9, 7, 5, 1, -400, 100, 24, 21, 7, 11, 0, 428, 6192, 218, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 8
  {14, 3, 1, WEGE(8, 3), haus8, nachbar8, sand8, WEG(8), 0, 0, 20, 2, 3, 0, 5, 0, 80, 26, 5, 5, 0, -400, 100, 29, 15, 10, 12, 0, 698, 6616, 294, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 9
  {23, 1, 1, WEGE(9, 5), haus9, nachbar9, sand9, WEG(9), 0, 0, 20, 2, 2, 0, 5, 0, 70, 9, 11, 7, 4, -400, 100, 32, 24, 11, 11, 0, 424, 6840, 48, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 10
  {11, 7, 2, WEGE(10, 5), haus10, nachbar10, sand10, WEG(10), 0, 0, 20, 2, 2, 0, 5, 0, 75, 10, 9, 7, 4, -400, 100, 27, 28, 11, 14, 0, 388, 4048, 343, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 11
  {16, 1, 1, WEGE(11, 5), haus11, nachbar11, sand11, WEG(11), 0, 0, 20, 2, 2, 0, 5, 0, 65, 12, 3, 1, 3, -400, 100, 29, 23, 11, 10, 0, 536, 4976, 40, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 12
  {12, 3, 1, WEGE(12, 4), haus12, nachbar12, sand12, WEG(12), 0, 0, 20, 0, 2, 0, 5, 0, 75, 12, 12, 1, 4, -400, 100, 27, 29, 11, 14, 0, 608, 3968, 170, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 13
  {35, 0, 1, WEGE(13, 6), haus13, nachbar13, sand13, WEG(13), 0, 0, 0, 0, 3, 0, 5, 0, 70, 18, 5, 1, 3, -400, 100, 32, 23, 11, 11, 0, 654, 6644, 0, 0, 0, 0, 0},
#endif
#if LV_ANZAHL >= 14
  {7, 5, 1, WEGE(14, 5), haus14, nachbar14, sand14, WEG(14), 0, 0, 0, 0, 0, 0, 5, 0, 70, 8, 7, 7, 5, -400, 100, 27, 24, 11, 16, 0, 216, 2624, 314, stab14, 16, 0, 0},
#endif
#if LV_ANZAHL >= 15
  {15, 3, 1, WEGE(15, 7), haus15, nachbar15, sand15, WEG(15), 0, 0, 0, 0, 0, 0, 5, 0, 60, 12, 7, 5, 3, -400, 100, 27, 19, 11, 12, 0, 216, 2716, 168, stab15, 16, 0, 0},
#endif
#if LV_ANZAHL >= 16
  {10, 0, 1, WEGE(16, 7), haus16, nachbar16, sand16, WEG(16), 0, 0, 0, 0, 0, 0, 5, 0, 50, 22, 9, 5, 3, -400, 100, 26, 16, 11, 12, 0, 210, 3168, 0, stab16, 18, rette16, 1},
#endif
#if LV_ANZAHL >= 17
  {13, 2, 1, WEGE(17, 4), haus17, nachbar17, sand17, WEG(17), 0, 0, 0, 0, 0, 0, 5, 0, 60, 2, 4, 9, 4, -400, 100, 25, 18, 9, 12, 0, 158, 1700, 84, stab17, 22, 0, 0},
#endif
};
#endif
