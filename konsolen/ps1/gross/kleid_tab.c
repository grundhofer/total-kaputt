/* Die Kleider: 1 bis 12 Hauptspiel, 13 und 14 Schadenskarten, 15 bis 17 Haeuser zum Hineingehen. Reihenfolge der Kaesten: spaetere ueberschreiben fruehere. Farben als 0xBBGGRR. */
#include "kleid.h"
#define N_(a) (u8)(sizeof(a) / sizeof *(a))
#define BILD(n, x, z, b, h) {D_BILD, n - S_LAUB_, 0, 0, x, z, b, 0, h, 0}
#define HAUS(f, dach, db, x, z, w, t, h) {D_HAUS, f - F_MINT_, dach, db - F_MINT_, x, z, w, t, h, 0}
#define KLOTZ(x, z, w, t, y0, h, c) {D_KASTEN, 0, (y0) / 4, 0, x, z, w, t, h, c}
#define AUTO(x, z, quer, c) {D_AUTO, quer, 0, 0, x, z, 0, 0, 0, c}

#define GANZ(b) {0, 15, 0, 15, b, 0}
/* ---- 1 Pfahlhaus am Strand, frueher Morgen ---- */
static const KlKasten k1[] = {
    {4, 11, 5, 8, 2, 9, W_ROTHOLZ, W_STROH, W_HBRUCH, 0}, {5, 6, 6, 7, 2, 2, W_FROT, L_, L_, 0}, {9, 10, 6, 7, 2, 2, W_FROT, L_, L_, 0}, {4, 4, 6, 7, 5, 6, W_FROT, L_, L_, 0}, {11, 11, 6, 7, 5, 6, W_FROT, L_, L_, 0}, {4, 11, 9, 9, 2, 9, W_STROH, W_STROH, W_HBRUCH, 0},
    {14, 20, 0, 5, 2, 9, W_GRAUHOLZ, W_STROH, W_HBRUCH, 0}, {16, 17, 3, 4, 2, 2, W_FROT, L_, L_, 0}, {14, 14, 3, 4, 5, 6, W_FROT, L_, L_, 0}, {14, 20, 6, 6, 2, 9, W_STROH, W_STROH, W_HBRUCH, 0}};
static const KlForm f1[] = {{F_WALM, 4, 11, 9, 9, 2, 9, 40, 22}, {F_GIEBELX, 14, 20, 6, 6, 2, 9, 34, 16}};
static const KlBoden b1[] = {GANZ(B_SAND_), {0, 15, 13, 13, B_BRANDUNG_, 2}, {0, 15, 14, 15, B_MEER_, 0}, {3, 3, 9, 15, B_STEG_, 1}};
static const KlDing d1[] = {BILD(S_PALME_, -700, 420, 520, 640), BILD(S_PALME_, -1010, 60, 460, 560), BILD(S_PALME_, 1330, 560, 500, 620), BILD(S_BOOT_, -330, 1180, 330, 330), BILD(S_BOOT_, 760, 1330, 260, 260), BILD(S_SCHIRM_, -760, -420, 260, 230), BILD(S_BUSCH_, 560, 760, 180, 150), BILD(S_BUSCH_, -1200, -500, 200, 170),
    HAUS(F_HOLZ_, 1, F_STROH_, 420, 830, 330, 240, 190), KLOTZ(-790, 700, 12, 12, 0, 70, 0x506890), KLOTZ(-790, 1000, 12, 12, 0, 70, 0x506890), BILD(S_FASS_, 640, 520, 70, 78), BILD(S_FASS_, 700, 560, 70, 78)};

/* ---- 2 Eckladen am Marktplatz, Mittag ---- */
static const KlKasten k2[] = {
    {2, 11, 3, 3, 2, 2, W_MARKISE, W_MARKISE, L_, 0}, {2, 2, 3, 3, 2, 11, W_MARKISE, L_, L_, 0}, {2, 11, 5, 9, 2, 11, W_OCKER, W_BIBER, W_HBRUCH, 0}, {4, 5, 6, 7, 2, 2, W_FOCKER, L_, L_, 0}, {8, 9, 6, 7, 2, 2, W_FOCKER, L_, L_, 0}, {11, 11, 6, 7, 6, 7, W_FOCKER, L_, L_, 0}, {2, 2, 6, 7, 4, 9, W_FOCKER, L_, L_, 0}, {2, 11, 10, 10, 2, 11, W_OCKER, W_BIBER, W_HBRUCH, 0},
    {15, 21, 0, 6, 2, 11, W_MINT, W_SCHIEFER, W_ZBRUCH, 0}, {16, 21, 1, 6, 2, 2, W_FMINT, L_, L_, 0}, {15, 15, 1, 6, 2, 11, W_FMINT, L_, L_, 0}, {21, 21, 1, 6, 2, 11, W_FMINT, L_, L_, 0}, {15, 21, 7, 7, 2, 11, W_MINT, W_SCHIEFER, W_HBRUCH, 0}};
static const KlForm f2[] = {{F_GIEBELX, 2, 11, 10, 10, 2, 11, 42, 18}, {F_GIEBELZ, 15, 21, 7, 7, 2, 11, 44, 14}};
static const KlBoden b2[] = {GANZ(B_PFLASTER_), {0, 15, 0, 1, B_ASPHALT_, 0}, {0, 15, 2, 2, B_BORD_, 0}, {4, 11, 5, 11, B_PLATTEN_, 0}};
static const KlDing d2[] = {HAUS(F_ROSA_, 1, F_BIBER_, -620, 1180, 420, 300, 470), HAUS(F_OCKER_, 2, F_SCHIEFER_, -120, 1200, 360, 300, 560), HAUS(F_HELL_, 1, F_BIBER_, 330, 1190, 440, 300, 420), HAUS(F_MINT_, 2, F_BIBER_, 860, 1210, 400, 300, 540), HAUS(F_OCKER_, 1, F_BIBER_, -1250, 500, 300, 460, 450), HAUS(F_ZIEGEL_, 2, F_SCHIEFER_, 1380, 480, 300, 460, 470), HAUS(F_ROSA_, 3, F_BIBER_, 1340, -260, 300, 380, 400),
    KLOTZ(-760, 760, 150, 90, 0, 62, 0x4878a0), KLOTZ(-760, 760, 180, 130, 116, 134, 0x3838c8), KLOTZ(-500, 800, 140, 90, 0, 62, 0x4878a0), KLOTZ(-500, 800, 170, 130, 116, 134, 0xe0e8f0), KLOTZ(-240, 790, 140, 90, 0, 62, 0x4878a0), KLOTZ(-240, 790, 170, 130, 116, 134, 0x50a048),
    BILD(S_LAUB_, -960, 240, 330, 400), BILD(S_LAUB_, 620, 760, 330, 400), BILD(S_LAMPE_, -700, -300, 100, 300), BILD(S_LAMPE_, 420, 700, 100, 300), BILD(S_FASS_, -640, 660, 66, 74), AUTO(-900, -840, 0, 0x3040c0), AUTO(760, -900, 0, 0xc0a050)};

/* ---- 3 Fabrikschlot, Sonnenuntergang ---- */
static const KlKasten k3[] = {
    {9, 12, 0, 1, 7, 10, W_KLINKER, W_KLINKER, W_ZBRUCH, 0}, {9, 12, 2, 11, 7, 10, W_ZIEGEL, W_TEER, W_ZBRUCH, 0}, {9, 12, 8, 9, 7, 10, W_KALK, W_TEER, W_ZBRUCH, 0}, {9, 12, 11, 11, 7, 10, W_KLINKER, W_TEER, W_ZBRUCH, 0},
    {14, 20, 0, 6, 4, 11, W_KLINKER, W_ZINK, W_ZBRUCH, 0}, {14, 20, 1, 2, 4, 11, W_FABRIK, L_, L_, 60}, {14, 20, 4, 5, 4, 11, W_FABRIK, L_, L_, 45}, {8, 14, 0, 3, 0, 1, W_SANDSTEIN, W_DECKPLATTE, W_ZBRUCH, 0}};
static const KlForm f3[] = {{F_RUND, 9, 12, 2, 11, 7, 10, 138, 0}, {F_GIEBELX, 14, 20, 6, 6, 4, 11, 30, 0}};
static const KlBoden b3[] = {GANZ(B_ASCHE_), {0, 15, 13, 13, B_GLEIS_, 0}, {0, 15, 3, 4, B_SCHOTTER_, 0}, {4, 4, 0, 12, B_GLEIS_, 1}, {9, 15, 6, 10, B_PLATTEN_, 0}};
static const KlDing d3[] = {HAUS(F_KLINKER_, 1, F_BLECH_, -520, 1210, 620, 260, 330), HAUS(F_KLINKER_, 1, F_BLECH_, 180, 1230, 620, 260, 330), HAUS(F_ZIEGEL_, 0, F_BLECH_, 820, 1250, 420, 260, 460), HAUS(F_KLINKER_, 2, F_BLECH_, -1260, 460, 300, 560, 300), HAUS(F_ZIEGEL_, 2, F_BLECH_, 1380, 420, 300, 520, 360),
    KLOTZ(-300, 1130, 70, 70, 0, 760, 0x384880), KLOTZ(560, 1130, 60, 60, 0, 620, 0x384880), BILD(S_KRAN_, -900, 900, 560, 700), BILD(S_FASS_, -560, 420, 80, 90), BILD(S_FASS_, -620, 370, 80, 90), BILD(S_FASS_, -500, 360, 80, 90), KLOTZ(-512, 760, 90, 200, 24, 110, 0x406078), KLOTZ(-512, 520, 90, 200, 24, 110, 0x384c88)};

/* ---- 4 Stadthaus in der Gasse, Regen ---- */
static const KlKasten k4[] = {
    {5, 12, 4, 4, 3, 8, W_BALKEN, W_BALKEN, W_HBRUCH, 0}, {5, 12, 5, 9, 3, 8, W_MINT, W_SCHIEFER, W_HBRUCH, 0}, {5, 12, 6, 9, 3, 8, W_FMINT, L_, L_, 38}, {5, 12, 10, 10, 3, 8, W_MINT, W_SCHIEFER, W_HBRUCH, 0},
    {15, 18, 0, 7, 3, 10, W_FZIEGEL, W_TEER, W_ZBRUCH, 30}, {0, 2, 0, 7, 3, 8, W_FHELL, W_TEER, W_ZBRUCH, 30}, {5, 12, 0, 7, 11, 11, W_FOCKER, W_TEER, W_ZBRUCH, 0}, {5, 12, 0, 2, 0, 0, W_GRANIT, W_DECKPLATTE, W_ZBRUCH, 0}};
static const KlForm f4[] = {{F_GIEBELZ, 5, 12, 10, 10, 3, 8, 58, 16}};
static const KlBoden b4[] = {GANZ(B_PFLASTER_), {0, 15, 2, 3, B_ASPHALT_, 0}, {0, 15, 4, 4, B_BORD_, 0}, {0, 15, 12, 12, B_ASPHALT_, 0}};
static const KlDing d4[] = {HAUS(F_HELL_, 0, F_SCHIEFER_, -560, 1050, 440, 300, 720), HAUS(F_ZIEGEL_, 1, F_SCHIEFER_, -80, 1080, 460, 300, 640), HAUS(F_ROSA_, 0, F_SCHIEFER_, 400, 1060, 420, 300, 760), HAUS(F_KLINKER_, 1, F_SCHIEFER_, 880, 1070, 440, 300, 600), HAUS(F_OCKER_, 0, F_SCHIEFER_, 1160, 420, 300, 560, 700), HAUS(F_KLINKER_, 0, F_SCHIEFER_, -1130, 480, 300, 600, 700), HAUS(F_HELL_, 1, F_SCHIEFER_, -1150, -240, 300, 500, 560),
    BILD(S_LAMPE_, -430, 480, 110, 330), BILD(S_LAMPE_, 760, 560, 110, 330), BILD(S_LAMPE_, -800, -260, 110, 330), AUTO(-700, 820, 0, 0x584838), AUTO(560, 860, 0, 0x304878)};

/* ---- 5 Autohaus an der Allee, klarer Tag ---- */
static const KlKasten k5[] = {
    {2, 13, 0, 4, 1, 10, W_BETON, W_BETON, W_BBRUCH, 0}, {2, 13, 5, 6, 1, 10, W_GLASBAND, W_TEER, W_BBRUCH, 0}, {2, 13, 7, 7, 1, 10, W_KUPFER, W_KUPFER, W_HBRUCH, 0},
    {16, 22, 0, 6, 3, 9, W_BETON, W_TEER, W_ZBRUCH, 0}, {16, 22, 1, 6, 3, 9, W_FBETON, L_, L_, 0}};
static const KlForm f5[] = {{F_WALM, 2, 13, 7, 7, 1, 10, 26, 24}};
static const KlBoden b5[] = {GANZ(B_PLATTEN_), {0, 15, 0, 3, B_ASPHALT_, 0}, {0, 15, 2, 2, B_LINIE_, 0}, {0, 15, 4, 4, B_BORD_, 0}, {0, 15, 12, 15, B_GRAS_, 0}, {0, 2, 5, 15, B_GRAS_, 0}};
static const KlDing d5[] = {BILD(S_LAUB_, -860, 860, 400, 500), BILD(S_LAUB_, -420, 900, 400, 500), BILD(S_LAUB_, 20, 920, 400, 500), BILD(S_LAUB_, 460, 900, 400, 500), BILD(S_LAUB_, 900, 860, 400, 500), BILD(S_LAUB_, -960, 360, 360, 450), BILD(S_LAUB_, -960, -100, 360, 450), BILD(S_LAUB_, 1260, 300, 360, 450),
    HAUS(F_KALK_, 0, F_BETON_, -700, 1340, 420, 260, 560), HAUS(F_BETON_, 0, F_BETON_, 240, 1360, 500, 260, 700), HAUS(F_KALK_, 0, F_BETON_, 900, 1340, 380, 260, 480), AUTO(-640, 520, 1, 0x3038d0), AUTO(-640, 340, 1, 0xd0a040), AUTO(-640, 160, 1, 0x40c0f0), AUTO(-900, -720, 0, 0xe8e8e8), AUTO(700, -860, 0, 0x50a050), BILD(S_LAMPE_, 500, 660, 110, 380)};

/* ---- 6 Uhrturm in der Altstadt, Nacht ---- */
static const KlKasten k6[] = {
    {6, 11, 0, 8, 3, 7, W_KLINKER, W_TEER, W_ZBRUCH, 0}, {6, 11, 1, 8, 3, 7, W_FKLINKER, L_, L_, 55}, {6, 11, 9, 10, 3, 7, W_SANDSTEIN, W_KUPFER, W_BBRUCH, 0}, {8, 9, 9, 10, 3, 3, W_UHR, L_, L_, 100}, {6, 6, 9, 10, 4, 5, W_UHR, L_, L_, 100}, {11, 11, 9, 10, 4, 5, W_UHR, L_, L_, 100}, {8, 9, 9, 10, 7, 7, W_UHR, L_, L_, 100}, {6, 11, 11, 11, 3, 7, W_KUPFER, W_KUPFER, W_BBRUCH, 0},
    {16, 20, 0, 6, 1, 11, W_FHELL, W_BIBER, W_ZBRUCH, 42}, {16, 20, 7, 7, 1, 11, W_SANDSTEIN, W_BIBER, W_HBRUCH, 0}, {3, 13, 0, 6, 10, 11, W_FZIEGEL, W_TEER, W_ZBRUCH, 40}, {0, 1, 0, 5, 1, 9, W_FHELL, W_TEER, W_ZBRUCH, 40}, {6, 11, 0, 2, 0, 0, W_GRANIT, W_DECKPLATTE, W_ZBRUCH, 0}};
static const KlForm f6[] = {{F_WALM, 6, 11, 11, 11, 3, 7, 80, 12}, {F_GIEBELZ, 16, 20, 7, 7, 1, 11, 60, 12}};
static const KlBoden b6[] = {GANZ(B_PFLASTER_), {5, 10, 3, 11, B_PLATTEN_, 0}};
static const KlDing d6[] = {HAUS(F_ROSA_, 2, F_BIBER_, -640, 1080, 380, 300, 480), HAUS(F_HELL_, 1, F_BIBER_, -200, 1110, 440, 300, 400), HAUS(F_OCKER_, 2, F_SCHIEFER_, 260, 1090, 380, 300, 520), HAUS(F_ZIEGEL_, 1, F_BIBER_, 720, 1100, 460, 300, 430), HAUS(F_KLINKER_, 2, F_BIBER_, 1250, 420, 320, 460, 480), HAUS(F_HELL_, 1, F_BIBER_, -1190, 420, 320, 460, 450), HAUS(F_OCKER_, 2, F_BIBER_, -1190, -160, 320, 400, 420),
    BILD(S_LAMPE_, -300, 420, 110, 320), BILD(S_LAMPE_, 430, 640, 110, 320), BILD(S_LAMPE_, -760, -240, 110, 320), BILD(S_LAMPE_, 420, -500, 110, 320)};

/* ---- 7 Hafenspeicher, Abend ---- */
static const KlKasten k7[] = {
    {2, 13, 0, 3, 8, 9, W_KLINKER, W_TEER, W_BBRUCH, 0}, {2, 13, 4, 4, 1, 9, W_BALKEN, W_BALKEN, W_BBRUCH, 0}, {2, 13, 5, 6, 1, 9, W_KLINKER, W_TEER, W_BBRUCH, 0}, {4, 5, 5, 6, 1, 1, W_ZTOR, L_, L_, 0}, {10, 11, 5, 6, 1, 1, W_ZTOR, L_, L_, 0}, {7, 8, 5, 6, 1, 1, W_FKLINKER, L_, L_, 100}, {2, 2, 5, 6, 2, 7, W_FKLINKER, L_, L_, 40}, {13, 13, 5, 6, 2, 7, W_FKLINKER, L_, L_, 40}, {2, 13, 7, 7, 1, 9, W_KLINKER, W_BIBER, W_HBRUCH, 0},
    {16, 22, 0, 6, 3, 9, W_GRUENHOLZ, W_TEER, W_ZBRUCH, 0}, {18, 19, 0, 1, 3, 3, W_ZTOR, L_, L_, 0}, {16, 22, 3, 4, 3, 9, W_FABRIK, L_, L_, 50}};
static const KlForm f7[] = {{F_GIEBELZ, 2, 13, 7, 7, 1, 9, 36, 16}, {F_GIEBELX, 16, 22, 6, 6, 3, 9, 32, 0}};
static const KlBoden b7[] = {GANZ(B_PFLASTER_), {0, 15, 13, 13, B_KAI_, 0}, {0, 15, 14, 15, B_HAFEN_, 0}, {3, 3, 0, 12, B_GLEIS_, 1}, {0, 2, 0, 15, B_HAFEN_, 0}, {2, 2, 0, 13, B_KAI_, 3}};
static const KlDing d7[] = {BILD(S_KRAN_, -560, 860, 700, 860), BILD(S_KRAN_, 200, 900, 640, 800), BILD(S_KRAN_, 1000, 880, 640, 800), BILD(S_BOOT_, -980, 260, 360, 360), BILD(S_BOOT_, -300, 1220, 380, 380), BILD(S_BOOT_, 620, 1300, 340, 340),
    HAUS(F_CONTAINER_, 0, F_BLECH_, -420, 640, 260, 110, 110), HAUS(F_KLINKER_, 2, F_BIBER_, 1390, 620, 340, 360, 420), KLOTZ(500, 700, 240, 100, 0, 104, 0x3858b8), KLOTZ(560, 700, 240, 100, 106, 208, 0x907038), BILD(S_FASS_, -420, 460, 76, 84), BILD(S_FASS_, -360, 420, 76, 84), BILD(S_LAMPE_, 420, 560, 110, 360), BILD(S_LAMPE_, -640, -160, 110, 360)};

/* ---- 8 Strandhotel, praller Mittag ---- */
static const KlKasten k8[] = {
    {0, 9, 0, 3, 0, 11, W_KALK, W_KALK, W_BBRUCH, 0}, {0, 2, 0, 2, 0, 5, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {7, 9, 0, 2, 0, 5, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {0, 9, 4, 9, 0, 11, W_HOTEL, W_KALK, W_KALKBRUCH, 0}, {0, 9, 10, 10, 0, 11, W_KALK, W_TERRASSE, W_KALKBRUCH, 0}, {2, 7, 10, 10, 3, 8, L_, W_POOL, L_, 0},
    {13, 19, 0, 6, 3, 11, W_OCKER, W_BIBER, W_ZBRUCH, 0}, {13, 19, 1, 6, 3, 11, W_FOCKER, L_, L_, 0}, {13, 19, 7, 7, 3, 11, W_OCKER, W_BIBER, W_HBRUCH, 0}};
static const KlForm f8[] = {{F_WALM, 13, 19, 7, 7, 3, 11, 40, 18}};
static const KlBoden b8[] = {GANZ(B_PLATTEN_), {0, 15, 12, 12, B_SAND_, 0}, {0, 15, 13, 13, B_BRANDUNG_, 2}, {0, 15, 14, 15, B_MEER_, 0}, {0, 2, 0, 12, B_SAND_, 0}, {13, 15, 9, 12, B_SAND_, 0}, {3, 15, 0, 1, B_ASPHALT_, 0}, {3, 15, 2, 2, B_BORD_, 0}};
static const KlDing d8[] = {BILD(S_PALME_, -760, 700, 480, 620), BILD(S_PALME_, 240, 740, 480, 640), BILD(S_PALME_, 860, 760, 460, 600), BILD(S_PALME_, -980, -160, 480, 620), BILD(S_PALME_, 1240, 200, 460, 600), BILD(S_SCHIRM_, -960, 400, 220, 210), BILD(S_SCHIRM_, -760, 200, 220, 210), BILD(S_SCHIRM_, -480, 760, 220, 210), BILD(S_SCHIRM_, 480, 780, 220, 210), BILD(S_BOOT_, -240, 1260, 330, 330), BILD(S_BOOT_, 900, 1320, 300, 300),
    KLOTZ(-860, 420, 120, 44, 10, 26, 0xe8f0f0), KLOTZ(-660, 220, 120, 44, 10, 26, 0xe8f0f0), KLOTZ(-380, 780, 120, 44, 10, 26, 0x60c8f0), AUTO(700, -860, 0, 0x4060e8)};

/* ---- 9 Bruecke ueber den Fluss, klarer Morgen in den Bergen ---- */
static const KlKasten k9[] = {
    {0, 23, 7, 7, 4, 6, W_DECKPLATTE, W_TEER, W_BBRUCH, 0}, {3, 4, 0, 6, 3, 7, W_GRANIT, W_GRANIT, W_BBRUCH, 0}, {19, 20, 0, 6, 3, 7, W_GRANIT, W_GRANIT, W_BBRUCH, 0}, {2, 2, 6, 6, 4, 6, W_GRANIT, W_GRANIT, W_BBRUCH, 0}, {5, 5, 6, 6, 4, 6, W_GRANIT, W_GRANIT, W_BBRUCH, 0}, {18, 18, 6, 6, 4, 6, W_GRANIT, W_GRANIT, W_BBRUCH, 0}, {21, 21, 6, 6, 4, 6, W_GRANIT, W_GRANIT, W_BBRUCH, 0},
    {3, 20, 8, 8, 4, 6, W_GELAENDER, W_BALKEN, W_HBRUCH, 0}, {11, 12, 8, 9, 4, 6, W_ROTHOLZ, W_KUPFER, W_HBRUCH, 0}, {0, 2, 8, 11, 4, 6, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {21, 23, 8, 11, 4, 6, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {0, 2, 11, 11, 4, 6, W_SANDSTEIN, W_KUPFER, W_ZBRUCH, 0}, {21, 23, 11, 11, 4, 6, W_SANDSTEIN, W_KUPFER, W_ZBRUCH, 0},
    {0, 1, 0, 6, 4, 6, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {22, 23, 0, 6, 4, 6, W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH, 0}, {2, 2, 8, 9, 4, 5, W_KTORS, L_, L_, 0}, {21, 21, 8, 9, 4, 5, W_KTORS, L_, L_, 0}, {1, 2, 9, 10, 4, 4, W_KTORS, L_, L_, 0}, {21, 22, 9, 10, 4, 4, W_KTORS, L_, L_, 0},
    {8, 15, 0, 0, 10, 11, W_TEER, W_BALKEN, W_ZBRUCH, 0}, {8, 15, 1, 2, 10, 11, W_ROTHOLZ, W_ZINK, W_ZBRUCH, 0}, {10, 13, 1, 2, 10, 10, W_FROT, L_, L_, 0}};
static const KlForm f9[] = {{F_BOGEN, 5, 5, 6, 6, 4, 6, 54, 0}, {F_BOGEN, 21, 21, 6, 6, 4, 6, 54, 0}, {F_BOGEN, 2, 2, 6, 6, 4, 6, -54, 0}, {F_BOGEN, 18, 18, 6, 6, 4, 6, -54, 0}, {F_WALM, 0, 2, 11, 11, 4, 6, 120, 12}, {F_WALM, 21, 23, 11, 11, 4, 6, 120, 12}, {F_GIEBELX, 11, 12, 9, 9, 4, 6, 52, 8}};
static const KlBoden b9[] = {GANZ(B_WIESE_), {6, 6, 0, 15, B_UFER_, 3}, {13, 13, 0, 15, B_UFER_, 1}, {7, 12, 0, 15, B_FLUSS_, 1}, {0, 5, 8, 8, B_WEG_, 0}, {14, 15, 8, 8, B_WEG_, 0}};
static const KlDing d9[] = {BILD(S_TANNE_, -760, 620, 330, 560), BILD(S_TANNE_, -980, 480, 330, 560), BILD(S_TANNE_, -620, 900, 330, 560), BILD(S_TANNE_, -1240, 760, 350, 600), BILD(S_TANNE_, -1050, -260, 330, 560), BILD(S_TANNE_, 960, 700, 330, 560), BILD(S_TANNE_, 1180, 520, 350, 600), BILD(S_TANNE_, 860, 980, 330, 560), BILD(S_TANNE_, 1360, 60, 350, 600), BILD(S_TANNE_, -900, 1140, 330, 560), BILD(S_BUSCH_, -560, 460, 170, 140), BILD(S_BUSCH_, 820, 420, 170, 140), HAUS(F_HOLZ_, 1, F_BIBER_, -980, 1000, 300, 220, 190), BILD(S_BOOT_, 160, 1160, 280, 280)};

/* ---- 10 Wasserturm am Werk, windiger Tag ---- */
static const KlKasten k10[] = {
    {8, 15, 0, 5, 3, 10, W_KLINKER, W_KLINKER, W_ZBRUCH, 0}, {8, 15, 6, 6, 3, 10, W_ROHBETON, W_ROHBETON, W_BBRUCH, 0}, {8, 15, 7, 9, 3, 10, W_TANK, W_ZINK, W_HBRUCH, 0}, {8, 15, 8, 8, 3, 10, W_WASSERBAND, W_ZINK, W_HBRUCH, 0}, {8, 15, 9, 11, 3, 10, W_ZINK, W_ZINK, W_HBRUCH, 0}, {8, 15, 9, 9, 3, 10, W_TANK, W_ZINK, W_HBRUCH, 0}, {10, 13, 7, 8, 5, 8, W_TANK, W_TANK, W_ZBRUCH, 0},
    {19, 23, 0, 7, 4, 11, W_KLINKER, W_TEER, W_ZBRUCH, 0}, {19, 23, 1, 6, 4, 11, W_FABRIK, L_, L_, 0}, {0, 3, 0, 6, 7, 11, W_FZIEGEL, W_BIBER, W_ZBRUCH, 0}, {0, 3, 6, 6, 7, 11, W_ZIEGEL, W_BIBER, W_HBRUCH, 0}, {16, 22, 0, 2, 0, 0, W_KLINKER, W_DECKPLATTE, W_ZBRUCH, 0}};
static const KlForm f10[] = {{F_RUND, 8, 15, 6, 9, 3, 10, 258, 0}, {F_KEGEL, 8, 15, 9, 11, 3, 10, 48, 10}, {F_GIEBELX, 0, 3, 6, 6, 7, 11, 56, 12}};
static const KlBoden b10[] = {GANZ(B_GRAS_), {0, 15, 13, 13, B_GLEIS_, 0}, {0, 15, 12, 12, B_SCHOTTER_, 0}, {7, 12, 3, 11, B_KIES_, 0}, {0, 15, 2, 2, B_WEG_, 0}, {9, 9, 0, 3, B_WEG_, 1}};
static const KlDing d10[] = {HAUS(F_KLINKER_, 1, F_BLECH_, 420, 1220, 640, 260, 300), HAUS(F_BETON_, 0, F_BETON_, 1080, 1240, 420, 260, 500), KLOTZ(820, 1130, 64, 64, 0, 700, 0x5868a8), BILD(S_LAUB_, -760, 940, 360, 440), BILD(S_LAUB_, -1120, 520, 360, 440), BILD(S_LAUB_, -1060, -120, 340, 420), BILD(S_LAUB_, 1340, 260, 360, 440), BILD(S_BUSCH_, -700, 340, 190, 160), BILD(S_BUSCH_, 640, 760, 190, 160),
    KLOTZ(-420, 704, 260, 96, 24, 120, 0x3048a0), KLOTZ(-130, 704, 260, 96, 24, 120, 0x486840), KLOTZ(160, 704, 260, 96, 24, 120, 0x3048a0), AUTO(-900, -700, 0, 0x40a0e0)};

/* ---- 11 Kirche, Abenddaemmerung ---- */
static const KlKasten k11[] = {
    {3, 6, 0, 7, 3, 6, W_KALK, W_KALK, W_KALKBRUCH, 0}, {4, 5, 6, 7, 3, 3, W_UHR, L_, L_, 100}, {3, 3, 6, 7, 4, 5, W_UHR, L_, L_, 100}, {3, 6, 8, 9, 3, 6, W_GLOCKE, W_SANDSTEIN, W_KALKBRUCH, 0}, {3, 6, 10, 11, 3, 6, W_SCHIEFER, W_SCHIEFER, W_HBRUCH, 0}, {4, 5, 0, 1, 3, 3, W_KTOR, L_, L_, 0},
    {8, 19, 0, 4, 1, 8, W_KALK, W_KALK, W_KALKBRUCH, 0}, {9, 10, 1, 2, 1, 8, W_KFENSTER, L_, L_, 100}, {12, 13, 1, 2, 1, 8, W_KFENSTER, L_, L_, 100}, {15, 16, 1, 2, 1, 8, W_KFENSTER, L_, L_, 100}, {9, 10, 3, 4, 1, 8, W_KSPITZE, L_, L_, 100}, {12, 13, 3, 4, 1, 8, W_KSPITZE, L_, L_, 100}, {15, 16, 3, 4, 1, 8, W_KSPITZE, L_, L_, 100}, {19, 19, 1, 2, 3, 6, W_KFENSTER, L_, L_, 100}, {19, 19, 3, 4, 3, 6, W_KSPITZE, L_, L_, 100}, {8, 19, 5, 7, 1, 8, W_KALK, W_SCHIEFER, W_HBRUCH, 0},
    {0, 1, 0, 3, 8, 11, W_FZIEGEL, W_BIBER, W_ZBRUCH, 60}, {0, 1, 4, 4, 8, 11, W_ZIEGEL, W_BIBER, W_ZBRUCH, 0}};
static const KlForm f11[] = {{F_WALM, 3, 6, 10, 11, 3, 6, 128, 10}, {F_GIEBELX, 8, 19, 5, 7, 1, 8, 50, 14}, {F_GIEBELZ, 0, 1, 4, 4, 8, 11, 60, 8}};
static const KlBoden b11[] = {GANZ(B_WIESE_), {5, 5, 0, 8, B_WEG_, 1}, {0, 15, 2, 2, B_WEG_, 0}, {5, 5, 2, 2, B_KIES_, 0}};
static const KlDing d11[] = {BILD(S_GRAB_, -720, 120, 90, 100), BILD(S_GRAB_, -860, 160, 90, 100), BILD(S_GRAB_, -780, 300, 90, 100), BILD(S_GRAB_, -940, 320, 90, 100), BILD(S_GRAB_, -640, 420, 90, 100), BILD(S_GRAB_, -820, 460, 90, 100), BILD(S_GRAB_, 60, 440, 90, 100), BILD(S_GRAB_, 220, 460, 90, 100), BILD(S_GRAB_, 380, 430, 90, 100), BILD(S_GRAB_, 520, 460, 90, 100), BILD(S_LAUB_, -1060, 700, 420, 520), BILD(S_LAUB_, 1120, 560, 420, 520), BILD(S_LAUB_, 240, 860, 420, 520), BILD(S_TANNE_, -1240, 60, 330, 540), BILD(S_BUSCH_, -420, 560, 190, 150), BILD(S_BUSCH_, 800, 520, 190, 150),
    HAUS(F_OCKER_, 1, F_BIBER_, -640, 1200, 380, 260, 260), HAUS(F_HELL_, 1, F_STROH_, 720, 1180, 380, 260, 240), BILD(S_LAMPE_, -330, 360, 100, 290), BILD(S_LAMPE_, -330, -560, 100, 290)};

/* ---- 12 Silo am Hafen, grauer Tag ---- */
static const KlKasten k12[] = {
    {7, 18, 0, 3, 4, 9, W_ROHBETON, W_ROHBETON, W_BBRUCH, 0}, {7, 18, 4, 11, 4, 9, W_WELLBLECH, W_ZINK, W_HBRUCH, 0}, {7, 10, 8, 9, 4, 9, W_KORNBAND, L_, L_, 0}, {7, 18, 11, 11, 4, 9, W_ZINK, W_ZINK, W_HBRUCH, 0}, {8, 9, 4, 10, 5, 8, W_KORN, W_KORN, W_KORN, 0},
    {21, 23, 0, 6, 2, 11, W_KLINKER, W_TEER, W_ZBRUCH, 0}, {21, 23, 1, 6, 2, 11, W_FKLINKER, L_, L_, 14}};
static const KlForm f12[] = {{F_ROEHREN, 7, 18, 4, 11, 4, 9, 4, 44}, {F_WALM, 7, 10, 11, 11, 4, 9, 72, 0}, {F_WALM, 11, 14, 11, 11, 4, 9, 72, 0}, {F_WALM, 15, 18, 11, 11, 4, 9, 72, 0}};
static const KlBoden b12[] = {GANZ(B_ASPHALT_), {6, 14, 3, 11, B_PLATTEN_, 0}, {0, 15, 12, 12, B_GLEIS_, 0}, {0, 15, 13, 13, B_KAI_, 0}, {0, 15, 14, 15, B_HAFEN_, 0}, {5, 5, 0, 11, B_GLEIS_, 1}};
static const KlDing d12[] = {HAUS(F_CONTAINER_, 0, F_BLECH_, -620, 560, 280, 110, 110), KLOTZ(-620, 700, 280, 110, 0, 110, 0x406898), KLOTZ(-580, 630, 280, 110, 112, 222, 0x906830), KLOTZ(-980, 420, 280, 110, 0, 110, 0x509050), KLOTZ(-960, 420, 280, 110, 112, 222, 0x3848b0), BILD(S_KRAN_, -260, 860, 700, 880), BILD(S_KRAN_, 560, 900, 700, 880), BILD(S_KRAN_, 1240, 700, 660, 820), KLOTZ(300, 1330, 900, 180, 0, 150, 0x384048), KLOTZ(20, 1330, 150, 150, 150, 330, 0xc8d0d0), KLOTZ(420, 1330, 220, 140, 150, 210, 0x3850a8),
    KLOTZ(-400, 578, 220, 90, 24, 120, 0x506070), KLOTZ(-160, 578, 220, 90, 24, 120, 0x506070), BILD(S_LAMPE_, -480, -120, 110, 380)};

/* ---- 13 Marktplatz (Schaden), blaue Stunde, alle Fenster an ---- */
static const KlKasten k13[] = {
    {0, 8, 0, 2, 1, 8, W_SANDSTEIN, W_TEER, W_ZBRUCH, 0}, {0, 8, 3, 3, 1, 8, W_MARKISE, W_MARKISE, W_HBRUCH, 0}, {0, 8, 4, 5, 1, 8, W_FHELL, L_, W_ZBRUCH, 70}, {0, 8, 6, 6, 1, 8, W_KUPFER, W_TERRASSE, W_BBRUCH, 0}, {8, 8, 0, 1, 4, 5, W_ROT, W_ROT, W_ZBRUCH, 0},
    {10, 13, 0, 6, 3, 6, W_FKLINKER, W_TEER, W_ZBRUCH, 55}, {10, 13, 7, 10, 3, 6, W_SANDSTEIN, W_KUPFER, W_BBRUCH, 0}, {11, 12, 9, 10, 3, 6, W_UHR, L_, L_, 100}, {10, 13, 9, 10, 4, 5, W_UHR, L_, L_, 100}, {10, 13, 11, 11, 3, 6, W_KUPFER, W_KUPFER, W_BBRUCH, 0},
    {17, 22, 0, 3, 2, 7, W_KLINKER, W_KLINKER, W_ZBRUCH, 0}, {17, 22, 4, 4, 2, 7, W_ROHBETON, W_ROHBETON, W_BBRUCH, 0}, {17, 22, 5, 7, 2, 7, W_TANK, W_ZINK, W_HBRUCH, 0}, {17, 22, 6, 6, 2, 7, W_WASSERBAND, L_, L_, 0}, {17, 22, 7, 9, 2, 7, W_ZINK, W_ZINK, W_HBRUCH, 0},
    {10, 13, 2, 2, 9, 11, W_KUPFER, W_KUPFER, W_HBRUCH, 0}, {11, 12, 0, 0, 0, 0, W_ROT, W_ROT, W_HBRUCH, 0}, {15, 15, 0, 1, 4, 5, W_BLAU, W_BLAU, W_ZBRUCH, 0}, {23, 23, 0, 0, 5, 5, W_OCKER, W_BLAU, W_HBRUCH, 0}, {19, 20, 0, 0, 4, 4, W_GRUENHOLZ, W_ZINK, W_HBRUCH, 0}};
static const KlForm f13[] = {{F_WALM, 10, 13, 11, 11, 3, 6, 72, 12}, {F_RUND, 17, 22, 4, 7, 2, 7, 196, 0}, {F_KEGEL, 17, 22, 7, 9, 2, 7, 44, 8}, {F_GIEBELX, 10, 13, 2, 2, 9, 11, 30, 10}};
static const KlBoden b13[] = {GANZ(B_PFLASTER_), {0, 15, 0, 1, B_ASPHALT_, 0}, {0, 15, 2, 2, B_BORD_, 0}, {3, 15, 4, 11, B_PLATTEN_, 0}};
static const KlDing d13[] = {HAUS(F_ROSA_, 1, F_BIBER_, -560, 1160, 420, 280, 430), HAUS(F_OCKER_, 2, F_SCHIEFER_, -80, 1180, 380, 280, 540), HAUS(F_MINT_, 1, F_BIBER_, 400, 1170, 420, 280, 410), HAUS(F_ZIEGEL_, 2, F_SCHIEFER_, 880, 1190, 400, 280, 520), HAUS(F_HELL_, 2, F_BIBER_, -1180, 420, 300, 480, 460), HAUS(F_OCKER_, 2, F_BIBER_, 1400, 380, 300, 480, 430),
    BILD(S_LAMPE_, 100, -520, 110, 330), BILD(S_LAMPE_, 480, -520, 110, 330), BILD(S_LAMPE_, -640, -300, 110, 330), BILD(S_LAMPE_, 1060, -360, 110, 330), BILD(S_LAUB_, -700, 640, 320, 390), BILD(S_LAUB_, 1100, 640, 320, 390), AUTO(-420, -700, 0, 0xd0a840), AUTO(820, -720, 0, 0x40b0e0)};

/* ---- 14 Hafen bei Nacht (Schaden), das Leuchtfeuer brennt ---- */
static const KlKasten k14[] = {
    {0, 7, 0, 3, 2, 8, W_KLINKER, W_TEER, W_ZBRUCH, 0}, {0, 7, 4, 5, 2, 8, W_FABRIK, L_, W_ZBRUCH, 60}, {0, 7, 6, 6, 2, 8, W_KLINKER, W_ZINK, W_BBRUCH, 0},
    {9, 12, 0, 6, 3, 6, W_GRUENHOLZ, W_ZINK, W_ZBRUCH, 0}, {9, 12, 7, 10, 3, 6, W_ROHBETON, W_ZINK, W_BBRUCH, 0}, {10, 11, 8, 9, 3, 6, W_FBETON, L_, L_, 0}, {5, 16, 11, 11, 4, 5, W_BALKEN, W_ROT, W_HBRUCH, 0},
    {14, 15, 0, 1, 1, 2, W_TANK, W_ROT, W_ZBRUCH, 0}, {14, 15, 0, 1, 4, 5, W_TANK, W_ROT, W_ZBRUCH, 0}, {14, 15, 0, 1, 8, 9, W_TANK, W_ROT, W_ZBRUCH, 0}, {16, 16, 0, 0, 4, 5, W_OCKER, W_OCKER, W_HBRUCH, 0}, {10, 11, 0, 0, 0, 0, W_ROT, W_ROT, W_HBRUCH, 0},
    {18, 20, 0, 2, 4, 6, W_GRANIT, W_GRANIT, W_ZBRUCH, 0}, {18, 20, 3, 4, 4, 6, W_KALK, W_KALK, W_KALKBRUCH, 0}, {18, 20, 5, 5, 4, 6, W_ROT, W_ROT, W_ZBRUCH, 0}, {18, 20, 6, 6, 4, 6, W_KALK, W_KALK, W_KALKBRUCH, 0}, {18, 20, 7, 7, 4, 6, W_ROT, W_ROT, W_ZBRUCH, 0}, {18, 20, 8, 8, 4, 6, W_KALK, W_GRANIT, W_BBRUCH, 0}, {18, 20, 10, 10, 4, 6, W_KUPFER, W_KUPFER, W_HBRUCH, 0},
    {9, 12, 0, 2, 9, 11, W_FZIEGEL, W_BIBER, W_ZBRUCH, 70}, {9, 12, 3, 3, 9, 11, W_ZIEGEL, W_TEER, W_BBRUCH, 0}};
static const KlForm f14[] = {{F_RUND, 14, 15, 0, 1, 1, 2, 66, 0}, {F_RUND, 14, 15, 0, 1, 4, 5, 66, 0}, {F_RUND, 14, 15, 0, 1, 8, 9, 66, 0}, {F_RUND, 18, 20, 3, 9, 4, 6, 100, 0}, {F_KEGEL, 18, 20, 10, 10, 4, 6, 50, 10}, {F_GIEBELX, 0, 7, 6, 6, 2, 8, 30, 10}};
static const KlBoden b14[] = {GANZ(B_ASPHALT_), {3, 15, 5, 11, B_PLATTEN_, 0}, {0, 15, 12, 12, B_GLEIS_, 0}, {0, 15, 13, 13, B_KAI_, 0}, {0, 15, 14, 15, B_HAFEN_, 0}, {15, 15, 0, 13, B_KAI_, 1}};
static const KlDing d14[] = {BILD(S_KRAN_, -700, 860, 680, 840), BILD(S_KRAN_, 320, 900, 680, 840), BILD(S_BOOT_, -240, 1240, 380, 380), BILD(S_BOOT_, 760, 1280, 340, 340), HAUS(F_CONTAINER_, 0, F_BLECH_, -820, 420, 260, 110, 110), KLOTZ(-820, 300, 260, 100, 0, 110, 0x3858b8), KLOTZ(-780, 360, 260, 100, 112, 220, 0x907038), KLOTZ(-860, 20, 110, 260, 0, 110, 0x509050),
    BILD(S_LAMPE_, 60, -480, 110, 360), BILD(S_LAMPE_, 560, -480, 110, 360), BILD(S_LAMPE_, -640, -300, 110, 360), BILD(S_LAMPE_, 1000, 300, 110, 360), BILD(S_FASS_, 640, 460, 76, 84), BILD(S_FASS_, 700, 420, 76, 84), KLOTZ(1180, 1330, 700, 180, 0, 150, 0x484038)};

/* --- begehbare Haeuser: innen Lampen und Taefelung (kleid.c, gitter.c) --- */
static const KlKasten k15[] = {
    {1, 13, 0, 0, 0, 11, W_GRUENHOLZ, L_, W_HBRUCH, 0}, {1, 13, 1, 3, 0, 11, W_MINT, L_, W_HBRUCH, 0}, {1, 13, 4, 4, 0, 11, W_MARKISE, W_MARKISE, W_HBRUCH, 0}, {1, 13, 5, 5, 0, 11, W_GELAENDER, W_TERRASSE, W_HBRUCH, 0}, {4, 10, 6, 8, 3, 9, W_FZIEGEL, W_ZIEGEL, W_ZBRUCH, 80}, {3, 11, 9, 9, 2, 10, W_BIBER, W_BIBER, W_HBRUCH, 0},
    {5, 6, 0, 4, 4, 8, W_ZIEGEL, W_ZIEGEL, W_ZBRUCH, 0}, {8, 9, 0, 4, 4, 8, W_ZIEGEL, W_ZIEGEL, W_ZBRUCH, 0}, {16, 19, 0, 5, 2, 9, W_FHELL, L_, W_ZBRUCH, 60}, {16, 19, 6, 6, 2, 9, W_BIBER, W_BIBER, W_ZBRUCH, 0}};
static const KlForm f15[] = {{F_WALM, 3, 11, 9, 9, 2, 10, 34, 14}, {F_GIEBELZ, 16, 19, 6, 6, 2, 9, 40, 10}};
static const KlBoden b15[] = {GANZ(B_PLATTEN_), {0, 15, 0, 1, B_ASPHALT_, 0}, {0, 15, 2, 2, B_BORD_, 0}};
static const KlDing d15[] = {BILD(S_PALME_, -700, 420, 300, 460), BILD(S_PALME_, 420, 700, 300, 460), BILD(S_LAMPE_, -560, -420, 110, 360), BILD(S_LAMPE_, 600, -420, 110, 360), BILD(S_SCHIRM_, -640, -60, 220, 200), BILD(S_SCHIRM_, -700, 200, 220, 200), HAUS(F_ROSA_, 1, F_BIBER_, -500, 1160, 420, 280, 360), HAUS(F_MINT_, 2, F_SCHIEFER_, 160, 1180, 380, 280, 440)};

static const KlKasten k16[] = {
    {0, 15, 0, 0, 0, 11, W_GRANIT, L_, W_HBRUCH, 0}, {0, 15, 1, 4, 0, 11, W_ROTHOLZ, L_, W_HBRUCH, 0}, {0, 15, 5, 5, 0, 11, W_GRAUHOLZ, W_DIELE, W_HBRUCH, 0}, {0, 15, 6, 8, 0, 11, W_FROT, L_, W_HBRUCH, 0}, {0, 15, 9, 9, 0, 11, W_SCHIEFER, W_SCHIEFER, W_HBRUCH, 0},
    {3, 12, 0, 8, 4, 7, W_ZIEGEL, W_ZIEGEL, W_ZBRUCH, 0}, {18, 21, 0, 0, 1, 9, W_GRANIT, L_, W_ZBRUCH, 0}, {18, 21, 1, 6, 1, 9, W_FKLINKER, W_TEER, W_ZBRUCH, 50}};
static const KlForm f16[] = {{F_GIEBELX, 0, 15, 9, 9, 0, 11, 30, 12}};
static const KlBoden b16[] = {GANZ(B_PFLASTER_), {0, 15, 0, 1, B_ASPHALT_, 0}, {0, 15, 2, 2, B_BORD_, 0}};
static const KlDing d16[] = {BILD(S_LAMPE_, -620, -460, 110, 360), BILD(S_LAMPE_, 560, -460, 110, 360), BILD(S_LAUB_, -760, 500, 340, 460), BILD(S_LAUB_, 760, 760, 340, 460), HAUS(F_KLINKER_, 1, F_SCHIEFER_, -380, 1180, 480, 280, 460), HAUS(F_HELL_, 2, F_BIBER_, 220, 1180, 380, 280, 520)};

static const KlKasten k17[] = {
    {6, 12, 0, 0, 3, 9, W_GRANIT, L_, W_BBRUCH, 0}, {6, 12, 1, 4, 3, 9, W_ROHBETON, L_, W_BBRUCH, 0}, {7, 11, 0, 4, 4, 8, W_BETON, L_, W_BBRUCH, 0}, {6, 12, 5, 5, 3, 9, W_BETON, W_TERRASSE, W_BBRUCH, 0}, {7, 11, 6, 7, 4, 8, W_KLINKER, W_KLINKER, W_ZBRUCH, 0}, {7, 11, 8, 9, 4, 8, W_ZIEGEL, W_ZIEGEL, W_ZBRUCH, 0},
    {6, 12, 10, 10, 1, 9, W_GELAENDER, L_, W_BBRUCH, 0}, {6, 12, 11, 11, 1, 9, W_KUPFER, W_KUPFER, W_HBRUCH, 0}, {17, 20, 0, 5, 2, 9, W_FMINT, L_, W_ZBRUCH, 60}, {17, 20, 6, 6, 2, 9, W_SCHIEFER, W_SCHIEFER, W_ZBRUCH, 0}};
static const KlForm f17[] = {{F_GIEBELZ, 17, 20, 6, 6, 2, 9, 44, 10}};
static const KlBoden b17[] = {GANZ(B_WIESE_), {0, 15, 0, 0, B_WEG_, 1}, {7, 7, 1, 3, B_WEG_, 0}, {6, 9, 4, 8, B_PLATTEN_, 0}};
static const KlDing d17[] = {BILD(S_TANNE_, -620, 480, 300, 520), BILD(S_TANNE_, -820, 120, 280, 460), BILD(S_TANNE_, 300, 760, 300, 520), BILD(S_TANNE_, 820, 800, 300, 520), BILD(S_TANNE_, -300, 860, 300, 540), BILD(S_BUSCH_, -520, 260, 160, 120), BILD(S_BUSCH_, 420, 420, 160, 120)};

#define KL(n) k##n, f##n, b##n, d##n, N_(k##n), N_(f##n), N_(b##n), N_(d##n)
#define GLAS_ {W_LADENGLAS, W_LADENGLAS, W_LADENGLAS}
#define HORI(n) H_##n##_ - H_STADT_
const Kleid KLEID[KLEIDER] = {
    [1] = {KL(1), {{0}, {W_GRANIT, W_GRANIT, W_ZBRUCH}, {W_ROTHOLZ, W_STROH, W_HBRUCH}, {W_DECKPLATTE, W_DECKPLATTE, W_BBRUCH}, GLAS_}, {W_GRAUHOLZ, W_STROH, W_HBRUCH}, W_INNEN, {W_ZBRUCH, W_HBRUCH, W_BBRUCH, W_HBRUCH},
        {112, 126, 156}, {206, 158, 98}, {136, 128, 120}, 0, {0xb88860, 0xd0a078, 0xe0c0a8, 0xb8d8fc, 0x98a868, 0xa8a858, 0xb0a850}, 0x605048, HORI(MEER), 1, FX_WASSER | FX_VOEGEL, 0, 0, 0x7088a0},
    [2] = {KL(2), {{0}, {W_ZIEGEL, W_ZIEGEL, W_ZBRUCH}, {W_OCKER, W_BIBER, W_HBRUCH}, {W_SANDSTEIN, W_SANDSTEIN, W_BBRUCH}, GLAS_}, {W_MINT, W_SCHIEFER, W_ZBRUCH}, W_INNEN, {W_ZBRUCH, W_ZBRUCH, W_BBRUCH, W_HBRUCH},
        {112, 120, 134}, {146, 130, 100}, {128, 128, 128}, 0, {0xc88440, 0xd89c58, 0xe0b880, 0xf0dcc0, 0x98a0a8, 0x8890a0, 0x808898}, 0x808080, HORI(ALTSTADT), 1, FX_VOEGEL, 0, 0, 0x808080},
    [3] = {KL(3), {{0}, {W_ZIEGEL, W_TEER, W_ZBRUCH}, {W_BALKEN, W_ZINK, W_HBRUCH}, {W_ROHBETON, W_ROHBETON, W_BBRUCH}, GLAS_}, {W_KLINKER, W_ZINK, W_ZBRUCH}, W_INNEN, {W_ZBRUCH, W_ZBRUCH, W_ZBRUCH, W_KALKBRUCH},
        {104, 88, 112}, {240, 146, 62}, {150, 110, 96}, 1, {0x603038, 0x784870, 0x5070d8, 0x50a8ff, 0x385080, 0x404868, 0x404458}, 0x304880, HORI(FABRIK), 2, FX_SONNE | FX_RAUCH, 180, 34, 0x606888},
    [4] = {KL(4), {{0}, {W_GRANIT, W_GRANIT, W_ZBRUCH}, {W_MINT, W_SCHIEFER, W_HBRUCH}, {W_DECKPLATTE, W_DECKPLATTE, W_BBRUCH}, GLAS_}, {W_FHELL, W_TEER, W_ZBRUCH}, W_INNENB, {W_ZBRUCH, W_HBRUCH, W_HBRUCH, W_ZBRUCH},
        {122, 132, 146}, {44, 46, 48}, {88, 98, 112}, 1, {0x58483c, 0x68584a, 0x786858, 0x887868, 0x605448, 0x504640, 0x484038}, 0x585048, HORI(STADT), 4, FX_REGEN | FX_LATERNEN, 0, 0, 0x585c60},
    [5] = {KL(5), {{0}, {W_ZIEGEL, W_TEER, W_ZBRUCH}, {W_KUPFER, W_KUPFER, W_HBRUCH}, {W_BETON, W_TEER, W_BBRUCH}, GLAS_}, {W_BETON, W_TEER, W_ZBRUCH}, W_INNENB, {W_BBRUCH, W_BBRUCH, W_BBRUCH, W_HBRUCH},
        {100, 114, 136}, {138, 128, 106}, {132, 130, 124}, 0, {0xd07030, 0xe08c48, 0xe8b078, 0xf8e0c0, 0x68a878, 0x68a070, 0x609868}, 0x707070, HORI(ALLEE), 1, FX_VOEGEL, 0, 0, 0x787878},
    [6] = {KL(6), {{0}, {W_KLINKER, W_TEER, W_ZBRUCH}, {W_BALKEN, W_BIBER, W_HBRUCH}, {W_SANDSTEIN, W_KUPFER, W_BBRUCH}, GLAS_}, {W_FHELL, W_BIBER, W_ZBRUCH}, W_INNEN, {W_ZBRUCH, W_ZBRUCH, W_BBRUCH, W_ZBRUCH},
        {66, 78, 114}, {56, 68, 104}, {56, 64, 92}, 2, {0x280c08, 0x381810, 0x50281c, 0x704030, 0x3c241c, 0x342018, 0x301c14}, 0x281c18, HORI(ALTSTADT), 1, FX_STERNE | FX_MOND | FX_LATERNEN, 170, 78, 0x504038},
    [7] = {KL(7), {{0}, {W_KLINKER, W_KLINKER, W_ZBRUCH}, {W_BALKEN, W_BIBER, W_HBRUCH}, {W_KLINKER, W_TEER, W_BBRUCH}, GLAS_}, {W_GRUENHOLZ, W_TEER, W_ZBRUCH}, W_INNEN, {W_BBRUCH, W_HBRUCH, W_HBRUCH, W_ZBRUCH},
        {112, 98, 128}, {216, 140, 96}, {112, 98, 108}, 1, {0x683828, 0x885048, 0x9878a8, 0x90b0f0, 0x806058, 0x705048, 0x684840}, 0x584058, HORI(HAFEN), 1, FX_WASSER | FX_LATERNEN | FX_VOEGEL, 0, 0, 0x606070},
    [8] = {KL(8), {{0}, {W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH}, {W_KALK, W_KALK, W_KALKBRUCH}, {W_KALK, W_KALK, W_BBRUCH}, GLAS_}, {W_OCKER, W_BIBER, W_ZBRUCH}, W_INNENB, {W_KALKBRUCH, W_BBRUCH, W_KALKBRUCH, W_HBRUCH},
        {104, 114, 128}, {136, 126, 104}, {142, 140, 134}, 0, {0xd87820, 0xe89838, 0xe8c070, 0xf0e8c8, 0xb8a840, 0xb8a848, 0xb0a050}, 0x606060, HORI(MEER), 1, FX_WASSER | FX_VOEGEL, 0, 0, 0x80a0b0},
    [9] = {KL(9), {{0}, {W_SANDSTEIN, W_SANDSTEIN, W_ZBRUCH}, {W_BALKEN, W_BALKEN, W_HBRUCH}, {W_GRANIT, W_DECKPLATTE, W_BBRUCH}, GLAS_}, {W_ROTHOLZ, W_ZINK, W_HBRUCH}, W_INNEN, {W_BBRUCH, W_BBRUCH, W_ZBRUCH, W_BBRUCH},
        {104, 118, 138}, {162, 138, 96}, {126, 130, 124}, 0, {0xc08048, 0xd09c60, 0xe0c090, 0xe8e4d8, 0x609068, 0x588c60, 0x508858}, 0x707070, HORI(BERGE), 1, FX_WASSER | FX_VOEGEL, 0, 0, 0x708068},
    [10] = {KL(10), {{0}, {W_KLINKER, W_KLINKER, W_ZBRUCH}, {W_TANK, W_ZINK, W_HBRUCH}, {W_ROHBETON, W_ROHBETON, W_BBRUCH}, GLAS_}, {W_KLINKER, W_TEER, W_ZBRUCH}, W_INNENB, {W_ZBRUCH, W_BBRUCH, W_ZBRUCH, W_ZBRUCH},
        {120, 130, 146}, {180, 166, 136}, {126, 126, 120}, 0, {0xb88868, 0xc89c80, 0xd8b8a0, 0xe0d8d0, 0x689878, 0x609070, 0x588868}, 0x909090, HORI(FABRIK), 5, FX_TANK | FX_RAUCH | FX_VOEGEL, 0, 0, 0x788078},
    [11] = {KL(11), {{0}, {W_KALK, W_KALK, W_KALKBRUCH}, {W_SCHIEFER, W_SCHIEFER, W_HBRUCH}, {W_SANDSTEIN, W_SANDSTEIN, W_BBRUCH}, {W_KFENSTER, W_LADENGLAS, W_LADENGLAS}}, {W_FZIEGEL, W_BIBER, W_ZBRUCH}, W_INNEN, {W_KALKBRUCH, W_KALKBRUCH, W_BBRUCH, W_HBRUCH},
        {92, 86, 112}, {138, 98, 74}, {92, 84, 112}, 1, {0x582820, 0x783c48, 0x8858a0, 0x80a0f8, 0x584048, 0x503c40, 0x483838}, 0x503858, HORI(DORF), 1, FX_MOND | FX_LATERNEN | FX_GLOCKE | FX_VOEGEL, 3700, 74, 0x585868},
    [12] = {KL(12), {{0}, {W_ROHBETON, W_ROHBETON, W_ZBRUCH}, {W_WELLBLECH, W_ZINK, W_HBRUCH}, {W_ROHBETON, W_ROHBETON, W_BBRUCH}, GLAS_}, {W_KLINKER, W_TEER, W_ZBRUCH}, W_INNENB, {W_KORN, W_KORN, W_HBRUCH, W_BBRUCH},
        {108, 114, 120}, {84, 84, 80}, {108, 114, 118}, 0, {0x90887c, 0xa0988c, 0xb4aca0, 0xccc8c0, 0x808078, 0x787870, 0x707068}, 0xa09890, HORI(HAFEN), 3, FX_WASSER | FX_KORN | FX_VOEGEL, 0, 0, 0x6c7074},
    [13] = {KL(13), {{0}, {W_KLINKER, W_KLINKER, W_ZBRUCH}, {W_ROTHOLZ, W_ZINK, W_HBRUCH}, {W_SANDSTEIN, W_TEER, W_BBRUCH}, GLAS_}, {W_MINT, W_SCHIEFER, W_ZBRUCH}, W_INNENB, {W_ZBRUCH, W_HBRUCH, W_BBRUCH, W_HBRUCH},
        {100, 100, 138}, {190, 118, 84}, {98, 92, 124}, 1, {0x703020, 0x904838, 0xb06868, 0x78a0f0, 0x584858, 0x504450, 0x484048}, 0x503850, HORI(ALTSTADT), 1, FX_LATERNEN | FX_VOEGEL, 0, 0, 0x606478},
    [14] = {KL(14), {{0}, {W_KLINKER, W_KLINKER, W_ZBRUCH}, {W_BALKEN, W_ZINK, W_HBRUCH}, {W_ROHBETON, W_ROHBETON, W_BBRUCH}, GLAS_}, {W_KLINKER, W_TEER, W_ZBRUCH}, W_INNENB, {W_ZBRUCH, W_ZBRUCH, W_BBRUCH, W_HBRUCH},
        {78, 94, 130}, {70, 84, 122}, {62, 74, 104}, 2, {0x200804, 0x30140c, 0x482818, 0x684030, 0x40281c, 0x382418, 0x302014}, 0x201c18, HORI(HAFEN), 1, FX_STERNE | FX_MOND | FX_WASSER | FX_LATERNEN, 200, 70, 0x484440},
    [15] = {KL(15), {{0}, {W_ZIEGEL, W_ZIEGEL, W_ZBRUCH}, {W_MINT, W_DIELE, W_HBRUCH}, {W_BETON, W_TEER, W_BBRUCH}, GLAS_}, {W_FHELL, W_BIBER, W_ZBRUCH}, W_OCKER, {W_ZBRUCH, W_HBRUCH, W_HBRUCH, W_ZBRUCH},
        {98, 98, 132}, {200, 128, 84}, {104, 96, 124}, 1, {0x703828, 0x905040, 0xb87070, 0x80b0f0, 0x685860, 0x605058, 0x585050}, 0x583850, HORI(MEER), 1, FX_WASSER | FX_LATERNEN | FX_VOEGEL, 0, 0, 0x607088},
    [16] = {KL(16), {{0}, {W_ZIEGEL, W_ZIEGEL, W_ZBRUCH}, {W_ROTHOLZ, W_DIELE, W_HBRUCH}, {W_BETON, W_TEER, W_BBRUCH}, GLAS_}, {W_KLINKER, W_TEER, W_ZBRUCH}, W_BLAU, {W_HBRUCH, W_HBRUCH, W_ZBRUCH, W_HBRUCH},
        {84, 94, 116}, {36, 38, 44}, {66, 76, 96}, 2, {0x38281c, 0x483428, 0x584034, 0x685040, 0x403830, 0x38302c, 0x302c28}, 0x403830, HORI(STADT), 3, FX_REGEN | FX_LATERNEN, 0, 0, 0x484c50},
    [17] = {KL(17), {{0}, {W_ZIEGEL, W_ZIEGEL, W_ZBRUCH}, {W_BALKEN, W_KUPFER, W_HBRUCH}, {W_ROHBETON, W_BETON, W_BBRUCH}, GLAS_}, {W_FMINT, W_SCHIEFER, W_ZBRUCH}, W_INNENB, {W_BBRUCH, W_BBRUCH, W_ZBRUCH, W_BBRUCH},
        {112, 112, 130}, {214, 150, 92}, {124, 116, 112}, 0, {0xa86840, 0xc08858, 0xd8b090, 0xb0d0f8, 0x608068, 0x587860, 0x507058}, 0x706878, HORI(BERGE), 1, FX_VOEGEL | FX_SONNE, 300, 60, 0x687060},
};
