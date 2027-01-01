/* Kleider anziehen: Startdaten ins VRAM, Paletten je Tageszeit, Texturwahl je Block, Dachformen. */
#define KLEID_PALETTEN
#include "kleid.h"
#include "ruhe_tab.h"
const Kleid *kl = KLEID; u32 form_v[EN], kl_ton = 0x808080; extern u32 _spaet_anfang[], _spaet_ende[]; extern const u32 kleid_bin[];

void kleid_laden(void) {                     /* laeuft, solange .bss noch die Startdaten enthaelt: hier keine eigenen Variablen anfassen */
    const u32 *q = kleid_bin; u32 n = *q++; const u16 *t = (const u16 *)q, *d = t + 4 * n;
    for (; n; n--, t += 4) { vram_laden(t[0], t[1], t[2], t[3], d); d += t[2] * t[3]; }
    gpu_warten(); for (u32 *z = _spaet_anfang; z < _spaet_ende; z++) *z = 0;
}
/* Lager: 384 Worte je Zeile ab (640, 112), ab Zeile 144 in drei Streifen zu 128 Worten ab (896, 256). Gelesen werden ganze Zeilen */
static u32 *vram_lesen(int x, int y, int w, int h, u32 *z) {
    gpu_warten(); GP0 = 0x01000000; GP0 = 0xc0000000; GP0 = XY(x, y); GP0 = XY(w, h); while (!(GPUSTAT & (1u << 27))) {}
    for (int i = 0; i < w * h / 2; i++) { while (!(GPUSTAT & (1u << 27))) {} *z++ = GP0; } return z;
}
#ifdef MAC
void lager_lesen(u32 ab, u32 n, u8 *z);      /* mac/mac.c: aus build/ruhe.bin */
#else
void lager_lesen(u32 ab, u32 n, u8 *z) { u32 *w = (u32 *)z; for (u32 r = ab / 768; r * 768 < ab + n; r++) w = r < 144 ? vram_lesen(640, 112 + r, 384, 1, w) : vram_lesen(896, 256 + (r - 144) * 3, 128, 3, w); }
#endif
const RuheTab *ruhe_tab(int plan) {
    for (u32 i = 0; i < sizeof RUHE_T / sizeof *RUHE_T; i++) if (RUHE_T[i].plan == plan) return &RUHE_T[i]; return 0; }

/* --- Paletten --- */
static u16 ton15(u32 c, const u8 *t) { if (!c) return 0; u32 r = (c & 31) * t[0] >> 7, g = (c >> 5 & 31) * t[1] >> 7, b = (c >> 10 & 31) * t[2] >> 7; if (r > 31) r = 31; if (g > 31) g = 31; if (b > 31) b = 31; c = r | g << 5 | b << 10; return (u16)(c ? c : 1); }
static u8 am_netz[2];                        /* je leuchtender Textur ein Bit: kommt im Haus vor, kommt beim Nachbarn vor */
static void wandpalette(int a, int st, int strom, u16 *z) {
    if (a >= W_LEUCHT && am_netz[1] >> (a - W_LEUCHT) & 1) strom = 1;      /* nur das Haus verliert den Strom, nicht die Strasse */
    int leucht = a >= W_LEUCHT; const u16 *q = p_wand + 16 * (leucht && !strom ? art_bild[a] : a); u32 m = leucht && strom ? p_leuchtmaske[a - W_LEUCHT] : 0; u8 t[3] = {128, 128, 128};
    if (leucht) for (int i = 0; i < 3; i++) { int v = kl->am[i] * 7 / 10 + kl->so[i] * 4 / 10; t[i] = (u8)(v > 255 ? 255 : v); }      /* wie eine Wand im halben Licht: diese Flaechen bekommen keine Eckfarben */
    u8 dunkel_[3] = {30, 26, 30}; for (int i = 0; i < 16; i++) { u32 c = q[i]; if (i > 12 && i - 13 < st) c = ton15(q[4], dunkel_); else if (leucht && !(m >> i & 1)) c = ton15(c, t); z[i] = (u16)c; }
}
static void paletten(int ab, int bis, int strom) {
    u16 z[384] __attribute__((aligned(4))); for (int r = ab * 4 / 24; r <= (bis * 4 - 1) / 24; r++) { for (int i = 0; i < 24; i++) { int n = r * 24 + i; if (n < W_ANZAHL * 4) wandpalette(n >> 2, n & 3, strom, z + 16 * i); else for (int j = 0; j < 16; j++) z[16 * i + j] = 0; } vram_laden(640, r, 384, 1, z); }
}
void kleid_strom(int an) { paletten(W_LEUCHT, W_ANZAHL, an); }
static void umweltpaletten(void) {
    u16 z[384] __attribute__((aligned(4))); static const u8 an[2][3] = {{255, 205, 112}, {255, 226, 150}};
    for (int r = 0; r * 24 < U_ANZAHL; r++) { for (int i = 0; i < 24; i++) { int n = r * 24 + i; for (int j = 0; j < 16; j++) { u32 c = n < U_ANZAHL ? p_umwelt[n * 16 + j] : 0; int hell = 0;
                if (j > 13 && ((n >= F_MINT_ && n <= F_KLINKER_) || (n >= H_STADT_ && n <= H_ALTSTADT_)) && kl->fenster > j - 14) { c = (u32)(an[j - 14][0] >> 3) | (u32)(an[j - 14][1] >> 3) << 5 | (u32)(an[j - 14][2] >> 3) << 10; hell = 1; }
                if (n == S_LAMPE_ && kl->fx & FX_LATERNEN && (c & 31) > 29) hell = 1; z[16 * i + j] = hell ? (u16)c : ton15(c, kl->um);
                if (c && !hell && n >= H_STADT_ && n <= H_ALTSTADT_) { static const u8 dunst[3] = {118, 60, 24}; u32 f = dunst[kl->fenster], a = z[16 * i + j], g = kl->himmel[3], e = 0; if (n == H_MEER_) f /= 2; for (int q = 0; q < 3; q++) e |= ((a >> 5 * q & 31) * (256 - f) + (g >> 8 * q >> 3 & 31) * f) >> 8 << 5 * q; z[16 * i + j] = (u16)(e ? e : 1); } } }     /* Ferne: Dunst in der Farbe des Himmels */ vram_laden(640, 14 + r, 384, 1, z); }
    z[0] = 0;
    for (int i = 1; i < 16; i++) { u32 w = 0x8000; for (int q = 0; q < 3; q++) w |= ((kl->wolke >> 8 * q & 255) * (u32)i / 15 >> 3) << 5 * q; z[i] = (u16)w; } vram_laden(640 + P_WOLKEN * 16, 80, 16, 1, z);
}
extern int lampen_haus; void boden_laden(void); void lagen_bauen(void);
void kleid_waehlen(int plan) {
    kl = &KLEID[plan < KLEIDER ? plan : 0]; if (!kl->kn && !kl->bn) kl = &KLEID[1]; kl_ton = kl->um[0] | (u32)kl->um[1] << 8 | (u32)kl->um[2] << 16;
    lampen_haus = plan >= 15 && plan < 18 ? plan - 15 : -1; farben_bauen(); paletten(0, W_ANZAHL, 1); am_netz[0] = am_netz[1] = 0; umweltpaletten(); boden_laden(); lagen_bauen(); umgebung_start();
}

/* --- Textur je Flaeche --- */
static u32 streu(u32 a, u32 b, u32 c, u32 d) { u32 h = a * 73856093u ^ b * 19349663u ^ c * 83492791u ^ d * 2654435761u; h ^= h >> 13; h *= 0x5bd1e995u; return h ^ h >> 15; }
u8 kleid_art(int c, int d) {
    int st = heil[c], q = c + DO[d], x = KX(c), y = KY(c), z = KZ(c), g = nachbar[c], b = g ? kl->nb[2] : kl->stoff[st][2], a, ph = 0; int w = d < 2 ? z : x, neg = d == 0 || d == 3, unten = d > 3 ? z : y; const KlKasten *bei = 0;
    int pfosten = lampen_haus >= 0 && ((innen[c + DO[0]] && !heil[c + DO[0]]) || (innen[c + DO[1]] && !heil[c + DO[1]])) && ((innen[c + DO[2]] && !heil[c + DO[2]]) || (innen[c + DO[3]] && !heil[c + DO[3]]));      /* freie Pfeiler behalten in den begehbaren Haeusern ihr Kleid, damit man sieht, was traegt */
    if (d < 4 && innen[q] && !heil[q] && !pfosten) return lampen_haus >= 0 ? (y == 0 || y == 6 ? W_GRUENHOLZ : st == ST_BETON ? W_DECKPLATTE : kl->innen) : st == ST_BETON ? W_DECKPLATTE : y < 5 ? kl->innen : W_INNENB; if (d == 5 && innen[q] && !heil[q]) return W_DIELE;
    a = g ? kl->nb[d == 5] : kl->stoff[st][d == 5]; if (d == 4 && st == ST_HOLZ) a = W_BALKEN;
    for (int i = 0; i < kl->kn; i++) { const KlKasten *k = &kl->k[i]; if (x < k->x0 || x > k->x1 || y < k->y0 || y > k->y1 || z < k->z0 || z > k->z1) continue; if (k->bruch != L_) b = k->bruch; int n = d == 5 ? k->oben : d == 4 ? L_ : k->seite; if (n != L_) { a = n; bei = k; } }
    if (heil[q]) return (u8)b;
    if (bei) { int e0 = d < 2 ? bei->z0 : bei->x0, e1 = d < 2 ? bei->z1 : bei->x1, i = neg ? e1 - w : w - e0, j = d > 3 ? unten - bei->z0 : y - bei->y0; ph = ((i ^ w ^ neg) & 1) | ((j ^ unten) & 1) << 1;
        if (bei->licht && art_licht[a] && streu((u32)i >> 1, (u32)j >> 1, (u32)d, (u32)e0) % 100 < bei->licht) { a = art_licht[a]; am_netz[g != 0] |= (u8)(1 << (a - W_LEUCHT)); } }
    return (u8)(a | ph << 6);
}

/* --- Formen --- */
static int fest(int x, int y, int z) { return (u32)x < NX && (u32)y < NY && (u32)z < NZ && heil[PI(x, y, z)]; }
static s32 wurzel(u32 n) { u32 r = 0, b = 1u << 30; while (b > n) b >>= 2; while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return (s32)r; }
void kleid_formen(void) {
    for (int i = 0; i < EN; i++) form_v[i] = 0;
    for (int i = 0; i < kl->fn; i++) { const KlForm *f = &kl->f[i]; s32 mx = (f->x0 + f->x1 + 1) * 32, mz = (f->z0 + f->z1 + 1) * 32, hx = (f->x1 + 1 - f->x0) * 32, hz = (f->z1 + 1 - f->z0) * 32;
        for (int x = f->x0; x <= f->x1 + 1; x++) for (int z = f->z0; z <= f->z1 + 1; z++) { int oben = 0; for (int y = f->y1 + 1; y > f->y0 && !oben; y--) for (int e = 0; e < 4; e++) { int a = x - (e & 1), b = z - (e >> 1); if (a >= f->x0 && a <= f->x1 && b >= f->z0 && b <= f->z1 && fest(a, y - 1, b)) oben = y; }
            for (int y = f->y0; y <= f->y1 + 1; y++) { int e = EI(x, y, z); s32 vx = (s8)form_v[e] * 2, vy = (s8)(form_v[e] >> 8) * 2, vz = (s8)(form_v[e] >> 16) * 2, dx = x * 64 - mx, dz = z * 64 - mz, ax = dx < 0 ? -dx : dx, az = dz < 0 ? -dz : dz;
                if (f->art == F_RUND) { int n = 0; for (int v = 0; v < 8; v++) n += fest(x - (v & 1), y - (v >> 2), z - (v >> 1 & 1)); int voll_ = 0; for (int v = 0; v < 4; v++) { int a = x - (v & 1), b = z - (v >> 1); voll_ += a >= f->x0 && a <= f->x1 && b >= f->z0 && b <= f->z1 && (fest(a, y, b) || fest(a, y - 1, b)); }
                    s32 r = wurzel((u32)(dx * dx + dz * dz)); if (voll_ == 4 || !n || r < f->a * 6 / 10) continue; vx = dx * f->a / r - dx; vz = dz * f->a / r - dz; }
                else if (f->art == F_BOGEN) { if (y == f->y0) vy = (f->a > 0 ? x - f->x0 : f->x1 + 1 - x) * (f->a > 0 ? f->a : -f->a); }
                else if (f->art == F_ROEHREN) { int t = (x - f->x0) % f->a * 4 / f->a; t = t == 0 ? 4 : t == 1 || t == 3 ? 1 : 0; if (z == f->z0 || z == f->z1 + 1) vz += (z == f->z0 ? 1 : -1) * f->b * t / 4; if (x == f->x0 || x == f->x1 + 1) { int m = f->z0 + (f->z1 + 1 - f->z0) / 2, q = z < m ? m - z : z - m; vx += (x == f->x0 ? 1 : -1) * f->b * (q >= 3 ? 4 : q == 2 ? 1 : 0) / 4; } }
                else { if (!oben || y == f->y0) continue; s32 q = f->art == F_GIEBELX ? hz - az : f->art == F_GIEBELZ ? hx - ax : f->art == F_WALM ? (hx - ax < hz - az ? hx - ax : hz - az) : hx - wurzel((u32)((dx + vx) * (dx + vx) + (dz + vz) * (dz + vz))); if (q < 0) q = 0;
                    s32 h = f->y0 * 64 + 10 + (q * f->a >> 6), soll = y == oben ? h : h < y * 64 ? h : y * 64; vy = soll - y * 64; if (q == 0 && f->b) { if (f->art != F_GIEBELX && ax >= hx) vx += dx < 0 ? -f->b : f->b; if (f->art != F_GIEBELZ && az >= hz) vz += dz < 0 ? -f->b : f->b; } }
                vx = klemme(vx / 2, -127, 127); vy = klemme(vy / 2, -127, 127); vz = klemme(vz / 2, -127, 127); form_v[e] = (u32)(vx & 255) | (u32)(vy & 255) << 8 | (u32)(vz & 255) << 16; } } }
}
#define KS_ 11585
#define KA_ 11585
#define KD_ 8192
/* 0-7 senkrecht rundum (+x, +x+z, +z, ...), 8-15 dieselben Richtungen als Dachschraege */
const s16 KLN[16][3] = {{16384, 0, 0}, {KA_, 0, KA_}, {0, 0, 16384}, {-KA_, 0, KA_}, {-16384, 0, 0}, {-KA_, 0, -KA_}, {0, 0, -16384}, {KA_, 0, -KA_},
    {KS_, -KS_, 0}, {KD_, -KS_, KD_}, {0, -KS_, KS_}, {-KD_, -KS_, KD_}, {-KS_, -KS_, 0}, {-KD_, -KS_, -KD_}, {0, -KS_, -KS_}, {KD_, -KS_, -KD_}};
/* Neigung einer Flaeche aus ihren vier Versaetzen: 0 = gerade, 1..16 = Klasse, -1 = zu einem Strich zusammengefallen. ort: Eckversatz im Raster (x, y, z) je Ecke */
int kleid_klasse(const u32 *w, const u8 *ort, int d) {
    if (!(w[0] | w[1] | w[2] | w[3])) return 0; s32 p[4][3]; for (int i = 0; i < 4; i++) { p[i][0] = ort[i * 3] * 32 + (s8)w[i]; p[i][1] = ort[i * 3 + 1] * 32 + (s8)(w[i] >> 8); p[i][2] = ort[i * 3 + 2] * 32 + (s8)(w[i] >> 16); }
    s32 a[3], b[3]; for (int i = 0; i < 3; i++) { a[i] = p[1][i] - p[0][i] + p[3][i] - p[2][i]; b[i] = p[2][i] - p[0][i] + p[3][i] - p[1][i]; }
    s32 n[3] = {(a[1] * b[2] - a[2] * b[1]) >> 4, (a[2] * b[0] - a[0] * b[2]) >> 4, (a[0] * b[1] - a[1] * b[0]) >> 4};
    if (d < 4 ? (d == 0 ? n[0] > 0 : d == 1 ? n[0] < 0 : d == 2 ? n[2] > 0 : n[2] < 0) : (d == 5 ? n[1] < 0 : n[1] > 0)) for (int i = 0; i < 3; i++) n[i] = -n[i];
    s32 x = n[0] < 0 ? -n[0] : n[0], y = n[1] < 0 ? -n[1] : n[1], z = n[2] < 0 ? -n[2] : n[2], g = x > z ? x : z; if (x + y + z < 30) return -1;
    if (d < 4 && (d < 2 ? z : x) * 8 < (d < 2 ? x : z) && y * 8 < g && !((w[0] | w[1] | w[2] | w[3]) & 0xff00ff)) return 0; if (d > 3 && g * 7 < y) return 0;
    int k = x * 5 > z * 12 ? 0 : z * 5 > x * 12 ? 2 : 1; if (k == 0) k = n[0] > 0 ? 0 : 4; else if (k == 2) k = n[2] > 0 ? 2 : 6; else k = n[0] > 0 ? (n[2] > 0 ? 1 : 7) : (n[2] > 0 ? 3 : 5);
    return 1 + k + (n[1] > g / 3 ? 8 : 0);
}
