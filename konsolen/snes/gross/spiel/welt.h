/* Gemeinsames der SA-1-Module. Alles hier laeuft mit Datenbank $40, der Kern wird ueber bruecke.h gerufen.
   Regeln: malnehmen und teilen nur ueber mul16/div16, keine vorbelegten Variablen, keine Felder auf dem Stapel, oberstes Bit mit > 127 pruefen. */
#ifndef WELT_H
#define WELT_H
#define SA1_SEITE
#include "austausch.h"
#include "bruecke.h"
#define WELT ((uint8_t *)B_WELT)
#define RAUM ((uint8_t *)B_RAUM)
#define EV   ((uint16_t *)B_EV)
#define FV   ((uint16_t *)B_FV)
#define FF   ((uint16_t *)B_FF)
#define FW   ((uint16_t *)B_FW)
#define FL   ((uint16_t *)B_FL)
#define LAND ((uint16_t *)B_LAND)
#define BL   ((uint16_t *)B_BL)
#define MK   ((uint8_t *)0xEA00)                       /* Zellen des grossen Stuecks */
#define BRIEF (*(Brief __far *)(0x410000UL + A_BRIEF))
#define BLOCK ((const __far uint16_t *)(0x410000UL + A_BLOCK))
#define LOSE_(z) ((z) > 127)
#define IST_SCHUTT(a)   ((a) >= SCHUTT && (a) <= SCHUTT3)
#define IST_ZUBEHOER(a) ((a) == WALM_Z || (a) == DECK_Z || (a) > KEIL_KB)
#define IST_KEIL(a)     ((a) == WALM_K || (a) == WALM_Z || (a) >= KEIL_KL)      /* Dachschraege */
#define ROLLE(a) (kopf[K_ROLLEN + (a)])                 /* je Zellart: Blockbild | Schuttbild << 4 | Gewicht << 6, legt der Stil des Levels fest */
#define IST_NACHBAR(a)  ((a) >= PUTZ && (a) <= P_SIMS)
#define IST_KERN(a)     (!IST_SCHUTT(a) && !IST_ZUBEHOER(a) && !IST_NACHBAR(a))
#define LAGEN 10                                        /* so hoch kann das grosse Stueck samt Kamin hoechstens sein */
/* Kopf je Level, erzeugt von kleid.py: ab 0x1400 + 800 im Satz */
#define K_RADIUS 3
#define K_HAMMER 4
#define K_KANONE 5
#define K_LADUNG 6
#define K_ZUEND  7
#define K_FEUER  8
#define K_ZIEL   9
#define K_SPARSAM 10
#define K_DREH   11
#define K_START  12
#define K_NACHBAR 14
#define K_BAND   20          /* Baustelle nach lv_baustelle(): 32 Zeilen (d + 8) zu 32 Bit (x + 8), Blick 0 */
#define K_ROLLEN 148
#define K_STUETZE 180        /* Vorrat Stuetzen, dahinter Seile */
#define K_SCHUTZ 182         /* Zahl der Kaesten (hoechstens 2), die stehen bleiben muessen, dann je x0 x1 y0 y1 z0 z1; ab + 14 ihre Bloecke. Schreibt pruefung/level.py, zusatzkopf() */
#define K_MARKEN 184         /* Schadenskarte: drei Marken als Worte, in 100 Euro (Karten haben keinen K_SCHUTZ) */
#define K_DINGE  200         /* Schadenskarte, siehe spielarten.h */
#define STUETZE  WAND2       /* Zellbild der Stuetzen; ein Haus mit Stuetzen benutzt es sonst nicht */
#define GRUND_SATZ 6912      /* Boden je Level und Blick: 54 Halbzeilen zu 32 Worten, hell und beschattet */
extern s32 mul16(s16 a, s16 b);
extern s16 div16(s16 a, u16 b);
/* erzeugter Assembler */
extern void strahlen(void), ereignisse(void), fallen(void), stempeln(void), loeschen(void), alles_neu(void);
extern void nachschlagen(uint16_t n);
/* welt.c */
extern uint16_t fleck_n, fl_n, lad_radius, nb_weg, takt, level, blick, band_ab, sch_menge, sch_draussen;
extern const __far uint8_t *kopf;
uint16_t vor(uint16_t c), zur(uint16_t c), kernstoff(uint16_t c);      /* Zelle aus Blick 0 ins Bild und zurueck; Baustoff laut Bauliste, c wie im Bild */
void blick_setzen(uint16_t v), boden_setzen(void), band_reissen(void);
uint16_t knall_da(void), schutt_sauber(void);
void strahlen_ohne(void);
uint16_t rnd(void);
void melde(uint16_t art, int16_t x, int16_t y, uint16_t g);
int16_t bx(uint16_t c), by(uint16_t c), boden_y(uint16_t c);
uint16_t stoff(uint8_t z), lage(uint16_t c);
void setze_ev(uint16_t c, uint16_t v), leere(uint16_t c), lose(uint16_t c, uint16_t warte);
void nachbar_treffer(uint16_t c, uint16_t stufe), schutt(int16_t x, int16_t d, uint16_t hoch, uint16_t st, uint16_t menge), landungen(void), spalten_neu(void);
void splitter_bei(uint16_t c, uint16_t art), kern_lesen(void), stoss_melden(uint16_t c, uint16_t v, uint16_t g), stoesse_abgeben(void), welt_laden(uint16_t nr);
void schutt_zaehlen(int16_t x, int16_t d, uint16_t n), schatten(int16_t x, int16_t d), schatten_weg(void), brandfleck(uint16_t c), flecken_legen(void), aussen(int16_t x, int16_t d, uint16_t b), aussen_legen(uint16_t immer), boden_leer(uint16_t auch);      /* Boden unter und neben dem Gitter */
/* stueck.c */
extern uint16_t k_an, k_bau;
void stueck_neu(void), stueck_bau(void);
uint16_t stueck_schritt(void);
/* werkzeug.c */
extern uint16_t kugel_zeit, zuend_da, lad_n, lad_c[LADUNGEN], lad_s[LADUNGEN], sperre, schlag_zelle;
uint16_t im_haus(uint16_t c);
void hammerschlag(uint16_t c, uint16_t r, uint16_t e), zufall_neu(void);
uint16_t im_schutz(uint16_t c);
void bedienen(void), werkzeug_neu(void), marken(void), sprengen(uint16_t c);
/* regeln.c */
uint16_t bewegt(void);
extern uint16_t br_n, modus, vorrat[5], gegeben[5];
void regeln_neu(void), regeln_takt(void), merken(void), zug_zurueck(void), drehen(uint16_t um), feuer(uint16_t c), feuer_takt(void), zeitlupe(void), aufgeprallt(void), licht_neu(void), auftakt(uint16_t was);
/* klang.c */
void klang_neu(void), klang(uint16_t nr, uint16_t laut, uint16_t c, int16_t stufe), klang_ereignis(uint16_t art, uint16_t c, uint16_t wert), klang_sprengung(uint16_t c), klang_aufprall(uint16_t bloecke, uint16_t tempo, uint16_t c), klang_takt(void);
/* spielarten.c */
#include "spielarten.h"
/* spiel.c */
void bild_neu(void);
#endif
