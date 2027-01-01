/* Wertetabelle der Karte "Marktplatz" (Level 13), je 100 Euro. Kaesten in Kernzellen, passend zu level/neu.txt @13.
   Spalten: Art, nur dieser Stoff, x, y, z, je Block, einmal bei 70 % (Auto, Gastank: sofort), Wasserschaden, Name */
#define SH_MAX 16
#if ST_PROFIL == ST_PROFIL_PS1
const ShDing SH[] = {
  {SH_GAS,  0,       15, 15, 0, 1,  4, 5,   0,  400,   0, "Gastank"},
  {SH_BAU,  0,        2, 5,  0, 11, 3, 6,   1,    0,   0, "Alter Turm (Ziel)"},
  {SH_BAU,  ST_GLAS,  7, 15, 0, 6,  1, 8,  40,    0, 300, "Schaufenster"},
  {SH_BAU,  0,        7, 15, 0, 6,  1, 8,  12, 2000,   0, "Kaufhaus"},
  {SH_AUTO, 0,       19, 20, 0, 0,  4, 4,   0,  600,  50, "Sportwagen"},
  {SH_TANK, 0,       17, 22, 4, 9,  2, 7,  10, 1200,   0, "Wassertank"},
  {SH_BAU,  0,       17, 22, 0, 3,  2, 7,  10,  500,   0, "Wasserturm"},
  {SH_AUTO, 0,        8, 9,  0, 0, 10, 10,   0,  250,  50, "Auto rot"},
  {SH_AUTO, 0,       11, 12, 0, 0,  0, 0,   0,  180,  50, "Auto blau"},
  {SH_AUTO, 0,        0, 1,  0, 0,  5, 5,   0,   60,   0, "Bauwagen"}};
const u16 SH_MARKE[3] = {1000, 5000, 9000};
#elif ST_PROFIL == ST_PROFIL_N64
const ShDing SH[] = {
  {SH_GAS,  0,       15, 15, 0, 1,  10, 11,   0,  400,   0, "Gastank"},
  {SH_BAU,  0,        2, 5,  0, 14, 9, 12,   1,    0,   0, "Alter Turm (Ziel)"},
  {SH_BAU,  ST_GLAS,  7, 15, 0, 6,  7, 14,  40,    0, 300, "Schaufenster"},
  {SH_BAU,  0,        7, 15, 0, 8,  7, 14,  12, 2000,   0, "Kaufhaus"},
  {SH_AUTO, 0,       19, 20, 0, 0,  10, 10,   0,  600,  50, "Sportwagen"},
  {SH_TANK, 0,       17, 22, 6, 11,  8, 13,  10, 1200,   0, "Wassertank"},
  {SH_BAU,  0,       17, 22, 0, 5,  8, 13,  10,  500,   0, "Wasserturm"},
  {SH_AUTO, 0,        8, 9,  0, 0,  5, 5,   0,  250,  50, "Auto rot"},
  {SH_AUTO, 0,       11, 12, 0, 0,  5, 5,   0,  180,  50, "Auto blau"},
  {SH_BAU,  ST_GLAS,  1, 6,  0, 2, 14, 20, 15,    0,   0, "Fenster Wohnhaus"},
  {SH_BAU,  0,        1, 6,  0, 6, 14, 20,  8, 1500,   0, "Wohnhaus"},
  {SH_AUTO, 0,        0, 1,  0, 0,  10, 10,   0,   60,   0, "Bauwagen"}};
const u16 SH_MARKE[3] = {1000, 5000, 9000};
#else
const ShDing SH[] = {{SH_BAU, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ""}}; const u16 SH_MARKE[3] = {1, 2, 3};   /* SNES: keine Karte, siehe LIESMICH.md */
#endif
const u8 SH_N = sizeof SH / sizeof *SH;
