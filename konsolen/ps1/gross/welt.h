/* Bruchlast PS1: gemeinsame Typen. Masse der Anzeige: 1 Block = 64 Einheiten, y zeigt nach unten.
   Drei Raster mit denselben 24x12x12 Zellen: Statik und Koerper zaehlen dicht (c24), die Anzeige mit Rand (PI). */
#ifndef WELT_H
#define WELT_H
#include "ps1.h"
#include "koerper.h"                         /* bindet statik.h ein */
#define NI __attribute__((noinline))
#define KALT __attribute__((noinline, optimize("Os"), section(".kalt")))     /* selten gebraucht: ganz ans Ende, siehe platte/ps1.ld */
enum { NX = 24, NY = 12, NZ = 12, NC = NX * NY * NZ, PX = NX + 2, PZ = NZ + 2, PY = NY + 2, PN = PX * PZ * PY, EX = NX + 1, EZ = NZ + 1, EN = EX * EZ * (NY + 1),
       B = 64, MX = 8, MZ = 6, OTN = 128, LKN = 52, MAXFL = 3000, STR = 13, PAKETVERSATZ = MAXFL * STR * 4, MAXK = KOE_KOERPER + 1, ECKEN_H = 3300, ECKEN_K = 4800,
       FORT = 255 };                         /* zu[c] == FORT: Block ist weg, die Anzeige raeumt ihn noch ab */
#define PI(x, y, z) ((x) + 1 + PX * ((z) + 1 + PZ * ((y) + 1)))
#define EI(x, y, z) ((x) + EX * ((z) + EZ * (y)))
#define KX(c) (koord[c] & 255)
#define KY(c) (koord[c] >> 8 & 255)
#define KZ(c) (koord[c] >> 16 & 255)

typedef struct Fl { u16 e[4]; union { struct { u8 x, y, z, gt; }; u32 ort; }; struct Fl *n, *v; u32 *p; u8 a[4]; u8 d, art, stufe, k; } Fl;   /* 32 Byte; stufe: Bit 0-1 Riss, ab Bit 4 Lastfarbe + 1 */
enum { LISTEN = 22 };                        /* sechs Richtungen, dahinter 16 Neigungsklassen (kleid.h) */
typedef struct {
    Fl *l[LISTEN];
    SVek *ecke; u32 *xy; u16 nk, platz, marke, leck;   /* leck: Ecken, die keine Flaeche mehr hat */
    s16 F[3][3];                             /* Drehung, 14 Bit, Achsen der Anzeige */
    s32 pos[3];                              /* Schwerpunkt, 1/256 Einheit */
    s16 s[3], halb[3];
    u8 lo[3], hi[3]; u16 z0, nz, n_alt; const u32 *fz[LISTEN]; u8 da, offen, alter, ruht, beben;   /* offen: so viele Auftraege der Anzeige haengen daran */
} K;                                         /* koerper[0] = alles, was steht; koerper[i + 1] = Koerper i der Physik */

extern u8 stoff[PN], heil[PN], bes[PN], zu[PN], riss[PN], luft[PN], zl[PN]; extern u32 koord[PN], voll[NY + 2][NZ];
extern u16 fl_nr[PN][6], zliste[NC], nach_pi[NC], nach_c24[PN]; extern K koerper[MAXK]; extern Fl fl[MAXFL];
extern const s16 DO[6];
extern volatile u32 n_flaechen, n_sicht, n_frei, n_warten, n_aend, n_ecken_k;
extern u32 *frei; extern Mat Rm; extern s32 cam[3], T[3]; extern int ccx, ccy, ccz;
extern volatile u32 bild_nr, laedt;

#ifdef STOPPEN                               /* Messbau: Takte je Teil des Bildes, dazu die Werte des teuersten Bildes (haupt.c) */
extern volatile u32 s_teil[28]; extern Zeit s_t;
#define S_START s_t = zeit();
#define S_(n) { Zeit z_ = zeit(); s_teil[n] = takte(s_t, z_); s_t = z_; }
#else
#define S_START
#define S_(n)
#endif
extern int kam_ruht;                         /* seit dieser Puffer zuletzt gemalt wurde, steht die Kamera: Schirmpunkte ruhender Dinge gelten noch */
void kamera_merken_(int b);
extern u32 kern_spitze; extern int knapp, eilig, grossknall;                            /* haupt.c: in diesem Bild ist die Zeit knapp */

/* haus.c: Bauplaene laden, Kern, Koerper und Anzeige gemeinsam fuellen */
void haus_laden(int nr, int stand);         /* stand 1: Zug zurueck */
typedef struct { u8 x0, x1, y0, y1, z0, z1; } Kasten; enum { KASTEN = 8 }; extern Kasten kasten_[KASTEN]; extern int kasten_n;
extern volatile u32 heil_masse, laden_ticks; extern u8 nachbar[PN];

/* gitter.c */
void gitter_leeren(void);
void gitter_flaechen(void);
void farben_bauen(void);
void zelle_weg(int c);
void umfeld_kasten(int x0, int x1, int y0, int y1, int z0, int z1);
extern int sammeln, lastsicht;
void riss_setzen(int c, int stufe);
void zelle_melden(int c, u32 maske);
void luft_oeffnen(int c);
void flaechen_arbeit(int hoechstens);
u32  flaechen_stand(void);                   /* Marke fuer flaechen_fertig */
int  flaechen_fertig(u32 marke);
void licht_runde(int wieviele);
void last_runde(int wieviele);
void pakete_nachziehen(int b);
void ecken_start(K *k, int erwartet);
void ecken_sparen(K *k);
int  umbuchen(K *k, int von, int wieviele);
void haus_ecken_ruecken(int n);
void koerper_leeren(K *k);
void hang_runde(int voll_);                    /* Durchhang und Zittern, nur Optik */
void hang_still(void);
void nah_runde(int n);                       /* feine Kacheln, sobald die Kamera nah ist: n Flaechen je Bild umstellen */
int  bricht_bei(int c);                      /* liegt der Block an einer Bruchkante? */
void ecke_welt(int x, int y, int z, s32 *p);   /* wo eine Rasterecke des Hauses gerade zu sehen ist */
void koerper_licht(K *k);
void koepfe_start(int b);
void koepfe_ende(int b);
extern const u32 *listenkopf[2];
void haus_malen(int b);
void koerper_malen(K *k, int b);
#define SPAD_KOEPFE ((u32 *)0x1f800000)
#define SPAD_FREI   ((u32 *)0x1f800310)       /* 240 Byte fuer kurze Zwischenwerte beim Zeichnen */
/* Fach eines Weltpunkts: Summe der Zellabstaende zur Kamera */
static inline __attribute__((always_inline)) u32 *fach(s32 x, s32 y, s32 z, int naeher) {
    s32 a = (x >> 6) + MX - ccx, b = (-y >> 6) - ccy, c = (z >> 6) + MZ - ccz; if (a < 0) a = -a; if (b < 0) b = -b; if (c < 0) c = -c;
    s32 n = a + b + c + 3 - naeher; return SPAD_KOEPFE + (n < 2 ? 2 : n > OTN - 4 ? OTN - 4 : n);
}
static inline void ein(u32 *o, u32 *p, u32 w) { p[0] = w << 24 | *o; *o = (u32)p & 0xffffff; }

/* licht.c */
void licht_start(void);
void licht_auftrag(void);
void licht_hochladen(void);
void schatten_malen(u32 *o);
extern volatile int licht_neu;
int  belegt_bei(s32 x, s32 y, s32 z);         /* steht oder liegt dort ein Block? auch in Bruchstuecken, Stand des letzten Lichtlaufs */

/* effekte.c */
void effekte_laden(void);
void effekte_leeren(void);
void last_blinken(void);
void effekte_bewegen(int dt);
void himmel_malen(u32 *o, int b, int wx, int wy);
void boden_malen(u32 *o, int b);
void staub_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int r, int farbe);
void staub_malen(void);
void sturzwelle(s32 x, s32 y, s32 z, int hx, int hz, int staerke, int farbe);     /* Staubwalze rund um eine Grundflaeche, laeuft ueber mehrere Bilder */
void umriss(const K *k, s32 *hx, s32 *hz);
void truemmer_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int st, int klein);
void truemmer_abgleich(void);                /* lose Bloecke der Koerperphysik -> sichtbare Truemmer */
void truemmer_malen(int b);
void haufen_runde(void);
void haufen_malen(int b);
void splitter_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, u32 farbe, int n);
void splitter_malen(void);
void welle_start(s32 x, s32 y, s32 z);
void welle_malen(u32 *o, int b);
void blitz_malen(u32 *o);
void dinge_malen(int b);
void sprite(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int uw, int vh, int pal, u32 farbe, int misch, int seite);
void linie(u32 *o, u32 a, u32 b, u32 farbe);
void kasten(u32 *o, int x, int y, int w, int h, u32 farbe);
int  punkt(s32 x, s32 y, s32 z, u32 *xy);
int  hoehe_bei(s32 x, s32 y, s32 z);
extern volatile u32 n_staub, n_staub_px, n_truemmer, n_haufen; extern int wackel, blitz, welle_an;

/* wucht.c: Lichtscheine, Funken, Bewehrung, Lichtbahnen, Dunst, Flammen, Nachrieseln */
void schein_neu(s32 x, s32 y, s32 z, int r, int dauer, u32 farbe);
void funken_neu(s32 x, s32 y, s32 z, s32 vx, s32 vy, s32 vz, int weit, int n);
void eisen_neu(int flaeche);
void eisen_malen(int kn, u32 *kopf, const u8 *tab);
void wucht_malen(u32 *vorn);
void wucht_schritt(void);
void wucht_leeren(void);
extern int ausklang;

/* bruecke.c: Statik <-> Koerper <-> Anzeige */
void bruecke_start(int plan, const u8 *bau, int stand);
void bruecke_sichern(void);                  /* vor einem Eingriff: Zustand fuer den Zug zurueck, rund 85 KB kopieren */
int  bruecke_kann_zurueck(void);
void bruecke_vor(void);                      /* nach den Eingriffen: Bruchstuecke holen, Koerper rechnen, Lasten melden, Anzeige nachfuehren */
void bruecke_statik(void);                   /* am Bildende: st_tick */
int  schlagen(int c, int richtung, int energie);          /* Treffer auf eine Zelle der Anzeige; auch Nachbar */
int  sprengen(int c, int radius_halb, int energie);
int  greifbar(int c);                        /* kann ein Werkzeug diesen Block treffen? */
void block_ort(int c, const s32 *l, s32 *w);
extern u32 takt_ab;                          /* Bildnummer, bei der die Rechnung begann (Schadensmodus: Zuendung) */
int  bruecke_ruht(void);
extern volatile u32 gefallen, nachbar_weg, nachbar_n, n_koerper, zeitlupe, stueck_groesse, stueck_max, uebergabe, statik_takte, statik_max, koerper_takte, koerper_max, n_stuecke, n_eingriffe, n_ereignisse[8];
extern volatile u32 schutt_menge, schutt_aussen, zaehlung; extern volatile s32 schutt_ox, schutt_oz, nb_ort;
extern volatile u32 n_flieger, still_bilder, ohne_koerper, einsturz, lupe_rest; extern int feuer_an;
extern int stillstand, anzeige_sparen, teilt, bodenschlag, es_rutscht, haus_lose, arbeitet_nicht;     /* arbeitet_nicht: Bilder, seit zuletzt etwas brannte, brach, knarrte oder fiel; es_rutscht: ein Stueck bewegt sich deutlich; haus_lose: ein geloestes Stueck, groesser als das halbe Haus, steht noch an seinem Platz */
 extern volatile u32 n_lasten, n_treffer, statik_ticks, stehend_masse, heil_boden, stueck_kx, stueck_kz, stueck_kippt, erstes_stueck;
#define ST_AE 6700

/* spiel.c: Kamera, Fadenkreuz, Werkzeuge */
enum { HAMMER, KANONE, LADUNG, MAXLAD = 12 };
void spiel_start(int plan);                  /* Haus laden, Vorrat auffuellen */
void spiel_schritt(u32 taste, u32 neu_, u32 los);          /* ein Bild mit Werkzeugen */
void spiel_weiter(int rechnen);              /* ein Bild ohne Werkzeuge; 0 = eingefroren (Pause) */
void spiel_malen(u32 *o);
int  spiel_zurueck(void);                    /* 0 = zu spaet */
int  spiel_ruht(void);
int  spiel_leer(void);                       /* nichts mehr da, womit man etwas tun koennte */
void knall_bild(int c, int gross);           /* Blitz, Staub, Funken, Druckwelle und Ton an der Zelle c; rechnet nichts */
void spiel_titelknall(void);                 /* zwei Ladungen an die vorderen Beine, danach entscheidet der Kern */
void kamera(void); int kamera_tasten(u32 ta); void kamera_merken(void); void regie_aus(int bilder); int regie_an(void);
extern volatile s32 winkel, abstand, hoehe, neig, fokus_x, fokus_z, zx, zy, vorrat[3], hilfe_getan;
extern volatile u32 plan_nr, kosten, zuendungen, frei_spiel, werkzeug, zuendstufe, zuend_halten, auf_ladung;
extern int ziel, lad_n, zuend, halte;
enum { H_LEICHT = 1, H_STARK = 2, H_KANONE = 4, H_LADUNG = 8, H_ZUEND = 16, H_LAST = 32, H_DREH = 64, H_WERKZEUG = 128, H_STUFE = 256, H_ZURUECK = 512, H_NEHMEN = 1024, H_NEIGEN = 2048 };
s32 zufall(s32 n);                           /* nur fuer die Optik, nie fuer Statik oder Koerper */
static inline s32 klemme(s32 v, s32 a, s32 b) { return v < a ? a : v > b ? b : v; }
static inline void mitte(int c, s32 *p) { p[0] = ((s32)KX(c) - MX) * B + 32; p[1] = -(s32)KY(c) * B - 32; p[2] = ((s32)KZ(c) - MZ) * B + 32; }
void welt_ort(const K *k, const s32 *lokal, s32 *w);

/* anzeige.c: Schrift, Zeichen, Platten, Zeiger. Was zuerst gemalt wird, liegt oben */
void anzeige_laden(void);
int  breite(const char *t, u32 n);
void schreibe(u32 *o, int x, int y, const char *t, u32 n, u32 farbe);
void mittig(u32 *o, int x, int y, const char *t, u32 n, u32 farbe);
int  gross_breite(const char *t);
void gross(u32 *o, int x, int y, const char *t, int kuehl, u32 farbe);          /* mittig um x */
void zeichen(u32 *o, int x, int y, int z, u32 farbe);
void tafel(u32 *o, int x, int y, int w, int h, u32 u, u32 v, int pal, int seite, u32 farbe);
void platte(u32 *o, int x, int y, int w, int h);
void dunkel(u32 *o, int x, int y, int w, int h, u32 farbe);  /* abziehen */
void schriftzug(u32 *o, int x, int y, u32 farbe);
void stempel(u32 *o, int mx, int my, const char *t);
extern volatile u32 sprache;
/* bild.c: alles, was ueber der Szene steht */
void oben_malen(u32 *o), oben_bild(u32 *o), frage(u32 *o);
/* szene.c: Sandbett, Absperrband, Feuer, Rahmen des Auftakts */
void sand_malen(u32 *o, u32 farbe);
void band_legen(void);                       /* Absperrband um die Baustelle, nach haus_laden */
void band_malen(void);
int  band_pruefen(int ende);                 /* reisst es? 1 = in diesem Augenblick. ende: mit dem Ergebnis, dann gilt die genaue Regel */
extern volatile u32 band_ab;
void rahmen_malen(int nr, int staerke, u32 farbe);

/* VRAM */
enum { VS_K = SEITE(320, 0, 0, 0), VS_D = SEITE(448, 0, 1, 0), VS_N = SEITE(384, 0, 0, 0), M_ADD = 1 << 5, M_SUB = 2 << 5,
       VS_Z = SEITE(512, 0, 0, 0), VS_T = SEITE(576, 0, 0, 0), PA_ZEICHEN = 0, PA_WARM, PA_KUEHL, PA_TITEL, PA_SAND, PA_FLAMME, PA_WERKZEUG,
       P_SCHATTEN = 0, P_WOLKEN, P_STADT, P_BAUM, P_SCHEIN, P_KUGEL, P_LADUNG, P_KNALL };
#define PALN(n) PALETTE(640 + ((n) % 24) * 16, (n) / 24)
#define PALD(n) PALETTE(640 + (n) * 16, 80)
#define PALA(n) PALETTE(640 + (n) * 16, 84)      /* anzeige.py */
#define PALL(klasse, stufe) PALETTE(640 + (((klasse) & 3) * 4 + (stufe)) * 16, 81 + ((klasse) >> 2))
#define PALS(tint, alter) PALETTE(640, ((tint) == 3 ? 96 : 32 + (tint) * 16) + (alter))      /* 0 Ziegelstaub, 1 Betonstaub, 2 Feuerball, 3 Rauch */
#endif
