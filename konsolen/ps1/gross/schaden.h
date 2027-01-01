/* Schadensmodus, Rechenteil: zaehlt Schaden in Geld und fuehrt die Folgeschaeden aus. Nur Ganzzahlen, laeuft auf PS1 und Mac gleich (mac/).
   Gleiche Regeln wie konsolen/n64/gross/quelle/schaden.c. Betraege in 100 Euro. Zellen sind Kernzellen (ST_IDX).
   Fester Takt: Vor der Zuendung rechnet nichts. Die Zuendung laedt das Haus frisch, stellt den Takt (takt_ab) auf 0 und ordnet die Ladungen nach Stufe und Zelle.
   Danach zaehlt nur der Takt, nie eine gemessene Zeit. Darum geben gleiche Ladungen immer gleiches Geld. */
#ifndef SCHADEN_H
#define SCHADEN_H
#include "level.h"
enum { SH_KARTEN = 2, SH_LV = 13, SH_MAX = 16 };                        /* Karte k steht in LV[] als Level SH_LV + k */
enum { SH_BAU, SH_AUTO, SH_GAS, SH_TANK, SH_ZIEL, SH_ROT };            /* ZIEL: wie BAU, nur hier duerfen Ladungen hin. ROT: wie AUTO, geht danach hoch wie GAS */
enum { SN_TURM, SN_KAUFHAUS, SN_SCHAUFENSTER, SN_GASTANK, SN_WASSERTANK, SN_WASSERTURM, SN_TANKWAGEN, SN_SPORTWAGEN, SN_BAUWAGEN, SN_TANK, SN_ROHRLEITUNG, SN_STAPLER, SN_LAGERHAUS, SN_KRAN, SN_AUSLEGER, SN_LEUCHTTURM, SN_PAVILLON, SN_HAFENAMT, SN_ZAHL };     /* Reihenfolge wie die Texte sh.n.* in anzeige.py */
/* stoff: 0 = jeder Stoff im Kasten. block: je verlorenem Block. ganz: einmal, wenn SH_GANZ % weg sind (Auto, Gastank: sofort). nass: einmal, wenn ein Wassertank
   leerlaeuft und das Ding hoechstens SH_FLUT Bloecke entfernt steht. Der erste passende Kasten gilt: eine Zelle zaehlt nie doppelt */
typedef struct { u8 art, stoff, x0, x1, y0, y1, z0, z1, block; u16 ganz, nass; u8 name; } ShDing;
enum { SH_GANZ = 70, SH_FLUT = 6, SH_KNALL = 12, SH_RADIUS = 6, SH_ENERGIE = 400 };      /* Knall: Takte zwischen Leck und Explosion; Radius in halben Bloecken; eine Ladung hat 5 und 300 */
enum { SH_LOESCHEN = 300, SH_STILL = 45, SH_ZAEH = 150, SH_ENDE = 3600 };      /* Feuer geht so viele Takte nach dem letzten grossen Ereignis aus; Ende, wenn so lange alles ruht, oder wenn ZAEH Takte lang kein Geld mehr kam und nichts Grosses mehr faellt; spaetestens ENDE */
typedef struct { const ShDing *ding; u8 n, ladungen; u16 marke[3]; } ShKarte;
extern const ShKarte SH_KARTE[SH_KARTEN];
enum { SG_TRUEMMER, SG_FEUER, SG_KNALL, SG_WASSER, SG_ZAHL };              /* Ursachen */
typedef struct { u16 da, weg; u32 geld; u8 ganz, nass; u16 lunte, wo; u32 erst, voll, teil[SG_ZAHL]; } ShStand;      /* teil: Geld je Ursache; erst, voll: Takt des ersten Schadens und des Totalschadens */
enum { SE_GELD, SE_TOTAL, SE_LUNTE, SE_KNALL, SE_LECK, SE_NASS };
typedef struct { u8 art, ding; u16 zelle; u32 geld, takt; } ShEreignis;
extern u8 sh_an, sh_laeuft, sh_ende, sh_kette;     /* an: 0 = kein Schadensmodus, sonst Karte + 1. laeuft: gezuendet. ende: abgerechnet, die Welt laeuft weiter. kette: so viele Dinge hat es erwischt, der Turm zaehlt mit */
extern ShStand sh_stand[SH_MAX]; extern const ShKarte *sh_karte; extern u16 sh_knalle;
void sh_start(u8 karte);                 /* nach dem Laden */
int  sh_wem(u16 zelle);                  /* Nummer des Dings, -1 = keins */
u8   sh_erlaubt(u16 zelle);              /* hier darf eine Ladung hin */
void sh_weg(u16 zelle);                  /* Block hat das stehende Haus verlassen */
void sh_last(u16 zelle, u16 gewicht, u16 energie);
void sh_takt(void (*knall)(u16 zelle, u8 radius, u16 energie));      /* je Takt vor der Statik */
u8   sh_offen(void);                     /* eine Lunte brennt noch */
void sh_fertig(u8 ruht, u8 gross);       /* nach jedem Takt: setzt sh_ende */
u32  sh_uhr(void); u32 sh_summe(void);   /* Takte seit der Zuendung; 100 Euro */
u8   sh_marken(u32 geld);                /* 0..3 */
int  sh_naechster(void);                 /* Ding mit der kuerzesten Lunte, -1 = keins */
u8   sh_ereignis(ShEreignis *e);         /* 0 = nichts mehr */
void lad_setzen(int i, u16 zelle, int seite, int stufe); int lad_lesen(int i, int *seite, int *stufe); void spiel_fest_zuenden(void);     /* spiel.c */
u32  sh_wert(int ding);                  /* alles, was hier zu holen ist */
#endif
