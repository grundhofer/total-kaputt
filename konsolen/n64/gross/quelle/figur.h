/* Die Figur: laufen, umsehen, springen, klettern, fallen, getroffen werden. Liest den Spielkern, aendert ihn nie. Masse in Bloecken (0,5 m), Zeiten in VI (1/60 s) */
#pragma once
#include "welt.h"
#include "bild.h"
#define FIGUR_HOCH 3.55f     /* 1,78 m */
#define FIGUR_AUGE 3.2f
#define FIGUR_BREIT .5f      /* halbe Breite: durch eine Tuer von 2 Bloecken passt sie mit Spiel */
enum { TOD_NICHT, TOD_VERSCHUETTET, TOD_KNALL, TOD_STURZ };
enum { KLEIN = 5 };          /* Stuecke bis zu so vielen Bloecken schiebt sie beiseite, wenn sie liegen (wie KOE_KLEIN) */
typedef struct {
	float x, y, z, vy, winkel, neigung;      /* Fuesse; Winkel wie kamera_t: 0 schaut nach hinten (+z), positive Neigung schaut nach unten */
	float schritt, tempo, auge, ruck;        /* Schrittfolge in Bogenmass; Tempo 0 bis 1; geglaettete Fusshoehe; Erschuetterung der Augen 0 bis 1 */
	float schmerz, blick_v, blick_h;         /* 0 heil, 1 tot; Drehtempo */
	float druck, stoss_x, stoss_z;           /* so lange klemmt sie ein Stueck ein, 0 bis 1; Druckwelle schiebt */
	float klettern, k_ab, k_zu, k_x, k_z;    /* klettern: 0 nein, sonst 0 bis 1 des Weges auf eine Kante */
	bool boden, geht, blind; int tot; float fall_ab, weg, gedreht;      /* blind: Auge steckt in einem Stueck; weg, gedreht: insgesamt, fuer die Einweisung */
} figur_t;
extern figur_t figur;
typedef struct { float x0, x1, z0, z1, h; } deckung_t;      /* Kasten in Bloecken */
extern deckung_t deckung[2]; extern float deckung_x, deckung_z;      /* zwei Mauern aus Sandsaecken, dahinter der sichere Platz */
void figur_start(const ZfRegel *r);
void figur_vi(int sx, int sy, int blick_x, int blick_y, bool sprung);      /* ein VI: Stick roh, Blicktasten -1 bis 1 */
void figur_tick(void);                       /* nach jedem Spieltick: Truemmer, die sie treffen */
void figur_knall(float x, float y, float z); /* Ladung geht hoch */
float figur_wucht(float x, float y, float z);      /* Abstand zu einem Knall, wie er wirkt: jede Wand zaehlt drei Bloecke, die Deckung sechs. Unter TOEDLICH stirbt sie, unter GEFAHR ist sie verletzt */
enum { TOEDLICH = 6, GEFAHR = 13 };
void figur_kamera(kamera_t *k);
bool figur_drin(void);                       /* ueber ihr lag am Anfang Haus */
bool figur_deckung(void);                    /* hinter den Sandsaecken */
bool figur_kopffrei(void);                   /* ueber ihr ist jetzt nichts mehr */
