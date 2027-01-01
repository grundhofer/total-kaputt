/* Vergleichskern: ein Lastdurchlauf ueber 10x8x10 Bloecke. Kein Spielcode,
 * nur ein Muster mit demselben Zugriffsbild wie eine Statik (Felder in WRAM,
 * Nachbarn oben, unten, seitlich). Laeuft unveraendert auch durch 816-tcc. */
#include "kern.h"

uint8_t  mat[804];
uint16_t last[804];
uint16_t gew[804];
const uint16_t gewicht[4] = { 0, 10, 24, 6 };

void last_vorbereiten(void)
{
    uint16_t i;
    for (i = 0; i < 800; i++) {
        last[i] = 0;
        mat[i] = (i % 7 == 3) ? 0 : (uint8_t)(1 + (i & 1));
        gew[i] = gewicht[mat[i]];
    }
}

void last_c(void)
{
    int16_t i;
    for (i = 699; i >= 0; i--) {
        uint8_t m = mat[i + 100];
        uint16_t w;
        if (!m)
            continue;
        w = last[i + 100] + gewicht[m];
        if (mat[i])
            last[i] += w;
        else {
            w >>= 1;
            last[i + 99] += w;
            last[i + 101] += w;
        }
    }
}

/* Dasselbe mit Wortfeld gew[] (0 = leer) und Zeigern statt Feldzugriffen. */
void last_c2(void)
{
    uint16_t *l = &last[699];
    uint16_t *g = &gew[699];
    uint16_t n = 700, w;
    do {
        w = g[100];
        if (w) {
            w += l[100];
            if (g[0])
                l[0] += w;
            else {
                w >>= 1;
                l[99] += w;
                l[101] += w;
            }
        }
        l--;
        g--;
    } while (--n);
}

uint16_t last_summe(void)
{
    uint16_t i, s = 0;
    for (i = 0; i < 800; i++)
        s = (uint16_t)(s * 3 + last[i]);
    return s;
}
