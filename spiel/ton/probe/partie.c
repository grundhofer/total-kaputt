/* Rechnet auf dem Mac eine kurze Partie mit dem echten Statikkern und schreibt auf, was ton_regeln.h daraus macht.
   Ergebnis: partie.h, abgespielt von plan.h (TEIL 5). Neu erzeugen: partie.sh */
#include <stdio.h>
#include "statik.h"
#include "haeuser.h"
#include "../ton_regeln.h"

static unsigned bild, anzahl;
static void zeile(int art, int a, int b, int c) { if (anzahl++ < 400) printf("    {%u, %d, %d, %d, %d},\n", bild, art, a, b, c); }
void ton_spiele(uint8_t nr, uint8_t laut, uint8_t seite, int8_t stufe) { zeile(nr, laut, seite, stufe); }
void ton_schleife(uint8_t nr, uint8_t laut) { zeile(100 + nr, laut, 0, 0); }

static struct { unsigned tick; u16 n, tempo; u8 seite; } flug[200];

int main(void)
{
    unsigned t, i, fluege = 0, laden = 0; int staub = 0; StEreignis e; StStueck s; StBlock b;
    printf("/* erzeugt von partie.sh aus dem Statikkern, nicht von Hand aendern: Bild, Nummer (ueber 100: Schleife), laut, Seite, Stufe */\n");
    printf("static const struct { uint16_t bild; uint8_t nr, laut, seite; int8_t stufe; } partie[] = {\n");
    st_laden(&HAUS[HAUS_WOHNHAUS]);
    while (!st_ruht() && laden++ < 3000) st_tick(65535u);
    while (st_ereignis(&e)) {}
    for (t = 0; t < 700; t++) {
        bild = 420 + 2 * t;
        if (t == 0 || t == 1 || t == 12) { st_sprengung(ST_IDX(t == 12 ? 4 : 8, 1, 3), 8, 500); ton_sprengung(t == 0, t == 12 ? 4 : 8); staub = 90; }
        st_tick(ST_BUDGET);
        while (st_ereignis(&e)) ton_ereignis(&e, (u8)(e.zelle % ST_NX * 15 / (ST_NX - 1)));
        while (st_stueck(&s)) {
            long y = s.sy, v = 0; unsigned n = 0;                       /* freier Fall, 1/256 Block; 0,0218 Block je Tick und Tick = 5,6 */
            while (y > 128) { v += 6; y -= v; n++; }
            if (fluege < 200) { flug[fluege].tick = t + n + 1; flug[fluege].n = s.bloecke; flug[fluege].tempo = (u16)v; flug[fluege++].seite = (u8)(s.sx < 0 ? 0 : s.sx / 273 > 15 ? 15 : s.sx / 273); }
            while (st_stueck_block(&b)) {}
        }
        for (i = 0; i < fluege; i++) if (flug[i].tick == t) { ton_aufprall(flug[i].n, flug[i].tempo, flug[i].seite); staub += flug[i].n; }
        ton_regeln_takt();
        if (staub > 127) staub = 127;
        if (t % 4 == 3) { if (staub) staub -= 2 + staub / 24; if (staub < 8) staub = 0; ton_staubwolke((u8)staub); }
    }
    printf("};\n#define PARTIE_ZAHL %u\n", anzahl > 400 ? 400 : anzahl);
    if (anzahl > 400) fprintf(stderr, "Tabelle zu klein: %u\n", anzahl);
    return anzahl > 400;
}
