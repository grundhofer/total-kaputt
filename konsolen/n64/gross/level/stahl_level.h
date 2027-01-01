/* Erzeugt von werkzeuge/stahl_level.py aus kern2/level/level_n64.c (Baulisten: erweiterung/stahl/level/STAHL.md). Nicht von Hand aendern. */
/* ---- Level 13: Der Wasserturm ---- */
static const LvKasten haus_s1[] = {
  {5, 9, 9, 0, 7, 11, 11}, {5, 14, 14, 0, 7, 11, 11}, {5, 9, 9, 0, 7, 16, 16}, {5, 14, 14, 0, 7, 16, 16},
  {3, 8, 15, 8, 8, 10, 17}, {LV_WAND | 1, 8, 15, 9, 10, 10, 17}, {2, 8, 15, 11, 11, 10, 17}};
static const LvKasten nachbar_s1[] = {
  {LV_WAND | 1, 19, 23, 0, 7, 10, 17}, {3, 19, 23, 3, 3, 10, 17}, {2, 19, 23, 7, 7, 10, 17}, {LV_WAND | 4, 2, 15, 0, 2, 3, 5},
  {4, 2, 15, 2, 2, 3, 5}};
static const LvSand sand_s1[] = {{-5, 7, 7, 20}};
static const LvStab stab_s1[] = {
  {1, 9, 4, 11, 14, 0, 11}, {1, 14, 4, 11, 9, 0, 11}, {1, 9, 4, 16, 14, 0, 16}, {1, 14, 4, 16, 9, 0, 16},
  {1, 9, 4, 11, 9, 0, 16}, {1, 9, 4, 16, 9, 0, 11}, {1, 14, 4, 11, 14, 0, 16}, {1, 14, 4, 16, 14, 0, 11},
  {1, 9, 7, 11, 14, 4, 11}, {1, 14, 7, 11, 9, 4, 11}, {1, 9, 7, 16, 14, 4, 16}, {1, 14, 7, 16, 9, 4, 16},
  {1, 9, 7, 11, 9, 4, 16}, {1, 9, 7, 16, 9, 4, 11}, {1, 14, 7, 11, 14, 4, 16}, {1, 14, 7, 16, 14, 4, 11}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w_s1A[] = {{LV_SCHNITT, 9, 7, 11, 12, 1}, {LV_SCHNITT, 9, 7, 16, 13, 1}, {LV_SCHNITT, 9, 4, 11, 4, 1}, {LV_SCHNITT, 9, 4, 16, 5, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s1X[] = {{LV_BRENNER, 9, 1, 11, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s1Y[] = {{LV_SCHNITT, 9, 4, 11, 4, 1}, {LV_SCHNITT, 9, 4, 16, 5, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s1Z[] = {{LV_SCHNITT, 9, 7, 11, 8, 1}, {LV_SCHNITT, 14, 7, 11, 9, 1}, {LV_SCHNITT, 9, 4, 11, 0, 1}, {LV_SCHNITT, 14, 4, 11, 1, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s1W[] = {{LV_SCHNITT, 14, 7, 11, 14, 1}, {LV_SCHNITT, 14, 7, 16, 15, 1}, {LV_SCHNITT, 14, 4, 11, 6, 1}, {LV_SCHNITT, 14, 4, 16, 7, 1},
  {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg_s1[] = {{'A', 5, w_s1A}, {'X', 2, w_s1X}, {'Y', 3, w_s1Y}, {'Z', 5, w_s1Z}, {'W', 5, w_s1W}};
#endif

/* ---- Level 14: Die Winde ---- */
static const LvKasten haus_s2[] = {
  {3, 6, 16, 5, 5, 9, 14}, {3, 6, 16, 10, 10, 9, 14}, {5, 6, 6, 0, 10, 9, 9}, {5, 11, 11, 0, 10, 9, 9}, {5, 16, 16, 0, 10, 9, 9},
  {5, 6, 6, 0, 10, 14, 14}, {5, 11, 11, 0, 10, 14, 14}, {5, 16, 16, 0, 10, 14, 14}, {5, 6, 16, 5, 5, 9, 9},
  {5, 6, 16, 5, 5, 14, 14}, {5, 6, 16, 10, 10, 9, 9}, {5, 6, 16, 10, 10, 14, 14}, {5, 6, 6, 10, 10, 9, 14},
  {5, 16, 16, 10, 10, 9, 14}, {LV_WAND | 1, 6, 16, 11, 11, 9, 14}};
static const LvKasten nachbar_s2[] = {
  {LV_WAND | 1, 19, 23, 0, 7, 9, 14}, {3, 19, 23, 3, 3, 9, 14}, {2, 19, 23, 7, 7, 9, 14}};
static const LvSand sand_s2[] = {{-7, 5, 6, 17}};
static const LvStab stab_s2[] = {
  {1, 6, 5, 9, 11, 0, 9}, {1, 11, 5, 9, 6, 0, 9}, {1, 6, 5, 14, 11, 0, 14}, {1, 11, 5, 14, 6, 0, 14}, {1, 6, 10, 9, 11, 5, 9},
  {1, 11, 10, 9, 6, 5, 9}, {1, 6, 10, 14, 11, 5, 14}, {1, 11, 10, 14, 6, 5, 14}, {1, 6, 5, 9, 6, 0, 14},
  {1, 6, 5, 14, 6, 0, 9}, {1, 16, 5, 9, 16, 0, 14}, {1, 16, 5, 14, 16, 0, 9}, {1, 6, 10, 9, 6, 5, 14}, {1, 6, 10, 14, 6, 5, 9},
  {1, 16, 10, 9, 16, 5, 14}, {1, 16, 10, 14, 16, 5, 9}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w_s2A[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2B[] = {{LV_SCHNITT, 6, 5, 9, 0, 1}, {LV_SCHNITT, 6, 5, 14, 2, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2X[] = {{LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2Y[] = {{LV_SCHNITT, 11, 10, 9, 5, 1}, {LV_SCHNITT, 11, 10, 14, 7, 1}, {LV_SEIL, 6, 10, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2Z[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2W[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 6, 11, 11, 0, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s2V[] = {{LV_SCHNITT, 11, 5, 9, 1, 1}, {LV_SCHNITT, 11, 5, 14, 3, 1}, {LV_SEIL, 16, 10, 11, 1, 20}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg_s2[] = {{'A', 4, w_s2A}, {'B', 4, w_s2B}, {'X', 2, w_s2X}, {'Y', 4, w_s2Y}, {'Z', 3, w_s2Z}, {'W', 4, w_s2W}, {'V', 4, w_s2V}};
#endif

/* ---- Level 15: Das Haengedach ---- */
static const LvKasten haus_s3[] = {
  {5, 7, 7, 0, 7, 9, 9}, {5, 7, 7, 0, 7, 14, 14}, {5, 11, 11, 0, 7, 9, 9}, {5, 11, 11, 0, 7, 14, 14}, {3, 6, 12, 8, 8, 9, 14},
  {5, 7, 14, 8, 8, 9, 9}, {5, 7, 14, 8, 8, 14, 14}, {LV_WAND | 1, 6, 11, 9, 11, 9, 14}, {1, 19, 19, 0, 4, 9, 14},
  {3, 13, 19, 5, 5, 9, 14}};
static const LvKasten nachbar_s3[] = {
  };
static const LvSand sand_s3[] = {{-7, 5, 4, 19}};
static const LvStab stab_s3[] = {
  {1, 7, 7, 9, 11, 3, 9}, {1, 11, 7, 9, 7, 3, 9}, {1, 7, 7, 14, 11, 3, 14}, {1, 11, 7, 14, 7, 3, 14}, {1, 7, 3, 9, 11, 0, 9},
  {1, 11, 3, 9, 7, 0, 9}, {1, 7, 3, 14, 11, 0, 14}, {1, 11, 3, 14, 7, 0, 14}, {1, 7, 7, 9, 7, 3, 14}, {1, 7, 7, 14, 7, 3, 9},
  {1, 11, 7, 9, 11, 3, 14}, {1, 11, 7, 14, 11, 3, 9}, {1, 7, 3, 9, 7, 0, 14}, {1, 7, 3, 14, 7, 0, 9}, {1, 11, 3, 9, 11, 0, 14},
  {1, 11, 3, 14, 11, 0, 9}, {0, 14, 8, 9, 14, 5, 9}, {0, 14, 8, 14, 14, 5, 14}};
static const LvKasten rette_s3[] = {{1, 13, 19, 5, 5, 9, 14}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w_s3A[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3B[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_SCHNITT, 14, 8, 14, 17, 1},
  {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3X[] = {{LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3Y[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3Z[] = {{LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_SCHNITT, 14, 8, 14, 17, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3W[] = {{LV_STUETZE, 14, 5, 9, 0, 1}, {LV_STUETZE, 14, 5, 14, 0, 1}, {LV_BRENNER, 7, 1, 9, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0},
  {LV_FORT, 14, 5, 9, 0, 1}, {LV_FORT, 14, 5, 14, 0, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s3V[] = {{LV_SCHNITT, 14, 8, 9, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg_s3[] = {{'A', 4, w_s3A}, {'B', 6, w_s3B}, {'X', 2, w_s3X}, {'Y', 3, w_s3Y}, {'Z', 4, w_s3Z}, {'W', 7, w_s3W}, {'V', 2, w_s3V}};
#endif

/* ---- Level 16: Die haengende Halle ---- */
static const LvKasten haus_s4[] = {
  {5, 6, 6, 0, 8, 8, 8}, {5, 11, 11, 0, 8, 8, 8}, {5, 16, 16, 0, 8, 8, 8}, {5, 6, 6, 0, 8, 15, 15}, {5, 11, 11, 0, 8, 15, 15},
  {5, 16, 16, 0, 8, 15, 15}, {5, 6, 16, 9, 9, 8, 8}, {5, 6, 16, 9, 9, 15, 15}, {5, 8, 8, 9, 9, 9, 14}, {5, 11, 11, 9, 9, 9, 14},
  {5, 14, 14, 9, 9, 9, 14}, {3, 8, 14, 4, 4, 10, 13}, {LV_WAND | 1, 8, 14, 5, 6, 10, 13}};
static const LvKasten nachbar_s4[] = {
  {LV_WAND | 1, 18, 22, 0, 3, 9, 14}, {3, 18, 22, 3, 3, 9, 14}};
static const LvSand sand_s4[] = {{-5, 5, 5, 18}};
static const LvStab stab_s4[] = {
  {1, 6, 8, 8, 6, 4, 15}, {1, 6, 4, 8, 6, 0, 15}, {1, 6, 8, 15, 6, 4, 8}, {1, 6, 4, 15, 6, 0, 8}, {1, 16, 8, 8, 16, 4, 15},
  {1, 16, 4, 8, 16, 0, 15}, {1, 16, 8, 15, 16, 4, 8}, {1, 16, 4, 15, 16, 0, 8}, {1, 6, 8, 8, 11, 4, 8}, {1, 6, 4, 8, 11, 0, 8},
  {1, 11, 8, 8, 6, 4, 8}, {1, 11, 4, 8, 6, 0, 8}, {1, 6, 8, 15, 11, 4, 15}, {1, 6, 4, 15, 11, 0, 15}, {1, 11, 8, 15, 6, 4, 15},
  {1, 11, 4, 15, 6, 0, 15}, {0, 8, 9, 10, 8, 4, 10}, {0, 8, 9, 13, 8, 4, 13}, {0, 11, 9, 10, 11, 4, 10},
  {0, 11, 9, 13, 11, 4, 13}, {0, 14, 9, 10, 14, 4, 10}, {0, 14, 9, 13, 14, 4, 13}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w_s4A[] = {{LV_SCHNITT, 8, 9, 10, 16, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s4B[] = {{LV_SCHNITT, 14, 9, 13, 21, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s4X[] = {{LV_SCHNITT, 11, 9, 10, 18, 1}, {LV_SCHNITT, 11, 9, 13, 19, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_s4Y[] = {{LV_SCHNITT, 6, 8, 8, 0, 1}, {LV_SCHNITT, 6, 8, 15, 2, 1}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg_s4[] = {{'A', 2, w_s4A}, {'B', 2, w_s4B}, {'X', 3, w_s4X}, {'Y', 3, w_s4Y}};
#endif

#ifndef LV_OHNE_WEGE
#define WEGE_S(n) n
#define WEG_S(w) w
#else
#define WEGE_S(n) 0
#define WEG_S(w) 0
#endif
#define STAHL_LEVEL \
  [12] = {7, 5, 1, WEGE_S(5), haus_s1, nachbar_s1, sand_s1, WEG_S(weg_s1), 0, 0, 0, 0, 0, 0, 5, 0, 70, 8, 9, 7, 11, -400, 100, 27, 28, 11, 28, 0, 216, 2624, 314, stab_s1, 16, 0, 0}, \
  [13] = {15, 3, 1, WEGE_S(7), haus_s2, nachbar_s2, sand_s2, WEG_S(weg_s2), 0, 0, 0, 0, 0, 0, 5, 0, 60, 12, 11, 5, 9, -400, 100, 27, 27, 11, 24, 0, 216, 2716, 168, stab_s2, 16, 0, 0}, \
  [14] = {10, 0, 1, WEGE_S(7), haus_s3, nachbar_s3, sand_s3, WEG_S(weg_s3), 0, 0, 0, 0, 0, 0, 5, 0, 50, 22, 14, 5, 9, -400, 100, 26, 26, 11, 24, 0, 210, 3168, 0, stab_s3, 18, rette_s3, 1}, \
  [15] = {13, 2, 1, WEGE_S(4), haus_s4, nachbar_s4, sand_s4, WEG_S(weg_s4), 0, 0, 0, 0, 0, 0, 5, 0, 60, 2, 8, 9, 10, -400, 100, 25, 26, 9, 24, 0, 158, 1700, 84, stab_s4, 22, 0, 0},
