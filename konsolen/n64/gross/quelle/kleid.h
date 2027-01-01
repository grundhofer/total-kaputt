/* Kleid eines Levels: Texturen, Formen, Licht, Himmel, Kulisse, Aufsaetze. Alles aus rom:/kleid (werkzeuge/kleider.mjs), je Level nur das eigene.
 * Reine Anzeige. Der Spielkern liest hier nichts. */
#pragma once
#include "welt.h"
#include "bild.h"
#include "kleid_daten.h"

/* Texturplaetze: 1..31 Muster am Haus (Textur + Anfang des Motivs), ab 32 feste Rollen, danach Boden und Kulisse */
enum { SI_SOCKEL = 27, SI_PUTZLOCH, SI_ZIEGELF, SI_KLARGLAS, SI_TREPPE };      /* nur in Haeusern zum Hineingehen, von kleider.mjs fest belegt */
enum { SLOTS = 32, SL_SAND = 32, SL_BAND, SL_SCHUTT, SL_BZ, SL_BH, SL_BB, SL_WIRK, SL_KULISSE, SL_ALLE = 80 };
enum { KS_STOFFE, KS_SLOTS, KS_ZEILEN, KS_LICHTER, KS_NORMALEN, KS_WEGE, KS_ZELLE, KS_LICHT, KS_FORM, KS_BODEN, KS_FERN, KS_ECKEN, KS_OBJEKTE, KS_LAGEN, KS_BAEUME, KS_SCHMUCK };
typedef struct {      /* Reihenfolge wie in kleider.mjs */
	char kennung[4]; uint32_t laenge;
	float sonne[3], grund[3], himmel[3], licht[3], boden0[3], boden1[3], verlauf[6][3];
	uint32_t wolke, wolke2, fern, nah, dunst, staub, staub2, mond;
	uint8_t horizont, baum[2], wetter, sterne, eigen, nacht, vor1, scherbe, zimmer[6], vor0;
	uint16_t n[20]; uint32_t ab[20];
} kl_kopf_t;
typedef struct { uint8_t slot[7], glanz; } kl_zeile_t;      /* 0..5 Richtungen, 6 Bruch; glanz: Bit je Richtung, 64 = Nachbar */
typedef struct { uint8_t t[8]; } kl_lichter_t;              /* Zeile in tafel[] je Richtung */
typedef struct { uint8_t slot, klein, art, frei, a0, a1, b0, b1; } kl_boden_t;
typedef struct { float o[3], r; } kl_objekt_t;
typedef struct { uint8_t slot, klein, objekt, n; uint16_t erste, frei; } kl_lage_t;
typedef struct { float x, z, g; uint32_t oben, unten, art; } kl_baum_t;
typedef struct { uint16_t zelle, ab; uint8_t n, art, frei[2]; float o[3], r; } kl_schmuck_t;
extern const kl_kopf_t *kl; extern int kl_nr;
#define KL(typ, s) ((const typ *)((const char *)kl + kl->ab[s]))
extern const uint8_t *kl_zelle, *kl_licht, *kl_form; extern const kl_zeile_t *kl_zeilen; extern const kl_lichter_t *kl_lichter; extern const int8_t (*kl_wege)[4];
extern uint32_t kl_punkt[NY + 1][NZ + 1];                    /* Rasterpunkte mit Form: Bit x */
extern bool kl_formen; extern uint8_t kl_fein[SL_ALLE];      /* Kachel je Block statt je zwei Bloecke */
extern float sonne_stueck[3], schatten_stueck[3];            /* Licht der bewegten Stuecke, 0 bis 1 */

void kleid_laden(int nr);                                     /* aus welt_bauen, beim Levelwechsel; der RSP muss ruhen */
void kleid_dach(void);                                        /* nach jedem Laden: Schraegen aus haus.c weg, wo das Kleid eigene hat */
void licht_kleid(void);                                       /* licht.c: Tafeln fuer die neue Sonne */
static inline int kl_formnr(int x, int y, int z) { return kl_form[x + 25 * (z + 25 * y)]; }
static inline int kl_slot(int m, int l, int d, int c)
{
	const kl_zeile_t *z = &kl_zeilen[kl_zelle[c]];
	if (m == M_SCHERBE) return kl->scherbe;
	if (l == L_BRUCH) return z->slot[6];
	if (l == L_AUSSEN || m == M_GLAS) return z->slot[d];
	return kl->zimmer[d == 5 ? 3 : d == 4 ? 4 : l == L_ZIMMER4 ? 5 : l - 1];
}

/* wirkung.c: was nur die Level 9 bis 12 haben */
void wi_weg(void); void wi_neu(void); void wi_tick(void); void wi_zeichnen(int p, int bild, const T3DMat4FP *eins);

/* umgebung.c */
void um_himmel(const kamera_t *k);
void um_fern(void);
void um_boden(int p);
void um_objekte(const float a[3], const float m[3], const T3DViewport *v);
void um_baeume(int p, float winkel, const float a[3]);
void um_schmuck(const T3DMat4FP *haus, int p);
void um_wetter(int bild);
void um_neu(void);                                            /* Level beginnt neu */
bool stueck_matrix(int k, T3DMat4 *g);                          /* stuecke.c */
