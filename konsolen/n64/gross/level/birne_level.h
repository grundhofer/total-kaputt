/* Level 17: Der alte Turm. Eigenes Haus fuer die Abrissbirne: ein hohler Backsteinturm mit Betondecken und Holzdach, wie ein Baum zu faellen. Vorn der Hof (Sand), hinten und an den Seiten Nachbarn. */
static const LvKasten haus_b1[] = {
  {LV_WAND | 1, 8, 15, 0, 12, 9, 14}, {3, 8, 15, 5, 5, 9, 14}, {3, 8, 15, 9, 9, 9, 14}, {2, 8, 15, 13, 13, 9, 14}};
static const LvKasten nachbar_b1[] = {{LV_WAND | 4, 8, 15, 0, 3, 18, 21}, {4, 8, 15, 3, 3, 18, 21}, {LV_WAND | 1, 19, 23, 0, 5, 10, 15}, {2, 19, 23, 5, 5, 10, 15}};
static const LvSand sand_b1[] = {{4, 19, -12, 8}};
#ifndef LV_OHNE_WEGE
static const LvSchritt w_b1A[] = {{LV_BIRNE, 9, 2, 9, ST_ZM, 187}, {LV_RUHE, 0, 0, 0, 0, 0}, {LV_BIRNE, 14, 2, 9, ST_ZM, 187}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_b1B[] = {{LV_BIRNE, 14, 1, 9, ST_ZM, 187}, {LV_RUHE, 0, 0, 0, 0, 0}, {LV_BIRNE, 9, 1, 9, ST_ZM, 187}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_b1X[] = {{LV_BIRNE, 9, 2, 9, ST_ZM, 187}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_b1Y[] = {{LV_BIRNE, 9, 2, 9, ST_ZM, 170}, {LV_RUHE, 0, 0, 0, 0, 0}, {LV_BIRNE, 14, 2, 9, ST_ZM, 170}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvSchritt w_b1Z[] = {{LV_BIRNE, 15, 2, 11, ST_XP, 190}, {LV_RUHE, 0, 0, 0, 0, 0}, {LV_BIRNE, 15, 2, 13, ST_XP, 190}, {LV_RUHE, 0, 0, 0, 0, 0}};
static const LvWeg weg_b1[] = {{'A', 4, w_b1A}, {'B', 4, w_b1B}, {'X', 2, w_b1X}, {'Y', 4, w_b1Y}, {'Z', 4, w_b1Z}};
#endif
#define BIRNE_LEVEL [16] = {4, 4, 1, WEGE_S(5), haus_b1, nachbar_b1, sand_b1, WEG_S(weg_b1), 0, 0, 0, 0, 0, 0, 5, 0, 70, 10, 11, 3, 9, -400, 100, 31, 24, 12, 20, 0, 408, 6336, 212},
