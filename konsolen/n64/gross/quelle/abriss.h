/* Spielkern: verbindet Statik (kern/statik.c), Uebergabe (level/uebergabe.c), Stuecke (kern/koerper.c) und Werkzeuge. Nur Ganzzahlen,
 * ohne libdragon. Laeuft auf N64 und Mac Bit fuer Bit gleich (pruefung/spiel). Die Anzeige haengt an den Rueckrufen m_* und liest sonst nur.
 * Orte: 1/65536 Block. Ein Tick = 1/30 s. In der Zeitlupe ruft main.c seltener und blendet nur das Bild ueber: das Ergebnis bleibt gleich. */
#pragma once
#include "haus.h"
#include "koerper.h"
#include "uebergabe.h"
#include "stahl.h"

/* VOLL gilt, solange mindestens AB_VOLL Koerper in Bewegung sind: die brauchen dann selbst bis 16 ms.
 * VOR gilt, bis das erste Stueck faellt: bis dahin ist Rechenzeit uebrig, und der Bruch laeuft schneller durchs Haus */
enum { AB_BUDGET = 16000, AB_BUDGET_VOR = 24000, AB_BUDGET_VOLL = 9000, AB_VOLL = 8, AB_VIEL = 120, AB_LADUNGEN = 8, AB_LUPE = 30, AB_BLOCK_JE_TICK = 260, AB_RUHE = 45, AB_FEST = 75, AB_GROSS = 60 };
enum { AB_OFFEN, AB_GEWONNEN, AB_STEHT, AB_NACHBAR };                          /* Urteil */
typedef struct { u16 zelle; u8 seite, stufe; s16 zeit; } AbLadung;              /* seite: Richtung aus dem Block heraus; zeit < 0 = noch nicht gezuendet */
typedef struct { s32 ort[3], v[3]; s16 energie; u8 an, alter; } AbKugel;
typedef struct {
	u32 tick, masse_anfang, masse_steht, nachbar_anfang, nachbar_steht;         /* Masse in 1/16 Blockgewicht, Nachbar in Bloecken */
	u16 lupe, stuecke, zerstoert, groesstes; u8 haus, frei, gefallen;           /* lupe: restliche Ticks; frei: freies Spiel; gefallen: 1 ein Stueck, 2 ein grosses */
	u16 kosten, hammer, kanone, ladungen, zuendungen;                           /* hammer in leichten Schlaegen, ladungen = gezuendet: alles verbraucht, nicht Rest */
	AbLadung ladung[AB_LADUNGEN]; u8 nladung;
	AbKugel kugel;
	s16 kipp_x, kipp_z;                                                         /* erstes grosses Stueck: Kipprichtung aus dem Kern, 127 = 1 */
	u16 erst_tick, gross_tick, ruhig;                                           /* wann das erste und das erste grosse Stueck kam; seit wann alles ruht */
	u16 fest; u8 fest_liegt; u16 fest_stand;                                    /* seit wann sich am Ergebnis nichts mehr aendert, obwohl einzelne Truemmer noch ruckeln */
	u32 lasten, lasttreffer;                                                    /* Rueckwirkung der Truemmer: Zahl der Auflasten, davon mit Schlag */
	AbStahl stahl;                                                              /* Brenner, Seil, Stuetzen, Birne: stahl.h */
} AbStand;
extern AbStand ab;
extern HausBau ab_bau;

void ab_laden(int haus, u8 frei);           /* bauen; steht schon im Raster, ist aber noch nicht eingeschwungen */
u8   ab_einschwingen(int ticks);            /* so viele Ticks rechnen; 1 = fertig und als Anfang gesichert */
void ab_neustart(void);                     /* derselbe Zustand noch einmal, ohne Rechnen */
u8   ab_zurueck(void);                      /* 1 = letzter Eingriff zurueckgenommen; geht nur, solange noch kein Stueck fiel */
/* Werkzeuge. Rueckgabe 0 = Vorrat leer oder nicht moeglich */
int  ab_rest(int werkzeug);                 /* LV_HAMMER, LV_KANONE, LV_LADUNG, dazu die Werkzeuge aus stahl.h; -1 = unbegrenzt */
u8   ab_hammer(u16 zelle, u8 richtung, u8 stark);
u8   ab_schuss(const s32 ort[3], const s32 v[3]);
u8   ab_durchschuss(const s32 ort[3], const s32 v[3], s32 ende[3]);      /* nur Vorschau, aendert nichts: wie weit kaeme die Kugel durch heile Bloecke? 1 = sie trifft den Nachbarn */
u8   ab_hammer_koerper(u8 k, const s32 richtung[3], u8 stark);      /* Schlag auf ein Stueck; richtung 1/16384 */
u8   ab_ladung(u16 zelle, u8 seite, u8 stufe);      /* 1 gelegt, 2 weggenommen */
u8   ab_zuenden(void);                      /* Zahl der gezuendeten Ladungen */
void ab_sprengen(u16 zelle, u8 radius_halb, u16 energie);           /* ohne Vorrat: nur fuer den Titel */
void ab_tick(void);
u8   ab_ruht(void);
void koerper_nah(const s32 ort[3]);        /* Vorauswahl fuer viele Fragen um einen Ort, gilt bis zum naechsten Tick */
int  koerper_bei(const s32 ort[3]);         /* Koerper, der an diesem Ort einen Block hat, sonst -1 */
u8   ab_urteil(void);                       /* wenn alles AB_RUHE Ticks ruht, oder das Ziel erreicht ist und AB_FEST Ticks nichts Zaehlbares mehr geschah und nichts Grosses faellt */
u16  ab_anteil(void);                       /* aus der Statik geloester Anteil in Promille */
u8   ab_liegt(void);                        /* sichtbar gefallener Anteil in Prozent, zaehlt fuer den Stern */
u16  ab_nachbar_weg(void);
u32  ab_schutt(u32 *draussen, s32 ort[2]);  /* Absperrband: Schutt und gefallene Stuecke in 1/16 Block, wie viel davon ausserhalb der Baustelle liegt; ort (oder 0): dessen Mitte x, z in 1/16 Block */
#define AB_LEHNT 5                              /* ab so vielen ist der dritte Stern weg */
int  ab_lehnt(void);                        /* Bloecke grosser Stuecke, die am stehenden Nachbarn lehnen */
u8   ab_band_heil(void);                    /* Regel fuer den dritten Stern: kein Nachbarblock zerstoert, nichts Grosses lehnt dort, hoechstens LV_DRAUSSEN % des Schutts ausserhalb */
u32  ab_abdruck(void);                      /* Pruefsumme ueber Statik, Stuecke und Zaehler */

void ab_merken(void);                       /* fuer stahl.c: Stand vor dem Eingriff sichern */
int  ab_koerper_bei(const s32 ort[3]);       /* Koerper mit einem Block an diesem Ort oder -1 */

/* ---- Rueckrufe an die Anzeige ---- */
void m_alles_neu(void);
void m_zerstoert(u16 zelle, u8 stoff);
void m_riss(u16 zelle, u8 stufe);
void m_ereignis(const StEreignis *e);
void m_stueck(u8 k, const u16 *zellen, u16 n);              /* verlaesst das Haus und ist ab jetzt Koerper k */
void m_kruemel(const u16 *zellen, u16 n);                    /* verlaesst das Haus und zerfaellt in einzelne Bloecke */
void m_stoss(const KoeEreignis *e);
void m_knall(u16 zelle, u8 seite);
void m_kugel(const s32 ort[3], u8 stoff);                   /* Kugel schlaegt ein */
void m_vor_tick(void);                                      /* gleich aendern sich die Koerper: alte Lage merken */
