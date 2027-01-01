/* Bruchlast: die Level als Tabellen. Erklaerung: LIESMICH.md. Regeln wie im Statikkern: C99, nur Ganzzahlen, kein malloc.
   Alle Orte sind SZENENZELLEN: x nach rechts, y nach oben, z nach hinten, nie negativ (nur das Sandbett darf darueber hinaus).
   Zelle im Statikkern = ST_IDX(x - kern_x, y, z - kern_z). */
#ifndef LEVEL_H
#define LEVEL_H
#include "statik.h"

#if ST_PROFIL == ST_PROFIL_SNES          /* so gross ist die Szene mit Nachbarn */
#define LV_NX 15
#define LV_NY 8
#define LV_NZ 15
#elif ST_PROFIL == ST_PROFIL_PS1
#define LV_NX 24
#define LV_NY 12
#define LV_NZ 12
#else
#define LV_NX 24
#define LV_NY 16
#define LV_NZ 24
#endif
#define LV_IDX(x, y, z) ((u16)((x) + LV_NX * ((z) + LV_NZ * (y))))
#if ST_PROFIL == ST_PROFIL_N64
#define LV_ANZAHL 17                     /* 9 bis 12: level_neu_n64.h, 13 bis 16 Stahl: stahl_level.h, 17 Abrissbirne: birne_level.h */
#else
#define LV_ANZAHL 8
#endif

/* ---- Bauteile: der Reihe nach fuellen, spaetere ueberschreiben fruehere, ST_LEER schneidet aus ---- */
#define LV_WAND 0x80                     /* nur die vier Aussenwaende des Kastens */
typedef struct { u8 stoff, x0, x1, y0, y1, z0, z1; } LvKasten;
typedef struct { s8 x0, x1, z0, z1; } LvSand;                          /* hier darf das Haus hinfallen */

/* ---- Loesungen, Fallen, Proben ---- */
enum { LV_HAMMER, LV_KANONE, LV_LADUNG, LV_ZUENDEN, LV_RUHE, LV_BRENNER, LV_SCHNITT, LV_SEIL, LV_STUETZE, LV_FORT,   /* ab BRENNER: Stahlbau, siehe kern2/level/LIESMICH.md */
  LV_BIRNE };                            /* Abrissbirne: wert = so viele Ticks schwingen lassen, dann loslassen */
typedef struct { u8 art, x0, y0, z0, x1, y1, z1; } LvStab;             /* beide Enden in Szenenzellen */
typedef struct { u8 art, x, y, z, richtung, wert; } LvSchritt;         /* wert: Hammer = leichte Schlaege (2 = ein starker), Ladung = Stufe 1..4 */
typedef struct { char name; u8 anzahl; const LvSchritt *schritt; } LvWeg;   /* A, B, C loesen das Level; alle anderen sind Fallen und Proben */

typedef struct {
  u8 haus_n, nachbar_n, sand_n, weg_n;
  const LvKasten *haus, *nachbar; const LvSand *sand; const LvWeg *weg;
  u8 kern_x, kern_z;                     /* Lage des Kernrasters in der Szene */
  u8 hammer, kanone, ladung;             /* Vorrat. hammer in leichten Schlaegen */
  u8 zuendungen;                         /* 0 = beliebig viele */
  u8 ladung_radius;                      /* halbe Bloecke */
  u8 feuer, ziel, sparsam;               /* Ziel in Prozent der Masse, Grenze fuer den zweiten Stern */
  u8 start_x, start_y, start_z;          /* erstes Zielkreuz, auf der Vorderseite dieser Zelle */
  s16 winkel; u8 neigung, abstand;       /* PS1, N64: 1/4096 Kreis (negativ: Auge vorn links), 1/4096 Kreis, Bloecke */
  u8 blick_x, blick_y, blick_z;          /* dorthin schaut die Kamera, halbe Bloecke */
  u8 dreh;                               /* SNES: 0 vorn+rechts, 1 links+vorn, 2 hinten+links, 3 rechts+hinten sichtbar */
  u16 bloecke, masse, nachbar_bloecke;   /* Haus heil, masse in 1/16 Blockgewicht */
  const LvStab *stab; u8 stab_n;         /* Verbaende, nach st_laden mit st_stab setzen */
  const LvKasten *rette; u8 rette_n;     /* dieser Teil des Hauses soll stehen bleiben (Anbau, Fassade) */
} LvLevel;
extern const LvLevel LV[LV_ANZAHL];      /* level_snes.c, level_ps1.c oder level_n64.c */

/* ---- Werkzeuge ---- */
#define LV_E_LEICHT 30
#define LV_E_STARK  60
#define LV_E_KANONE 180
#define LV_E_LADUNG 300
#ifndef LV_STOSS
#define LV_STOSS    1                    /* Stossenergie aus koe_last mal so viel, bevor sie an st_treffer oder den Nachbarn geht */
#endif
#define LV_STUFE    45                   /* Ticks zwischen zwei Zuendstufen */
#define LV_K_HAMMER 1                    /* Kosten je leichtem Schlag, stark = 2 */
#define LV_K_KANONE 4
#define LV_K_LADUNG 6
#define LV_K_STAB   2                    /* Stab durchbrennen, 2 s */
#define LV_K_TRAEGER 12                  /* Stahlblock durchbrennen, 12 s */
#define LV_K_SEIL   8
#define LV_K_STUETZE 3
#define LV_K_BIRNE  5                    /* ein Schwung mit der Abrissbirne */
#define LV_WINDE    16                   /* so viel mehr zieht die Winde je Schritt, 1/16 Blockgewicht */
#define LV_WINDE_T  4                    /* Ticks je Schritt */

void lv_bauen(const LvKasten *k, u8 n, u8 *zellen);   /* zellen: LV_NX*LV_NY*LV_NZ Bytes, Index LV_IDX. Erst mit 0 fuellen */
void lv_kern(const LvLevel *l, const u8 *szene, u8 *haus);   /* Ausschnitt fuer st_laden: ST_ZELLEN Bytes, Index ST_IDX */

/* ---- Feuer (Level mit feuer = 1, freies Spiel) ---- */
#define LV_BRAENDE 8
typedef struct { u16 zelle; u8 alter; } LvBrand;
typedef struct { LvBrand b[LV_BRAENDE]; u8 n; } LvFeuer;      /* zum Zeichnen und fuer den Zug zurueck */
extern LvFeuer lv_feuer;
void lv_feuer_an(u16 zelle);             /* Ladung in dieser KERNzelle ist hochgegangen */
void lv_feuer_tick(void);                /* einmal je Spieltakt, vor st_tick */

/* ---- Wertung ---- */
u8  lv_gefallen(u16 heil, u16 steht);    /* Prozent, abgerundet */
u8  lv_sterne(const LvLevel *l, u8 gefallen, u16 kosten, u16 nachbar_weg);        /* Bit 0 GEFALLEN, 1 SPARSAM, 2 NACHBAR HEIL */
u16 lv_punkte(const LvLevel *l, u8 gefallen, u16 kosten, u16 nachbar_weg);
/* Absperrband (kern2/level/wertung.mjs): Schutt darf im Haus, einen Block rundherum und im Sandbett liegen. Liegt mehr als LV_DRAUSSEN Prozent ausserhalb, reisst das Band und der dritte Stern ist weg:
   ueber alle Bodenfelder menge und, wo lv_baustelle 0 ist, draussen summieren, dann  if (!lv_sauber(menge, draussen)) sterne &= ~4; */
#define LV_BAND 1
#define LV_DRAUSSEN 40
u8  lv_baustelle(const LvLevel *l, s16 x, s16 z);       /* Szenenzellen, auch ausserhalb der Szene */
u8  lv_sauber(u32 menge, u32 draussen);
#endif
