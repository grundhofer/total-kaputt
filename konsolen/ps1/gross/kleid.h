/* Kleider: Aussehen je Level. Die Statik weiss davon nichts, alles hier ist nur Bild.
   Kaesten sagen, welche Textur ein Block traegt; Formen verschieben Rasterecken (Daecher, runde Mauern). Beides gilt auch fuer Bruchstuecke. */
#ifndef KLEID_H
#define KLEID_H
#include "welt.h"
#include "kleid_bild.h"
enum { L_ = 255 };                           /* Textur unveraendert lassen */
typedef struct { u8 x0, x1, y0, y1, z0, z1, seite, oben, bruch, licht; } KlKasten;      /* licht: so viele von 100 Fenstern leuchten. Das Muster beginnt an der Kastenecke */
enum { F_WALM = 1, F_GIEBELX, F_GIEBELZ, F_KEGEL, F_RUND, F_BOGEN, F_ROEHREN };
typedef struct { u8 art, x0, x1, y0, y1, z0, z1; s16 a, b; } KlForm;      /* Dach: a = Anstieg je Block, b = Ueberstand (Einheiten). F_RUND: a = Halbmesser. F_BOGEN: Konsole, a = Anstieg der Unterkante je Block (negativ: nach links). F_ROEHREN: Roehren nebeneinander, je a Bloecke breit, Fuge b tief */
typedef struct { u8 i0, i1, j0, j1, bild, dreh; } KlBoden;    /* Bodenkacheln 0..15, j von vorn nach hinten; dreh in Vierteln */
enum { D_BILD, D_HAUS, D_AUTO, D_KASTEN };
typedef struct { u8 typ, bild, dach, dachbild; s16 x, z, w, t, h; u32 farbe; } KlDing;    /* D_HAUS: x, z = Mitte; dach: 0 flach, 1 First nach x, 2 First nach z, 3 Walm */
enum { FX_REGEN = 1, FX_STERNE = 2, FX_MOND = 4, FX_SONNE = 8, FX_WASSER = 16, FX_LATERNEN = 32, FX_KORN = 64, FX_TANK = 128, FX_GLOCKE = 256, FX_VOEGEL = 512, FX_RAUCH = 1024 };
typedef struct {
    const KlKasten *k; const KlForm *f; const KlBoden *b; const KlDing *d; u8 kn, fn, bn, dn;
    u8 stoff[5][3];                          /* je Stoff: Seite, oben, Bruch */
    u8 nb[3], innen, haufen[4];
    u8 am[3], so[3];                         /* Himmelslicht und Sonne auf den Bloecken, 0..255 */
    u8 um[3], fenster;                       /* Toenung der Umgebung (128 = wie gemalt); fenster: Licht in fernen Haeusern 0..2 */
    u32 himmel[7], wolke; u8 hori, wolkentempo; u16 fx;
    s16 mond_w, mond_h;                      /* Sonne oder Mond: Richtung 0..4095, Hoehe ueber dem Horizont */
    u32 sand;                                /* Farbe des Sandbetts (Toenung) */
} Kleid;
extern const Kleid KLEID[]; extern const Kleid *kl; enum { KLEIDER = 18 };
void kleid_laden(void);                      /* einmal, gleich nach ps1_start: Startdaten ins VRAM, danach .bss loeschen */
void kleid_waehlen(int plan);                /* vor dem Laden eines Hauses: Paletten, Licht, Boden */
void kleid_formen(void);                     /* sobald heil[] steht */
u8   kleid_art(int c, int d);                /* Textur | Versatz << 6 */
void kleid_strom(int an);                    /* Licht im Haus an oder aus; nur bei stehender GPU */
int  kleid_klasse(const u32 *w, const u8 *ort, int d);
void lager_lesen(u32 ab, u32 n, u8 *z);      /* aus dem VRAM zurueck */
extern u32 form_v[EN];                       /* Versatz je Rasterecke: x, y (nach oben), z je 8 Bit in 2 Einheiten; 0 = keiner */
extern const s16 KLN[16][3];                 /* Normalen der schraegen Klassen, 14 Bit, Anzeigeachsen */
extern u32 kl_ton;                           /* Toenung fuer Kleinteile, 0x808080 = keine */
extern u8 innen[PN];
#define ART(f) ((f)->art & 63)
#define PALW(a, st) PALETTE(640 + ((((a) & 63) * 4 + (st)) % 24) * 16, (((a) & 63) * 4 + (st)) / 24)
#define PALU(n) PALETTE(640 + ((n) % 24) * 16, 14 + (n) / 24)
enum { VS_FERN = SEITE(320, 256, 0, 0), VS_NAH1 = SEITE(384, 256, 0, 0), VS_U0 = SEITE(640, 256, 0, 0), VS_U2 = VS_U0 + 2, VS_U3 = VS_U0 + 3 };
static inline u32 toenen(u32 c, u32 t) { u32 r = (c & 255) * (t & 255) >> 7, g = (c >> 8 & 255) * (t >> 8 & 255) >> 7, b = (c >> 16 & 255) * (t >> 16 & 255) >> 7; return (r > 255 ? 255 : r) | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b) << 16; }
/* umgebung.c */
void umgebung_start(void); void wetter_malen(u32 *vorn); void umgebung_bild(void);      /* bild: einmal je Bild bei stehender GPU */
void umgebung_schritt(void); void sand_gemerkt(u32 *o, u32 farbe, int b);      /* sand_malen, bei stehender Kamera nur einmal */
#endif
