/* Bruchlast: Starrkoerper aus Rasterbloecken. Formate und Verfahren: LIESMICH.md */
#include "koerper.h"
#include "stoffe.h"
#ifdef KOE_GTE                                   /* PS1: Punkte mit der GTE drehen */
#include "gte.h"
#endif

typedef KoeKoerper K;
#define KOE_TEILE 8                             /* neue Koerper je Teilung */
#define GRUPPEN 24                              /* gefundene Gruppen je Teilung, der Rest wird Brocken */
#define STEHT 1
#define RAD 4096                                /* Beruehrungspunkte sind Kugeln mit 1/16 Block */
#define EINZUG 64                               /* und sitzen so weit innen, 1/1024 Block */
#ifndef KOE_KIPPZEIT
#define KOE_KIPPZEIT 120                        /* laenger gilt nichts als kippend, in Ticks */
#endif
#define MAHLT(k) (KOE_SCHLEIFT && Z.gelenk[k] && S.gel[Z.gelenk[k] - 1].luft)      /* schlaegt vorn auf, die Vorderkante wird zermahlen */
#define FUSS(k) (Z.gelenk[k] && S.gel[Z.gelenk[k] - 1].n)
#define KOE_GELENKE 2                           /* so viele Stuecke koennen zugleich um ihre Fuesse kippen */
#define KJE 6                                   /* Kontakte je Koerper gegen die Welt */
#define KUNT (KOE_GROSS ? 5 : 4)                /* davon hoechstens so viele von unten */
#ifndef KOE_HAERTE                              /* Bruchkraft beim Stoss: 5 = Stoss dauert 2 Ticks, Stoff haelt 2,5-mal so viel wie ruhend [A] */
#define KOE_HAERTE 5
#endif
/* Rechenzeit in CPU-Takten, am Zaehlmodell geeicht */
#define T_FEST 6000
#define T_KOERPER 4000
#define T_PUNKT 900                             /* volle Probe */
#define T_DREHEN 230                            /* je Punkt: drehen und verwerfen */
#define T_KONTAKT 2700
#define T_PAAR 2900                             /* je Paarkontakt und Koerper */
#define T_BROCKEN 600
#define T_PRUEF 900                             /* je geprueftes Paar und Koerper */
#define T_PROBE 900
#define KOE_HAEUFEN 160                         /* nur PS1: so viele lose Bloecke duerfen auf ihren Platz im Haufen warten */
#define KOE_TEILTAKTE (KOE_TAKTE / 9)           /* so viel ist fuer das Teilen zurueckgelegt */
#ifndef KOE_STOSS_AB                           /* ab so vielen g gilt ein Tick als Stoss und kann teilen */
#define KOE_STOSS_AB 4
#endif
#ifndef KOE_MITREISSEN                         /* Auslastung in 1/256 */
#define KOE_MITREISSEN 64
#endif
#ifndef KOE_ZERDRUECKT                          /* Stossenergie in Bruchenergien, ab der der getroffene eigene Block zerplatzt [A] */
#define KOE_ZERDRUECKT 2
#endif
static const u8 HALT[ST_STOFFE] = {0, 20, 20, 20, 1 ST_MIT_STAHL(60)};  /* Druckfestigkeit durch 32, Fuge gegen Boden oder Mauerwerk */
#define SCHNELL 2600                            /* ab 0,04 Block je Tick gilt eine Beruehrung als Aufprall; langsamere Lasten beurteilt der Statikkern */
#ifndef WIDERSTAND
#define WIDERSTAND 40                           /* Gegenkraft einer Aufprallstelle in Bruchenergien je Block: eine Stelle steht fuer rund 4 Bloecke [A] */
#endif
#ifndef KOE_WUCHT                               /* so viel der Stossenergie geht in den getroffenen Block, in 1/16 [A] */
#define KOE_WUCHT 16
#endif
#ifndef KOE_LEICHT                              /* leichtere Stuecke (Blockgewichte) zerschellen am stehenden Haus selbst und geben nur den Anteil Masse/KOE_LEICHT weiter [A] */
#define KOE_LEICHT 128
#endif
#ifndef KOE_ZAEH                                /* ein Stoss unter 1/KOE_ZAEH der Bruchenergie schadet nicht [A] */
#define KOE_ZAEH 1
#endif
#ifndef KOE_ZAPFEN                              /* Tragkraft der Fuesse, um die ein Stueck kippt, in 1/32 der Druckfestigkeit. Ueber 32: Der Rest der Mauer hilft mit [A] */
#define KOE_ZAPFEN 32
#endif
#ifndef KOE_GELENK_HAERTE                       /* Haerte des Stuecks, solange es kippt: es soll als Ganzes umschlagen */
#define KOE_GELENK_HAERTE 5
#endif
#ifndef KOE_GELENK_LAST
#define KOE_GELENK_LAST 4
#endif
#ifndef KOE_FLAECHE                             /* ruht ein Stueck auf dem Haus: so viele Bloecke tragen je Beruehrung. Ist es zu schwer, druecken sie sich ein [A] */
#define KOE_FLAECHE 1
#endif
#ifndef KOE_VORN                                /* bis zu dieser Neigung (Kosinus * 16384, 15 Grad) zermalmt ein kippendes Haus die Reste unter seiner fallenden Seite */
#define KOE_VORN 15826
#endif
#ifndef KOE_FUSSLOS                             /* N64: hat ein gekipptes Stueck keinen Fuss mehr, endet das Gelenk sofort. Sonst hielt es bis KOE_KIPPZEIT, und so lange riss nichts: das Haus lag nach dem Aufschlag 3 s ganz da */
#define KOE_FUSSLOS 1
#endif
#ifndef KOE_TIEF                                /* so tief darf die fallende Vorderkante eines kippenden Hauses einsinken, waehrend sie zermahlen wird, in 1/65536 Block [A] */
#define KOE_TIEF 49152
#endif
#ifndef KOE_HEBT                                /* so schnell kommt ein eingesunkenes Stueck danach hoechstens wieder heraus, 1/65536 Block je Tick */
#define KOE_HEBT 480
#endif
#ifndef KOE_BRICHT                              /* so muerbe ist ein Haus nach dem Aufschlag seiner Vorderkante, in Vierteln: dann zerbricht es an den schwachen Fugen statt auf der Kante zu schaukeln [A] */
#define KOE_BRICHT 24
#endif
#ifndef KOE_PRESST                              /* so viele Bruchenergien kostet es, ein Geschoss zu zermalmen: ein Teil der Stossenergie geht in Boden und Schutt [A] */
#define KOE_PRESST 1                            /* N64: 1 statt 2. Mit 2 blieb in Level 4 das Obergeschoss nach vier Bloecken Fall als Kasten stehen (oberste zehn Prozent in Hoehe 6,3 von 10, jetzt 0,9) */
#endif
#ifndef KOE_KNICKT                              /* ab dieser gestauten Fallhoehe bricht ein grosses Stueck beim naechsten Stoss an seiner schwaechsten Fuge, 1/256 Block [A] */
#define KOE_KNICKT 128
#endif
#ifndef KOE_MAHL                                /* so schnell drueckt der Boden sie dabei wieder heraus. 0 = gar nicht, erst danach [A] */
#define KOE_MAHL 0
#endif
#ifndef NAB                                     /* so viele Bloecke werden je Tick hoechstens zermahlen */
#define NAB (KOE_GROSS ? 12 : 6)
#endif
#ifndef KOE_SCHLEIFT                            /* Gegenkraft beim Zermahlen in 1/16 des Gewichts. 0 = aus, dann baeumt sich das Haus beim Umschlagen auf [A] */
#define KOE_SCHLEIFT 2
#endif
#ifndef KOE_BRUCH_AB                            /* so viele Ticks nach dem Aufschlag der Vorderkante beginnt das Haus zu zerbrechen. Auf der PS1 dauert das Teilen selbst schon 10 bis 15 Ticks [A] */
#define KOE_BRUCH_AB (KOE_GROSS ? 8 : 1)
#endif
#ifndef KOE_STAUCH                              /* so viel mehr Gegenkraft bei voller Tiefe KOE_TIEF, in 1/16 des Gewichts. Die Kraft waechst mit der Tiefe und nimmt Bewegung heraus [A] */
#define KOE_STAUCH 12
#endif
#ifndef KOE_NACH                                /* so viele Ticks nach dem Aufschlag der fallenden Seite bleibt ein kippendes Haus noch zaeh: so lange braucht das Dach bis zum Nachbarn [A] */
#define KOE_NACH 12
#endif
#ifndef KOE_PAARZEIT                            /* ab so viel verbrauchter Zeit (Achtel von KOE_TAKTE) werden nur noch die Punkte mit Kontakt geprueft */
#define KOE_PAARZEIT (KOE_GROSS ? 8 : 6)
#endif
#ifndef KOE_REIHUM                              /* 1: auch wer gerade erst wach wurde, kommt reihum dran, wenn er langsam ist. Kappt Spitzen */
#define KOE_REIHUM (!KOE_GROSS && k->alter > 5)
#endif
/* 80 ist zu gross: in Haus 8 bleibt ein Mauerrest des Sockels schraeg stehen. Gemessen:
   N64: 64 zu gross (8 B 260 von 300), 56, 48 und 40 sicher, 40 mit der groessten Reserve (1000 von 1000, N64).
   PS1 (Raster 24): 64 ist der einzige Wert, mit dem 6 A und 8 A alle 52 Laeufe schaffen. Mit 56 und weniger trifft 6 A in 6 von 52 den Nachbarn, mit 80 bleibt 8 A einmal stehen und 9 A sechsmal */
#ifndef KOE_KLOTZ                               /* groessere Stuecke kommen nicht als Kasten zur Ruhe, sie zerbrechen vorher an der schwaechsten Fuge, in Bloecken [A] */
#if ST_PROFIL == ST_PROFIL_N64
#define KOE_KLOTZ 40
#else
#define KOE_KLOTZ 64
#endif
#endif
#ifndef KOE_MUERBE                              /* weiter als das (in Vierteln) werden die Fugen eines Klotzes nicht schwaecher */
#define KOE_MUERBE 40
#endif
#ifndef KOE_KANTE                               /* so viel schwaecher werden seine Fugen alle 8 Ticks, solange ein grosses Stueck schraeg aufliegt, in Vierteln. 0 = aus [A] */
#define KOE_KANTE 10
#endif
#ifndef KOE_MALMT                               /* bis zu dieser Groesse zermalmt eine zu grosse Last ein liegendes Stueck, in Bloecken */
#define KOE_MALMT 16
#endif
#ifndef KOE_BREMSE                              /* wer aufliegt, verliert je Tick 1/2^KOE_BREMSE seiner Bewegung: Schutt ist weich, nichts rollt weit [A] */
#define KOE_BREMSE 4
#endif
#ifndef KOE_BREMSE_AB                           /* erst ab so viel Auflage wird gebremst; 0 = immer */
#define KOE_BREMSE_AB 0
#endif
#ifndef KOE_GEDULD                              /* so viele Ticks darf ein aufliegendes Stueck knarren, dann wird es angehalten */
#define KOE_GEDULD 100
#endif
#ifndef KOE_REIBUNG                             /* in Achteln */
#define KOE_REIBUNG 7
#endif
#define QUETSCH 28000                           /* ab dieser Tiefe (0,43 Block) platzt ein Block ab */
#define KOE_SINKT 19000                         /* so tief sinkt ein nachgebender Fuss, dann ist er zerdrueckt: 0,29 Block */
#define TIEFST 8192                             /* so tief darf ein Beruehrungspunkt hoechstens in den Boden: 1/8 Block */
#define NMAX (KOE_NX > KOE_NZ ? (KOE_NX > KOE_NY ? KOE_NX : KOE_NY) : (KOE_NZ > KOE_NY ? KOE_NZ : KOE_NY))
#define SCHLANGE 1024                           /* Ring der Suche; Zweierpotenz */

typedef struct { s32 m, s[3], q[6]; u16 n, je[ST_STOFFE]; u8 lo[3], hi[3], ziel; } Summe;   /* q: xx yy zz xy xz yz */
typedef struct { s16 wert; u16 zelle; } Aussen;
typedef struct { s32 m, s1, s2; u16 zug, schub, mom, arbeit; u8 a0, a1, b0, b1; } Schicht;         /* Fugen: zwischen Schicht i-1 und i. arbeit: Bruchenergie aller Bloecke der Schicht */
typedef struct { u8 k, art, nc; u8 ti; s32 dv[3], dw[3]; struct { s16 l[3]; s32 j[3]; } c[KJE]; } Auftrag;
enum { A_FREI, A_AUFBAU, A_STOSS, A_LAST, A_NEU };      /* NEU: nach Verlusten neu vermessen, ohne Schnitt */
enum { P_NICHTS, P_SUMME, P_ETIKETT, P_SUCHE, P_ZUWEISEN, P_PUNKTE, P_BAUEN, P_WECHSEL };

static struct {
  K k[KOE_KOERPER];
  KoeBrocken b[KOE_BROCKEN];
#if !KOE_GROSS
  struct { s32 x, z; u8 stoff; } haeufen[KOE_HAEUFEN]; u8 ha_an, ha_n;      /* PS1: ueberzaehlige Bloecke warten hier auf ihren Platz im Haufen */
#endif
  u8 wem[KOE_ZELLEN], stoff[KOE_ZELLEN], schutt[KOE_SX * KOE_SZ];
  KoeEreignis e[32]; KoeLast l[16]; u8 ea, en, la, ln;
  KoeZaehler z;
  u32 tick, letzt; /* letzt: Tick des letzten Eingriffs von aussen */ u16 bw; u8 hoch, schutt_max, reihum, saeule[KOE_LAGE], rings[KOE_LAGE];/* hoechste stehende Lage + 1, im Ganzen, je Saeule und je Saeule samt ihren vier Nachbarn; hoechster Schutt in 1/16 */
  s16 r[KOE_KOERPER][KOE_PUNKTE][3], box[KOE_KOERPER][6];   /* gedrehte Beruehrungspunkte und ihr Kasten, 1/1024 Block */
  s32 kw[KOE_KOERPER][3][3];                    /* Kehrwert der Traegheit in Weltachsen */
  struct { u8 a, b, oben; u32 maske; } pc[KOE_PAARE * 2]; u8 npc;   /* Punkte mit Kontakt gegen Koerper bei der letzten Pruefung dieses Paars; oben: 1 = a liegt auf b, 2 = b auf a */
  Auftrag auf[4];
  /* Uebernahme vom Statikkern */
  Summe an; u8 an_k;
  /* laufende Teilung */
  struct { u8 phase, x, y, z, ox, oy, oz; u16 c; u8 ng, nt, teil, g, bereit; u8 schnitt[3], tiefe[3], presse, lage, warte; u16 kopf, ende; s32 u; Auftrag a; } j;
  Summe g[GRUPPEN]; Aussen aus[KOE_TEILE][48]; Schicht sch[3][NMAX + 1]; K vor;
  u8 neu[KOE_ZELLEN]; u16 ring[SCHLANGE];
  struct { u8 k, an, n, alt, luft, mahlt, auf; u16 z[KOE_FUESSE]; } gel[KOE_GELENKE];   /* kippende Stuecke: ihre Fuesse geben nach. an = 0: frei; n = Fuesse, die noch da sind */
  struct { s32 pos[3]; s16 R[3][3], cm[3]; } lage[KOE_KOERPER]; u8 halb;      /* Lage vor dem letzten Schritt, nur in der Zeitlupe */
} S;

/* ---- Zwischenwerte eines Ticks, gehoeren nicht zum Zustand ---- */
typedef struct { s16 u[3], ub[3]; s32 ki, p; } Richt;
typedef struct { u8 a, b, pi, ax; s8 s; u16 zelle; s16 r[3], rb[3], qa, qb; s32 ziel, v0, kf, kap, last; Richt d[3]; } Kontakt;      /* kf: Kehrwert, wenn das untere Stueck fest steht; 0 = gilt hier nicht */
static struct {
  Kontakt k[KOE_KONTAKTE + KOE_PAARE]; int n, np, offen;   /* 0.. = Welt, ab KOE_KONTAKTE = Paare */
  u8 erst[KOE_KOERPER], anz[KOE_KOERPER], paare[KOE_KOERPER], li[KOE_KOERPER]; int nli, wach, knapp, punkte, tests, bloecke;
  u8 aus[KOE_KOERPER], nah[KOE_KOERPER], pt[KOE_KOERPER], voll[KOE_KOERPER], folge[KOE_PAARE]; int nab; struct { u8 k; u16 zelle; } ab[NAB]; s32 schub[KOE_KOERPER][3], alt[KOE_KOERPER][6], h[KOE_KOERPER][6];
  u8 gelenk[KOE_KOERPER];                         /* 1 + Platz in S.gel, 0 = kippt nicht um seine Fuesse */
} Z;

#define WACH(k) ((k)->zustand == KOE_WACHT && !(k)->halten)
#define DRAN(i) (WACH(&S.k[i]) && !Z.aus[i])    /* wird in diesem Tick gerechnet */
static s32 ab(s32 v) { return v < 0 ? -v : v; }
/* a*b - c*d; laeuft es bei unsinnig schneller Drehung ueber, ist das Ergebnis falsch, aber festgelegt und wird danach begrenzt */
#define KREUZ(a, b, c, d) ((s32)((u32)(a) * (u32)(b) - (u32)(c) * (u32)(d) + 2048u) >> 12)
#define MALR(a, b, r, sch) ((s32)((u32)(a) * (u32)(b) + (u32)(r)) >> (sch))         /* a*b gerundet, ebenso */
static s32 klemme(s32 v, s32 a, s32 b) { return v < a ? a : v > b ? b : v; }
static u32 streu(u32 v) { v = (v ^ 0x5bd1u) * 0x9E3779B1u; return v ^ v >> 15; }
static u8 logstark(u32 v) { int e = 0; while (v > 31) { v >>= 1; e++; } return (u8)(v < 16 ? v : e * 16 + v > 255 ? 255 : e * 16 + v); }

static void ereignis(int art, int k, u32 st, int stoff, const s32 *o, u32 wert) {
  KoeEreignis *e; if (S.en == 32) { S.ea = (S.ea + 1) & 31; S.en--; }
  e = &S.e[(S.ea + S.en++) & 31]; e->art = (u8)art; e->koerper = (u8)k; e->staerke = logstark(st); e->stoff = (u8)stoff; e->wert = (u16)wert;
  for (int i = 0; i < 3; i++) e->ort[i] = (s16)klemme(o[i] >> 8, -32767, 32767);
}
static void lasten(int zelle, u32 gew, int dauer, int richt, u32 energie) {
  KoeLast *l; int i, m = 0; if (gew > 65535) gew = 65535; if (energie > 65535) energie = 65535;
  for (i = 0; i < S.ln; i++) { l = &S.l[(S.la + i) & 15]; if (l->zelle == zelle && l->dauer == dauer) { if (dauer == 255) l->gewicht = (u16)(l->gewicht + gew > 65535 ? 65535 : l->gewicht + gew); else if (l->gewicht < gew) l->gewicht = (u16)gew; if (l->energie < energie) l->energie = (u16)energie; return; } }
  if (S.ln == 16) { for (i = 1; i < 16; i++) if (S.l[i].gewicht < S.l[m].gewicht) m = i; if (S.l[m].gewicht >= gew) return; l = &S.l[m]; } else l = &S.l[(S.la + S.ln++) & 15];
  l->zelle = (u16)zelle; l->gewicht = (u16)gew; l->dauer = (u8)dauer; l->richtung = (u8)richt; l->energie = (u16)energie;
}

/* ---- Umgebung ---------------------------------------------------------------------- */
static int schutt_bei(int cx, int cz) { cx += KOE_RAND; cz += KOE_RAND; return (u32)cx < KOE_SX && (u32)cz < KOE_SZ ? S.schutt[cx + KOE_SX * cz] : 0; }
static int steht(int cx, int cy, int cz) { return (u32)cx < KOE_NX && (u32)cz < KOE_NZ && (u32)cy < KOE_NY && S.wem[KOE_IDX(cx, cy, cz)] == STEHT; }

static void ringsum(int q) {                     /* nach einer Aenderung der Saeule q */
  static const s8 N[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}}; int i, j, x = q % KOE_NX, z = q / KOE_NX;
  for (i = 0; i < 5; i++) { int u = x + N[i][0], v = z + N[i][1], m = 0; if ((u32)u >= KOE_NX || (u32)v >= KOE_NZ) continue;
    for (j = 0; j < 5; j++) { int a = u + N[j][0], b = v + N[j][1]; if ((u32)a < KOE_NX && (u32)b < KOE_NZ && S.saeule[a + KOE_NX * b] > m) m = S.saeule[a + KOE_NX * b]; } S.rings[u + KOE_NX * v] = (u8)m; }
}
static void saeule_neu(int c) {
  int q = c % KOE_LAGE, y = S.saeule[q]; if (c / KOE_LAGE != y - 1) return; while (y > 0 && S.wem[q + (y - 1) * KOE_LAGE] != STEHT) y--; S.saeule[q] = (u8)y; ringsum(q);
}
/* Faellt das Stueck frei, so dass in diesem Tick nichts Stehendes und kein Schutt in Reichweite ist? Dann entfallen alle Punktproben. */
static int fliegt(const K *k) {
  int x0 = (k->unten[0] >> 16) - 1, x1 = (k->oben[0] >> 16) + 1, z0 = (k->unten[2] >> 16) - 1, z1 = (k->oben[2] >> 16) + 1, x, z; s32 y = k->unten[1] + (k->v[1] < 0 ? k->v[1] : 0) - 8192, h;
  if (y <= 0) return 0; if (y > (S.hoch * 16 > S.schutt_max ? S.hoch * 16 : S.schutt_max) * 4096) return 1;
  h = y >> 12; if ((x1 - x0) * (z1 - z0) > 160) return 0;
  for (z = z0; z <= z1; z++) for (x = x0; x <= x1; x++) { if ((u32)x < KOE_NX && (u32)z < KOE_NZ && S.saeule[x + KOE_NX * z] * 16 > h) return 0; if (schutt_bei(x, z) > h) return 0; }
  return 1;
}
static void ablegen(s32 px, s32 pz, int stoff) {   /* ein Block wird Schutt */
  static const s8 N[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; static const u8 HOCH[ST_STOFFE] = {0, 10, 5, 11, 2 ST_MIT_STAHL(3)};
  int cx = px >> 16, cz = pz >> 16, i, n, h; u32 dreh = S.z.schutt & 3;
  for (n = 0; n < 8; n++) {
    int b, best = -1; if ((u32)(cx + KOE_RAND) >= KOE_SX || (u32)(cz + KOE_RAND) >= KOE_SZ) { S.z.draussen++; return; }
    h = schutt_bei(cx, cz); b = steht(cx, h >> 4, cz) ? 999 : h - 13;
    for (i = 0; i < 4; i++) { int r = (i + dreh) & 3, x = cx + N[r][0], z = cz + N[r][1], q = schutt_bei(x, z); if (!steht(x, q >> 4, z) && q < b) { b = q; best = r; } }
    if (best < 0) break;
    cx += N[best][0]; cz += N[best][1];
  }
  i = cx + KOE_RAND + KOE_SX * (cz + KOE_RAND); if ((u32)(cx + KOE_RAND) >= KOE_SX || (u32)(cz + KOE_RAND) >= KOE_SZ) { S.z.draussen++; return; }
  n = S.schutt[i] + HOCH[stoff]; if (n > 250) n = 250;
  for (h = 0; h < KOE_KOERPER; h++) { const K *k = &S.k[h]; int u;      /* unter einem Stueck waechst der Schutt nur bis an dessen Unterseite: er hebt nichts an */
    if ((k->zustand != KOE_WACHT && k->zustand != KOE_RUHT) || k->unten[0] >= (cx + 1) * 65536 || k->oben[0] <= cx * 65536 || k->unten[2] >= (cz + 1) * 65536 || k->oben[2] <= cz * 65536) continue;
    u = k->unten[1] >> 12; if (n > u) n = u; }
  if (n < S.schutt[i]) n = S.schutt[i]; S.schutt[i] = (u8)n; if (n > S.schutt_max) S.schutt_max = (u8)n; S.z.schutt++;
}
#if !KOE_GROSS
/* PS1 (zuerst fuer die PS1 geschrieben): Reisst ein grosses Stueck, werden bis zu 150 Bloecke in einem Tick lose. Sind alle Plaetze
   fuer fliegende voll, suchte jeder sofort seinen Platz im Haufen. Jetzt hoechstens 12 je Tick, der Rest wartet. */
static void anhaeufen(void) { for (int n = 12; n && S.ha_n; n--, S.ha_n--) { int i = S.ha_an; S.ha_an = (u8)((i + 1) % KOE_HAEUFEN); ablegen(S.haeufen[i].x, S.haeufen[i].z, S.haeufen[i].stoff); } }
#endif
static void brocken_neu(const s32 *p, const s32 *v, int zelle, int stoff) {
  KoeBrocken *b = 0; int i, n = S.z.brocken >= KOE_BROCKEN ? 0 : KOE_BROCKEN;      /* alle belegt: nicht erst suchen */
  for (i = 0; i < n; i++) { if (++S.bw >= KOE_BROCKEN) S.bw = 0; if (!S.b[S.bw].art) { b = &S.b[S.bw]; break; } }
  if (!b) { if (steht(p[0] >> 16, p[1] >> 16, p[2] >> 16)) S.z.staub++;
#if !KOE_GROSS
    else if (S.ha_n < KOE_HAEUFEN) { i = (S.ha_an + S.ha_n++) % KOE_HAEUFEN; S.haeufen[i].x = p[0]; S.haeufen[i].z = p[2]; S.haeufen[i].stoff = (u8)stoff; }
#endif
    else ablegen(p[0], p[2], stoff); return; }
  for (i = 0; i < 3; i++) { b->pos[i] = p[i]; b->v[i] = (s16)(klemme(v[i], -58000, 58000) >> 2); }
  { int cx = p[0] >> 16, cy = p[1] >> 16, cz = p[2] >> 16; if (steht(cx, cy, cz) && steht(cx, cy + 1, cz)) {      /* mitten in einer stehenden Wand entstanden: auf der naechsten freien Seite davor setzen, sonst klebt er dort */
    s32 e, w = 1 << 20; int ax = -1, s = 0; for (i = 0; i < 4; i++) { int g = i & 1 ? 1 : -1; if (steht(cx + (i < 2 ? g : 0), cy, cz + (i < 2 ? 0 : g))) continue; e = p[i & 2] & 65535; if (g > 0) e = 65536 - e; if (e < w) { w = e; ax = i & 2; s = g; } }
    if (ax >= 0) { b->pos[ax] += s * (w + 32768); if ((s32)b->v[ax] * s < 0) b->v[ax] = 0; } } }
  b->zelle = (u16)zelle; b->stoff = (u8)stoff; b->art = 1; b->alter = 0; b->dreh = (u8)streu((u32)zelle); S.z.brocken++;
}
/* Dauerlast zuruecknehmen: dauer 0 heisst, der Kern vergisst die Dauerlasten auf dieser Zelle */
static void last_ab(K *k) { int i; for (i = 0; i < k->nauf; i++) if (S.wem[k->auf[i]] == STEHT) lasten(k->auf[i], 0, 0, ST_UNTEN, 0); k->nauf = 0; }
static void wecken(int i) {
  K *k = &S.k[i]; if (k->zustand != KOE_RUHT) return;
  for (int j = 0; j < 3; j++) { Z.alt[i][j] = k->v[j]; Z.alt[i][j + 3] = k->w[j]; }
  k->zustand = KOE_WACHT; k->ruhe = k->gestuetzt = 0; k->lager = (u8)(k->lager > 140 ? 140 : k->lager); k->still = 0; k->gedreht = k->rest = 9999; k->alter = 1; ereignis(KOE_E_WACH, i, 0, k->stoff, k->pos, k->n);
}
static void wecken_um(const s32 *u, const s32 *o) {
  for (int i = 0; i < KOE_KOERPER; i++) { K *k = &S.k[i]; if (k->zustand != KOE_RUHT && k->zustand != KOE_WACHT) continue;
    if (k->oben[1] < u[1] + 16000) continue;      /* liegt ganz darunter: dem fehlt nichts */
    if (k->unten[0] < o[0] + 9000 && k->oben[0] > u[0] - 9000 && k->unten[1] < o[1] + 9000 && k->oben[1] > u[1] - 9000 && k->unten[2] < o[2] + 9000 && k->oben[2] > u[2] - 9000) { if (k->zustand == KOE_RUHT) wecken(i); else k->ruhe = k->gestuetzt = 0; } }      /* wer noch wach ist, darf in diesem Tick nicht zur Ruhe kommen */
}

/* ---- Masse, Schwerpunkt, Traegheit ---------------------------------------------------- */
static void summe_leer(Summe *g) { int i; g->m = 0; g->n = 0; g->ziel = 255; for (i = 0; i < 3; i++) { g->s[i] = 0; g->lo[i] = 255; g->hi[i] = 0; } for (i = 0; i < 6; i++) g->q[i] = 0; for (i = 0; i < ST_STOFFE; i++) g->je[i] = 0; }
static void summe_dazu(Summe *g, int x, int y, int z, int st) {
  s32 m = ST_STOFF[st].gewicht, mx = m * x, my = m * y, mz = m * z;
  g->m += m; g->n++; g->je[st]++; g->s[0] += mx; g->s[1] += my; g->s[2] += mz;
  g->q[0] += mx * x; g->q[1] += my * y; g->q[2] += mz * z; g->q[3] += mx * y; g->q[4] += mx * z; g->q[5] += my * z;
  if (x < g->lo[0]) g->lo[0] = (u8)x; if (x > g->hi[0]) g->hi[0] = (u8)x; if (y < g->lo[1]) g->lo[1] = (u8)y; if (y > g->hi[1]) g->hi[1] = (u8)y; if (z < g->lo[2]) g->lo[2] = (u8)z; if (z > g->hi[2]) g->hi[2] = (u8)z;
}
static void eigenschaften(K *k, const Summe *g) {
  s32 M = g->m, t[3], c[3], q[6], J[6], C[6], det, gr; int o[3], i, a, e, sch = 0; static const u8 P[6][2] = {{0, 0}, {1, 1}, {2, 2}, {0, 1}, {0, 2}, {1, 2}};
  for (i = 0; i < 3; i++) { o[i] = (g->s[i] + M / 2) / M; t[i] = g->s[i] - M * o[i]; c[i] = t[i] * 256 / M; k->cm[i] = (s16)(o[i] * 1024 + 512 + t[i] * 1024 / M); }
  for (i = 0; i < 6; i++) { a = P[i][0]; e = P[i][1]; q[i] = (g->q[i] - o[a] * g->s[e] - o[e] * g->s[a] + o[a] * o[e] * M) * 256 - t[a] * c[e]; q[i] = q[i] / M * 8 + q[i] % M * 8 / M; if (i < 3) q[i] += 171; }   /* Streuung, 11 Bit; 1/12 je Block */
  J[0] = q[1] + q[2]; J[1] = q[0] + q[2]; J[2] = q[0] + q[1]; J[3] = -q[3]; J[4] = -q[4]; J[5] = -q[5];
  gr = J[0] > J[1] ? J[0] : J[1]; if (J[2] > gr) gr = J[2];
  while (gr >= 16384) { gr >>= 1; sch--; } while (gr < 8192) { gr <<= 1; sch++; }
  for (i = 0; i < 6; i++) J[i] = sch < 0 ? (J[i] + (1 << (-sch - 1))) >> -sch : J[i] * (1 << sch);
  C[0] = J[1] * J[2] - J[5] * J[5]; C[1] = J[0] * J[2] - J[4] * J[4]; C[2] = J[0] * J[1] - J[3] * J[3];
  C[3] = J[4] * J[5] - J[3] * J[2]; C[4] = J[3] * J[5] - J[4] * J[1]; C[5] = J[3] * J[4] - J[5] * J[0];
  det = (J[0] * (C[0] >> 12) + J[3] * (C[3] >> 12) + J[4] * (C[4] >> 12)) >> 14; if (det < 16) det = 16;
  /* K = C/det * 2^(s-26), s = 11 + sch; in ks Bits */
  gr = 0; for (i = 0; i < 6; i++) { C[i] = C[i] / det * 4 + C[i] % det * 4 / det; if (ab(C[i]) > gr) gr = ab(C[i]); }
  a = 26 - 11 - sch + 2; while (gr >= 32768) { for (i = 0; i < 6; i++) C[i] = C[i] >= 0 ? C[i] >> 1 : -(-C[i] >> 1); gr >>= 1; a--; }
  k->ks = (u8)a; for (i = 0; i < 6; i++) k->K[i] = (s16)C[i];
  k->masse = M; k->n = g->n; a = 1; for (i = 2; i < ST_STOFFE; i++) if (g->je[i] > g->je[a]) a = i;
  k->stoff = (u8)a; for (i = 0; i < 3; i++) { k->lo[i] = g->lo[i]; k->hi[i] = g->hi[i]; }
  gr = 0; for (i = 0; i < 3; i++) { s32 h = k->cm[i] - k->lo[i] * 1024, f = (k->hi[i] + 1) * 1024 - k->cm[i]; h = (h > f ? h : f) >> 4; gr += h * h; }   /* 1/64 Block */
  a = 64; while (a * a < gr) a += 16;
  k->radius = (s16)(a * 4); k->wmax = 0x3c0000 / a * 4; if (k->wmax > 45056) k->wmax = 45056;             /* aeusserster Punkt hoechstens 0,94 Block je Tick */
}

/* ---- Beruehrungspunkte: aeusserste Ecken in vielen Richtungen --------------------------- */
#define IST(c, k2, t) (S.wem[c] == (k2) && ((t) < 0 || S.neu[c] == (t)))
static void aussen_leer(Aussen *a) { for (int i = 0; i < 48; i++) { a[i].wert = -32000; a[i].zelle = 0; } }
static void aussen_dazu(Aussen *a, const Summe *g, int x, int y, int z, int c, int teil, int auflager) {
  int i, p = x + z, q = x - z, w2 = S.j.a.k + 2;
  if (x > g->lo[0] && x < g->hi[0] && y > g->lo[1] && y < g->hi[1] && z > g->lo[2] && z < g->hi[2] && IST(c - 1, w2, teil) && IST(c + 1, w2, teil) && IST(c - KOE_NX, w2, teil) && IST(c + KOE_NX, w2, teil) && IST(c - KOE_LAGE, w2, teil) && IST(c + KOE_LAGE, w2, teil)) return;
#define ECKE(nr, w_) i = (w_); if (i > a[nr].wert) { a[nr].wert = (s16)i; a[nr].zelle = (u16)c; }
  ECKE(0, -p - y) ECKE(1, q - y) ECKE(2, y - p) ECKE(3, y + q) ECKE(4, -q - y) ECKE(5, p - y) ECKE(6, y - q) ECKE(7, y + p)          /* Bit 0 x, 1 y, 2 z */
#define SEITE(nr, s, t) { Aussen *f = a + 8 + 4 * (nr); int u_ = (s) + (t), d_ = (s) - (t); if (-u_ > f[0].wert) { f[0].wert = (s16)-u_; f[0].zelle = (u16)c; } if (d_ > f[1].wert) { f[1].wert = (s16)d_; f[1].zelle = (u16)c; } if (-d_ > f[2].wert) { f[2].wert = (s16)-d_; f[2].zelle = (u16)c; } if (u_ > f[3].wert) { f[3].wert = (s16)u_; f[3].zelle = (u16)c; } }
  if (x == g->lo[0]) SEITE(0, y, z) if (x == g->hi[0]) SEITE(1, y, z) if (y == g->lo[1]) SEITE(2, x, z) if (y == g->hi[1]) SEITE(3, x, z) if (z == g->lo[2]) SEITE(4, x, y) if (z == g->hi[2]) SEITE(5, x, y)
  if (auflager && (y == 0 || S.wem[c - KOE_LAGE] == STEHT)) for (i = 0; i < 8; i++) {      /* hier liegt das Stueck wirklich auf */
    int v = i < 4 ? (i & 1 ? 2 * x : -2 * x) + (i & 2 ? z : -z) : (i & 1 ? x : -x) + (i & 2 ? 2 * z : -2 * z); if (v > a[32 + i].wert) { a[32 + i].wert = (s16)v; a[32 + i].zelle = (u16)c; } }
#define NEBEN(bed, d) ((bed) && S.wem[c + (d)] == w2 && S.neu[c + (d)] != teil)
  if (teil >= 0 && (NEBEN(y > 0, -KOE_LAGE) || NEBEN(y < KOE_NY - 1, KOE_LAGE) || NEBEN(x > 0, -1) || NEBEN(x < KOE_NX - 1, 1) || NEBEN(z > 0, -KOE_NX) || NEBEN(z < KOE_NZ - 1, KOE_NX))) {    /* Schnittflaeche: dort liegen die Teile aufeinander */
    ECKE(32, -p - y) ECKE(33, q - y) ECKE(34, y - p) ECKE(35, y + q) ECKE(36, -q - y) ECKE(37, p - y) ECKE(38, y - q) ECKE(39, y + p) }
  if (g->n > 8) { u32 h = streu((u32)c); i = 40 + (h & 7); if ((s16)(h >> 8 & 0x7fff) > a[i].wert) { a[i].wert = (s16)(h >> 8 & 0x7fff); a[i].zelle = (u16)c; } }   /* verstreute Oberflaeche */
}
static void ecke(const K *k, int c, int okt, s16 *l) {
  int y = c / KOE_LAGE, r = c - y * KOE_LAGE, z = r / KOE_NX, x = r - z * KOE_NX;
  l[0] = (s16)(x * 1024 - k->cm[0] + (okt & 1 ? 1024 - EINZUG : EINZUG)); l[1] = (s16)(y * 1024 - k->cm[1] + (okt & 2 ? 1024 - EINZUG : EINZUG)); l[2] = (s16)(z * 1024 - k->cm[2] + (okt & 4 ? 1024 - EINZUG : EINZUG));
}
static void punkte_bauen(K *k, const Aussen *a) {
  static const u8 FOLGEN[2][5][2] = {{{0, 8}, {32, 40}, {16, 24}, {8, 16}, {24, 32}}, {{0, 8}, {16, 24}, {8, 16}, {24, 32}, {32, 40}}}; const u8 (*FOLGE)[2] = FOLGEN[S.j.a.art != A_AUFBAU && k->n < 30]; int t, i, j, okt;
  k->np = 0;
  for (t = 0; t < 6; t++) for (i = t < 5 ? FOLGE[t][0] : 40; i < (t < 5 ? FOLGE[t][1] : 48); i++) {
    s16 l[3]; if (a[i].wert == -32000 || k->np >= KOE_FEST) continue;
    if (i < 8) okt = i; else if (i < 32) { int f = (i - 8) >> 2, s = i & 3, ax = f >> 1; okt = ax == 0 ? (f & 1) | (s & 1) << 1 | (s & 2) << 1 : ax == 1 ? (f & 1) << 1 | (s & 1) | (s & 2) << 1 : (f & 1) << 2 | s; }
    else if (i < 40) okt = S.j.a.art == A_AUFBAU ? (i & 1) | (i & 2) << 1 : i - 32; else okt = (int)(streu(a[i].zelle) >> 9 & 7);
    ecke(k, a[i].zelle, okt, l);
    for (j = 0; j < k->np; j++) if (ab(k->p[j].l[0] - l[0]) < 300 && ab(k->p[j].l[1] - l[1]) < 300 && ab(k->p[j].l[2] - l[2]) < 300) break;
    if (j < k->np) continue;
    { KoePunkt *p = &k->p[k->np++]; p->l[0] = l[0]; p->l[1] = l[1]; p->l[2] = l[2]; p->pn = p->p1 = p->p2 = 0; p->art = 0; p->pause = 0; }
  }
  k->nfest = k->np; for (i = k->nfest; i < k->nfest + KOE_WECHSEL; i++) k->p[i].art = 255;
  k->np = (u8)(k->nfest + KOE_WECHSEL);
}

/* ---- Lage ---------------------------------------------------------------------------------- */
static void drehmatrix(K *k) {
  int i, j; s32 e, la, lb; s16 (*R)[3] = k->R; s32 w0 = k->w[0], w1 = k->w[1], w2 = k->w[2], x[3], y[3];
  if (!(w0 | w1 | w2)) return;
  for (j = 0; j < 2; j++) { s32 a = R[0][j], b = R[1][j], c = R[2][j], *f = k->fein + 3 * j;
    f[0] += (w1 * c - w2 * b + 2048) >> 12; f[1] += (w2 * a - w0 * c + 2048) >> 12; f[2] += (w0 * b - w1 * a + 2048) >> 12; }
  for (i = 0; i < 3; i++) { x[i] = (k->fein[i] + 32) >> 6; y[i] = (k->fein[i + 3] + 32) >> 6; }
  e = (x[0] * y[0] + x[1] * y[1] + x[2] * y[2]) >> 15; la = (16384 * 16384 - (x[0] * x[0] + x[1] * x[1] + x[2] * x[2])) >> 15; lb = (16384 * 16384 - (y[0] * y[0] + y[1] * y[1] + y[2] * y[2])) >> 15;
  if (ab(e) + ab(la) + ab(lb) > 3) for (i = 0; i < 3; i++) { k->fein[i] += (x[i] * la - y[i] * e) >> 8; k->fein[i + 3] += (y[i] * lb - x[i] * e) >> 8; x[i] = (k->fein[i] + 32) >> 6; y[i] = (k->fein[i + 3] + 32) >> 6; }
  for (i = 0; i < 3; i++) { R[i][0] = (s16)x[i]; R[i][1] = (s16)y[i]; }
  R[0][2] = (s16)((x[1] * y[2] - x[2] * y[1] + 8192) >> 14); R[1][2] = (s16)((x[2] * y[0] - x[0] * y[2] + 8192) >> 14); R[2][2] = (s16)((x[0] * y[1] - x[1] * y[0] + 8192) >> 14);
}
static void punkt_drehen(const K *k, const s16 *l, s16 *r) {     /* bitgleich mit MVMVA der GTE: Summe >> 12, dann gerundet auf 14 */
  s32 a = l[0], b = l[1], c = l[2]; const s16 *q = k->R[0];
  r[0] = (s16)((((a * q[0] + b * q[1] + c * q[2]) >> 12) + 2) >> 2); r[1] = (s16)((((a * q[3] + b * q[4] + c * q[5]) >> 12) + 2) >> 2); r[2] = (s16)((((a * q[6] + b * q[7] + c * q[8]) >> 12) + 2) >> 2);
}
#ifndef KOE_PUNKTE_DREHEN                       /* PS1: mit KOE_GTE aus gte.h */
static void punkte_drehen(const K *k, s16 (*r)[3]) { for (int i = 0; i < k->np; i++) if (k->p[i].art != 255) punkt_drehen(k, k->p[i].l, r[i]); }
#define KOE_PUNKTE_DREHEN punkte_drehen
#endif
static void vorbereiten(int ki) {              /* Punkte, Huelle, Traegheit in Weltachsen */
  K *k = &S.k[ki]; const s16 *p = S.r[ki][0]; int i, j; s16 *h = S.box[ki]; s32 u0 = 99999, u1 = 99999, u2 = 99999, o0 = -99999, o1 = -99999, o2 = -99999, a, b, c, dreh = (ab(k->w[0]) + ab(k->w[1]) + ab(k->w[2])) >> 4; s32 T[3][3]; const s16 *q = k->K;
  k->gedreht += dreh; k->rest += dreh;
  if (k->rest > (Z.knapp ? 160 : 40)) { k->rest = 0;             /* mehr als 0,0025 rad seit dem letzten Mal, in der Not 0,01 */
    KOE_PUNKTE_DREHEN(k, S.r[ki]);
    for (i = 0; i < k->np; i++, p += 3) { if (k->p[i].art == 255) continue; a = p[0]; b = p[1]; c = p[2];
      if (a < u0) u0 = a; if (a > o0) o0 = a; if (b < u1) u1 = b; if (b > o1) o1 = b; if (c < u2) u2 = c; if (c > o2) o2 = c; }
    h[0] = (s16)u0; h[1] = (s16)u1; h[2] = (s16)u2; h[3] = (s16)o0; h[4] = (s16)o1; h[5] = (s16)o2;
  } else { u0 = h[0]; u1 = h[1]; u2 = h[2]; o0 = h[3]; o1 = h[4]; o2 = h[5]; }
  if (k->zustand == KOE_WACHT) { s32 t = FUSS(ki) ? (MAHLT(ki) ? KOE_TIEF : KOE_SINKT) : TIEFST, d; if (t < k->darf) t = k->darf > KOE_HEBT ? k->darf - KOE_HEBT : 0; if (t < TIEFST) t = TIEFST; k->darf = (u16)t;      /* wer eingesunken ist, kommt langsam heraus: ein Haus, das ruckartig steigt, sieht jeder */
    d = -t - (k->pos[1] + (u1 - EINZUG) * 64); if (d > 0) { k->pos[1] += d; if (k->v[1] < 0) k->v[1] -= k->v[1] >> 2; } }      /* nie tiefer im Boden */
  a = k->pos[0]; b = k->pos[1]; c = k->pos[2];
  k->unten[0] = a + (u0 - 128) * 64; k->unten[1] = b + (u1 - 128) * 64; k->unten[2] = c + (u2 - 128) * 64;
  k->oben[0] = a + (o0 + 128) * 64; k->oben[1] = b + (o1 + 128) * 64; k->oben[2] = c + (o2 + 128) * 64;
  if (k->zustand != KOE_WACHT) return;
  if (k->gedreht < 150) return; k->gedreht = 0;      /* unter 0,01 rad bleibt sie gleich */
  for (i = 0; i < 3; i++) { a = k->R[i][0]; b = k->R[i][1]; c = k->R[i][2]; T[i][0] = (a * q[0] + b * q[3] + c * q[4]) >> 14; T[i][1] = (a * q[3] + b * q[1] + c * q[5]) >> 14; T[i][2] = (a * q[4] + b * q[5] + c * q[2]) >> 14; }
  for (i = 0; i < 3; i++) for (j = i; j < 3; j++) S.kw[ki][i][j] = S.kw[ki][j][i] = (T[i][0] * k->R[j][0] + T[i][1] * k->R[j][1] + T[i][2] * k->R[j][2] + 8192) >> 14;
}

/* Zu tief ineinander: der weichere Block an der Stelle platzt ab, statt dass die Stuecke durcheinander gleiten */
static void quetschen(int ai, int pi, int bi, int zb) {
  const K *a = &S.k[ai], *b = &S.k[bi]; const s16 *l = a->p[pi].l; int za, i, k, z; if (Z.nab >= 4) return;
  { int x = (l[0] + a->cm[0]) >> 10, y = (l[1] + a->cm[1]) >> 10, q = (l[2] + a->cm[2]) >> 10; za = (u32)x < KOE_NX && (u32)y < KOE_NY && (u32)q < KOE_NZ ? KOE_IDX(x, y, q) : -1; if (za >= 0 && S.wem[za] != ai + 2) za = -1; }
  i = za >= 0 && a->n > 6 && (zb < 0 || b->n <= 6 || ST_STOFF[S.stoff[za]].bruchenergie < ST_STOFF[S.stoff[zb]].bruchenergie || (S.stoff[za] == S.stoff[zb] && a->n > b->n)); if (!i && (zb < 0 || b->n <= 6)) return;
  k = i ? ai : bi; z = i ? za : zb; for (i = 0; i < Z.nab; i++) if (Z.ab[i].zelle == z) return; Z.ab[Z.nab].k = (u8)k; Z.ab[Z.nab++].zelle = (u16)z;
}

/* ---- Kontakte finden ------------------------------------------------------------------------- */
typedef struct { s32 spalt, dring, v; int zelle; u8 pi, ax; s8 s; } Fund;
static s32 punktv(const K *k, const s16 *r, int ax) { int a1 = ax == 2 ? 0 : ax + 1, a2 = ax == 0 ? 2 : ax - 1; return k->v[ax] + KREUZ(k->w[a1], r[a2], k->w[a2], r[a1]); }
/* Was liegt an diesem Punkt? Hoechstens ein Fund nach unten und einer seitlich. */
static int pruefe_punkt(const K *k, const s16 *r, Fund *f) {
  s32 px = k->pos[0] + r[0] * 64, py = k->pos[1] + r[1] * 64, pz = k->pos[2] + r[2] * 64, v, h, sp; const u8 *w; int cx = px >> 16, cy = py >> 16, cz = pz >> 16, n = 0, c, u = -1, drin = (u32)cx < KOE_NX && (u32)cz < KOE_NZ;
  c = drin ? KOE_IDX(cx, cy, cz) : 0;
  if (drin && (u32)cy < KOE_NY && S.wem[c] == STEHT) {                 /* mitten im Haus: zur naechsten freien Seite */
    s32 fx = px & 65535, fy = py & 65535, fz = pz & 65535, b = 999999, t; f->zelle = c; f->ax = 1; f->s = 1;
    if (!steht(cx, cy + 1, cz)) { b = 65536 - fy - 12288; }
    /* seitlich hinaus, aber dorthin, wo der Rest des Stuecks ist: sonst rutscht es durch eine duenne Wand auf die andere Seite */
    if (r[0] > -512 && fx < b && !steht(cx - 1, cy, cz)) { b = fx; f->ax = 0; f->s = -1; } t = 65536 - fx; if (r[0] < 512 && t < b && !steht(cx + 1, cy, cz)) { b = t; f->ax = 0; f->s = 1; }
    if (r[2] > -512 && fz < b && !steht(cx, cy, cz - 1)) { b = fz; f->ax = 2; f->s = -1; } t = 65536 - fz; if (r[2] < 512 && t < b && !steht(cx, cy, cz + 1)) { b = t; f->ax = 2; f->s = 1; }
    if (cy > 0 && fy < b && !steht(cx, cy - 1, cz)) { b = fy; f->ax = 1; f->s = -1; }
    if (b == 999999) return 0;
    f->spalt = f->ax == 1 && f->s == 1 ? -(65536 - fy + RAD) : -b; f->dring = -f->spalt; f->v = punktv(k, r, f->ax); return 1;
  }
  if (drin && cy > 0 && cy <= KOE_NY && S.wem[c - KOE_LAGE] == STEHT) { h = cy * 65536; u = c - KOE_LAGE; } else h = schutt_bei(cx, cz) * 4096;
  sp = py - h - RAD;
  if (sp < 131072) v = k->v[1] + KREUZ(k->w[2], r[0], k->w[0], r[2]); else v = 0;
  if (sp < (v < 0 ? 1024 - 2 * v : 1024)) { f->spalt = sp; f->dring = -sp - v; f->v = v; f->zelle = u; f->ax = 1; f->s = 1; f++; n = 1; }
  if (!drin || cy >= S.hoch || cy < 0) return n;
  w = &S.wem[c]; if (cx > 0 && cx < KOE_NX - 1 && cz > 0 && cz < KOE_NZ - 1 && w[1] != STEHT && w[-1] != STEHT && w[KOE_NX] != STEHT && w[-KOE_NX] != STEHT) return n;
  {
    v = k->v[0] + KREUZ(k->w[1], r[2], k->w[2], r[1]);
    if (v > 0) { if (cx < KOE_NX - 1 && S.wem[c + 1] == STEHT && (sp = 65536 - (px & 65535)) < 2 * v) { f->spalt = sp; f->v = v; f->zelle = c + 1; f->ax = 0; f->s = -1; return n + 1; } }
    else if (cx > 0 && S.wem[c - 1] == STEHT && (sp = px & 65535) < -2 * v) { f->spalt = sp; f->v = v; f->zelle = c - 1; f->ax = 0; f->s = 1; return n + 1; }
    v = k->v[2] + KREUZ(k->w[0], r[1], k->w[1], r[0]);
    if (v > 0) { if (cz < KOE_NZ - 1 && S.wem[c + KOE_NX] == STEHT && (sp = 65536 - (pz & 65535)) < 2 * v) { f->spalt = sp; f->v = v; f->zelle = c + KOE_NX; f->ax = 2; f->s = -1; return n + 1; } }
    else if (cz > 0 && S.wem[c - KOE_NX] == STEHT && (sp = pz & 65535) < -2 * v) { f->spalt = sp; f->v = v; f->zelle = c - KOE_NX; f->ax = 2; f->s = 1; return n + 1; }
  }
  return n;
}
static s32 richtung(const s32 (*kw)[3], int ks, const s16 *r, int ax, s16 *u) {        /* u = K (r x e), Rueckgabe Wirkung bei Einheitsstoss, 12 Bit */
  int a1 = ax == 2 ? 0 : ax + 1, a2 = ax == 0 ? 2 : ax - 1, sch = ks - 2; s32 r1 = r[a1], r2 = r[a2], ru = 1 << (sch - 1), x, y;
  u[0] = (s16)((kw[0][a1] * r2 - kw[0][a2] * r1 + ru) >> sch); u[1] = (s16)((kw[1][a1] * r2 - kw[1][a2] * r1 + ru) >> sch); u[2] = (s16)((kw[2][a1] * r2 - kw[2][a2] * r1 + ru) >> sch);
  x = u[a1]; y = u[a2]; x = 4096 + ((x * r2 - y * r1 + 512) >> 10); return x < 4096 ? 4096 : x;
}
/* Kraft in 1/16 Blockgewicht -> Stoss je Tick auf dieses Stueck, 1/65536 Block je Tick */
static s32 kraft(const K *k, s32 f) { s32 m = k->masse; while (f > 1400000) { f >>= 1; m >>= 1; } if (m < 1) m = 1; f = f * 1428 / m; return f > 0x3fffff ? 0x3fffff : f; }
static void welt_kontakt(int ki, const Fund *f) {
  K *k = &S.k[ki]; Kontakt *c = &Z.k[Z.n]; const s16 *r = S.r[ki][f->pi]; KoePunkt *p = &k->p[f->pi]; int j, art = 1 + f->ax * 2 + (f->s > 0); s32 t;
  Z.n++; Z.anz[ki]++; c->a = (u8)ki; c->b = 255; c->pi = f->pi; c->ax = f->ax; c->s = f->s; c->zelle = (u16)f->zelle; c->r[0] = r[0]; c->r[1] = r[1]; c->r[2] = r[2]; c->qa = 4096; c->qb = 0;
  c->v0 = f->v; c->kap = 0x3fffff;
  if (c->zelle != 0xffff) { int st = S.stoff[c->zelle]; c->kap = kraft(k, ab(f->v) > SCHNELL ? WIDERSTAND * ST_STOFF[st].bruchenergie : KOE_FLAECHE * 32 * HALT[st]); }      /* ein Stueck haelt nur so viel auf, wie die getroffene Stelle aushaelt: es faehrt hinein */
  t = f->spalt > 0 ? -f->spalt : 0; if (t < -200000) t = -200000; c->ziel = f->s > 0 ? t : -t;
  if (f->spalt < -QUETSCH && f->zelle != 0xffff && !((S.tick + f->pi) & 3)) quetschen(ki, f->pi, ki, -1);
  if (f->spalt < -1024 && !(FUSS(ki) && f->ax == 1 && f->s > 0)) { t = (-1024 - f->spalt) >> 2; if (t > 6144) t = 6144; if (f->zelle == 0xffff && t > 3072) t = 3072; if (k->n > KOE_KLOTZ && t > 2 * KOE_HEBT) t = 2 * KOE_HEBT; if (t > ab(Z.schub[ki][f->ax])) Z.schub[ki][f->ax] = f->s > 0 ? t : -t; }
  if (p->art != art) { p->pn = p->p1 = p->p2 = 0; p->art = (u8)art; } p->pause = 0;
  for (j = 0; j < 3; j++) { int ax = f->ax + j; if (ax > 2) ax -= 3; { Richt *d = &c->d[j]; s32 P = j ? j == 1 ? p->p1 : p->p2 : p->pn; d->ki = (1 << 24) / richtung((const s32 (*)[3])S.kw[ki], k->ks, r, ax, d->u); d->p = P;
      if (P) { k->v[ax] += P; k->w[0] += MALR(d->u[0], P, 512, 10); k->w[1] += MALR(d->u[1], P, 512, 10); k->w[2] += MALR(d->u[2], P, 512, 10); } } }   /* Anfang mit den Stoessen des letzten Ticks */
}
/* Ein kippendes Stueck dreht um seine letzten Fuesse. Sie tragen nur, was der Stoff aushaelt: darueber sinken sie ein und werden zerdrueckt,
   dann traegt der Block darueber. So dreht sich das Haus und sackt dabei zugleich, statt auf der Stelle zu fallen. */
static s32 grund(int x, int y, int z) { int h = schutt_bei(x, z) * 4096, i = y; if ((u32)x < KOE_NX && (u32)z < KOE_NZ) { if (i >= KOE_NY) i = KOE_NY - 1; for (; i >= 0 && i > y - 2; i--) if (S.wem[KOE_IDX(x, i, z)] == STEHT) { i = (i + 1) * 65536; return i > h ? i : h; } } return h; }
static int bricht(int ki);
static void gelenk(int ki) {
  const K *k = &S.k[ki]; int g = Z.gelenk[ki] - 1, i, j, n = 0, da = 0; s32 traegt = 0; u16 *q = S.gel[g].z; s32 rand = (ab(k->R[1][0]) + ab(k->R[1][1]) + ab(k->R[1][2])) * 2;      /* halbe Hoehe eines gedrehten Blocks, 1/65536 */
  for (i = 0; i < S.gel[g].n; i++) { int c = q[i], y = c / KOE_LAGE, r = c - y * KOE_LAGE, z = r / KOE_NX, x = r - z * KOE_NX; s16 l[3], w[3]; s32 u, h;
    for (j = 0; j < 4 && S.wem[c] != ki + 2; j++) { c += KOE_LAGE; if (++y >= KOE_NY) break; } if (j == 4 || y >= KOE_NY) continue;      /* zerdrueckt oder abgebrochen: jetzt traegt der Block darueber */
    q[n++] = (u16)c; l[0] = (s16)(x * 1024 + 512 - k->cm[0]); l[1] = (s16)(y * 1024 + 512 - k->cm[1]); l[2] = (s16)(z * 1024 + 512 - k->cm[2]); punkt_drehen(k, l, w);
    u = k->pos[1] + w[1] * 64 - rand; h = grund((k->pos[0] + w[0] * 64) >> 16, (u + 24000) >> 16, (k->pos[2] + w[2] * 64) >> 16); u -= h;
    if (u > 6000) continue; da++; j = HALT[S.stoff[c]]; traegt += j;
    if (u < -KOE_SINKT + 1500 && Z.nab < 4) { Z.ab[Z.nab].k = (u8)ki; Z.ab[Z.nab++].zelle = (u16)c; } }
  S.gel[g].n = (u8)n; if (da) S.gel[g].luft = 0; else S.gel[g].luft++;
  if (S.gel[g].luft > 20) S.gel[g].n = 0;
  if (S.gel[g].auf) S.gel[g].auf++; else if (S.gel[g].mahlt) S.gel[g].auf = 1;
  if (++S.gel[g].alt > KOE_KIPPZEIT || (KOE_FUSSLOS && !S.gel[g].n && (Z.anz[ki] || k->gestuetzt) && k->R[1][1] < KOE_VORN) || (k->R[1][1] < 13400 && !S.gel[g].mahlt) || S.gel[g].auf > KOE_NACH + (bricht(ki) ? 20 : 0) || (S.gel[g].auf > 2 && ((k->w[0] >> 6) * k->kz - (k->w[2] >> 6) * k->kx) < 127 * 8)) { S.gel[g].an = 0; S.gel[g].n = 0; Z.gelenk[ki] = 0; if (k->R[1][1] < 16080 && k->riss < KOE_BRICHT) S.k[ki].riss = KOE_BRICHT; return; }      /* 35 Grad: umgeschlagen, ab jetzt bricht es wie jedes andere */
  S.gel[g].mahlt = 0; if (!S.gel[g].n || !Z.anz[ki]) return; for (j = 0, i = 0; i < Z.anz[ki]; i++) { const Kontakt *c = &Z.k[Z.erst[ki] + i]; j += c->ax == 1 && c->s > 0; }
  if (KOE_SCHLEIFT && j && !da) {               /* die Fuesse haben abgehoben, das Haus schlaegt vorn auf: die Vorderkante gibt nach und wird zermalmt */
    for (i = 0; i < Z.anz[ki]; i++) { Kontakt *c = &Z.k[Z.erst[ki] + i]; if (c->ax != 1 || c->s < 0) continue; { s32 t = c->zelle == 0xffff ? -(k->pos[1] + c->r[1] * 64) : 0; t = klemme(t, 0, KOE_TIEF) >> 8; c->kap = KOE_G * KOE_SCHLEIFT / 16 / j + KOE_G * KOE_STAUCH / 16 * (t * t / (KOE_TIEF >> 8)) / (KOE_TIEF >> 8) / j; } }
    { int hy = k->hi[1] < k->lo[1] + 3 ? k->hi[1] : k->lo[1] + 3; s32 m = -(k->pos[1] >> 6) - KOE_MAHL;      /* Bloecke, deren Mitte unter dem Boden liegt */
      for (int y = k->lo[1]; y <= hy; y++) for (int z = k->lo[2]; z <= k->hi[2]; z++) { s32 h = k->R[1][1] * (y * 1024 + 512 - k->cm[1]) + k->R[1][2] * (z * 1024 + 512 - k->cm[2]); int c = KOE_IDX(k->lo[0], y, z);
        for (int x = k->lo[0]; x <= k->hi[0]; x++, c++) if (S.wem[c] == ki + 2 && Z.nab < NAB && (h + k->R[1][0] * (x * 1024 + 512 - k->cm[0])) >> 14 < m) { Z.ab[Z.nab].k = (u8)ki; Z.ab[Z.nab++].zelle = (u16)c; S.gel[g].mahlt = 1; } } }
    return; }
  if (j) { s32 p = kraft(k, traegt * KOE_ZAPFEN) / j; for (i = 0; i < Z.anz[ki]; i++) { Kontakt *c = &Z.k[Z.erst[ki] + i]; if (c->ax == 1 && c->s > 0) c->kap = p; } }
  if (k->kx | k->kz) for (i = 0; i < Z.anz[ki]; i++) { Kontakt *c = &Z.k[Z.erst[ki] + i]; s32 v = c->r[0] * k->kx + c->r[2] * k->kz; if (c->ax != 1 || c->s < 0 || v < 1024L * 127) continue;      /* vor dem Schwerpunkt */
    if (k->R[1][1] < KOE_VORN) { if (S.gel[g].alt < KOE_KIPPZEIT - KOE_NACH) S.gel[g].alt = KOE_KIPPZEIT - KOE_NACH; continue; }      /* aufgeschlagen: gleich zerbricht es an seinen Fugen wie jedes andere */
    { s32 p = kraft(k, 2 * 32 * HALT[k->stoff]); if (p < c->kap) c->kap = p; if (!((S.tick + (u32)i) & 1)) quetschen(ki, c->pi, ki, -1); } }      /* Reste vor dem Schwerpunkt tragen nur sich selbst: sie werden zermalmt, sonst bliebe das Haus schief darauf stehen */
}
static void welt_kontakte(int ki) {
  K *k = &S.k[ki]; static Fund f[KOE_PUNKTE + 2]; Fund q[2]; u8 best[5]; s32 hoch; int i, j, n = 0, m, nq = 0, grenze = KOE_KONTAKTE - Z.n - 3 * --Z.offen, voll; const s16 (*r)[3] = (const s16 (*)[3])S.r[ki]; s32 decke = (S.hoch * 16 > S.schutt_max ? S.hoch * 16 : S.schutt_max) * 4096 + 140000 - k->pos[1];
  if (grenze > KJE) grenze = KJE; voll = grenze > KUNT ? KUNT : grenze; Z.erst[ki] = (u8)Z.n; Z.anz[ki] = 0;
  decke >>= 6; hoch = 2 * k->tempo + 2 * KOE_G + 8192;
  for (i = 0; i < k->np; i++) { KoePunkt *p = &k->p[i]; if (p->art == 255 || (!KOE_GROSS && (k->tempo < 4000 || Z.knapp || (k->np > 12 && r[i][1] > 0)) && !p->art && ((i + S.tick) & 1))) continue;      /* obere Punkte und die langsamer Stuecke nur jeden zweiten Tick */
    m = 0; if (r[i][1] <= decke) { int x = (k->pos[0] + r[i][0] * 64) >> 16, z = (k->pos[2] + r[i][2] * 64) >> 16; s32 y = k->pos[1] + r[i][1] * 64 - hoch;      /* hoch ueber allem, was hier und nebenan steht oder liegt: keine Probe */
      if (y < schutt_bei(x, z) * 4096 || ((u32)x < KOE_NX && (u32)z < KOE_NZ && y < S.rings[x + KOE_NX * z] * 65536)) { Z.punkte++; Z.voll[ki]++; m = pruefe_punkt(k, r[i], &f[n]); } }
    if (!m) { p->art = 0; if (i >= k->nfest && ++p->pause > 8) p->art = 255; continue; }
    f[n].pi = f[n + 1].pi = (u8)i; if (m == 2) { m = nq < 2 ? nq++ : f[n + 1].spalt < q[0].spalt ? 0 : -1; if (m >= 0) q[m] = f[n + 1]; }
    if (f[n].ax == 1 && f[n].s > 0) n++; else { m = nq < 2 ? nq++ : f[n].spalt < q[0].spalt ? 0 : -1; if (m >= 0) q[m] = f[n]; } }
  if (n > 4 || n > grenze) {                   /* vier aeusserste und der dringendste genuegen; dringend = Tiefe nach diesem Tick ohne Stoss */
    s32 w0 = -999999, w1 = w0, w2 = w0, w3 = w0, w4 = w0; for (i = 0; i < 5; i++) best[i] = 0;
    for (i = 0; i < n; i++) { const s16 *rr = r[f[i].pi]; s32 a = rr[0], b = rr[2], t = f[i].dring, d = klemme(t, -65536, 16384) >> 3; if (d - a - b > w0) { w0 = d - a - b; best[0] = (u8)i; } if (d + a - b > w1) { w1 = d + a - b; best[1] = (u8)i; } if (d + b - a > w2) { w2 = d + b - a; best[2] = (u8)i; } if (d + a + b > w3) { w3 = d + a + b; best[3] = (u8)i; } if (t > w4) { w4 = t; best[4] = (u8)i; } }
    j = best[0]; best[0] = best[4]; best[4] = (u8)j;    /* der tiefste zuerst */
    m = 0; for (i = 0; i < 5; i++) { for (j = 0; j < i; j++) if (best[j] == best[i]) break; if (j < i) continue; if (m >= voll) break; welt_kontakt(ki, &f[best[i]]); m++; }
  } else for (i = 0; i < n; i++) welt_kontakt(ki, &f[i]);
  for (i = 0; i < nq && Z.anz[ki] < grenze; i++) welt_kontakt(ki, &q[i]);
}
static int in_anderem(int ki, const s16 *r) {   /* steckt der Punkt in einem anderen Koerper? */
  const K *k = &S.k[ki]; s32 p[3], d[3]; int i, j, c[3]; for (i = 0; i < 3; i++) p[i] = k->pos[i] + r[i] * 64;
  for (i = 0; i < KOE_KOERPER; i++) { const K *b = &S.k[i]; if (i == ki || (b->zustand != KOE_WACHT && b->zustand != KOE_RUHT)) continue;
    if (p[1] < b->unten[1] || p[1] > b->oben[1] || p[0] < b->unten[0] || p[0] > b->oben[0] || p[2] < b->unten[2] || p[2] > b->oben[2]) continue;
    for (j = 0; j < 3; j++) d[j] = (p[j] - b->pos[j]) >> 6;
    for (j = 0; j < 3; j++) { c[j] = (((b->R[0][j] * d[0] + b->R[1][j] * d[1] + b->R[2][j] * d[2] + 8192) >> 14) + b->cm[j]) >> 10; if (c[j] < b->lo[j] || c[j] > b->hi[j]) break; }
    if (j == 3 && S.wem[KOE_IDX(c[0], c[1], c[2])] == i + 2) return 1; }
  return 0;
}
static void punkt_dazu(int ki, const s16 *l, const s16 *r, int muss) {   /* neuer wechselnder Punkt. Je Himmelsrichtung ein Platz: der aeusserste bleibt */
  K *k = &S.k[ki]; int i, b; KoePunkt *p;
  for (i = 0; i < k->np; i++) if (k->p[i].art != 255 && ab(k->p[i].l[0] - l[0]) < 200 && ab(k->p[i].l[1] - l[1]) < 200 && ab(k->p[i].l[2] - l[2]) < 200) return;
  b = k->nfest + ((r[0] > 0) | (r[2] > 0) << 1 | (KOE_WECHSEL > 4 && ab(r[0]) > ab(r[2])) << 2); p = &k->p[b];
  if (p->art != 255 && !p->pause && !muss && ab(S.r[ki][b][0]) + ab(S.r[ki][b][2]) >= ab(r[0]) + ab(r[2])) return;
  for (i = 0; i < 3; i++) { p->l[i] = l[i]; S.r[ki][b][i] = r[i]; } p->art = 0; p->pause = 0; p->pn = p->p1 = p->p2 = 0;
  for (i = 0; i < 3; i++) { if (r[i] < S.box[ki][i]) S.box[ki][i] = r[i]; if (r[i] > S.box[ki][i + 3]) S.box[ki][i + 3] = r[i]; }
}
/* Dicht ueber dem Boden die wirklich tiefste Ecke suchen; bei grossen Stuecken nur, wenn etwas tiefer als 0,11 Block steckt */
static void tiefster(int ki, int gross) {
  K *k = &S.k[ki]; int x0 = k->lo[0], n = k->hi[0] - x0 + 1, y, z, c, i, z0 = -1; s32 a = k->R[1][0], b = k->R[1][1], d = k->R[1][2], best = 0x7fffffff, h, m = a < 0 ? a * (n - 1) : 0; s16 l[3], r[3];
  if (gross) best = (-7200 - k->pos[1]) / 4 + ((a * k->cm[0] + b * k->cm[1] + d * k->cm[2]) >> 10) - a * x0 - (a < 0 ? a : 0) - (b < 0 ? b : 0) - (d < 0 ? d : 0);
  for (y = k->lo[1]; y <= k->hi[1]; y++) { h = b * y + d * k->lo[2]; c = KOE_IDX(x0, y, k->lo[2]);
    for (z = k->lo[2]; z <= k->hi[2]; z++, h += d, c += KOE_NX) if (h + m < best) { s32 q = h; for (i = 0; i < n; i++, q += a) if (q < best && S.wem[c + i] == ki + 2) { best = q; z0 = c + i; } } }
  if (z0 < 0) return; ecke(k, z0, (a < 0) | (b < 0) << 1 | (d < 0) << 2, l); punkt_drehen(k, l, r); punkt_dazu(ki, l, r, 1);
}
/* Reihum weitere Bloecke der Oberflaeche pruefen: findet Pfeiler unter der Mitte einer Platte */
static void umlauf(int ki, int n) {
  K *k = &S.k[ki]; int w0 = k->hi[0] - k->lo[0] + 1, w1 = k->hi[1] - k->lo[1] + 1, w2 = k->hi[2] - k->lo[2] + 1, voll = w0 * w1 * w2, okt = (k->R[1][0] < 0) | (k->R[1][1] < 0) << 1 | (k->R[1][2] < 0) << 2, v = 0, un;
  { s32 a = ab(k->R[1][0]), b = ab(k->R[1][1]), c = ab(k->R[1][2]); un = b >= a && b >= c ? (okt & 2 ? KOE_LAGE : -KOE_LAGE) : a >= c ? (okt & 1 ? 1 : -1) : okt & 4 ? KOE_NX : -KOE_NX; }     /* Nachbar auf der Unterseite */
  for (; n > 0; n--) {
    int t = k->lauf, y = t / (w0 * w2), z, x, c; s16 l[3], r[3]; Fund f[2]; if (++v > 60) break;
    t -= y * w0 * w2; z = t / w0; x = t - z * w0 + k->lo[0]; y += k->lo[1]; z += k->lo[2]; k->lauf = (u16)(k->lauf + 7 >= voll ? (k->lauf + 7) % 7 : k->lauf + 7); c = KOE_IDX(x, y, z);
    if (S.wem[c] != ki + 2) { n++; continue; }
    { int q = c + un; if (q >= 0 && q < KOE_ZELLEN && S.wem[q] == ki + 2 && !((un == 1 && x == KOE_NX - 1) || (un == -1 && x == 0))) continue; }
    ecke(k, c, okt, l); punkt_drehen(k, l, r); if (!pruefe_punkt(k, r, f) && !in_anderem(ki, r)) continue;
    punkt_dazu(ki, l, r, 0);
  }
}
/* Punkte von a im Inneren von b? Normale = Weltachse, die der naechsten freien Seite von b am naechsten liegt.
   Rasterstuecke liegen oft genau uebereinander. Dann ist die naechste Seite eines Eckpunkts die falsche (seitlich statt oben).
   Deshalb zaehlt jede Seite so viel weiter, wie a in diese Richtung noch in b steckt (halbe Tiefe der Huellen, hoechstens 1 Block). */
static void anteile(const K *a, const K *b, int wa, int wb, int *qa, int *qb) {      /* wie viel vom Stoss jeder bekommt */
  if (!wa) { *qa = 0; *qb = 4096; } else if (!wb) { *qa = 4096; *qb = 0; } else if (a->masse <= b->masse) { *qa = 4096; *qb = a->masse * 4096 / b->masse; } else { *qa = b->masse * 4096 / a->masse; *qb = 4096; }
}
static int paar(int ai, int bi, u32 maske) {     /* Rueckgabe: Zahl der Kontakte */
  K *a = &S.k[ai], *b = &S.k[bi]; int i, j, n = 0, wb = bi + 2, qa, qb; const s16 *r = S.r[ai][0];
  s32 vl[3] = {a->v[0] - b->v[0], a->v[1] - b->v[1], a->v[2] - b->v[2]}, dv[3] = {vl[0], vl[1], vl[2]}; const s32 g0 = a->pos[0] + dv[0], g1 = a->pos[1] + dv[1], g2 = a->pos[2] + dv[2];
  s32 u0 = (b->unten[0] - g0) >> 6, o0 = (b->oben[0] - g0) >> 6, u1 = (b->unten[1] - g1) >> 6, o1 = (b->oben[1] - g1) >> 6, u2 = (b->unten[2] - g2) >> 6, o2 = (b->oben[2] - g2) >> 6;      /* wo der Punkt nach diesem Tick waere */
  const u32 w0 = (u32)(o0 - u0), w1 = (u32)(o1 - u1), w2 = (u32)(o2 - u2);
  s32 auf[3][2]; int a0_ = -1; s8 wx[3], wz[3];
  anteile(a, b, DRAN(ai), DRAN(bi), &qa, &qb);
  Z.tests++; Z.pt[ai]++; Z.pt[bi]++;
  for (i = 0; i < a->np && n < 4; i++, r += 3, maske >>= 1) {
    s32 p0, p1, p2, d0, d1, d2, l[3], tief, best, vn, ziel; int fest, c[3], ze, la = 0, ls = 0, ax, s; Kontakt *q;
    if (!(maske & 1)) { if (!maske) return n; continue; }
    if ((u32)((p1 = r[1]) - u1) > w1 || (u32)((p0 = r[0]) - u0) > w0 || (u32)((p2 = r[2]) - u2) > w2 || a->p[i].art == 255) continue;
    if (Z.np >= KOE_PAARE) return n;
    if (a0_ < 0) {                              /* erst jetzt noetig: Bewegung gegeneinander, duennste Achse von b, Aufschlag je Seite */
      s32 e[3], best = 65536; int nax = -1, ns = 0; for (j = 0; j < 3; j++) { e[j] = (a->pos[j] - b->pos[j]) >> 9; }
      for (j = 0; j < 3; j++) { s32 R0 = b->R[0][j], R1 = b->R[1][j], R2 = b->R[2][j], q0 = ab(R0), q1 = ab(R1), q2 = ab(R2), m = R0 * e[0] + R1 * e[1] + R2 * e[2], h[2];
        if (q1 >= q0 && q1 >= q2) { wx[j] = 1; wz[j] = R1 > 0 ? 1 : -1; } else if (q0 >= q2) { wx[j] = 0; wz[j] = R0 > 0 ? 1 : -1; } else { wx[j] = 2; wz[j] = R2 > 0 ? 1 : -1; }      /* so liegt diese Achse in der Welt */
        h[0] = a->oben[wx[j]] - b->unten[wx[j]] - 16384; h[1] = b->oben[wx[j]] - a->unten[wx[j]] - 16384;      /* so weit muesste a nach -, + hinaus; ohne die Raender der Huellen */
        for (int q = 0; q < 2; q++) { if (h[q] < best) { best = h[q]; nax = wx[j]; ns = q ? 1 : -1; } auf[j][q == (wz[j] > 0)] = klemme(h[q] >> 7, 0, 1024); }
        auf[j][0] += m > 0 ? 512 : 0; auf[j][1] += m < 0 ? 512 : 0; }                       /* nicht noch tiefer durch b druecken */
      if (nax >= 0) dv[nax] -= ns * RAD;                                               /* Punkte sind Kugeln: auf dieser Seite schon beim Beruehren melden */
      a0_ = b->hi[0] - b->lo[0] < b->hi[1] - b->lo[1] ? 0 : 1; if (b->hi[2] - b->lo[2] < b->hi[a0_] - b->lo[a0_]) a0_ = 2; }
    Z.tests += 1 << 8; p0 = a->pos[0] + p0 * 64; p1 = a->pos[1] + p1 * 64; p2 = a->pos[2] + p2 * 64;
    d0 = (p0 - b->pos[0] + dv[0]) >> 6; d1 = (p1 - b->pos[1] + dv[1]) >> 6; d2 = (p2 - b->pos[2] + dv[2]) >> 6;
    for (j = 3, la = a0_; j; j--, la = la == 2 ? 0 : la + 1) { const s16 *R = &b->R[0][la]; l[la] = ((R[0] * d0 + R[3] * d1 + R[6] * d2 + 8192) >> 14) + b->cm[la]; c[la] = l[la] >> 10; if (c[la] < b->lo[la] || c[la] > b->hi[la]) break; }
    if (j) continue;
    ze = KOE_IDX(c[0], c[1], c[2]); if (S.wem[ze] != wb) continue;
    best = 99999;                              
    for (j = 0; j < 3; j++) { s32 f = l[j] & 1023, u = f + auf[j][0], o = 1024 - f + auf[j][1]; int sch = j == 0 ? 1 : j == 1 ? KOE_LAGE : KOE_NX;
      if (u < best && (c[j] == b->lo[j] || S.wem[ze - sch] != wb)) { best = u; la = j; ls = -1; } if (o < best && (c[j] == b->hi[j] || S.wem[ze + sch] != wb)) { best = o; la = j; ls = 1; } }
    if (!ls) continue; best = l[la] & 1023; if (ls > 0) best = 1024 - best;
    ax = wx[la]; s = wz[la] * ls;
    tief = best * 64; q = &Z.k[KOE_KONTAKTE + Z.np];
    q->rb[0] = (s16)klemme((p0 - b->pos[0]) >> 6, -32000, 32000); q->rb[1] = (s16)klemme((p1 - b->pos[1]) >> 6, -32000, 32000); q->rb[2] = (s16)klemme((p2 - b->pos[2]) >> 6, -32000, 32000);
    vn = punktv(a, r, ax) - punktv(b, q->rb, ax); if (s < 0) vn = -vn;
    if (vn < -3000) { if (b->zustand == KOE_RUHT && a->ruhe < 3 && (ab(vn) >> 6) * (a->masse >> 2) > (b->masse >> 2) * 80) wecken(bi); else if (a->zustand == KOE_RUHT && b->ruhe < 3 && (ab(vn) >> 6) * (b->masse >> 2) > (a->masse >> 2) * 80) wecken(ai);
      anteile(a, b, DRAN(ai), DRAN(bi), &qa, &qb); }      /* wer selbst schon fast ruht, weckt niemanden; der Geweckte bekommt seinen Teil noch in diesem Tick */
    fest = ax != 1 ? 0 : s > 0 ? qa && (!qb || b->gestuetzt) : qb && (!qa || a->gestuetzt) ? 2 : 0;      /* 1: b traegt a, 2: a traegt b */
    ziel = (tief + s * dv[ax]);      /* Tiefe jetzt, ohne die Bewegung dieses Ticks */ if (ziel > 1500) { s32 e = (ziel - 1500) >> 3, ea, eb; if (e > 3072) e = 3072; ea = fest == 1 ? e : fest == 2 ? 0 : e * qa >> 12; eb = fest == 2 ? e : fest == 1 ? 0 : e * qb >> 12; if (ea > ab(Z.schub[ai][ax])) Z.schub[ai][ax] = s * ea; if (eb > ab(Z.schub[bi][ax])) Z.schub[bi][ax] = -s * eb; }
    if (tief > QUETSCH && (vn < -6000 || !((S.tick + (u32)i) & 3))) quetschen(ai, i, bi, ze);
    if (ziel > 0) ziel = 0;
    { int ga = qa, gb = qb; if (ax == 1) { if (s > 0) { if (qb == 4096 && Z.anz[bi] && qa < 2048) ga = 2048; } else if (qa == 4096 && qb && Z.anz[ai] && qb < 2048) gb = 2048; }   /* unten liegt ein leichtes Stueck fest auf: es zaehlt mehr als seine Masse */
    q->a = (u8)ai; q->b = (u8)bi; q->pi = (u8)i; q->ax = (u8)ax; q->s = (s8)s; q->zelle = 0xffff; q->r[0] = r[0]; q->r[1] = r[1]; q->r[2] = r[2]; q->qa = (s16)ga; q->qb = (s16)gb; q->ziel = s > 0 ? ziel : -ziel; q->v0 = s > 0 ? vn : -vn;
    q->last = 0; q->kf = 0; for (j = 0; j < 3; j++) { int x = ax + j; s32 g = 0, h; if (x > 2) x -= 3; if (ga) { h = richtung((const s32 (*)[3])S.kw[ai], a->ks, r, x, q->d[j].u); if (!j && fest == 1) q->kf = (1 << 24) / h; g = h * (ga >> 2); } if (gb) { h = richtung((const s32 (*)[3])S.kw[bi], b->ks, q->rb, x, q->d[j].ub); if (!j && fest == 2) q->kf = (1 << 24) / h; g += h * (gb >> 2); } q->d[j].ki = (1 << 24) / ((g + 512) >> 10); q->d[j].p = 0; } }
    a->p[i].pause = 0; Z.np++; n++; Z.paare[ai]++; Z.paare[bi]++;
  }
  return n;
}
static u32 gemerkt(int a, int b) { for (int i = 0; i < S.npc; i++) if (S.pc[i].a == a && S.pc[i].b == b) return S.pc[i].maske; return 0; }
static void halt_weg(int i) { int q = S.pc[i].oben & 1 ? S.pc[i].a : S.pc[i].oben & 2 ? S.pc[i].b : -1; if (q >= 0) { if (S.k[q].zustand == KOE_RUHT) wecken(q); } else { if (S.k[S.pc[i].a].zustand == KOE_RUHT) wecken(S.pc[i].a); if (S.k[S.pc[i].b].zustand == KOE_RUHT) wecken(S.pc[i].b); } }      /* der Kontakt, auf dem es liegt oder an dem es lehnt, ist weg */
static void merken(int a, int b, u32 m, int oben) {
  int i; for (i = 0; i < S.npc; i++) if (S.pc[i].a == a && S.pc[i].b == b) { if ((S.pc[i].oben & ~oben) || (!m && S.pc[i].maske)) halt_weg(i); S.pc[i].maske = m; S.pc[i].oben = (u8)oben; return; }
  if (m && i < KOE_PAARE * 2) { S.pc[i].a = (u8)a; S.pc[i].b = (u8)b; S.pc[i].maske = m; S.pc[i].oben = (u8)oben; S.npc++; }
}
static void vergessen(void) {                    /* Paare ohne Kontakt oder auseinander: streichen. Was nur gerade nicht dran war, bleibt */
  int i, n = 0; for (i = 0; i < S.npc; i++) { const K *a = &S.k[S.pc[i].a], *b = &S.k[S.pc[i].b]; if (!S.pc[i].maske || a->zustand < KOE_WACHT || a->zustand > KOE_RUHT || b->zustand < KOE_WACHT || b->zustand > KOE_RUHT) continue;
    if (a->unten[0] > b->oben[0] || b->unten[0] > a->oben[0] || a->unten[1] > b->oben[1] || b->unten[1] > a->oben[1] || a->unten[2] > b->oben[2] || b->unten[2] > a->oben[2]) { halt_weg(i); continue; } S.pc[n++] = S.pc[i]; }
  S.npc = (u8)n;
}
static s32 bisher(void) { return T_FEST + Z.punkte * T_PUNKT + Z.wach * (T_KOERPER + 20 * T_DREHEN) + Z.n * 2200 + Z.np * 2 * T_PAAR + (Z.tests & 255) * 1600 + (Z.tests >> 8) * 700 + (s32)S.z.brocken * T_BROCKEN; }   /* geschaetzte Takte dieses Ticks bis hier */
static int paar_merken(int a, int b, u32 m) {
  int i, n = Z.np, k, oben = 0; u32 neu = 0; if (n >= KOE_PAARE) return 0; k = paar(a, b, m); for (i = n; i < Z.np; i++) { const Kontakt *c = &Z.k[KOE_KONTAKTE + i]; neu |= 1u << c->pi; if (c->ax == 1) oben |= c->s > 0 ? 1 : 2; } merken(a, b, neu, oben); return k;
}
static void nachsehen(void) {                    /* Ein Stueck darf auf einem langsam bewegten einschlafen. Rueckt dieses weiter, muss es neu Halt suchen. Zittern auf der Stelle zaehlt nicht. */
  int i, j; u8 weit[KOE_KOERPER]; for (i = 0; i < KOE_KOERPER; i++) { K *k = &S.k[i]; s32 p = 0, d = 0; weit[i] = 0; if (!DRAN(i)) continue;
    for (j = 0; j < 3; j++) { p += ab((s16)(k->pos[j] >> 8) - k->bei[j]); d += ab(k->R[1][j] - k->bei[j + 3]); }
    if (p + ((d >> 4) * k->radius >> 10) > (k->lager > 90 ? 77 : 26)) { weit[i] = 1; for (j = 0; j < 3; j++) { k->bei[j] = (s16)(k->pos[j] >> 8); k->bei[j + 3] = k->R[1][j]; } if (S.npc >= KOE_PAARE * 2) { u8 g = k->gestuetzt, r = k->ruhe; wecken_um(k->unten, k->oben); k->gestuetzt = g; k->ruhe = r; } } }      /* 0,1 Block, nach 3 s Knarren 0,3; ist das Gedaechtnis voll, lieber alle ringsum wecken */
  for (i = 0; i < S.npc; i++) { int o = S.pc[i].oben, a = S.pc[i].a, b = S.pc[i].b; if (o & 1 && weit[b] && S.k[a].zustand == KOE_RUHT) wecken(a); if (o & 2 && weit[a] && S.k[b].zustand == KOE_RUHT) wecken(b); }
}
static void paare_finden(void) {               /* jedes Paar wird jeden zweiten Tick ganz geprueft, langsame jeden vierten, dazwischen nur die Punkte mit Kontakt */
  int x, y; vergessen(); Z.nli = 0; for (x = 0; x < KOE_KOERPER; x++) if (S.k[x].zustand >= KOE_BAUT && S.k[x].zustand <= KOE_RUHT) Z.li[Z.nli++] = (u8)x;
  for (x = 0; x < Z.nli; x++) { const K *a = &S.k[Z.li[x]]; s32 *h = Z.h[x]; for (y = 0; y < 3; y++) { s32 v = DRAN(Z.li[x]) ? a->v[y] : 0; h[y] = a->unten[y] + (v < 0 ? v : 0); h[y + 3] = a->oben[y] + (v > 0 ? v : 0); } }      /* Huelle samt Weg dieses Ticks */
  for (x = 1; x < Z.nli; x++) { int i = Z.li[x], wa; K *a = &S.k[i]; const s32 *p = Z.h[x]; s32 u0 = p[0], u1 = p[1], u2 = p[2], o0 = p[3], o1 = p[4], o2 = p[5]; wa = DRAN(i);
    for (y = 0; y < x; y++) { int j = Z.li[y]; K *b = &S.k[j]; u32 m1, m2; const s32 *q = Z.h[y];
      if (u0 > q[3] || q[0] > o0 || u2 > q[5] || q[2] > o2 || u1 > q[4] || q[1] > o1) continue;
      if (!(wa || DRAN(j))) continue;
      if ((KOE_GROSS || a->tempo + b->tempo > 12000 || !((i + j + (int)S.tick) & (a->tempo + b->tempo < 5000 ? 3 : 1))) && bisher() < (a->tempo + b->tempo < 5000 ? KOE_TAKTE / 8 * KOE_PAARZEIT : KOE_TAKTE)) { m1 = m2 = 0xffffffffu; if (!KOE_GROSS && (S.tick >> 1 & 1)) { if (a->n <= b->n) m2 = gemerkt(j, i); else m1 = gemerkt(i, j); } } else {      /* PS1: die Punkte des groesseren nur jedes zweite Mal */
        m1 = gemerkt(i, j); m2 = gemerkt(j, i); if (!(m1 | m2)) continue; }
      if (a->n <= b->n) { if ((!m1 || paar_merken(i, j, m1) < 3) && m2) paar_merken(j, i, m2); } else if ((!m2 || paar_merken(j, i, m2) < 3) && m1) paar_merken(i, j, m1); } }      /* erst die Punkte des kleineren; drei Kontakte genuegen */
}

/* ---- Loeser: Stoesse der Reihe nach, Summe je Kontakt bleibt drueckend ------------------------- */
#define LOES(A, A1, A2, D, UNT, OB, ZIEL) { Richt *d = &c->d[D]; s32 vn = v##A + KREUZ(w##A1, c->r[A2], w##A2, c->r[A1]), P = MALR((ZIEL) - vn, d->ki, 2048, 12), al = d->p; \
    P += al; if (P < (UNT)) P = (UNT); if (P > (OB)) P = (OB); d->p = P; P -= al; if (P) { v##A += P; w0 += MALR(d->u[0], P, 512, 10); w1 += MALR(d->u[1], P, 512, 10); w2 += MALR(d->u[2], P, 512, 10); } }
#define KOPF(A, A1, A2) if (c->s > 0) LOES(A, A1, A2, 0, 0, c->kap, c->ziel) else LOES(A, A1, A2, 0, -c->kap, 0, c->ziel) g = ab(c->d[0].p) * mu >> 3;
static void loese_welt(int ki, int runden) {
  K *k = &S.k[ki]; int n = Z.anz[ki], i; s32 v0 = k->v[0], v1 = k->v[1], v2 = k->v[2], w0 = k->w[0], w1 = k->w[1], w2 = k->w[2], g, mu = k->rutsch ? 0 : KOE_REIBUNG;
  for (; runden > 0; runden--) { Kontakt *c = &Z.k[Z.erst[ki] + n - 1];         /* der tiefste kommt zuletzt und stimmt dann genau */
    for (i = n; i > 0; i--, c--) {
      if (runden > 2) { if (c->ax == 1) { KOPF(1, 2, 0) } else if (c->ax == 0) { KOPF(0, 1, 2) } else { KOPF(2, 0, 1) } }
      else if (c->ax == 1) { KOPF(1, 2, 0) LOES(2, 0, 1, 1, -g, g, 0) LOES(0, 1, 2, 2, -g, g, 0) }
      else if (c->ax == 0) { KOPF(0, 1, 2) LOES(1, 2, 0, 1, -g, g, 0) LOES(2, 0, 1, 2, -g, g, 0) }
      else { KOPF(2, 0, 1) LOES(0, 1, 2, 1, -g, g, 0) LOES(1, 2, 0, 2, -g, g, 0) } }
    { s32 m = 2 * k->wmax; w0 = klemme(w0, -m, m); w1 = klemme(w1, -m, m); w2 = klemme(w2, -m, m); } }
  k->v[0] = v0; k->v[1] = v1; k->v[2] = v2; k->w[0] = w0; k->w[1] = w1; k->w[2] = w2;
}
static void stoss(Kontakt *c, int j, s32 P) {
  int ax = c->ax + j, i; Richt *d = &c->d[j]; K *a = &S.k[c->a]; if (ax > 2) ax -= 3;
  if (c->qa) { s32 q = c->qa == 4096 ? P : MALR(P, c->qa, 2048, 12); a->v[ax] += q; for (i = 0; i < 3; i++) a->w[i] += MALR(d->u[i], q, 512, 10); }
  if (c->qb) { K *b = &S.k[c->b]; s32 q = c->qb == 4096 ? P : MALR(P, c->qb, 2048, 12); b->v[ax] -= q; for (i = 0; i < 3; i++) b->w[i] -= MALR(d->ub[i], q, 512, 10); }
}
static void loese_paare(int zweiter) {         /* zweiter: was loese_stapel gleich ganz aufhaelt, nicht noch einmal */
  for (int n = 0; n < Z.np; n++) { Kontakt *c = &Z.k[KOE_KONTAKTE + n]; if (zweiter && c->kf) continue; K *a = &S.k[c->a], *b = &S.k[c->b]; s32 g = 0;
    for (int j = 0; j < 3; j++) { int ax = c->ax + j; Richt *d = &c->d[j]; s32 vn, P, al = d->p, lo, hi; if (ax > 2) ax -= 3;
      vn = punktv(a, c->r, ax) - punktv(b, c->rb, ax);
      P = MALR((j ? 0 : c->ziel) - vn, d->ki, 2048, 12); if (j) { lo = -g; hi = g; } else if (c->s > 0) { lo = 0; hi = 0x7ffff; } else { lo = -0x7ffff; hi = 0; }
      P = klemme(P + al, lo, hi); d->p = P; if (!j) g = ab(P) * KOE_REIBUNG >> 3; if (P != al) stoss(c, j, P - al); } }
}

/* Letzter Durchgang von unten nach oben: was sicher liegt, gilt als fest und haelt das Stueck darueber ganz auf.
   Sonst sinken Stapel ineinander, weil die wenigen Durchlaeufe das Gewicht nicht bis zum Boden weitergeben. */
static void loese_stapel(void) {
  int i, j, n = 0; s32 h[KOE_PAARE];
  for (i = 0; i < Z.np; i++) { const Kontakt *c = &Z.k[KOE_KONTAKTE + i]; s32 y; if (!c->kf) continue; y = S.k[c->s > 0 ? c->b : c->a].pos[1]; for (j = n++; j > 0 && h[j - 1] > y; j--) { h[j] = h[j - 1]; Z.folge[j] = Z.folge[j - 1]; } h[j] = y; Z.folge[j] = (u8)i; }
  for (j = 0; j < (n > 1 ? 2 : 1); j++) for (i = 0; i < n; i++) { Kontakt *c = &Z.k[KOE_KONTAKTE + Z.folge[i]]; K *a = &S.k[c->a], *b = &S.k[c->b]; Richt *d = &c->d[0]; s32 va = punktv(a, c->r, 1), vb = punktv(b, c->rb, 1), P; int x;
      if (c->s > 0) { if (vb > 0) vb = 0; } else if (va > 0) va = 0;      /* was von unten hochkommt, schiebt hier nicht: das ist im gewoehnlichen Durchgang erledigt */
      P = MALR(c->ziel - va + vb, c->kf, 2048, 12);
      if (c->s > 0) { if (P <= 0) continue; a->v[1] += P; for (x = 0; x < 3; x++) a->w[x] += MALR(d->u[x], P, 512, 10); } else { if (P >= 0) continue; b->v[1] -= P; for (x = 0; x < 3; x++) b->w[x] -= MALR(d->ub[x], P, 512, 10); } d->p += P; c->last += ab(P); }
}

/* ---- Folgen eines Stosses: Ereignis, Last auf das Haus, Auftrag zum Teilen --------------------- */
static void zurueckdrehen(const K *k, const s32 *w, s32 *l) {   /* Welt -> Raster; ueber 1,1 Block je Tick wird gekappt */
  s32 a = klemme(w[0], -74000, 74000), b = klemme(w[1], -74000, 74000), c = klemme(w[2], -74000, 74000); for (int j = 0; j < 3; j++) l[j] = (k->R[0][j] * a + k->R[1][j] * b + k->R[2][j] * c + 8192) >> 14;
}
static Auftrag *auftrag(int ki, int art) {
  int i; Auftrag *a = 0; for (i = 0; i < 4; i++) { if (S.auf[i].art && S.auf[i].k == ki) return 0; if (!S.auf[i].art) a = &S.auf[i]; }
  if (S.j.phase && S.j.a.k == ki && S.j.phase != P_SUMME) return 0;
  if (a) { a->k = (u8)ki; a->art = (u8)art; a->nc = 0; a->ti = (u8)S.tick; } return a;
}
static int bricht(int ki);
static void folgen(int ki) {
  K *k = &S.k[ki]; int i, j, n = 0, bruch; s32 dv[3], dw[3], w, stark = 0, wo[3] = {0, 0, 0}, sum = 0, druck = 0; Kontakt *l[KJE + 6];
  for (i = 0; i < Z.anz[ki]; i++) l[n++] = &Z.k[Z.erst[ki] + i];
  if (Z.paare[ki]) for (i = 0; i < Z.np && n < KJE + 6; i++) if (Z.k[KOE_KONTAKTE + i].a == ki || Z.k[KOE_KONTAKTE + i].b == ki) l[n++] = &Z.k[KOE_KONTAKTE + i];
  k->gestuetzt = k->unruhe = 0; if (!n) return;
  { s32 mx[8], mn[8]; int gut = 0, langsam = ab(k->v[0]) + ab(k->v[1]) + ab(k->v[2]) + (((ab(k->w[0]) + ab(k->w[1]) + ab(k->w[2])) >> 6) * (k->radius >> 4)) < 9000; if (langsam) for (i = 0; i < 8; i++) { mx[i] = -99999; mn[i] = 99999; }
    for (i = 0; i < n; i++) { Kontakt *c = l[i]; const s16 *r = c->a == ki ? c->r : c->rb; s32 p = ab(c->d[0].p), x = r[0], z = r[2], q; if (c->b != 255) p = p * (c->a == ki ? c->qa : c->qb) >> 12;
      if (!p) continue; sum += p; if (p > stark) { stark = p; for (j = 0; j < 3; j++) wo[j] = k->pos[j] + r[j] * 64; }
      if (c->b != 255) { K *o = &S.k[c->a == ki ? c->b : c->a]; if (WACH(o) && ab(o->v[0]) + ab(o->v[1]) + ab(o->v[2]) + ((ab(o->w[0]) + ab(o->w[1]) + ab(o->w[2])) >> 2) > 1200) k->unruhe = 1; }
      if (c->ax == 1 && (c->s > 0) != (c->a == ki)) { const K *o; if (c->b == 255) continue; o = &S.k[c->a == ki ? c->b : c->a]; druck += (c->last >> 4) * (o->masse >> 2) / 357 + (p >> 4) * k->masse / 89; continue; }      /* drueckt von oben: Last, keine Stuetze */
      gut++; if (!langsam) continue; q = x; if (q > mx[0]) mx[0] = q; if (q < mn[0]) mn[0] = q; q = z; if (q > mx[1]) mx[1] = q; if (q < mn[1]) mn[1] = q; q = x + z; if (q > mx[2]) mx[2] = q; if (q < mn[2]) mn[2] = q; q = x - z; if (q > mx[3]) mx[3] = q; if (q < mn[3]) mn[3] = q;
      q = 2 * x + z; if (q > mx[4]) mx[4] = q; if (q < mn[4]) mn[4] = q; q = 2 * x - z; if (q > mx[5]) mx[5] = q; if (q < mn[5]) mn[5] = q; q = x + 2 * z; if (q > mx[6]) mx[6] = q; if (q < mn[6]) mn[6] = q; q = x - 2 * z; if (q > mx[7]) mx[7] = q; if (q < mn[7]) mn[7] = q; }
    if (gut && !langsam) k->gestuetzt = 1; else if (gut) { static const u8 T[8] = {80, 80, 113, 113, 179, 179, 179, 179}; for (i = 0; i < 8; i++) if (mx[i] < -T[i] || mn[i] > T[i]) break; k->gestuetzt = i == 8 ? 2 : 1; } }
  if (k->n <= KOE_MALMT && k->gestuetzt && druck > (2 + k->n / 4) * 32 * HALT[k->stoff]) { koe_zerbroeseln((u8)ki); return; }      /* liegt unter einem viel zu schweren Stueck: wird zermalmt */
  for (i = 0; i < Z.anz[ki]; i++) { Kontakt *c = l[i]; s32 p = ab(c->d[0].p);     /* Last auf stehende Bloecke; der eigene Block wird dabei auch zerquetscht */
    if (p > 7 * KOE_G || (c->zelle != 0xffff && p > 40 && (ab(c->v0) > SCHNELL || p >= c->kap))) { u32 e = (u32)((p >> 4) * (k->masse >> 2)) >> 10, vn = (u32)ab(c->v0) >> 6; e = (e * (vn > 1023 ? 1023 : vn) >> 2) / 11;
      if (k->n > 12 && (e >> 4) > (u32)KOE_ZERDRUECKT * ST_STOFF[k->stoff].bruchenergie) quetschen(ki, c->pi, ki, -1);
      e = e * KOE_WUCHT >> 4; if (c->zelle != 0xffff && k->masse < KOE_LEICHT * 16) { u32 q = (u32)(k->masse >> 4) * 64 / KOE_LEICHT; e = (e * q >> 6) * q >> 6; }      /* 1/16 Blockgewicht mal Block, wie die Bruchenergie */
      if (c->zelle != 0xffff && e * KOE_ZAEH < ST_STOFF[S.stoff[c->zelle]].bruchenergie) e = 0;      /* kleine Stoesse federt der Block ab */
      if (c->zelle != 0xffff) lasten(c->zelle, (u32)((p >> 4) * k->masse / 268), 3, c->ax == 1 ? (c->s > 0 ? ST_UNTEN : ST_OBEN) : c->ax == 0 ? (c->s > 0 ? ST_XM : ST_XP) : c->s > 0 ? ST_ZM : ST_ZP, e); }
    else if (c->zelle != 0xffff && ((S.tick + (u32)ki) & 7) == 0 && c->ax == 1 && p > 40) lasten(c->zelle, (u32)((p >> 2) * k->masse / 357), 9, ST_UNTEN, 0); }
  if (stark > 5 * KOE_G && !k->still) { ereignis(KOE_E_AUFPRALL, ki, (u32)((stark >> 6) * (k->masse >> 2)) >> 6, k->stoff, wo, k->n); k->still = 5; }
  if (k->n > KOE_KLOTZ) { s32 e = 0; for (j = 0; j < 3; j++) { s32 a = ab(Z.alt[ki][j]) >> 8, b = ab(k->v[j]) >> 8, c = (ab(Z.alt[ki][j + 3]) >> 6) * (k->radius >> 4) >> 8, d = (ab(k->w[j]) >> 6) * (k->radius >> 4) >> 8; e += a * a - b * b + (c * c - d * d) / 5; }
    e = (e * 23 >> 8) + k->stau - (k->stau >> 5); k->stau = (u16)klemme(e, 0, 65000); }
  if (k->n < 2 || k->bruchpause || sum < KOE_G / 2) return; { int g_ = Z.gelenk[ki]; bruch = g_ && S.gel[g_ - 1].auf >= KOE_BRUCH_AB; if (MAHLT(ki) && (!bruch || bricht(ki))) return; }
  for (j = 0; j < 3; j++) { dv[j] = k->v[j] - Z.alt[ki][j]; dw[j] = k->w[j] - Z.alt[ki][j + 3]; }
  w = ab(dv[0]) + ab(dv[1]) + ab(dv[2]) + ((ab(dw[0]) + ab(dw[1]) + ab(dw[2])) >> 8) * (k->radius >> 4) / 4;
  i = bruch || w > (Z.gelenk[ki] ? 4 : KOE_STOSS_AB) * KOE_G ? A_STOSS : k->n >= 24 && ((S.tick + (u32)ki) & 7) == 3 && (k->ruhe > 3 || (k->lager > KOE_GEDULD && k->n > KOE_KLOTZ) || ab(k->w[0]) + ab(k->w[1]) + ab(k->w[2]) > 700) ? A_LAST : 0; if (!i) return;
  { Auftrag *a = auftrag(ki, i); if (!a) return; zurueckdrehen(k, dv, a->dv); zurueckdrehen(k, dw, a->dw); k->bruchpause = i == A_STOSS ? 5 : 8;
    for (i = 0; i < n && a->nc < KJE; i++) { Kontakt *c = l[i]; s32 J[3]; int t = a->nc; for (j = 0; j < 3; j++) { int ax = c->ax + j; if (ax > 2) ax -= 3; J[ax] = c->d[j].p; if (c->b != 255) J[ax] = c->a == ki ? J[ax] * c->qa >> 12 : -(J[ax] * c->qb >> 12); }
      if (!(J[0] | J[1] | J[2])) continue; a->nc++; zurueckdrehen(k, J, a->c[t].j);
      { const s16 *r = c->a == ki ? c->r : c->rb; s32 q[3] = {r[0], r[1], r[2]}, o[3]; zurueckdrehen(k, q, o); for (j = 0; j < 3; j++) a->c[t].l[j] = (s16)o[j]; } } }
}

/* ---- Teilen: Schnittkraefte aus Traegheit und Stoessen, Schnitt an der schwaechsten Ebene --------- */
static int schwaechste(const K *k, const Auftrag *a, int ax, s32 *guete, s32 *umax, s32 ab_u) {
  int b = ax == 2 ? 0 : ax + 1, c = ax == 0 ? 2 : ax - 1, i, j, erg = -1; const Schicht *sch = S.sch[ax]; s32 F = a->art == A_LAST ? 734 * 3 / 4 / (Z.gelenk[k - S.k] ? KOE_GELENK_LAST : 1) : 734 / (Z.gelenk[k - S.k] ? KOE_GELENK_HAERTE : KOE_HAERTE), Fa = 0, Fb = 0, Fc = 0, Mb = 0, Mc = 0, mu = 0; *guete = 0; *umax = 0; F = F * (4 + k->riss) >> 2;      /* Risse aus frueheren Stoessen */
  for (i = k->lo[ax]; i <= k->hi[ax]; i++) { const Schicht *s = &sch[i];
    if (i > k->lo[ax]) {                       /* Ebene zwischen i-1 und i: Kraft, mit der oben an unten zieht */
      s32 e1 = (s->b1 - s->b0 + 1), e2 = (s->a1 - s->a0 + 1), Z_ = s->zug, U, cb, cc, mb, mc, zg, dr; int kl;
      if (!s->zug) U = 4096; else {
        mb = Mb - ((Fa >> 6) * (((s->b0 + s->b1 + 1) * 512 - k->cm[c]) >> 2) >> 2); mc = Mc + ((Fa >> 6) * (((s->a0 + s->a1 + 1) * 512 - k->cm[b]) >> 2) >> 2);
        zg = Fa > 0 ? Fa : 0; dr = Fa < 0 ? (-Fa) >> 8 : 0; cb = s->mom + (((Z_ + dr) * e1 * 43) >> 8) + 1; cc = s->mom + (((Z_ + dr) * e2 * 43) >> 8) + 1;
        U = zg / Z_ + ab(mb) / cb + ab(mc) / cc + (ab(Fb) + ab(Fc)) / (s->schub + dr / 2); if (U > 4096) U = 4096; }
      if (U > *umax) *umax = U;
      if (U >= ab_u) { s32 g; kl = mu < k->masse / 2 ? 1 : 0; g = (kl ? mu : k->masse - mu) * 256 / k->masse; g = (U > 1024 ? 1024 : U) * (32 + g); if (g > *guete) { *guete = g; erg = i; } }
      Mb += Fc; Mc -= Fb;
    }
    if (s->m) { s32 rb = s->s1 * 1024 / s->m + 512 - k->cm[b], rc = s->s2 * 1024 / s->m + 512 - k->cm[c], ra = i * 1024 + 512 - k->cm[ax], fa, fb, fc;
      fa = a->dv[ax] + ((a->dw[b] * rc - a->dw[c] * rb) >> 12); fb = a->dv[b] + ((a->dw[c] * ra - a->dw[ax] * rc) >> 12); fc = a->dv[c] + ((a->dw[ax] * rb - a->dw[b] * ra) >> 12);
      fa = (klemme(fa, -200000, 200000) * F >> 12) * s->m; fb = (klemme(fb, -200000, 200000) * F >> 12) * s->m; fc = (klemme(fc, -200000, 200000) * F >> 12) * s->m;
      Fa += fa; Fb += fb; Fc += fc; Mb += (rc >> 4) * (fa >> 6) + (fc >> 1); Mc -= (fb >> 1) + (rb >> 4) * (fa >> 6); mu += s->m; }
    for (j = 0; j < a->nc; j++) { const s16 *l = a->c[j].l; if (((l[ax] + k->cm[ax]) >> 10) != i) continue;
      { s32 fa = -(klemme(a->c[j].j[ax], -200000, 200000) * F >> 12) * k->masse, fb = -(klemme(a->c[j].j[b], -200000, 200000) * F >> 12) * k->masse, fc = -(klemme(a->c[j].j[c], -200000, 200000) * F >> 12) * k->masse;
        Fa += fa; Fb += fb; Fc += fc; Mb += (l[c] >> 4) * (fa >> 6) + (fc >> 1); Mc -= (fb >> 1) + (l[b] >> 4) * (fa >> 6); } }
  }
  return erg;
}
/* Ein Haus faellt flach auf: das schwaechste Geschoss wird zermalmt, der Rest faellt weiter und trifft wieder auf. Gesucht ist die Schicht quer zum Stoss,
   deren Bloecke am wenigsten Energie schlucken; was darueber ist, muss sie aufbringen. Rueckgabe: Schicht oder -1 */
static int geschoss(const K *k, const Auftrag *a, int *ax) {
  int i, x = 0, best = -1; s32 m = 0, w = 0x7fffffff; for (i = 1; i < 3; i++) if (ab(a->dv[i]) > ab(a->dv[x])) x = i; *ax = x; if (ab(a->dv[x]) < 2 * KOE_G || k->hi[x] - k->lo[x] < 3) return -1;
  for (i = 1; i < 3; i++) { int j = (x + i) % 3; if (ab(a->dv[j]) * 3 > ab(a->dv[x]) * 2) return -1; }      /* schraeg: die Kante schlaegt auf, das bricht an den Fugen */
  if (a->dv[x] > 0) for (i = k->hi[x]; i > k->lo[x]; i--) { const Schicht *s = &S.sch[x][i]; if (m * 6 > k->masse && s->arbeit < w && (m >> 4) * k->stau >> 4 > s->arbeit * KOE_PRESST) { w = s->arbeit; best = i; } m += s->m; }
  else for (i = k->lo[x]; i < k->hi[x]; i++) { const Schicht *s = &S.sch[x][i]; if (m * 6 > k->masse && s->arbeit < w && (m >> 4) * k->stau >> 4 > s->arbeit * KOE_PRESST) { w = s->arbeit; best = i; } m += s->m; }
  return best;
}
static int etikett(int x, int y, int z) {       /* Zahnschnitt wie im Mauerverband */
  int e = 0; const u8 *s = S.j.schnitt, *t = S.j.tiefe; if (S.j.presse && (S.j.presse == 1 ? x : S.j.presse == 2 ? y : z) > S.j.lage) e = 8;
  if (s[0]) { int h = (y & 1) + (t[0] > 1 ? (y * 3 + z * 5 + (y * z >> 1)) & 1 : 0); e |= x + (t[0] ? h : 0) >= s[0]; }
  if (s[2]) { int h = (y & 1) + (t[2] > 1 ? (y * 5 + x * 3 + (y * x >> 1)) & 1 : 0); e |= (z + (t[2] ? h : 0) >= s[2]) << 2; }
  if (s[1]) { int h = (int)(streu((u32)((x >> 1) + 32 * (z >> 1))) & 3) == 0; e |= (y + (t[1] ? h : 0) >= s[1]) << 1; }
  return e;
}
static int naechster(int *rest) {               /* naechste Zelle des Koerpers im Kasten oder -1 (fertig) / -2 (Zeit um); Ort in S.j.ox.. */
  const K *k = &S.k[S.j.a.k]; int w = S.j.a.k + 2, c = S.j.c, x = S.j.x, x1 = k->hi[0], r = *rest, erg = -1;
  while (S.j.y <= k->hi[1]) {
    for (; x <= x1; x++, c++) { r--; if (S.wem[c] == w) { S.j.ox = (u8)x; S.j.oy = S.j.y; S.j.oz = S.j.z; erg = c; x++; c++; goto raus; } }
    if (r <= 0) { erg = -2; goto raus; }
    x = k->lo[0]; if (S.j.z++ >= k->hi[2]) { S.j.z = k->lo[2]; S.j.y++; } c = KOE_IDX(x, S.j.y, S.j.z); r--; }
  raus: S.j.x = (u8)x; S.j.c = (u16)c; *rest = r; return erg;
}
static void zeiger(void) { const K *k = &S.k[S.j.a.k]; S.j.x = k->lo[0]; S.j.y = k->lo[1]; S.j.z = k->lo[2]; S.j.c = (u16)KOE_IDX(S.j.x, S.j.y, S.j.z); }
static void xyz(int c, int *x, int *y, int *z) { int q = c / KOE_LAGE, r = c - q * KOE_LAGE; *y = q; q = r / KOE_NX; *z = q; *x = r - q * KOE_NX; }

static void schicht_start(int k) {
  int i, j; for (i = 0; i < 3; i++) for (j = 0; j <= NMAX; j++) { Schicht *s = &S.sch[i][j]; s->m = s->s1 = s->s2 = 0; s->zug = s->schub = s->mom = s->arbeit = 0; s->a0 = s->b0 = 255; s->a1 = s->b1 = 0; }
  S.j.a.k = (u8)k; S.j.phase = P_SUMME; S.j.bereit = 0; zeiger();
}
static void fuge(Schicht *s, int st, int st2, int a, int b) { const StFuge *f = &ST_FUGE[ST_FUGE_VON[st][st2]]; int q; q = s->zug + f->zug; s->zug = (u16)(q > 65535 ? 65535 : q); q = s->schub + f->schub; s->schub = (u16)(q > 65535 ? 65535 : q); q = s->mom + f->moment; s->mom = (u16)(q > 65535 ? 65535 : q);
  if (a < s->a0) s->a0 = (u8)a; if (a > s->a1) s->a1 = (u8)a; if (b < s->b0) s->b0 = (u8)b; if (b > s->b1) s->b1 = (u8)b; }
static void koerper_leer(K *k) { u8 *p = (u8 *)k; for (u32 i = 0; i < sizeof *k; i++) p[i] = 0; k->eltern = 255; }
u16 koe_meide;                                  /* PS1-Kopie: freie Plaetze, deren altes Bild noch nicht abgeraeumt ist (setzt bruecke.c). Sie gelten bis dahin als belegt, sonst muss das ganze Bild auf einen Schlag weg */
#define PLATZ_FREI(i) (S.k[i].zustand == KOE_FREI && !(koe_meide >> (i) & 1))
static int platz(void) {
  int i, b = -1; u32 best = 0; for (i = 0; i < KOE_KOERPER; i++) if (PLATZ_FREI(i)) return i;
  for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_FREI) return -1;      /* PS1: einer wird gerade abgeraeumt, darauf warten statt noch einen zu zerbroeseln */
  for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_RUHT) { u32 w = 100000u / S.k[i].n + S.k[i].alter; if (b < 0 || w > best) { best = w; b = i; } }
  if (b >= 0 && !(S.j.phase && S.j.a.k == b)) koe_zerbroeseln((u8)b); return -1;
}
static int zahl_wach(void) { int n = 0; for (int i = 0; i < KOE_KOERPER; i++) n += S.k[i].zustand == KOE_WACHT; return n; }

static void geburt(K *n, const K *alt, int teil, int gi) {      /* Lage und Bewegung vom alten Koerper; alles Uebrige steht schon in n */
  s16 d[3], r[3]; int i, j; const Auftrag *a = &S.j.a; s32 f = 0, u = S.j.u;
  for (i = 0; i < 3; i++) d[i] = (s16)(n->cm[i] - alt->cm[i]);
  punkt_drehen(alt, d, r);
  for (i = 0; i < 3; i++) { n->pos[i] = alt->pos[i] + r[i] * 64; for (j = 0; j < 3; j++) n->R[i][j] = alt->R[i][j]; n->w[i] = alt->w[i]; } for (i = 0; i < 6; i++) n->fein[i] = alt->fein[i];
  for (i = 0; i < 3; i++) n->v[i] = punktv(alt, r, i);
  /* Die Fuge riss, bevor der ganze Stoss durch war: Teile ohne Kontakt behalten einen Teil ihrer Bewegung */
  if (a->art == A_STOSS && u > 256 && (u8)((u8)S.tick - a->ti) < 14) {
    for (j = 0; j < a->nc; j++) { int x = (a->c[j].l[0] + alt->cm[0]) >> 10, y = (a->c[j].l[1] + alt->cm[1]) >> 10, z = (a->c[j].l[2] + alt->cm[2]) >> 10; if ((u32)x < KOE_NX && (u32)y < KOE_NY && (u32)z < KOE_NZ && S.neu[KOE_IDX(x, y, z)] == gi) break; }
    if (j == a->nc) { f = 256 - 65536 / u; f = f * (14 - (u8)((u8)S.tick - a->ti)) / 14; if (f > 200) f = 200; }
    if (f > 0) { s32 dv[3], dw[3]; for (i = 0; i < 3; i++) { dv[i] = (alt->R[i][0] * (a->dv[0] >> 2) + alt->R[i][1] * (a->dv[1] >> 2) + alt->R[i][2] * (a->dv[2] >> 2)) >> 12; dw[i] = (alt->R[i][0] * (a->dw[0] >> 2) + alt->R[i][1] * (a->dw[1] >> 2) + alt->R[i][2] * (a->dw[2] >> 2)) >> 12; }
      for (i = 0; i < 3; i++) { int a1 = i == 2 ? 0 : i + 1, a2 = i == 0 ? 2 : i - 1; n->v[i] -= (klemme(dv[i] + ((dw[a1] * r[a2] - dw[a2] * r[a1]) >> 12), -120000, 120000) * f) >> 8; }
      for (i = 0; i < 3; i++) n->w[i] -= klemme(dw[i], -90000, 90000) * f >> 8; } }
  j = (int)(streu((u32)(n->n * 7 + teil)) & 3); for (i = 0; i < 3; i++) n->w[i] -= n->w[i] * j >> 5;
  for (i = 0; i < 3; i++) { n->v[i] = klemme(n->v[i], -60000, 60000); n->w[i] = klemme(n->w[i], -n->wmax, n->wmax); }
  n->zustand = KOE_WACHT; n->alter = 1; n->bruchpause = 3; n->halten = 0; n->gedreht = n->rest = 9999;
}
static void los(const K *k, int c, u32 zuf) {    /* ein Block loest sich vom Koerper */
  int x, y, z, i; s16 l[3], r[3]; s32 p[3], v[3]; xyz(c, &x, &y, &z); l[0] = (s16)(x * 1024 + 512 - k->cm[0]); l[1] = (s16)(y * 1024 + 512 - k->cm[1]); l[2] = (s16)(z * 1024 + 512 - k->cm[2]); punkt_drehen(k, l, r);
  for (i = 0; i < 3; i++) { p[i] = k->pos[i] + r[i] * 64; v[i] = punktv(k, r, i); }
  (void)zuf; brocken_neu(p, v, c, S.stoff[c]); S.wem[c] = 0;
}
static void abplatzen(int ki, int c) {
  K *k = &S.k[ki]; int i, x, y, z; s32 m = ST_STOFF[S.stoff[c]].gewicht, d[3]; s16 ds[3], r[3];
  if (S.wem[c] != ki + 2 || k->n <= 6 || k->masse <= m || (S.j.phase > P_SUMME && S.j.a.k == ki) || (k->zustand != KOE_WACHT && k->zustand != KOE_RUHT)) return;
  xyz(c, &x, &y, &z); los(k, c, 0); d[0] = x * 1024 + 512 - k->cm[0]; d[1] = y * 1024 + 512 - k->cm[1]; d[2] = z * 1024 + 512 - k->cm[2];
  { int n = x < KOE_NX - 1 && S.wem[c + 1] == ki + 2 ? c + 1 : x > 0 && S.wem[c - 1] == ki + 2 ? c - 1 : z < KOE_NZ - 1 && S.wem[c + KOE_NX] == ki + 2 ? c + KOE_NX : z > 0 && S.wem[c - KOE_NX] == ki + 2 ? c - KOE_NX : y < KOE_NY - 1 && S.wem[c + KOE_LAGE] == ki + 2 ? c + KOE_LAGE : y > 0 && S.wem[c - KOE_LAGE] == ki + 2 ? c - KOE_LAGE : -1;
    for (i = 0; i < k->np; i++) { KoePunkt *p = &k->p[i]; if (p->art == 255 || ab(p->l[0] - d[0]) > 512 || ab(p->l[1] - d[1]) > 512 || ab(p->l[2] - d[2]) > 512) continue;      /* Punkte dieses Blocks ruecken auf den Nachbarn */
      if (n < 0) p->art = 255; else { ecke(k, n, (p->l[0] > d[0]) | (p->l[1] > d[1]) << 1 | (p->l[2] > d[2]) << 2, p->l); p->art = 0; p->pn = p->p1 = p->p2 = 0; } } }
  { s16 e[3] = {(s16)d[0], (s16)d[1], (s16)d[2]}; s32 u[3], o[3]; int g = k->gestuetzt; punkt_drehen(k, e, r); for (i = 0; i < 3; i++) { u[i] = k->pos[i] + r[i] * 64 - 57000; o[i] = u[i] + 114000; } wecken_um(u, o); k->gestuetzt = (u8)g; }      /* was auf dem Block lag */
  k->n--; k->masse -= m; for (i = 0; i < 3; i++) ds[i] = (s16)(-d[i] * m / k->masse);
  punkt_drehen(k, ds, r); { s32 v[3]; for (i = 0; i < 3; i++) v[i] = punktv(k, r, i); for (i = 0; i < 3; i++) { k->cm[i] = (s16)(k->cm[i] + ds[i]); k->pos[i] += r[i] * 64; k->v[i] = v[i]; } }
  for (i = 0; i < k->np; i++) for (x = 0; x < 3; x++) k->p[i].l[x] = (s16)(k->p[i].l[x] - ds[x]);
  k->rest = 9999; if (++k->verlust >= 2 + k->n / 24 && !MAHLT(ki) && auftrag(ki, A_NEU)) k->verlust = 0;
}
u8 koe_voll;                                    /* Auskunft fuer die Anzeige der PS1: dieser Tick lag ueber dem Richtwert oder hat einen Bruch ausgewertet oder vollzogen. Aendert keine Rechnung */
static void arbeiten(int rest) {
  int c, x, y, z, i, w, rest0 = rest; K *k;
  while (rest > 0) {
    if (S.j.phase == P_NICHTS || (S.j.phase == P_SUMME && S.j.a.art == A_FREI)) {      /* neuer Auftrag; sonst Schichten des groessten Stuecks auf Vorrat */
      int b = -1; for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_BAUT && !S.k[i].halten && i != S.an_k) break;
      if (i < KOE_KOERPER) { S.j.a.k = (u8)i; S.j.a.art = A_AUFBAU; S.j.phase = P_PUNKTE; aussen_leer(S.aus[0]); zeiger(); summe_leer(&S.g[0]); S.g[0].n = S.k[i].n; for (x = 0; x < 3; x++) { S.g[0].lo[x] = S.k[i].lo[x]; S.g[0].hi[x] = S.k[i].hi[x]; } goto los_; }
      for (i = 0; i < 4; i++) { Auftrag *a = &S.auf[i]; if (!a->art) continue; if (S.k[a->k].zustand != KOE_WACHT) { a->art = A_FREI; continue; } if (b < 0 || S.k[a->k].n > S.k[S.auf[b].k].n) b = i; }
      if (b >= 0) { Auftrag *a = &S.auf[b]; int vor = S.j.phase == P_SUMME && S.j.a.k == a->k; S.j.a = *a; a->art = A_FREI; S.j.u = 0; if (S.j.a.art == A_NEU) { S.j.schnitt[0] = S.j.schnitt[1] = S.j.schnitt[2] = S.j.presse = 0; S.j.phase = P_ETIKETT; zeiger(); } else if (!vor) schicht_start(S.j.a.k); }
      else if (S.j.phase == P_NICHTS) { for (i = 0; i < KOE_KOERPER; i++) if (WACH(&S.k[i]) && S.k[i].n >= 40 && (b < 0 || S.k[i].n > S.k[b].n)) b = i; if (b < 0) return; schicht_start(b); S.j.a.art = A_FREI; }
      else if (S.j.bereit || S.k[S.j.a.k].zustand != KOE_WACHT) { if (S.k[S.j.a.k].zustand != KOE_WACHT) S.j.phase = P_NICHTS; return; }
    }
    los_: k = &S.k[S.j.a.k]; w = S.j.a.k + 2;
    if (S.j.phase != P_BAUEN && S.j.phase != P_WECHSEL && k->zustand != KOE_WACHT && k->zustand != KOE_BAUT) { S.j.phase = P_NICHTS; continue; }
    switch (S.j.phase) {
    case P_SUMME: while (rest > 0 && !S.j.bereit) { c = naechster(&rest); if (c == -2) break; if (c == -1) { S.j.bereit = 1; break; } rest -= 16; x = S.j.ox; y = S.j.oy; z = S.j.oz;
        { int st = S.stoff[c]; s32 m = ST_STOFF[st].gewicht; int e_ = ST_STOFF[st].bruchenergie; Schicht *q = &S.sch[0][x]; q->arbeit = (u16)klemme(q->arbeit + e_, 0, 65535); q->m += m; q->s1 += m * y; q->s2 += m * z; q = &S.sch[1][y]; q->arbeit = (u16)klemme(q->arbeit + e_, 0, 65535); q->m += m; q->s1 += m * z; q->s2 += m * x; q = &S.sch[2][z]; q->arbeit = (u16)klemme(q->arbeit + e_, 0, 65535); q->m += m; q->s1 += m * x; q->s2 += m * y;
          if (x > 0 && S.wem[c - 1] == w) fuge(&S.sch[0][x], st, S.stoff[c - 1], y, z); if (y > 0 && S.wem[c - KOE_LAGE] == w) fuge(&S.sch[1][y], st, S.stoff[c - KOE_LAGE], z, x); if (z > 0 && S.wem[c - KOE_NX] == w) fuge(&S.sch[2][z], st, S.stoff[c - KOE_NX], x, y); } }
      if (S.j.a.art == A_FREI) { if (S.j.bereit) return; break; }
      if (S.j.bereit) { s32 g[3], b = 0; int n = 0; S.j.u = 0; rest -= 650; koe_voll = 1;
        int nur = -1; if (S.j.a.art == A_LAST) { s32 q[3] = {0, 0, 0}; for (i = 0; i < S.j.a.nc; i++) for (x = 0; x < 3; x++) q[x] += S.j.a.c[i].l[x]; for (x = 0; x < 3; x++) if (nur < 0 || ab(q[x]) > ab(q[nur])) nur = x; }
        /* Reisst eine Ebene, reissen bei grossen Stuecken auch die Ebenen quer dazu ab KOE_MITREISSEN: Waende loesen sich aus dem Kasten */
        int gross = S.j.a.art == A_STOSS && k->n >= 40; s32 us[3] = {0, 0, 0};
        for (i = 0; i < 3; i++) { int e; if (nur >= 0 && i != nur) { S.j.schnitt[i] = 0; g[i] = 0; continue; } e = schwaechste(k, &S.j.a, i, &g[i], &us[i], gross ? KOE_MITREISSEN : 256); S.j.schnitt[i] = (u8)(e < 0 ? 0 : e); if (e >= 0) n++; if (us[i] > S.j.u) S.j.u = us[i]; if (g[i] > b) b = g[i]; }
        int gel_ = Z.gelenk[S.j.a.k] && !S.gel[Z.gelenk[S.j.a.k] - 1].auf; S.j.presse = 0;
        if (k->n > KOE_KLOTZ && S.j.a.art == A_STOSS && !gel_) { int x_, l_ = geschoss(k, &S.j.a, &x_); if (l_ >= 0) { s32 m_ = k->masse >> 4; S.j.presse = (u8)(x_ + 1); S.j.lage = (u8)l_; if (S.j.u < 700) S.j.u = 700; m_ = S.sch[x_][l_].arbeit * KOE_PRESST * 16 / (m_ ? m_ : 1); k->stau = (u16)(k->stau > m_ ? k->stau - m_ : 0); if (!n || us[0] + us[1] + us[2] < 256) { n = 1; S.j.schnitt[0] = S.j.schnitt[1] = S.j.schnitt[2] = 0; } } }
        if (!S.j.presse && k->n > KOE_KLOTZ && S.j.u < 256 && !gel_ && ((S.j.a.art == A_STOSS && (k->stau > KOE_KNICKT || Z.gelenk[S.j.a.k])) || k->riss >= KOE_MUERBE)) {      /* harter Schlag oder lange genug geknackt: es bricht, und zwar dort, wo es am schwaechsten ist */
          s32 u_ = S.j.u * 3 / 4; k->stau /= 2; for (n = 0, b = 0, i = 0; i < 3; i++) { s32 q_; int e; S.j.schnitt[i] = 0; g[i] = 0; if (nur >= 0 && i != nur && S.j.u) continue; e = schwaechste(k, &S.j.a, i, &g[i], &q_, u_); if (e >= 0) { S.j.schnitt[i] = (u8)e; n++; if (g[i] > b) b = g[i]; } } if (n) S.j.u = 300; }
        if (S.j.u < 256) { n = 0; S.j.schnitt[0] = S.j.schnitt[1] = S.j.schnitt[2] = 0; }
        else if (!gross) for (i = 0; i < 3; i++) if (S.j.schnitt[i] && (g[i] < b || k->n < 30) && g[i] < b * (k->n < 30 ? 1 : 2) / (k->n < 30 ? 1 : 3)) { S.j.schnitt[i] = 0; n--; }
        for (i = 0; i < 3; i++) { int d = k->hi[i] - k->lo[i] + 1; S.j.tiefe[i] = (u8)(k->stoff == ST_HOLZ || k->n < 6 ? 0 : d > 7 ? 2 : 1); }
        if (!n) { if (S.j.u > 24 && k->riss < 12) k->riss++; S.j.phase = P_NICHTS; break; } S.j.phase = P_ETIKETT; zeiger(); }
      break;
    case P_ETIKETT: while (rest > 0) { c = naechster(&rest); if (c == -2) break; if (c == -1) { S.j.phase = P_SUCHE; S.j.ng = 0; S.j.kopf = S.j.ende = 0; zeiger(); break; } rest -= 3; x = S.j.ox; y = S.j.oy; z = S.j.oz; S.neu[c] = S.j.presse && (S.j.presse == 1 ? x : S.j.presse == 2 ? y : z) == S.j.lage ? 0x7f : (u8)(0x80 | etikett(x, y, z)); } break;
    case P_SUCHE: while (rest > 0) { Summe *g; int e;
        if (S.j.kopf == S.j.ende) { c = naechster(&rest); if (c == -2) break; if (c == -1) { S.j.phase = P_ZUWEISEN; break; } if (!(S.neu[c] & 0x80)) continue; if (S.j.ng >= GRUPPEN) { S.neu[c] = 0x7f; continue; }
          S.j.g = S.j.ng++; summe_leer(&S.g[S.j.g]); e = S.neu[c]; S.neu[c] = S.j.g; S.ring[S.j.ende++ & (SCHLANGE - 1)] = (u16)c; S.j.nt = (u8)e; continue; }
        c = S.ring[S.j.kopf++ & (SCHLANGE - 1)]; g = &S.g[S.j.g]; e = S.j.nt; rest -= 14; xyz(c, &x, &y, &z); summe_dazu(g, x, y, z, S.stoff[c]);
#define HIN(bed, d) if ((bed) && S.wem[c + (d)] == w && S.neu[c + (d)] == e && (u16)(S.j.ende - S.j.kopf) < SCHLANGE) { S.neu[c + (d)] = S.j.g; S.ring[S.j.ende++ & (SCHLANGE - 1)] = (u16)(c + (d)); }
        HIN(x > 0, -1) HIN(x < KOE_NX - 1, 1) HIN(z > 0, -KOE_NX) HIN(z < KOE_NZ - 1, KOE_NX) HIN(y > 0, -KOE_LAGE) HIN(y < KOE_NY - 1, KOE_LAGE) }
      break;
    case P_ZUWEISEN: {                          /* die groessten Gruppen werden Koerper, der Rest Brocken */
        int n = 0, frei = 0, wach = zahl_wach(), grenze; rest -= 20; for (i = 0; i < KOE_KOERPER; i++) frei += PLATZ_FREI(i); if (!frei) (void)platz();
        grenze = KOE_WACH - wach + 1; if (grenze > frei + 1) grenze = frei + 1; if (grenze > KOE_TEILE) grenze = KOE_TEILE; if (grenze < 1) grenze = 1;
        for (; n < grenze; n++) { int b = -1; for (i = 0; i < S.j.ng; i++) if (S.g[i].ziel == 255 && S.g[i].n >= KOE_MIN && (b < 0 || S.g[i].n > S.g[b].n)) b = i; if (b < 0) break; S.g[b].ziel = (u8)n; }
        if ((S.j.ng < 2 && S.j.a.art != A_NEU) || !n || (n == 1 && S.j.ng > 1 && k->n > 80 && frei == 0)) { S.j.phase = P_NICHTS; break; }
        S.j.nt = (u8)n; S.j.teil = 0; for (i = 0; i < n; i++) aussen_leer(S.aus[i]); S.j.phase = P_PUNKTE; zeiger(); } break;
    case P_PUNKTE: while (rest > 0) { c = naechster(&rest); if (c == -2) break; if (c == -1) { S.j.phase = P_BAUEN; S.j.teil = 0; break; } x = S.j.ox; y = S.j.oy; z = S.j.oz;
        if (S.j.a.art == A_AUFBAU) { rest -= 17; S.neu[c] = 0; aussen_dazu(S.aus[0], &S.g[0], x, y, z, c, -1, 1); } else if (S.neu[c] < GRUPPEN && S.g[S.neu[c]].ziel != 255) { const Summe *g = &S.g[S.neu[c]]; rest -= 16; aussen_dazu(S.aus[g->ziel], g, x, y, z, c, S.neu[c], 0); } } break;
    case P_BAUEN:
      if (S.j.a.art == A_AUFBAU) { rest -= 450; k->nfest = 0; punkte_bauen(k, S.aus[0]); k->zustand = KOE_WACHT; k->alter = 0; S.j.phase = P_NICHTS; k->gedreht = k->rest = 9999; vorbereiten(S.j.a.k); break; }
      { K *n = &S.vor; int p = S.j.a.k; rest -= 480; for (i = 0; i < S.j.ng; i++) if (S.g[i].ziel == S.j.teil) break;
        if (S.j.teil) { p = -1; for (x = 0; x < KOE_KOERPER; x++) if (PLATZ_FREI(x)) { p = x; break; } if (p < 0) { S.g[i].ziel = 255; goto weiter; } n = &S.k[p]; }
        koerper_leer(n); eigenschaften(n, &S.g[i]); punkte_bauen(n, S.aus[S.j.teil]); n->eltern = S.j.a.k; if (S.j.teil) { n->zustand = KOE_BAUT; n->halten = 1; for (x = 0; x < 3; x++) { n->unten[x] = 0x7f000000; n->oben[x] = -0x7f000000; } } S.g[i].ziel = (u8)(p | 0x80);
        weiter: if (++S.j.teil >= S.j.nt) S.j.phase = P_WECHSEL; } break;
    case P_WECHSEL: { K alt; if (rest < 500 && rest < rest0) return; if (!KOE_GROSS && bisher() > KOE_TAKTE * 9 / 8 && ++S.j.warte < 5) return; S.j.warte = 0; koe_voll = 1;      /* der Wechsel allein kostet auf der PS1 bis zu 180.000 Takte: einen ruhigen Tick abwarten, hoechstens 5 */
        alt = *k; int lo[3], hi[3]; if (k->zustand != KOE_WACHT) { for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_BAUT && S.k[i].halten && S.k[i].eltern == S.j.a.k && i != S.an_k) S.k[i].zustand = KOE_FREI; S.j.phase = P_NICHTS; break; }
        for (i = 0; i < 3; i++) { lo[i] = k->lo[i]; hi[i] = k->hi[i]; } S.vor.eltern = alt.eltern; S.vor.treib = 0; S.vor.lager = alt.lager; *k = S.vor;
        last_ab(&alt); { int g_ = Z.gelenk[S.j.a.k]; if (g_ && S.gel[g_ - 1].auf) { S.gel[g_ - 1].an = S.gel[g_ - 1].n = 0; Z.gelenk[S.j.a.k] = 0; } }
        for (i = 0; i < S.j.ng; i++) if (S.g[i].ziel != 255) { int p = S.g[i].ziel & 0x7f; K *n = &S.k[p]; geburt(n, &alt, i, i); n->nauf = 0; n->lager = alt.lager; n->riss = S.j.a.art == A_NEU ? alt.riss : alt.riss / 2; n->darf = alt.darf; n->stau = alt.stau; vorbereiten(p); if (p != S.j.a.k) ereignis(KOE_E_GETEILT, p, (u32)alt.masse * (u32)(S.j.u >> 7), n->stoff, n->pos, S.j.a.k); }
        for (y = lo[1]; y <= hi[1]; y++) for (z = lo[2]; z <= hi[2]; z++) for (x = lo[0], c = KOE_IDX(x, y, z); x <= hi[0]; x++, c++) if (S.wem[c] == w) { i = S.neu[c]; if (i < GRUPPEN && S.g[i].ziel != 255) S.wem[c] = (u8)((S.g[i].ziel & 0x7f) + 2); else los(&alt, c, (u32)c); }
        S.j.phase = P_NICHTS; } return;
    default: return;
    }
  }
}

/* ---- Dauerlast: ein ruhendes Stueck drueckt weiter auf das Haus ------------------------------------- */
static int nah_bei(const K *k, int zelle) {     /* traegt eine Nachbarzelle seine Last schon? */
  int i, x, y, z, u, v, w; xyz(zelle, &x, &y, &z);
  for (i = 0; i < k->nauf; i++) if (S.wem[k->auf[i]] == STEHT) { xyz(k->auf[i], &u, &v, &w); if (ab(u - x) < 2 && ab(v - y) < 2 && ab(w - z) < 2) return 1; } return 0;
}
static void hinlegen(int ki) {                   /* sein Gewicht nach den Kontaktkraeften verteilen; was auf einem Stueck liegt, geht an dessen Auflager weiter */
  K *k = &S.k[ki]; int i, j, n = 0, alt = k->nauf != 0; s32 sum = 0, gew = k->masse + k->traegt; u16 neu[4];      /* alt: liegt noch, wo es lag */
  for (i = 0; i < Z.anz[ki]; i++) { const Kontakt *c = &Z.k[Z.erst[ki] + i]; if (c->ax == 1 && c->s > 0) sum += ab(c->d[0].p) >> 4; }
  for (i = 0; i < Z.np; i++) { const Kontakt *c = &Z.k[KOE_KONTAKTE + i]; if (c->ax == 1 && (c->s > 0 ? c->a : c->b) == ki) sum += ab(c->d[0].p) >> 4; }
  if (sum < 1) return; if (gew > 60000) gew = 60000; while (sum > 30000) sum >>= 1;
  for (i = 0; i < Z.anz[ki]; i++) { const Kontakt *c = &Z.k[Z.erst[ki] + i]; if (c->ax == 1 && c->s > 0 && c->zelle != 0xffff && !nah_bei(k, c->zelle)) alt = 0; }
  if (!alt) last_ab(k);
  for (i = 0; i < Z.anz[ki]; i++) { const Kontakt *c = &Z.k[Z.erst[ki] + i]; if (c->ax == 1 && c->s > 0 && c->zelle != 0xffff) { if (!alt) { s32 g = gew * klemme(ab(c->d[0].p) >> 4, 0, sum) / sum; if (g > 0) lasten(c->zelle, (u32)g, 255, ST_UNTEN, 0); } for (j = 0; j < n; j++) if (neu[j] == c->zelle) break; if (j == n && n < 4) neu[n++] = c->zelle; } }
  for (i = 0; i < Z.np; i++) { const Kontakt *c = &Z.k[KOE_KONTAKTE + i]; K *u; s32 g; if (c->ax != 1 || (c->s > 0 ? c->a : c->b) != ki) continue;
    u = &S.k[c->s > 0 ? c->b : c->a]; g = gew * klemme(ab(c->d[0].p) >> 4, 0, sum) / sum; if (!u->nauf) { if (u->zustand != KOE_RUHT) u->traegt = (u16)klemme(u->traegt + g, 0, 60000); continue; }
    for (j = 0; j < u->nauf; j++) if (S.wem[u->auf[j]] == STEHT && g >= u->nauf) lasten(u->auf[j], (u32)(g / u->nauf), 255, ST_UNTEN, 0); }
  if (!alt) { for (i = 0; i < n; i++) k->auf[i] = neu[i]; k->nauf = (u8)n; } k->traegt = 0;
}

static int bricht(int ki) { int i; if (S.k[ki].n <= KOE_KLOTZ) return 0; if (S.j.phase && S.j.a.k == ki && S.j.a.art) return 1; for (i = 0; i < 4; i++) if (S.auf[i].art && S.auf[i].k == ki) return 1; return 0; }      /* wird gerade geteilt: das dauert auf der PS1 bis zu 1 s, so lange schlaeft es nicht ein */
/* ---- Bewegen, Ruhe, Zerfall ------------------------------------------------------------------------ */
static void bewegen(int ki) {
  K *k = &S.k[ki]; int i; s32 r, s; for (i = 0; i < Z.anz[ki]; i++) { Kontakt *c = &Z.k[Z.erst[ki] + i]; KoePunkt *p = &k->p[c->pi]; p->pn = (s16)klemme(c->d[0].p, -3 * KOE_G, 3 * KOE_G); p->p1 = (s16)klemme(c->d[1].p, -2 * KOE_G, 2 * KOE_G); p->p2 = (s16)klemme(c->d[2].p, -2 * KOE_G, 2 * KOE_G); }
  r = (ab(k->w[0]) + ab(k->w[1]) + ab(k->w[2])) >> 2; s = ab(k->v[0]) + ab(k->v[1]) + ab(k->v[2]) + (r >> 4) * (k->radius >> 4);
  k->tempo = (u16)(s > 65535 ? 65535 : s); { int c = (T_KOERPER + k->np * T_DREHEN + Z.voll[ki] * T_PUNKT + Z.anz[ki] * T_KONTAKT + Z.paare[ki] * T_PAAR + Z.pt[ki] * T_PRUEF) >> 8; k->kosten = (u8)(c > 255 ? 255 : c); }
  if (k->still) k->still--; if (k->bruchpause) k->bruchpause--;
  if (k->gestuetzt) { s32 g = S.tick - S.letzt > KOE_GEDULD ? 4000 : 700 + k->lager * 6;      /* seit 8 s nichts Neues: frueher anhalten, sonst knarrt ein grosser Haufen minutenlang */
    if (KOE_KANTE && k->n > KOE_KLOTZ && !Z.gelenk[ki] && k->R[1][1] < KOE_VORN && k->riss < KOE_MUERBE && ((S.tick + (u32)ki) & 7) == 1) k->riss = (u8)(k->riss + KOE_KANTE);      /* ein grosser Klotz auf der Kante reisst unter dem eigenen Gewicht */
    if (k->lager < 255 && s < 9000) k->lager++;
    if (k->gestuetzt == 2 && s < g && !k->unruhe) { for (i = 0; i < 3; i++) { k->v[i] -= k->v[i] >> 2; k->w[i] -= k->w[i] >> 2; }
      if (k->ruhe == 7 && k->n > KOE_KLOTZ && k->riss < KOE_MUERBE) { if (((S.tick + (u32)ki) & 7) == 4) k->riss = (u8)(k->riss + 3); }      /* ein grosser Klotz knackt nach: jede Runde haelt er weniger, bis er bricht oder wirklich fest liegt */
      else if (k->ruhe >= 7 && bricht(ki)) {} else if (++k->ruhe > 7) { ruhen: hinlegen(ki); for (i = 0; i < 3; i++) k->v[i] = k->w[i] = 0; k->zustand = KOE_RUHT; k->alter = 0; k->ruhe = 0; ereignis(KOE_E_RUHT, ki, (u32)k->masse, k->stoff, k->pos, k->n); return; } }
    else { k->ruhe = 0;
      if (k->gestuetzt == 1 && !k->rutsch && s < 60 && ++k->klemmt > 12) { k->rutsch = 30; k->klemmt = 0; }          /* haengt nur noch durch Reibung: loslassen */
      if (k->lager > KOE_BREMSE_AB && !Z.gelenk[ki]) for (i = 0; i < 3; i++) { int d = k->lager > KOE_GEDULD / 2 ? KOE_BREMSE - 1 : KOE_BREMSE; k->v[i] -= k->v[i] >> d; k->w[i] -= k->w[i] >> d; } }       /* Rollen und Kreiseln laeuft sich tot */
    if (k->rutsch) k->rutsch--;
    if (k->lager > KOE_GEDULD && k->n > KOE_KLOTZ && k->riss < KOE_MUERBE) { if (((S.tick + (u32)ki) & 7) == 4) k->riss = (u8)(k->riss + 3); }      /* auch wer nur noch zittert, bricht erst auseinander */
    else if (k->lager > KOE_GEDULD) { if (bricht(ki) && k->lager < 255) {} else if (k->n > 20 && k->gestuetzt == 2) goto ruhen; else if (k->n <= 20 || k->lager > KOE_GEDULD * 5 / 4) { koe_zerbroeseln((u8)ki); return; } }      /* zittert zu lange: grosse Stuecke anhalten, sobald sie sicher liegen */
  } else { k->ruhe = 0; if (s > 12000) { k->lager = 0; last_ab(k); } }      /* faellt wirklich: die Geduld beginnt neu */
  for (i = 0; i < 3; i++) { s32 q = Z.schub[ki][i]; k->v[i] = klemme(k->v[i], -60000, 60000); k->w[i] = klemme(k->w[i], -k->wmax, k->wmax); k->pos[i] += (k->v[i]) + q; }
  drehmatrix(k);
  if (Z.schub[ki][1] == 6144) { k->w[0] -= k->w[0] >> 2; k->w[1] -= k->w[1] >> 2; k->w[2] -= k->w[2] >> 2; if (k->v[1] < 0) k->v[1] -= k->v[1] >> 2; }     /* steckt tief: abbremsen, bis es heraus ist */
  vorbereiten(ki); if (k->alter > 900 || k->pos[1] < -8 * 65536) koe_zerbroeseln((u8)ki);
}
void koe_zerbroeseln(u8 k) { if (k < KOE_KOERPER && S.k[k].zustand >= KOE_WACHT && S.k[k].zustand != KOE_ZERFAELLT) { wecken_um(S.k[k].unten, S.k[k].oben); last_ab(&S.k[k]); S.k[k].zustand = KOE_ZERFAELLT; S.k[k].lauf = 0; } }
static void zerfall(int ki, int n) {            /* von unten nach oben, in Portionen */
  K *k = &S.k[ki]; int y0 = k->R[1][1] >= 0, w0 = k->hi[0] - k->lo[0] + 1, w1 = k->hi[1] - k->lo[1] + 1, w2 = k->hi[2] - k->lo[2] + 1, voll = w0 * w1 * w2, leer = 0;
  while (n > 0) { int t, x, y, z, c; if (k->lauf >= voll) { ereignis(KOE_E_SCHUTT, ki, (u32)k->masse, k->stoff, k->pos, k->n); koerper_leer(k); return; }
    t = k->lauf++; y = t / (w0 * w2); t -= y * w0 * w2; z = t / w0; x = t - z * w0; if (!y0) y = w1 - 1 - y; c = KOE_IDX(x + k->lo[0], y + k->lo[1], z + k->lo[2]); if (S.wem[c] != ki + 2) { if (++leer == 8) { leer = 0; n--; } continue; }
    n--; los(k, c, 0); }
}
static void brocken_schritt(void) {
  int i, j; for (i = 0; i < KOE_BROCKEN; i++) { KoeBrocken *b = &S.b[i]; int cx, cy, cz, h, st; s32 p1, bo; if (!b->art) continue;
    if (b->alter < 255) b->alter++;
    if (b->art == 2) { if ((i + (int)S.tick) & 3) continue; if (!steht(b->pos[0] >> 16, (b->pos[1] >> 16) - 1, b->pos[2] >> 16)) { b->art = 1; b->alter = 0; } continue; }
    j = b->v[1] - (KOE_G / 4); if (j < -14500) j = -14500; b->v[1] = (s16)j;
    { s32 nx = b->pos[0] + (b->v[0] * 4), nz = b->pos[2] + (b->v[2] * 4); if (steht(nx >> 16, b->pos[1] >> 16, nz >> 16) && !steht(b->pos[0] >> 16, b->pos[1] >> 16, b->pos[2] >> 16)) { b->v[0] = (s16)(-b->v[0] / 4); b->v[2] = (s16)(-b->v[2] / 4); } else { b->pos[0] = nx; b->pos[2] = nz; } }
    p1 = b->pos[1] + (b->v[1] * 4); cx = b->pos[0] >> 16; cz = b->pos[2] >> 16; cy = (p1 - 32768) >> 16; h = schutt_bei(cx, cz) * 4096; st = 0; bo = h + 26000;
    if (cy >= 0 && steht(cx, cy, cz)) { s32 o = (cy + 1) * 65536 + 32768; if (!steht(cx, cy + 1, cz)) { bo = o; st = 1; } else if (b->alter < 3 && !steht(cx, cy + 2, cz)) { bo = o + 65536; cy++; st = 1; } }
    b->pos[1] = p1; if (p1 > bo) continue;
    if (b->v[1] > 0) continue;
    if (b->v[1] < -3000 && b->alter < 200) { b->pos[1] = bo; if (b->v[1] < -5000 && ((u32)i & 3) == (S.tick & 3)) ereignis(KOE_E_BROCKEN, i, (u32)-b->v[1] >> 8, b->stoff, b->pos, 1); b->v[1] = (s16)(-b->v[1] >> (b->stoff == ST_HOLZ ? 2 : 3)); b->v[0] = (s16)(b->v[0] / 2); b->v[2] = (s16)(b->v[2] / 2); continue; }
    if (st) { b->pos[1] = bo; b->art = 2; b->v[0] = b->v[1] = b->v[2] = 0; lasten(KOE_IDX(cx, cy, cz), ST_STOFF[b->stoff].gewicht, 255, ST_UNTEN, 0); continue; }
    ablegen(b->pos[0], b->pos[2], b->stoff); b->art = 0; S.z.brocken--;
  }
}

/* ---- Schnittstelle ----------------------------------------------------------------------------------- */
void koe_start(void) { u8 *p = (u8 *)&S; for (u32 i = 0; i < sizeof S; i++) p[i] = 0; S.an_k = 255; for (int i = 0; i < KOE_KOERPER; i++) S.k[i].eltern = 255; }
void koe_steht(u16 c, u8 st) { if (c < KOE_ZELLEN && st && st < ST_STOFFE) { int y = c / KOE_LAGE + 1; S.wem[c] = STEHT; S.stoff[c] = st; if (y > S.hoch) S.hoch = (u8)y; if (y > S.saeule[c % KOE_LAGE]) { S.saeule[c % KOE_LAGE] = (u8)y; ringsum(c % KOE_LAGE); } } }
void koe_weg(u16 c) {
  int x, y, z; if (c >= KOE_ZELLEN || S.wem[c] != STEHT) return; xyz(c, &x, &y, &z); S.wem[c] = 0; saeule_neu(c); S.letzt = S.tick;
  { s32 u[3] = {x * 65536, y * 65536, z * 65536}, o[3] = {(x + 1) * 65536, (y + 1) * 65536 + 8192, (z + 1) * 65536}; wecken_um(u, o); }
}
u8 koe_neu(void) {
  int p, i; K *k; if (S.an_k != 255) return 255; p = platz(); if (p < 0) return 255;
  k = &S.k[p]; koerper_leer(k); k->zustand = KOE_BAUT; k->halten = 1; for (i = 0; i < 3; i++) { k->R[i][i] = 16384; k->unten[i] = 0x7f000000; k->oben[i] = -0x7f000000; } k->fein[0] = k->fein[4] = 1 << 20; S.an_k = (u8)p; summe_leer(&S.an); return (u8)p;
}
void koe_neu_block(u16 c) {
  int x, y, z; if (S.an_k == 255 || c >= KOE_ZELLEN || S.wem[c] != STEHT) return; xyz(c, &x, &y, &z); S.wem[c] = (u8)(S.an_k + 2); saeule_neu(c); summe_dazu(&S.an, x, y, z, S.stoff[c]);
}
void koe_neu_fertig(s8 kx, s8 kz, u8 kippt) {
  K *k; int i; if (S.an_k == 255) return; k = &S.k[S.an_k]; if (!S.an.n) { koerper_leer(k); S.an_k = 255; return; }
  S.letzt = S.tick; eigenschaften(k, &S.an); k->eltern = 255; k->halten = 0; for (i = 0; i < 3; i++) { k->pos[i] = k->cm[i] * 64; k->unten[i] = k->lo[i] * 65536; k->oben[i] = (k->hi[i] + 1) * 65536; }
  k->gedreht = k->rest = 9999; k->kx = kx; k->kz = kz; k->treib = kippt ? 90 : 0; S.an_k = 255;
  { s32 o[3] = {k->oben[0], k->oben[1] + 8192, k->oben[2]}; wecken_um(k->unten, o); }      /* was auf dem stehenden Haus schlief, liegt jetzt auf einem Stueck, das faellt: wecken, sonst bleibt es in der Luft haengen */
}
/* Das eben uebergebene Stueck k kippt um diese Fuesse. Vor koe_neu_fertig rufen, je Fuss einmal */
void koe_fuss(u8 k, u16 c) {
  int i, g = -1; if (k >= KOE_KOERPER || c >= KOE_ZELLEN) return; for (i = 0; i < KOE_GELENKE; i++) { if (S.gel[i].an && S.gel[i].k == k) { g = i; break; } if (!S.gel[i].an) g = i; }
  if (g < 0) return; if (!S.gel[g].an) { S.gel[g].an = 1; S.gel[g].k = k; S.gel[g].n = S.gel[g].alt = S.gel[g].luft = S.gel[g].auf = S.gel[g].mahlt = 0; } if (S.gel[g].n < KOE_FUESSE) S.gel[g].z[S.gel[g].n++] = c;
}
void koe_halten(u8 k, u8 an) { if (k < KOE_KOERPER && !(S.k[k].zustand == KOE_BAUT && (k == S.an_k || S.k[k].eltern != 255))) S.k[k].halten = an; }      /* Stuecke, die gerade erst entstehen, haelt das Modul selbst */
void koe_anstoss(u8 i, const s32 dv[3], const s32 dw[3]) {
  K *k; if (i >= KOE_KOERPER) return; k = &S.k[i]; if (k->zustand == KOE_RUHT) wecken(i); if (k->zustand != KOE_WACHT && k->zustand != KOE_BAUT) return; k->lager = 0; S.letzt = S.tick;
  for (int j = 0; j < 3; j++) { k->v[j] = klemme(k->v[j] + klemme(dv[j], -60000, 60000), -60000, 60000); k->w[j] = klemme(k->w[j] + klemme(dw[j], -45056, 45056), -k->wmax, k->wmax); }
}
void koe_druck(const s32 ort[3], u8 radius, s32 staerke) {
  int i, j; s32 R2 = radius * 16; S.letzt = S.tick; for (i = 0; i < KOE_KOERPER + KOE_BROCKEN; i++) { s32 d[3], q = 0, f; K *k = i < KOE_KOERPER ? &S.k[i] : 0; KoeBrocken *b = k ? 0 : &S.b[i - KOE_KOERPER]; if (k ? k->zustand != KOE_WACHT && k->zustand != KOE_RUHT : b->art != 1) continue;
    for (j = 0; j < 3; j++) { d[j] = ((k ? k->pos[j] : b->pos[j]) - ort[j]) >> 12; q += ab(d[j]) > 1000 ? 1000000 : d[j] * d[j]; } if (q >= R2 * R2) continue;
    if (k) { if (k->zustand == KOE_RUHT) wecken(i); k->lager = 0; } f = 16; while (f * f < q) f += 8; { s32 st = staerke * (R2 - (f < R2 ? f : R2)) / R2; if (k) st = st * 24 / (24 + k->n); for (j = 0; j < 3; j++) { s32 v = d[j] * (st >> 4) / f * 16; if (k) k->v[j] = klemme(k->v[j] + v, -60000, 60000); else b->v[j] = (s16)klemme(b->v[j] + (v >> 2), -14500, 14500); } } }
}
/* Wer ist dran? Schnelle und Stuecke ohne Halt immer. Langsame, die aufliegen, reihum, soweit die Rechenzeit reicht:
   sie stehen fuer diesen Tick still und gelten den anderen als fest. Rueckgabe: Takte, die fuer das Teilen bleiben.
   Aus Zeitnot zerfaellt nur, was schon etwas beruehrt: in der Luft saehe man es. */
static s32 einteilen(int *wach) {
  s32 t = KOE_TAKTE - KOE_TEILTAKTE - T_FEST - (s32)S.z.brocken * T_BROCKEN, muss = 0; int i, n, letzter = S.reihum, klein = -1;
  for (i = 0; i < KOE_KOERPER; i++) { K *k = &S.k[i]; Z.aus[i] = 0; if (!WACH(k)) continue; if (k->alter < 65535) k->alter++; if ((k->gestuetzt || KOE_REIHUM) && k->tempo < 2500 && !k->treib) { Z.aus[i] = 1; continue; }      /* auch wer gerade geweckt wurde, wartet auf der PS1 ein paar Ticks, bis er dran ist */ muss += k->kosten * 256; if (k->n <= 16 && (k->gestuetzt || k->still) && (klein < 0 || k->n < S.k[klein].n)) klein = i; }
  t -= muss; Z.knapp = t < 0; if (t < -KOE_TEILTAKTE && klein >= 0) koe_zerbroeseln((u8)klein);
  for (n = 0, i = S.reihum; n < KOE_KOERPER; n++) { if (++i >= KOE_KOERPER) i = 0; if (!WACH(&S.k[i]) || !Z.aus[i]) continue; if (S.k[i].kosten * 256 > t && letzter != S.reihum) break; t -= S.k[i].kosten * 256; Z.aus[i] = 0; letzter = i; if (t < 0) break; }
  S.reihum = (u8)letzter; for (*wach = 0, i = 0; i < KOE_KOERPER; i++) *wach += DRAN(i);
  t += KOE_TEILTAKTE; return t < KOE_TEILTAKTE / 2 ? KOE_TEILTAKTE / 2 : t;
}
/* Zeitlupe: zwei Aufrufe mit 1 sind zusammen genau ein Schritt mit 0. Der erste rechnet, der zweite tut nichts; dazwischen zeigt koe_lage() die Mitte. */
u8 koe_halb(void) { return S.halb; }
void koe_lage(u8 k, s32 pos[3], s16 R[3][3]) {
  const K *q = &S.k[k]; int i, j; u8 h = S.halb && (q->zustand == KOE_WACHT || q->zustand == KOE_RUHT);
  for (i = 0; i < 3; i++) if (S.lage[k].cm[i] != q->cm[i]) h = 0;      /* neu oder zerbrochen: keine alte Lage */
  for (i = 0; i < 3; i++) { pos[i] = h ? (q->pos[i] >> 1) + (S.lage[k].pos[i] >> 1) : q->pos[i]; for (j = 0; j < 3; j++) R[i][j] = h ? (s16)((q->R[i][j] + S.lage[k].R[i][j]) >> 1) : q->R[i][j]; }
}
void koe_tick(u8 lupe) {
  int i, wach = 0, leer = 0; s32 frei;
  if (lupe && S.halb) { S.halb = 0; return; } S.halb = lupe != 0;
  if (lupe) for (i = 0; i < KOE_KOERPER; i++) { int j; for (j = 0; j < 9; j++) { S.lage[i].pos[j / 3] = S.k[i].pos[j / 3]; S.lage[i].cm[j / 3] = WACH(&S.k[i]) || S.k[i].zustand == KOE_RUHT ? S.k[i].cm[j / 3] : -1; S.lage[i].R[j / 3][j % 3] = S.k[i].R[j / 3][j % 3]; } }
#ifdef KOE_GIFT                                  /* Pruefung: Zwischenwerte duerfen nie von einem Tick in den naechsten wirken */
  for (u32 q = 0; q < sizeof Z; q++) ((u8 *)&Z)[q] = (u8)(KOE_GIFT + q * 7);
#endif
  S.tick++; Z.n = Z.np = Z.punkte = Z.tests = Z.nab = 0;
  for (i = 0; i < KOE_KOERPER; i++) { Z.anz[i] = Z.paare[i] = Z.nah[i] = Z.pt[i] = Z.voll[i] = 0; Z.schub[i][0] = Z.schub[i][1] = Z.schub[i][2] = 0; wach += WACH(&S.k[i]); leer += S.k[i].zustand == KOE_FREI; }
  for (i = 0; i < KOE_KOERPER; i++) Z.gelenk[i] = 0; for (i = 0; i < KOE_GELENKE; i++) if (S.gel[i].an) { if (S.k[S.gel[i].k].zustand == KOE_WACHT) Z.gelenk[S.gel[i].k] = (u8)(i + 1); else if (S.k[S.gel[i].k].zustand != KOE_BAUT) S.gel[i].an = 0; }
  frei = einteilen(&wach); Z.wach = wach; Z.offen = 0; for (i = 0; i < KOE_KOERPER; i++) if (DRAN(i)) Z.offen += Z.nah[i] = !fliegt(&S.k[i]);
  while (Z.offen > KOE_KONTAKTE / 3) { int b = -1; for (i = 0; i < KOE_KOERPER; i++) if (DRAN(i) && Z.nah[i] && (S.k[i].gestuetzt || S.k[i].still) && (b < 0 || S.k[i].n < S.k[b].n)) b = i; if (b < 0) break; koe_zerbroeseln((u8)b); wach--; Z.offen--; }   /* zu viele am Boden: das kleinste zerfaellt */
  for (i = 0; i < KOE_KOERPER; i++) { K *k = &S.k[i]; if (k->zustand == KOE_RUHT && k->alter < 65535) { k->alter++; if (k->n <= KOE_KLEIN && k->alter > 20 && leer < KOE_KOERPER / 4) { koe_zerbroeseln((u8)i); leer++; } }      /* erst wenn die Plaetze knapp werden: liegende Stuecke sollen nicht grundlos zerfallen */
    if (!DRAN(i)) continue;
    k->v[1] -= KOE_G;
    if (k->treib) { s32 h = (k->w[2] * k->kx - k->w[0] * k->kz) >> 7; k->treib--; if (h > -900 && h < 900) { k->w[2] -= k->kx * 12 >> 6; k->w[0] += k->kz * 12 >> 6; } }
    Z.alt[i][0] = k->v[0]; Z.alt[i][1] = k->v[1]; Z.alt[i][2] = k->v[2]; Z.alt[i][3] = k->w[0]; Z.alt[i][4] = k->w[1]; Z.alt[i][5] = k->w[2];
    if (k->unten[1] < 100000 && k->tempo > 200) tiefster(i, (k->hi[0] - k->lo[0] + 1) * (k->hi[1] - k->lo[1] + 1) * (k->hi[2] - k->lo[2] + 1) > 250);
    if (k->n > 8 && (Z.nah[i] || k->gestuetzt)) { int p = KOE_GROSS ? 16 : k->n > 60 ? 5 : 2;
      if (k->n > 30 && k->tempo > 2500 && frei > KOE_TEILTAKTE + 48 * T_PROBE) { p += KOE_GROSS ? 60 : 24; frei -= 24 * T_PROBE; }       /* grosses Stueck im Fall und Zeit uebrig: genauer hinsehen */
      umlauf(i, Z.knapp && !KOE_GROSS ? (p + 1) / 2 : p); } if (Z.nah[i]) welt_kontakte(i); if (Z.gelenk[i]) gelenk(i); }
  if (wach) { paare_finden();
    for (int r = 0; r < 2; r++) { if (Z.np) { loese_paare(!KOE_GROSS && r); if (KOE_GROSS) loese_paare(0); } else if (!r) continue;
      for (i = 0; i < KOE_KOERPER; i++) if (Z.anz[i]) loese_welt(i, Z.np ? (r ? KOE_RUNDEN - 1 : 1) : KOE_RUNDEN); }
    if (Z.np) loese_stapel();
    for (i = 0; i < KOE_KOERPER; i++) if (DRAN(i)) folgen(i);
    for (i = 0; i < KOE_KOERPER; i++) if (DRAN(i)) bewegen(i);
    nachsehen(); }
  for (i = 0; i < Z.nab; i++) abplatzen(Z.ab[i].k, Z.ab[i].zelle);
  for (i = 0; i < Z.nab; i++) { int j; for (j = i + 1; j < Z.nab && Z.ab[j].k != Z.ab[i].k; j++) { } if (j == Z.nab && WACH(&S.k[Z.ab[i].k]) && S.k[Z.ab[i].k].rest == 9999) vorbereiten(Z.ab[i].k); }      /* je Stueck nur einmal */
  brocken_schritt();
#if !KOE_GROSS
  anhaeufen();
#endif
  { s32 t = KOE_TAKTE - bisher(); koe_voll = t < 0; if (t < frei) frei = t; if (frei < KOE_TEILTAKTE / 3) frei = KOE_TEILTAKTE / 3; }      /* jetzt sind die wirklichen Zahlen bekannt */
  arbeiten((int)(frei / 32));                   /* eine Einheit = 32 Takte */
  for (i = 0; i < KOE_KOERPER; i++) if (S.k[i].zustand == KOE_ZERFAELLT) { koe_voll = 1; zerfall(i, KOE_GROSS ? 64 : 20); break; }
}
const KoeKoerper *koe_koerper(u8 k) { return &S.k[k]; }
const KoeBrocken *koe_brocken(u16 i) { return &S.b[i]; }
u8 koe_wem(u16 c) { return S.wem[c]; }
u8 koe_stoff(u16 c) { return S.wem[c] ? S.stoff[c] : ST_LEER; }
u8 koe_schutt(s16 x, s16 z) { return (u8)schutt_bei(x, z); }
u8 koe_ereignis(KoeEreignis *e) { if (!S.en) return 0; *e = S.e[S.ea]; S.ea = (S.ea + 1) & 31; S.en--; return 1; }
u8 koe_last(KoeLast *l) { if (!S.ln) return 0; *l = S.l[S.la]; S.la = (S.la + 1) & 15; S.ln--; return 1; }
void *koe_zustand(u32 *g) { *g = sizeof S; return &S; }
#if KOE_GROSS
const KoeZaehler *koe_zaehler(void) { return &S.z; }
#else
const KoeZaehler *koe_zaehler(void) { static KoeZaehler q; q = S.z; q.schutt += S.ha_n; return &q; }      /* die Wartenden zaehlen schon als Schutt */
#endif
