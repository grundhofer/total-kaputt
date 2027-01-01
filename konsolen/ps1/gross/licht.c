/* Sonne und Schatten aus Bitzeilen. Fallende Stuecke tragen ihre Zellen in dieselben Zeilen ein. */
#include "welt.h"
typedef unsigned long long u64;
enum { SX = 48, SZ = 32, OX = 4, OZ = 4 };
static u32 hell[NY + 1][NZ], stueck[2][NY][NZ]; static u64 schat[SZ], schneu[SZ]; static u32 belegt[2][SZ];
static u16 karte[SZ * 2][SX / 2] __attribute__((aligned(4))), weich[512];
static int schritt, neu_hoch, k_an, z_an, hatte; volatile int licht_neu;

static void zellen_eintragen(K *k, int von, int bis) {
    Mat M; s32 t[3]; s16 (*F)[3] = k->F; static const s8 vz[3] = {1, -1, 1}; static const s16 mi[3] = {-120, 8, -88};   /* (x-7,5) (y+0,5) (z-5,5) mal 16 */
    for (int i = 0; i < 3; i++) {
        s32 q = (k->pos[i] >> 8) - ((F[i][0] * k->s[0] + F[i][1] * k->s[1] + F[i][2] * k->s[2]) >> 14);
        for (int j = 0; j < 3; j++) M.m[i][j] = (s16)((F[i][j] * vz[i] * vz[j]) >> 2);
        t[i] = vz[i] * (q >> 2) + (i == 0 ? MX * 16 : i == 2 ? MZ * 16 : 0) + ((M.m[i][0] * mi[0] + M.m[i][1] * mi[1] + M.m[i][2] * mi[2]) >> 12);
    }
    gte_matrix(&M); gte_versatz(t[0], t[1], t[2]);
    for (int i = von; i < bis; i++) {
        int c = zliste[k->z0 + i]; if (bes[c] != k - koerper) continue; u32 o = koord[c]; mtc2(0, (o & 255) << 4 | (o & 0xff00) << 12); mtc2(1, o >> 12 & 0xff0);
        __asm__ volatile("nop\n\tnop\n\tcop2 0x0480012"); s32 x = (s32)mfc2(25) >> 4, y = (s32)mfc2(26) >> 4, z = (s32)mfc2(27) >> 4; if (y < 0) y = 0;
        if ((u32)x < NX && y < NY && (u32)z < NZ) stueck[1][y][z] |= 1u << x;
        int sx = x + y + OX, sz = z + (y >> 1) + OZ; if ((u32)sx < SX - 1 && (u32)sz < SZ) schneu[sz] |= 3ull << sx;
    }
}
static void sonne(void) {
    u32 *o = hell[NY]; for (int z = 0; z < NZ; z++) o[z] = ~0u;
    for (int y = NY - 1; y >= 0; y--) for (int z = 0; z < NZ; z++) {
        u32 v = y & 1 ? hell[y + 1][z] : z ? hell[y + 1][z - 1] : ~0u, n = ((v << 1) | 1) & ~(voll[y][z] | stueck[0][y][z]) & 0xffffff, a = hell[y][z] ^ n;
        hell[y][z] = n; if (a) { u8 *q = &zl[PI(0, y, z)]; for (int x = 0; a; x++, a >>= 1) if (a & 1) q[x] ^= 1; } }
}
static void karte_zeilen(int von, int bis) {
    for (int z = von; z < bis; z++) {
        u64 a = z ? schat[z - 1] : 0, b = schat[z], c = z < SZ - 1 ? schat[z + 1] : 0; u16 *q = karte[z * 2], *r = karte[z * 2 + 1];
        for (int s = 0; s < 3; s++) {
            u32 i = s ? (u32)(a >> (s * 16 - 1)) : (u32)a << 1, j = s ? (u32)(b >> (s * 16 - 1)) : (u32)b << 1, k = s ? (u32)(c >> (s * 16 - 1)) : (u32)c << 1;
            if (!((i | j | k) & 0x3ffff)) { for (int x = 0; x < 8; x++) *q++ = *r++ = 0; continue; }
            for (int x = 0; x < 8; x++, i >>= 2, j >>= 2, k >>= 2) {
                u32 m = weich[(i & 7) | (j & 7) << 3 | (k & 7) << 6], n = weich[(i >> 1 & 7) | (j >> 1 & 7) << 3 | (k >> 1 & 7) << 6];
                *q++ = (u16)((m & 255) | n << 8); *r++ = (u16)((m >> 8) | (n & 0xff00)); }
        }
    }
}
/* Ein Haeppchen je Bild, hoechstens rund 15.000 Takte */
void NI licht_auftrag(void) {
    switch (schritt) {
    case 0: { int da = 0; for (int i = 1; i < MAXK; i++) if (koerper[i].da && !koerper[i].ruht) da = 1; if (!licht_neu && !da && !hatte) return; if (neu_hoch) return;
        hatte = da; licht_neu = 0; for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) stueck[1][y][z] = 0; for (int z = 0; z < SZ; z++) schneu[z] = 0; k_an = 1; z_an = 0; schritt = 1; return; }
    case 1: { int n = 220; while (n > 0 && k_an < MAXK) { K *k = &koerper[k_an]; if (!k->da || z_an >= k->nz) { k_an++; z_an = 0; continue; } int e = z_an + n; if (e > k->nz) e = k->nz; zellen_eintragen(k, z_an, e); n -= e - z_an; z_an = e; }
        gte_matrix(&Rm); gte_versatz(T[0], T[1], T[2]); if (k_an >= MAXK) schritt = 2; return; }
    case 2: for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) stueck[0][y][z] = stueck[1][y][z];
        sonne(); schritt = 3; return;
    case 3: for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) if (voll[y][z]) { u64 r = (u64)voll[y][z] << (y + OX); schneu[z + (y >> 1) + OZ] |= r | r << 1; }
        for (int z = 0; z < SZ; z++) { schat[z] = schneu[z]; belegt[1][z] = 0; for (int i = 0; i < 12; i++) if (schat[z] >> (i * 4) & 15) belegt[1][z] |= 1u << i; } schritt = 4; return;
    default: karte_zeilen((schritt - 4) * 8, (schritt - 3) * 8); if (++schritt == 8) { schritt = 0; neu_hoch = 1; } return;
    }
}
/* Nur aufrufen, wenn die GPU steht (Bildwechsel): 3 KB per DMA */
void licht_hochladen(void) {
    if (!neu_hoch) return; neu_hoch = 0;
    for (int z = 0; z < SZ; z++) belegt[0][z] = belegt[1][z];
    GP0 = 0x01000000; GP0 = 0xa0000000; GP0 = XY(352, 0); GP0 = XY(SX / 2, SZ * 2);
    D2_MADR = (u32)karte; D2_BCR = 16 | (SX * SZ / 2 / 16) << 16; D2_CHCR = 0x01000201; while (D2_CHCR & (1u << 24)) {}
    GP0 = 0x01000000;
}
void licht_start(void) {
    for (int i = 0; i < 512; i++) { u32 w = 0; for (int q = 0; q < 4; q++) { int dx = q & 1 ? 1 : -1, dy = q & 2 ? 1 : -1; 
#define BIT(x, y) (i >> ((x) + 1 + 3 * ((y) + 1)) & 1)
        int s = 9 * BIT(0, 0) + 3 * BIT(dx, 0) + 3 * BIT(0, dy) + BIT(dx, dy); w |= (u32)(s * 15 / 16) << (4 * q); } weich[i] = (u16)w; }
    for (int y = 0; y < NY; y++) for (int z = 0; z < NZ; z++) { hell[y][z] = 0; stueck[0][y][z] = 0; for (int x = 0; x < NX; x++) zl[PI(x, y, z)] &= 16; }
    licht_neu = 1; hatte = 0; schritt = 0; neu_hoch = 0; do licht_auftrag(); while (schritt);
}
void NI schatten_malen(u32 *o) {
    static u32 xy[3][13]; static u16 tz[3][13];
    for (int j = 0; j <= 8; j++) { u32 *a = xy[j & 1], *b = xy[(j & 1) ^ 1]; u16 *ta = tz[j & 1], *tb = tz[(j & 1) ^ 1];
        for (int i = 0; i < 13; i++) ta[i] = (u16)punkt((i * 4 - OX - MX) * B, 0, (j * 4 - OZ - MZ) * B, &a[i]);
        if (!j) continue; u32 da = 0; for (int q = -1; q < 5; q++) { int z = j * 4 - 4 + q; if (z >= 0 && z < SZ) da |= belegt[0][z]; } da |= da << 1 | da >> 1;
        for (int i = 0; i < 12; i++) if (da >> i & 1) { if (ta[i] < 170 || ta[i + 1] < 170 || tb[i] < 170 || tb[i + 1] < 170) continue;
            u32 *p = frei, u = 128 + i * 8, v = (j - 1) * 8; p[1] = 0x2e808080; p[2] = b[i]; p[3] = UV(u, v, PALD(P_SCHATTEN)); p[4] = b[i + 1]; p[5] = UV(u + 7, v, SEITE(320, 0, 0, 2));
            p[6] = a[i]; p[7] = UV(u, v + 7, 0); p[8] = a[i + 1]; p[9] = UV(u + 7, v + 7, 0); ein(o, p, 9); frei += 10; } }
}
int belegt_bei(s32 x, s32 y, s32 z) { int gx = (x >> 6) + MX, gy = -y >> 6, gz = (z >> 6) + MZ; return (u32)gx < NX && (u32)gy < NY && (u32)gz < NZ && (voll[gy][gz] | stueck[0][gy][gz]) >> gx & 1; }
