/* Spielstand auf dem Mac pruefen: cc -fsanitize=undefined,address -I../../quelle test.c ../../quelle/speicher.c -o /tmp/x && /tmp/x */
#include "speicher.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int fehler, zahl;
#define IST(a) do { zahl++; if (!(a)) { fehler++; printf("FEHLER Zeile %d: %s\n", __LINE__, #a); } } while (0)
static bool gleich(const spielstand_t *a, const spielstand_t *b) { uint8_t x[SP_BYTES], y[SP_BYTES]; sp_packen(a, x); sp_packen(b, y); return !memcmp(x, y, SP_BYTES); }
int main(void)
{
	uint8_t e[2][SP_BYTES], alt[2][SP_BYTES]; spielstand_t s, t, v; int n; srand(1); sp_vorgabe(&v);
	/* leer, in beiden ueblichen Formen */
	memset(e, 0, sizeof e); IST(sp_waehlen(e, &t, &n) == SP_LEER && gleich(&t, &v)); memset(e, 255, sizeof e); IST(sp_waehlen(e, &t, &n) == SP_LEER && gleich(&t, &v));
	/* hin und zurueck, abwechselnde Abschriften, die neuere gilt; auch beim Ueberlauf der Nummer */
	s = v; s.nr = 0xFFFFFFF0u; int ziel = 0;
	for (int i = 0; i < 40; i++) { s.nr++; s.sterne[i % 48] = rand() & 7; s.best[i % 48] = rand(); s.gelernt = rand(); s.optionen = rand() & SO_ALLE; s.sprache = i & 1; s.siege[i & 1]++; sp_packen(&s, e[ziel]); ziel ^= 1; IST(sp_waehlen(e, &t, &n) == SP_GUT && gleich(&s, &t) && n == ziel); }
	/* jedes einzelne gekippte Bit wird bemerkt; dann gilt die andere Abschrift */
	spielstand_t vor = s; memcpy(alt, e, sizeof e); sp_auspacken(e[ziel], &vor); int neu = ziel ^ 1;
	for (int b = 0; b < SP_BYTES * 8; b++) { memcpy(e, alt, sizeof e); e[neu][b / 8] ^= 1 << b % 8; int l = sp_waehlen(e, &t, &n); IST(l == SP_GUT && gleich(&t, &vor) && n == neu); }
	/* Stromausfall mitten im Schreiben: beliebige Menge der 22 Bloecke ist schon neu. Der alte oder der neue Stand gilt, nie ein Gemisch */
	for (int i = 0; i < 20000; i++) { memcpy(e, alt, sizeof e); spielstand_t w = s; w.nr++; w.best[3] = rand(); w.sterne[7] = rand() & 7; uint8_t a[SP_BYTES]; sp_packen(&w, a); for (int b = 0; b < SP_BYTES / 8; b++) if (rand() & 1) memcpy(e[ziel] + b * 8, a + b * 8, 8); IST(sp_waehlen(e, &t, &n) == SP_GUT && (gleich(&t, &s) || gleich(&t, &w))); }
	/* Unsinn in beiden: Vorgaben, kein Absturz */
	for (int i = 0; i < 20000; i++) { for (unsigned j = 0; j < sizeof e; j++) ((uint8_t *)e)[j] = rand(); IST(sp_waehlen(e, &t, &n) == SP_KAPUTT && gleich(&t, &v)); }
	/* neuere Fassung mit richtiger Pruefsumme: nicht anfassen */
	memcpy(e, alt, sizeof e); { uint8_t *p = e[1]; p[2] = SP_FASSUNG + 1; uint32_t c = ~0u; for (int i = 0; i < 172; i++) { c ^= p[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & -(c & 1)); } c = ~c; p[172] = c >> 24; p[173] = c >> 16; p[174] = c >> 8; p[175] = c; } IST(sp_waehlen(e, &t, &n) == SP_NEUER && gleich(&t, &v));
	printf("%d Pruefungen, %d Fehler\n", zahl, fehler); return fehler != 0;
}
