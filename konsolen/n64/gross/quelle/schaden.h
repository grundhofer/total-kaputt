/* Schadensmodus, Rechenteil: zaehlt Schaden in Geld und fuehrt die Sekundaerschaeden aus. Nur Ganzzahlen, ohne libdragon, laeuft auf N64 und Mac gleich.
 * Betraege in 100 Euro. Zellen sind Kernzellen (ST_IDX).
 * Fester Takt: Vor der Zuendung rechnet nichts. Mit der Zuendung beginnt der Kern vom gesicherten Anfang bei Tick 0, die Ladungen sind nach Stufe und Zelle
 * geordnet. Darum geben gleiche Ladungen immer gleiches Geld, egal wie lange man plant, in welcher Reihenfolge man klebt und was vorher war */
#pragma once
#include "level.h"
#include "zufuss_level.h"
enum { SH_KARTEN = 2, SH_HAUS = 100, SH_MAX = 16 };                     /* ab_laden(SH_HAUS + Karte) */
enum { SH_BAU, SH_AUTO, SH_GAS, SH_TANK, SH_ZIEL, SH_ROT };            /* ZIEL: wie BAU, nur hier duerfen Ladungen hin. ROT: wie AUTO, geht danach hoch wie GAS */
enum { SN_TURM, SN_KAUFHAUS, SN_SCHAUFENSTER, SN_GASTANK, SN_WASSERTANK, SN_WASSERTURM, SN_TANKWAGEN, SN_SPORTWAGEN, SN_FENSTER, SN_WOHNHAUS, SN_TANK, SN_ROHRLEITUNG, SN_STAPLER, SN_LAGERHAUS, SN_KRAN, SN_AUSLEGER, SN_LEUCHTTURM, SN_ZAHL };
/* stoff: 0 = jeder Stoff im Kasten. block: je verlorenem Block. ganz: einmal, wenn SH_GANZ % weg sind (Auto, Gastank: sofort). nass: einmal, wenn ein Wassertank
   leerlaeuft und das Ding hoechstens SH_FLUT Bloecke entfernt steht. Der erste passende Kasten gilt: eine Zelle zaehlt nie doppelt */
typedef struct { u8 art, stoff, x0, x1, y0, y1, z0, z1, block; u16 ganz, nass; u8 name; } ShDing;
enum { SH_GANZ = 70, SH_FLUT = 6, SH_KNALL = 12, SH_RADIUS = 6, SH_ENERGIE = 400 };      /* Knall: Ticks zwischen Leck und Explosion; Radius in halben Bloecken; eine Ladung hat 5 und 300 */
enum { SH_LOESCHEN = 300, SH_STILL = 45, SH_ZAEH = 150, SH_ENDE = 3600 };      /* Feuer geht so viele Ticks nach dem letzten grossen Ereignis aus; Ende, wenn so lange alles ruht, oder wenn ZAEH Ticks lang kein Geld mehr kam und nichts Grosses mehr faellt; spaetestens ENDE */
typedef struct { const ShDing *ding; u8 n, ladungen; u16 marke[3]; } ShKarte;
extern const ShKarte SH_KARTE[SH_KARTEN]; extern const LvLevel SH_LV[SH_KARTEN];
static inline const LvLevel *haus_level(int nr) { return nr >= ZF_AB ? &ZF_LV[nr - ZF_AB] : nr >= SH_HAUS ? &SH_LV[nr - SH_HAUS] : &LV[nr]; }      /* platz_t.haus -> Level, auch fuer Schadenskarten und Haeuser zum Hineingehen */
enum { SG_TRUEMMER = 1, SG_FEUER = 2, SG_KNALL = 4, SG_WASSER = 8, SG_LADUNG = 16 };      /* Ursachen je Ding */
typedef struct { u16 da, weg; u32 geld; u8 ganz, nass, grund; u16 lunte, wo; u32 erst, voll, teil[4]; } ShStand;      /* teil: Geld je Ursache (Truemmer, Feuer, Knall, Wasser); erst, voll: Tick des ersten Schadens und des Totalschadens */
enum { SE_GELD, SE_TOTAL, SE_LUNTE, SE_KNALL, SE_LECK, SE_NASS };
typedef struct { u8 art, ding; u16 zelle; u32 geld, tick; } ShEreignis;
extern u8 sh_an;                         /* 0 = kein Schadensmodus, sonst Karte + 1 */
extern u8 sh_laeuft;                     /* gezuendet: der Kern rechnet */
extern u8 sh_ende;                       /* Abrechnung: ab hier zaehlt nichts mehr, die Welt laeuft weiter */
extern u8 sh_kette;                      /* so viele Dinge hat es bis jetzt erwischt, der Zielturm zaehlt als erstes */
extern ShStand sh_stand[SH_MAX]; extern const ShKarte *sh_karte;
extern u16 sh_knalle;
void sh_start(u8 karte);                 /* nach dem Einschwingen und bei jedem Neustart */
int  sh_wem(u16 zelle);                  /* Nummer des Dings, -1 = keins */
u8   sh_erlaubt(u16 zelle);              /* hier darf eine Ladung hin */
void sh_weg(u16 zelle);                  /* Block hat das stehende Haus verlassen */
void sh_last(u16 zelle, u16 gewicht, u16 energie);
void sh_takt(void (*knall)(u16 zelle, u8 radius, u16 energie));      /* je Tick vor der Statik */
u8   sh_offen(void);                     /* eine Lunte brennt noch */
void sh_fertig(u8 ruht, u8 gross);        /* nach jedem Tick: setzt sh_ende */
u32  sh_uhr(void);                       /* Ticks seit der Zuendung */
u32  sh_summe(void);
u8   sh_marken(u32 geld);                /* 0..3 */
int  sh_naechster(void);                 /* Ding mit der kuerzesten Lunte, -1 = keins */
u8   sh_ereignis(ShEreignis *e);         /* 0 = nichts mehr */
