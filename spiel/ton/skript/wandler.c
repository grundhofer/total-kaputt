/* BRR (SNES) und ADPCM (PS1) packen und entpacken.
   wandler brr|vag|unbrr|unvag EIN AUS [Schleifenanfang in Werten, -1 = keine]
   EIN beim Packen: s16 mono ohne Kopf, Laenge ein Vielfaches von 16 (BRR) oder 28 (PS1).
   Rechnet wie die Tonchips; der Fehler wird gegen das wirklich Hoerbare gemessen. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int kl(int x) { return x < -32768 ? -32768 : x > 32767 ? 32767 : x; }

/* Vorhersage beim SNES, Rechenweg des S-DSP (halbe Werte, letzte Stelle faellt weg) */
static int brr_wert(int n, int s, int f, int p1, int p2) {
    int x = s > 12 ? (n < 0 ? -2048 : 0) : (n * (1 << s)) >> 1;
    p2 >>= 1;
    if (f == 1) x += (p1 >> 1) + ((-p1) >> 5);
    if (f == 2) x += p1 - p2 + (p2 >> 4) + ((p1 * -3) >> 6);
    if (f == 3) x += p1 - p2 + ((p1 * -13) >> 7) + ((p2 * 3) >> 4);
    return (int16_t)(kl(x) * 2);
}
static const int k0[5] = {0, 60, 115, 98, 122}, k1[5] = {0, 0, -52, -55, -60};
static int vag_wert(int n, int s, int f, int p1, int p2) {
    return kl((n * 4096 >> s) + ((p1 * k0[f] + p2 * k1[f] + 32) >> 6));
}
typedef int (*Wert)(int, int, int, int, int);

static void packe(const int16_t *x, int n, int laenge, int filter, int smax, Wert w, int *f_, int *s_, int8_t *nib, int *p1_, int *p2_) {
    double best = 1e30; int b1 = 0, b2 = 0;
    (void)n;
    for (int f = 0; f < filter; f++) for (int s = 0; s <= smax; s++) {
        int p1 = *p1_, p2 = *p2_; double e = 0; int8_t t[28];
        for (int i = 0; i < laenge && e < best; i++) {
            int v0 = w(0, s, f, p1, p2), gut = 0, gv = v0; long gd = labs((long)v0 - x[i]);
            int a = w(1, s, f, 0, 0) - w(0, s, f, 0, 0); if (a == 0) a = 1;
            int m = (int)(((long)x[i] - v0) / a);
            for (int k = m - 1; k <= m + 1; k++) {
                int q = k < -8 ? -8 : k > 7 ? 7 : k, v = w(q, s, f, p1, p2); long d = labs((long)v - x[i]);
                if (d < gd) { gd = d; gut = q; gv = v; }
            }
            t[i] = (int8_t)gut; e += (double)gd * gd; p2 = p1; p1 = gv;
        }
        if (e < best) { best = e; *f_ = f; *s_ = s; memcpy(nib, t, 28); b1 = p1; b2 = p2; }
    }
    *p1_ = b1; *p2_ = b2;
}

int main(int c, char **v) {
    if (c < 4) return 2;
    FILE *e = fopen(v[2], "rb"), *a = fopen(v[3], "wb"); if (!e || !a) return 2;
    static uint8_t roh[8 << 20]; long g = fread(roh, 1, sizeof roh, e);
    int schleife = c > 4 ? atoi(v[4]) : -1, snes = strstr(v[1], "brr") != 0, L = snes ? 16 : 28, p1 = 0, p2 = 0;
    if (v[1][0] == 'u') {
        int B = snes ? 9 : 16;
        for (long i = 0; i + B <= g; i += B) {
            const uint8_t *b = roh + i; int s, f, ende;
            if (snes) { s = b[0] >> 4; f = b[0] >> 2 & 3; ende = b[0] & 1; } else { s = b[0] & 15; f = b[0] >> 4; ende = b[1] & 1; }
            for (int k = 0; k < L; k++) {
                int n = snes ? (k & 1 ? b[1 + k / 2] : b[1 + k / 2] >> 4) : (k & 1 ? b[2 + k / 2] >> 4 : b[2 + k / 2]);
                n = (n & 15) - ((n & 8) << 1);
                int16_t x = (int16_t)(snes ? brr_wert(n, s, f, p1, p2) : vag_wert(n, s, f, p1, p2));
                p2 = p1; p1 = x; fwrite(&x, 2, 1, a);
            }
            if (ende) break;
        }
    } else {
        const int16_t *x = (const int16_t *)roh; long n = g / 2;
        if (n % L || (schleife >= 0 && schleife % L)) { fprintf(stderr, "Laenge kein Vielfaches von %d\n", L); return 2; }
        for (long i = 0; i < n; i += L) {
            int f = 0, s = 0; int8_t t[28]; uint8_t b[16] = {0};
            int erster = i == 0 || i == schleife, letzter = i + L >= n;      /* dort keine Vorhersage */
            packe(x + i, (int)(n - i), L, erster ? 1 : snes ? 4 : 5, 12, snes ? brr_wert : vag_wert, &f, &s, t, &p1, &p2);
            if (snes) {
                b[0] = (uint8_t)(s << 4 | f << 2 | (letzter ? 1 | (schleife >= 0) << 1 : 0));
                for (int k = 0; k < 16; k++) b[1 + k / 2] |= (uint8_t)((t[k] & 15) << (k & 1 ? 0 : 4));
                fwrite(b, 9, 1, a);
            } else {
                b[0] = (uint8_t)(s | f << 4);
                b[1] = (uint8_t)((letzter ? (schleife >= 0 ? 3 : 1) : 0) | (i == schleife ? 4 : 0));
                for (int k = 0; k < 28; k++) b[2 + k / 2] |= (uint8_t)((t[k] & 15) << (k & 1 ? 4 : 0));
                fwrite(b, 16, 1, a);
            }
        }
    }
    return fclose(a);
}
