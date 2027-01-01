/* Stahlbau-Werkzeuge: Schneidbrenner, Seil mit Winde, Stuetzen, Abrissbirne. Teil des Spielkerns: nur Ganzzahlen, ohne libdragon, N64 und Mac Bit fuer Bit gleich.
 * Der Zustand steckt als ab.stahl in AbStand: Zug zurueck und Neustart gelten damit von selbst. Bedienung: stahl_bedien.c, Bild: stahl_bild.c */
#pragma once
#include "level.h"

enum { AS_WINDE_VOLL = 640, AS_WEIT = 12, AS_BEZAHLT = 12 };      /* Winde: hoechstens 40 Blockgewichte, 12 Bloecke vom Haus entfernt */
/* Abrissbirne. Masse 8 Blockgewichte [A], Seil 8 Bloecke. Orte in 1/65536 Block: s = Abstand vor der angepeilten Wand, y = Hoehe */
enum { BP_KEINE, BP_ZIEHT, BP_SCHWINGT, BP_FLIEGT, BP_LIEGT, BP_HOLT };
enum { BI_MASSE = 128, BI_SEIL = 8 * 65536, BI_VOR = 19 * 32768, BI_R = 40000, BI_ANZUG = 24, BI_HOLEN = 45 };
typedef struct { u8 phase, r, weit; u16 zelle, alter, seit; s32 s, y, vs, vy, p, h, p0; s32 von_s, von_y; } AbBirne;      /* p, h: Spitze des Auslegers; r: Richtung aus der Wand heraus; weit: groesster Ausschlag zuletzt, 1/16 Block */
typedef struct {
	u16 gas, seile, stuetzen, birnen;                 /* verbraucht */
	u16 bezahlt[AS_BEZAHLT]; u8 nbezahlt;             /* begonnene Schnitte: Zelle, oder 0x8000 + Nummer des Stabs */
	u8 brennt, takt; u16 ziel;                        /* brennt: 1 Stab, 2 Block */
	u8 seil, winde, seil_r; u16 seil_c; s16 zug;      /* zug in 1/16 Blockgewicht */
	AbBirne b;
} AbStahl;

void stahl_laden(void);                      /* nach st_laden: Staebe setzen */
void stahl_tick(void);                       /* vor st_tick */
u8   stahl_laeuft(void);                     /* 1 = hier ist noch etwas in Bewegung */
u8   stahl_hat(int werkzeug);                /* gibt es das Werkzeug in diesem Haus? */
int  stahl_rest(int werkzeug);               /* wie ab_rest */
u8   stahl_offen(void);                      /* 1 = mit dem, was noch da ist, laesst sich weiter abreissen */
u16  stahl_rette_weg(u16 *alle);             /* Bloecke des Teils, der stehen bleiben soll: verloren, insgesamt */
/* Rueckgabe 0 = geht nicht */
u8   ab_brennen(u8 art, u16 ziel);           /* Flamme an: art 1 = Stab Nummer ziel, 2 = Stahlblock in Zelle ziel */
void ab_brennen_aus(void);
u8   ab_seil(u16 zelle, u8 r);               /* anhaengen, gezogen wird nach r (ST_XM bis ST_ZP) */
void ab_winde(u8 an);
void ab_seil_los(void);
int  ab_stuetze(u16 zelle);                  /* darunter eine Stuetze stellen: Nummer, -1 = passt nicht, -2 = keine mehr da */
u16  stahl_fuss(u16 zelle, int *unten);      /* unterster Block der Saeule ueber zelle; unten: Hoehe, auf der die Stuetze steht, -1 = kein Platz */
int  stahl_stuetze_an(u16 zelle);            /* Nummer der Stuetze unter dieser Zelle oder -1 */
u8   ab_stuetze_weg(u16 zelle);
u8   ab_birne_an(u16 zelle, u8 r);           /* Birne zurueckziehen und schwingen lassen */
u8   stahl_birne_platz(u16 zelle, u8 r);
void ab_birne_los(void);                     /* Seil laeuft frei: die Birne fliegt mit dem Schwung, den sie gerade hat */
void birne_ort(const AbBirne *b, s32 s, s32 y, s32 o[3]);
int  birne_vorschau(s32 (*ort)[3], int max, u16 *zelle);      /* Flugbahn, wenn jetzt losgelassen wird; zelle: dort schlaegt sie ein, sonst ST_KEINE */

/* Rueckrufe an die Anzeige, ohne Anzeige leer */
void m_schnitt(u8 nr);                       /* Stab ist durchgebrannt */
