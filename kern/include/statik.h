/* Bruchlast: Schnittstelle des Statikkerns. Erklaerung: docs/VERTRAG.md
   Regeln: C99, nur Ganzzahlen, kein malloc, keine Bibliothek, kein 64-Bit-Typ, genau EINE Instanz. */
#ifndef STATIK_H
#define STATIK_H
#include <stdint.h>

typedef uint8_t u8;   typedef int8_t s8;
typedef uint16_t u16; typedef int16_t s16;
typedef uint32_t u32; typedef int32_t s32;

#define ST_VERTRAG 1

/* ---- Profile ---------------------------------------------------------- */
#define ST_PROFIL_GB   0
#define ST_PROFIL_SNES 1
#define ST_PROFIL_PS1  2
#define ST_PROFIL_N64  3
#ifndef ST_PROFIL
#define ST_PROFIL ST_PROFIL_PS1
#endif

/* ST_BUDGET: Rechenzeit je Tick in AE; 1 AE = 64 CPU-Takte des Zielgeraets */
#if ST_PROFIL == ST_PROFIL_GB
#define ST_NX 8
#define ST_NY 8
#define ST_NZ 8
#define ST_BUDGET 220
#define ST_AUFLASTEN 4
#elif ST_PROFIL == ST_PROFIL_SNES
#define ST_NX 10
#define ST_NY 8
#define ST_NZ 10
#define ST_BUDGET 650
#define ST_AUFLASTEN 8
#elif ST_PROFIL == ST_PROFIL_PS1
#define ST_NX 16
#define ST_NY 12
#define ST_NZ 12
#define ST_BUDGET 6700
#define ST_AUFLASTEN 16
#else
#define ST_NX 24
#define ST_NY 16
#define ST_NZ 24
#define ST_BUDGET 16000
#define ST_AUFLASTEN 32
#endif
#define ST_TICKS_JE_S 30

/* ---- Raster: x nach rechts, y nach oben, z nach hinten ---------------- */
#define ST_LAGE   (ST_NX * ST_NZ)
#define ST_ZELLEN (ST_LAGE * ST_NY)
#define ST_IDX(x, y, z) ((u16)((x) + ST_NX * ((z) + ST_NZ * (y))))
#define ST_KEINE 0xFFFFu

/* Richtungen; Gegenrichtung = r ^ 1 */
enum { ST_XM, ST_XP, ST_ZM, ST_ZP, ST_UNTEN, ST_OBEN };

/* ---- Stoffe ------------------------------------------------------------ */
enum { ST_LEER, ST_ZIEGEL, ST_HOLZ, ST_BETON, ST_GLAS, ST_STOFFE };

typedef struct {        /* Eigenschaften des Blocks */
  u8  gewicht;          /* 1/16 Blockgewicht (Ziegel = 16) */
  u16 bruchenergie;     /* bricht den Block bei einem Treffer */
} StStoff;

typedef struct {        /* Eigenschaften der Fuge zwischen zwei Bloecken */
  u16 druck, zug, schub, moment;   /* Festigkeit, 1/16 Blockgewicht (Hebel: Blockkante) */
  u16 e, g, i;                     /* Steifigkeit laengs, quer, Biegung; nur das Verhaeltnis zaehlt */
} StFuge;

/* Tabellen in stoffe.h; Fugenart = ST_FUGE_VON[a][b] */
enum { ST_F_LEER, ST_F_MAUER, ST_F_HOLZ, ST_F_BETON, ST_F_AUFLAGER, ST_F_GLAS, ST_F_BODEN, ST_FUGEN };

/* ---- Laden -------------------------------------------------------------- */
typedef struct {
  u8 nx, ny, nz;        /* Ausdehnung, hoechstens so gross wie das Raster */
  u8 ox, oz;            /* Lage im Raster; y beginnt immer am Boden */
  const u8 *stoff;      /* nx*ny*nz Bytes, Index x + nx*(z + nz*y) */
} StHaus;

void st_laden(const StHaus *h);   /* setzt alles zurueck */
u8   st_ruht(void);               /* 1 = eingeschwungen, nichts mehr in Arbeit */

/* ---- Eingriffe (wirken sofort auf Bloecke und Fugen, Folgen ab dem naechsten Tick) */
void st_treffer(u16 zelle, u8 richtung, u16 energie);
void st_sprengung(u16 zelle, u8 radius_halb, u16 energie);      /* Radius in halben Bloecken */
void st_trennen(u16 zelle, u8 richtung);                        /* eine Fuge durchsaegen */
void st_entfernen(u16 zelle);                                   /* Block restlos weg */
void st_auflast(u16 zelle, u16 gewicht, u8 dauer);              /* 1/16 Blockgewicht, Ticks; 255 = bleibt */

/* ---- Rechnen ------------------------------------------------------------- */
void st_tick(u16 budget);         /* genau ein Tick, hoechstens budget AE */

/* ---- Lesen fuer die Anzeige ----------------------------------------------- */
u8   st_zelle(u16 zelle);         /* Stoff oder ST_LEER */
u8   st_fugen(u16 zelle);         /* Bit r gesetzt: Fuge in Richtung r uebertraegt noch Kraft */
u8   st_last(u16 zelle);          /* Ausnutzung: 128 = Bruchgrenze, 255 = Deckel */
u8   st_riss(u16 zelle);          /* 0 heil, 1 Haarriss, 2 Riss, 3 kurz vor dem Bruch */
void st_verformung(u16 zelle, s8 *d3);  /* x,y,z in 1/64 Block, nur Optik; darf 0 liefern */
u16  st_aenderung(void);          /* naechste Zelle mit neuem Stoff oder Riss, sonst ST_KEINE */
u32  st_bodenlast(void);          /* Summe der Kraefte am Boden, 1/16 Blockgewicht */

/* ---- Ereignisse ------------------------------------------------------------ */
enum { ST_E_KEIN, ST_E_KNARREN, ST_E_RISS, ST_E_BRUCH, ST_E_ZERSTOERT, ST_E_GELOEST, ST_E_RUHE };
typedef struct {
  u8  art;
  u8  richtung;         /* bei BRUCH: Fuge, sonst 0 */
  u16 zelle;
  u16 wert;             /* KNARREN/RISS: Ausnutzung, ZERSTOERT: Stoff, GELOEST: Nummer des Stuecks */
} StEreignis;
u8 st_ereignis(StEreignis *e);    /* 1 = eins geholt */

/* ---- Bruchstuecke uebernehmen ----------------------------------------------- */
typedef struct {
  u16 nummer, bloecke;
  u32 masse;            /* 1/16 Blockgewicht */
  s16 sx, sy, sz;       /* Schwerpunkt, 1/256 Block; Mitte der Zelle (0,0,0) = 128,128,128 */
  s16 dx, dy, dz;       /* Drehpunkt: Mitte der Kippkante, gleiches Mass */
  s8  kx, kz;           /* Kipprichtung waagerecht, Laenge etwa 127, 0/0 = keine */
  u8  kippt;            /* 1 = liegt noch auf und dreht um die Kante, 0 = faellt frei */
} StStueck;
typedef struct { u16 zelle; u8 stoff; } StBlock;
u8 st_stueck(StStueck *s);        /* 1 = Kopf geholt; danach alle Bloecke holen */
u8 st_stueck_block(StBlock *b);   /* 0 = fertig; der Block verlaesst dabei das Raster */

/* ---- Speicher und Zaehler ----------------------------------------------------- */
void *st_zustand(u32 *groesse);   /* gesamter veraenderlicher Zustand am Stueck: Sichern, Vorhersage */

typedef struct {
  u32 besuche;          /* bearbeitete Bloecke */
  u32 bindungen;        /* dabei gelesene Nachbarn */
  u32 leer;             /* nur uebersprungene Zellen */
  u32 mult, div;
} StZaehler;
#ifdef ST_ZAEHLEN
extern StZaehler st_zaehler;      /* legt der Kern an; gehoert nicht zum Zustand */
#define ST_Z(feld, n) (st_zaehler.feld += (n))
#else
#define ST_Z(feld, n) ((void)0)
#endif
/* Kostenmodell PS1 in CPU-Takten (Vertrag, Abschnitt 9) */
#define ST_KOSTEN(z) (40u * (z).besuche + 25u * (z).bindungen + 17u * (z).leer + 12u * (z).mult + 40u * (z).div)

#endif
