/* Bruchlast: fallende Bruchstuecke als Starrkoerper. Erklaerung und Anschluss: LIESMICH.md
   Regeln wie im Statikkern: C99, nur Ganzzahlen, kein malloc, keine Bibliothek, kein 64-Bit-Typ, genau EINE Instanz. */
#ifndef KOERPER_H
#define KOERPER_H
#include "statik.h"

/* ---- Groessen: vor dem Einbinden aenderbar ----------------------------------- */
#ifndef KOE_NX                  /* Raster. Darf groesser sein als das des Statikkerns (PS1: 24 breit samt Nachbar) */
#define KOE_NX ST_NX
#define KOE_NY ST_NY
#define KOE_NZ ST_NZ
#endif
#if ST_PROFIL == ST_PROFIL_N64
#define KOE_GROSS 1
#else
#define KOE_GROSS 0
#endif
#ifndef KOE_KOERPER             /* Plaetze */
#define KOE_KOERPER (KOE_GROSS ? 48 : 16)
#endif
#ifndef KOE_WACH                /* Teilen erzeugt hoechstens so viele Stuecke in Bewegung */
#define KOE_WACH    (KOE_GROSS ? 28 : 9)
#endif
#ifndef KOE_MIN                 /* kleinere Splitter einer Teilung werden Brocken */
#define KOE_MIN     (KOE_GROSS ? 3 : 4)
#endif
#ifndef KOE_BROCKEN             /* einzelne lose Bloecke */
#define KOE_BROCKEN (KOE_GROSS ? 192 : 64)
#endif
#ifndef KOE_FEST                /* feste und wechselnde Beruehrungspunkte je Koerper */
#define KOE_FEST    (KOE_GROSS ? 24 : 16)
#define KOE_WECHSEL (KOE_GROSS ? 8 : 4)
#endif
#ifndef KOE_KONTAKTE            /* Kontakte je Tick: gegen die Welt, gegen Koerper */
#define KOE_KONTAKTE (KOE_GROSS ? 128 : 32)      /* mindestens 3 je Koerper in Bewegung, dazu 2 in Reserve */
#define KOE_PAARE    (KOE_GROSS ? 40 : 16)
#endif
#ifndef KOE_RUNDEN              /* Durchlaeufe des Loesers */
#define KOE_RUNDEN  (KOE_GROSS ? 4 : 3)
#endif
#ifndef KOE_TAKTE               /* Rechenzeit je Tick in CPU-Takten: danach richtet sich, wie schnell geteilt wird */
#define KOE_TAKTE   (KOE_GROSS ? 620000 : 80000)   /* Richtwert, einzelne Ticks liegen darueber: LIESMICH.md */
#endif
#ifndef KOE_FUESSE              /* Fuesse, um die ein kippendes Stueck dreht */
#define KOE_FUESSE 40
#endif
#ifndef KOE_RAND                /* Schuttkarte reicht so weit ueber das Raster hinaus */
#define KOE_RAND 12
#endif
#ifndef KOE_KLEIN               /* bis zu dieser Groesse wird ein ruhendes Stueck Schutt, sobald nur noch ein Viertel der Plaetze frei ist */
#define KOE_KLEIN 5
#endif

#define KOE_LAGE   (KOE_NX * KOE_NZ)
#define KOE_ZELLEN (KOE_LAGE * KOE_NY)
#define KOE_IDX(x, y, z) ((x) + KOE_NX * ((z) + KOE_NZ * (y)))
#define KOE_PUNKTE (KOE_FEST + KOE_WECHSEL)
#define KOE_SX (KOE_NX + 2 * KOE_RAND)
#define KOE_SZ (KOE_NZ + 2 * KOE_RAND)
#define KOE_G  1428             /* Schwerkraft, 1/65536 Block je Tick^2 */

/* ---- Koerper ------------------------------------------------------------------- */
enum { KOE_FREI, KOE_BAUT, KOE_WACHT, KOE_RUHT, KOE_ZERFAELLT };   /* zustand */
typedef struct { s16 l[3]; s16 pn, p1, p2; u8 art, pause; } KoePunkt;     /* l: 1/1024 Block ab Schwerpunkt */
typedef struct {
  s32 pos[3];                   /* Schwerpunkt in der Welt, 1/65536 Block */
  s32 v[3];                     /* 1/65536 Block je Tick */
  s32 w[3];                     /* Drehrate in Weltachsen, 1/2^18 rad je Tick */
  s16 R[3][3];                  /* Drehung, 14 Nachkommabits. Welt = pos + R * (Raster - cm) */
  s16 cm[3];                    /* Schwerpunkt im Raster, 1/1024 Block; Ecke der Zelle (0,0,0) = 0 */
  u16 n;                        /* Bloecke */
  s32 masse;                    /* 1/16 Blockgewicht */
  u8  lo[3], hi[3];             /* Kasten im Raster, einschliesslich */
  u8  zustand, halten;          /* halten: Konsole braucht noch Zeit (koe_halten) */
  u16 alter;                    /* Ticks seit der Entstehung */
  u8  eltern;                   /* Nummer, aus der er durch Teilen entstand, sonst 255 */
  u8  stoff;                    /* haeufigster Stoff */
  /* ab hier intern */
  u8  ks, np, nfest, ruhe, lager, bruchpause, treib, still, gestuetzt, unruhe;
  s8  kx, kz; u8 kosten, klemmt, rutsch, verlust, riss; u16 tempo;
  u16 lauf; s16 radius;         /* 1/256 Block */
  u16 auf[4]; u8 nauf; u16 traegt; u16 darf, stau; s16 bei[6];   /* darf: so tief darf er gerade im Boden stecken, 1/65536 Block; stehende Bloecke, die seine Dauerlast schon haben; Gewicht ruhender Stuecke auf ihm; Lage, als er zuletzt jemanden auf sich geweckt hat */
  s32 wmax, unten[3], oben[3];
  s32 fein[6]; s16 K[6]; s32 gedreht, rest;
  KoePunkt p[KOE_PUNKTE];
} KoeKoerper;

typedef struct {                /* ein loser Block */
  s32 pos[3]; s16 v[3];         /* v: 1/16384 Block je Tick */
  u16 zelle; u8 stoff, art, alter, dreh;   /* art: 0 frei, 1 fliegt, 2 liegt auf dem Haus */
} KoeBrocken;

/* ---- Ereignisse fuer Staub und Ton, Lasten fuer den Statikkern ------------------- */
enum { KOE_E_KEIN, KOE_E_AUFPRALL, KOE_E_GETEILT, KOE_E_BROCKEN, KOE_E_RUHT, KOE_E_SCHUTT, KOE_E_WACH };
typedef struct {
  u8  art, koerper;             /* GETEILT: koerper = neues Stueck, wert = altes */
  u8  staerke;                  /* 0..255, 16 = doppelt so stark */
  u8  stoff;
  s16 ort[3];                   /* 1/256 Block */
  u16 wert;                     /* Bloecke des Koerpers; GETEILT: Nummer des alten */
} KoeEreignis;
typedef struct { u16 zelle; u16 gewicht; u8 dauer; u8 richtung; u16 energie; } KoeLast;  /* passt zu st_auflast und st_treffer; energie 0 = nur Last. dauer 255 = bleibt, 0 = Dauerlasten auf dieser Zelle zuruecknehmen */

/* ---- Laden -------------------------------------------------------------------------- */
void koe_start(void);                         /* alles leeren */
void koe_steht(u16 zelle, u8 stoff);          /* Raster fuellen: dieser Block steht */
void koe_weg(u16 zelle);                      /* stehender Block ist zerstoert; weckt, was darauf lag */

/* ---- Bruchstueck uebernehmen: Kopf, alle Bloecke (auch ueber mehrere Ticks), Schluss ------ */
u8   koe_neu(void);                           /* Nummer oder 255 = gerade geht es nicht */
void koe_neu_block(u16 zelle);
void koe_fuss(u8 k, u16 zelle);               /* nur wenn es kippt: ein Fuss, um den es sich dreht; hoechstens KOE_FUESSE */
void koe_neu_fertig(s8 kx, s8 kz, u8 kippt);  /* Kipprichtung aus StStueck */

/* ---- Rechnen --------------------------------------------------------------------------- */
void koe_tick(u8 lupe);                       /* 0 = 1/30 s. 1 = Zeitlupe: zwei Aufrufe sind genau ein Schritt, das Ergebnis bleibt also gleich */
u8 koe_halb(void);                            /* 1 = zwischen den zwei Aufrufen der Zeitlupe: dann auch st_tick und Uebergabe auslassen */
void koe_lage(u8 k, s32 pos[3], s16 R[3][3]); /* Lage zum Zeichnen; zwischen den zwei Aufrufen die Mitte aus alt und neu */
void koe_druck(const s32 ort[3], u8 radius, s32 staerke); /* Druckwelle: Bloecke, 1/65536 Block je Tick in der Mitte */
void koe_anstoss(u8 k, const s32 dv[3], const s32 dw[3]); /* Treffer auf ein Stueck: Aenderung von v und w; weckt es */
void koe_zerbroeseln(u8 k);                   /* Koerper sofort in Brocken und Schutt */
void koe_halten(u8 k, u8 an);                 /* neues Stueck einfrieren, bis die Anzeige es uebernommen hat */

/* ---- Lesen -------------------------------------------------------------------------------- */
const KoeKoerper *koe_koerper(u8 k);
const KoeBrocken *koe_brocken(u16 i);
u8   koe_wem(u16 zelle);                      /* 0 leer, 1 steht, sonst Koerper + 2 */
u8   koe_stoff(u16 zelle);
u8   koe_schutt(s16 x, s16 z);                /* Hoehe in 1/16 Block; x, z in Rasterzellen, auch ausserhalb */
u8   koe_ereignis(KoeEreignis *e);
u8   koe_last(KoeLast *l);
void *koe_zustand(u32 *groesse);

typedef struct { u32 brocken, schutt, draussen, staub; } KoeZaehler;  /* Bloecke: jeder ist genau einmal irgendwo */
const KoeZaehler *koe_zaehler(void);
#endif
