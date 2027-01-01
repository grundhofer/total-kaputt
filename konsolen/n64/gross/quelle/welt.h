/* Anzeige N64: gemeinsame Daten. Raster 24x16x24 mit einem Rand aus Luft ringsum.
 * x nach rechts im Bild, y nach oben, z nach hinten (vorn = z 0). Die Anzeige liest den Spielkern, sie aendert ihn nie. */
#pragma once
#include <libdragon.h>
#include <t3d/t3d.h>
#include <t3d/tpx.h>
#include "messen.h"
#include "stoffe_daten.h"
#include "abriss.h"
#include "raum.h"
#include "zufuss_level.h"
#define FUSSHAUS (ab.haus >= ZF_AB)      /* Haus zum Hineingehen: innen eigene Stoffe, Treppen, helleres Licht */

enum { NX = 24, NY = 16, NZ = 24, RX = 28, RZ = 26, RY = 18, RN = RX * RZ * RY, E = 16, BILDER = 3 };
/* Index im Feld mit Rand; Koordinaten -1 bis N */
#define I(x, y, z) ((x) + 1 + RX * ((z) + 1 + RZ * ((y) + 1)))

enum { L_AUSSEN, L_ZIMMER1, L_ZIMMER2, L_ZIMMER3, L_ZIMMER4, L_BRUCH, L_ZAHL };                    /* Aussehen einer Luftzelle */

/* Bitzeilen: [y+1][z+1], Bit x+1. Mit T gedreht: [x+1][y+1], Bit z+1 */
typedef uint32_t zeilen_t[RY][RZ];
typedef uint32_t zeilenT_t[RZ][RY];
extern zeilen_t fest, dachv, dachh, dicht, sicht;
extern uint8_t block[RN], luft[RN], riss[RN];
extern uint32_t kerbe[NY + 1][NZ + 1]; extern uint32_t kerbe_stueck[NY + 1][NZ + 1]; void kerben_merken(int x, int y, int z);      /* Gitterpunkte am Bruch: Bit x. Sie werden versetzt */
extern int8_t versatz[256][3];
static inline const int8_t *versatz_von(int x, int y, int z) { return versatz[(x * 37 + y * 101 + z * 59) & 255]; }
static inline int tief(uint32_t v)
{
	v &= -v; int n = 0;
	if (v & 0xFFFF0000) n += 16;
	if (v & 0xFF00FF00) n += 8;
	if (v & 0xF0F0F0F0) n += 4;
	if (v & 0xCCCCCCCC) n += 2;
	if (v & 0xAAAAAAAA) n += 1;
	return n;
}
extern uint32_t zufall_;
static inline uint32_t zufall(void) { zufall_ ^= zufall_ << 13; zufall_ ^= zufall_ >> 17; zufall_ ^= zufall_ << 5; return zufall_; }
static inline float zf(float a, float b) { return a + (b - a) * (zufall() & 0xFFFF) * (1.f / 65536); }

/* welt.c */
extern int bloecke_jetzt;
void welt_bauen(void);                      /* aus ab_bau und dem Statikkern: nur was noch steht */
void scheibe_kaputt(int x, int y, int z);
void zelle_weg(int x, int y, int z);        /* nur Raster und Bruchkanten, keine Splitter */
extern float haus_mitte[3], haus_halb;                 /* fuer die Kamera */

/* licht.c: Sonne und Himmel in Bitzeilen, schreibt nur geaenderte Punkte der Wandkarten */
extern uint16_t (*karte)[NZ][32];           /* [Ebene][Zeile][Spalte] RGBA16 */
extern uint16_t bodenkarte[BILDER][48][48];
extern float sonne_richtung[3];      /* je Level, kleid.c */
extern uint8_t hell[RN];                    /* Schein*72 + Sonne(0..8)*8 + Himmel(0..7), 255 = fest */
extern zeilen_t schein1, schein2;           /* Feuerschein, zwei Stufen */
extern int licht_zellen, licht_modus;       /* zuletzt geaenderte Zellen; Modus 1 = Lastansicht, 2 = Zielhaus hell, 3 = alles hell, was heil bleiben soll */
extern zeilen_t russ;                       /* verrusste Bloecke */
void boden_russ(float x, float z, float r);
extern zeilen_t last_hoch, last_mittel;     /* fuer die Lastansicht */
void licht_anlegen(void);
uint16_t licht_mitgift(int d, int x, int y, int z);      /* Licht, Russ und Riss einer Wandflaeche fuer das Stueck, das sich hier loest */
extern uint16_t (*mitgift)[6], mitgift_nr[ST_ZELLEN], mitgift_n;      /* je Flaeche; Zeile 0 = keine. Platz nur fuer die Bloecke, die es in diesem Level gibt */
bool licht_rechnen(bool alles);              /* in Scheiben von rund 10 ms je Bild; true = fertig. alles: in einem Zug, beim Laden */
void licht_blende(void);
void licht_riss(int x, int y, int z);
bool licht_blende_schritt(void);
int boden_sonne(float x, float z);
void boden_schatten(int p, const float (*punkte)[4], int n);
static inline int sonne_bei(int x, int y, int z)
{
	if (x < -1 || y < -1 || z < -1 || x > NX || y >= NY || z > NZ) return 8;      /* die oberste Luftschicht rechnet der Sonnenlauf nicht */
	int h = hell[I(x, y, z)]; return h == 255 ? 0 : (h % 72) >> 3;
}

/* Ausschnitt einer Wandkarte nach TMEM 2048. Ein Rand von einem Punkt fuer das Glaetten */
static inline void karte_laden(const uint16_t *k, int breit, int a0, int a1, int b0, int b1, int maxa, int maxb)
{
	int l = a0 ? a0 - 1 : 0, o = b0 ? b0 - 1 : 0, r = a1 < maxa ? a1 + 1 : maxa, u = b1 < maxb ? b1 + 1 : maxb;
	rdpq_set_texture_image_raw(0, PhysicalAddr(k), FMT_RGBA16, breit, 64);
	rdpq_load_tile(TILE6, l, o, r + 1, u + 1);
	rdpq_set_tile_size_fx(TILE1, l * 4 + 2, o * 4 + 2, r * 4 + 6, u * 4 + 6);
}

/* netz.c: Ebenen 0..143 = Richtung*24+Lage, danach Dachschraegen */
enum { DACHEBENEN = 8, EBENEN = 144 + DACHEBENEN };
enum { NACHBAR = 32 };                       /* Zuschlag auf stoff einer Gruppe: gehoert zum Nachbarhaus */
static inline int nachbarhaus(int x, int y, int z) { return ab_bau.nachbar[ST_IDX(x, y, z)]; }
typedef struct { uint16_t n, erste; uint8_t stoff, a0, a1, b0, b1, fern; } gruppe_t;
typedef struct { T3DVertPacked *ecken; gruppe_t *gruppen; int ngruppen, nquads; bool form; } ebene_t;      /* form: verschobene Ecken darin (kleid.h), also auch schraeg von hinten zu sehen */
typedef struct { int8_t hinten, c; } schraege_t;
extern ebene_t ebene[EBENEN];
extern schraege_t schraege[DACHEBENEN];
extern int nschraegen, netz_quads, netz_ebenen_neu, kerben_an;
extern bool netz_schmutz[EBENEN];
void netz_rechnen(const float auge[3], bool alles);
extern bool saat_an;                         /* Auge steht zwischen den Mauern: die Sichtflut beginnt dort. main.c setzt es je Bild */
void netz_aufraeumen(int bild); void netz_leeren(int bild);
typedef struct { uint8_t x, y, z, m; } zelle_t;
/* Netz eines Bruchstuecks, Ecken relativ zu ort (Bloecke) */
int stueck_netz(const zelle_t *z, int n, const float ort[3], T3DVertPacked **ecken, gruppe_t *gr, int maxgr, int *nquads, bool fein, float schaden);      /* fein: aussen ein Viereck je Block; schaden 0 bis 1: so viele Bloecke zeigen Risse */

void netz_wegwerfen(void *p); void block_wegwerfen(rspq_block_t *b);      /* erst wenn kein Bild mehr daraus liest */

/* stuecke.c: Netze der Koerper aus kern/koerper.c, lose Bloecke, Schutt */
enum { WUERFEL = 64, SCHUTTFLAECHEN = 240 };
extern float hoehe[25][25]; extern bool schutt_neu;        /* Schutt: Gitter zu 2 Bloecken ab -12 */
extern int wach, wuerfel_da, stueck_quads;
void stueck_lage(int k, float o[3], float R[3][3]);      /* Welt = o + R * Rasterort, zwischen zwei Ticks gemischt */
bool stueck_wartet(int k);                   /* k < 0: irgendeines. Dann darf der Kern nicht weiterrechnen */
void stuecke_warteschlange(void);            /* je Bild */
void knall_nachholen(void);                  /* je Bild, vor den Ticks nicht noetig: Schein und Russ des letzten Knalls */
extern int still_max;                        /* laengste Stille im Warten auf den Fall, in Ticks */
void stuecke_leeren(void);
void stuecke_neu(int k, const u16 *zellen, int n);          /* vor zelle_weg rufen */
void stuecke_geteilt(int neu, int alt);
void stuecke_schutt(void);                                   /* Schuttkarte hat sich geaendert */
void stuecke_pflegen(void);                                  /* je Bild: Listen abgleichen, wenige Netze neu bauen */
int stuecke_schatten(float (*pk)[4], int max);
extern float zwischen;                       /* Bild zwischen zwei Ticks: 0 = alter Stand, 1 = neuer */
void stuecke_staub(void);                    /* je Tick: Staub aus Fenstern und unter fallenden Stuecken */
void stueck_getroffen(int k, float w);       /* Risse und Scheiben eines Stuecks nach einem Aufschlag */
void stueck_dreckig(int k);
void stuecke_merken(void);                   /* vor jedem Tick: Lage aller Koerper festhalten */
void stuecke_zeichnen(T3DMat4FP *mat, int max);
extern rspq_block_t *stoff_laden[2][80];     /* kleid.h: 1..31 Haus, 32.. SL_* */
extern T3DVertPacked *wuerfel;
extern float schub_b[KOE_BROCKEN][2], schub_k[KOE_KOERPER][2];      /* beiseite geschobener Kleinschutt, x und z in Bloecken */

/* requisiten.c: Sandbett, Absperrband, Ladungen, Kugel, Hammer, Markierung am Ziel */
typedef struct { bool an, leer; int werkzeug; float ort[3], n[3], schwung, gross; bool oben, nur_rahmen; } zeiger3d_t;      /* ort: Mitte der getroffenen Flaeche; schwung: 0 am Block, 1 ausgeholt */
extern zeiger3d_t zeiger3d;
void requisiten_bauen(void);
void sand_zeichnen(const uint16_t *bodenkarte);
/* fuer innen.c: Kasten aus sechs Vierecken in 1/64 Block, zeichnen, Formen */
T3DVertPacked *quader(T3DVertPacked *v, float x, float y, float z, float a, float b, float c, uint32_t farbe); void malen(const T3DVertPacked *v, int n); T3DVertPacked *hammer_form(void), *ladung_form(void);
void band_zeichnen(void);
extern bool band_ab;                         /* Absperrband gerissen: der dritte Stern ist weg */
void band_reissen(float x, float z, const float auge[3]);         /* dort, wo der Schutt draussen liegt oder der Nachbar getroffen ist */
void band_neu(void); void band_bewegen(int vis);
int  requisiten_zeichnen(T3DMat4FP *mat, int max);

/* teilchen.c */
enum { SPLITTER = 600, WOLKEN = 300, FLAMMEN = 128 };
extern TPXParticleS16 *splitter[BILDER], *wolken_dichte[BILDER], *wolken_hell[BILDER], *flammen[BILDER];
extern int nwolken, nflammen, nball, nschein, nsplitter;
extern int staub_flaeche;                   /* geschaetzte Pixel aller Wolken im Kleinpuffer */
extern float beben;
typedef struct { float x, y, z; int rest; } brand_t;
extern brand_t brand[8];
float staub_bei(float x, float y, float z);      /* Dichte am Auge, 0 bis 1 */
void teilchen_leeren(void);
void teilchen_rechnen(int p, int schritte);
void splitter_von(float x, float y, float z, int m, int n, float wucht);
void staub(float x, float y, float z, float r, int n, float wucht);
void feuerball(float x, float y, float z);
void funken(float x, float y, float z, int n, float w);
void rieseln(float x, float y, float z, int n);
void tropfen(float x, float y, float z, float vx, float vy, float vz, uint32_t farbe, int g); extern uint8_t splitter_farbe[M_ZAHL][3][3];
void staubstoss(float x, float y, float z, float vx, float vy, float vz, float r, int dicht);
void rauch(float x, float y, float z, float r, float auf);
void staub_druck(float x, float z, float weit, float w); void walze(float x, float y, float z, float hx, float hz, int n, float w);
void brand_legen(float x, float y, float z, int dauer);

/* Schwanken: Neigung und Setzung des stehenden Hauses in Block je Block Hoehe, aus Lage und Last der Traeger */
extern float neig_x, neig_z, setzung;
void haus_schwingen(void);                  /* je Tick */
extern float einschlag, einschlag_ort[3];   /* groesster Aufschlag seit dem letzten Bild, 0 bis 1; main.c setzt ihn zurueck */
typedef struct { float ort[3], r; bool an; } front_t;
extern front_t front[4];                    /* Druckwellen in der Luft, r in Bloecken */
extern int heiss, heiss_last;          /* der Traeger mit der hoechsten Last und diese Last (100 = voll) */
extern int ruck;                            /* Ruettler: so viele Bilder kurz anstossen, das Haus knackt */
extern float wisch;                         /* Bewegungsunschaerfe beim grossen Aufschlag, 0 bis 1 */
enum { EISEN = 80 };
void eisen_neu(uint16_t zelle, int richtung);
void eisen_leeren(void);
int eisen_bauen(T3DVertPacked *v, const float auge[3]);
extern int stoesse;                         /* gebrochene Fugen seit dem letzten Tick */
void haus_arbeitet(void);                   /* je Tick: Rieseln, springende Scheiben, Druckwelle */

/* rueckrufe.c */
extern int blitz, stillstand; extern bool blitze_an; extern bool alles_neu, licht_noetig;
void getroffen(u16 zelle);                  /* angeschlagen, aber noch da: Riss zeigen */
void rueckrufe_bild(void);                  /* je Bild einmal: Grenzen je Bild zuruecksetzen */
