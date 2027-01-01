/* Kettenprobe SNES: Kugel mit dem Steuerkreuz bewegen, A schlaegt zu.
 * Zeigt Modus 1, HDMA-Himmel, Farbmischung, Sprites, DMA, C und Assembler,
 * dazu ein Tonprogramm auf dem SPC700. */
#include "snes.h"

#define BREIT 10
#define HOCH  9
#define ANZAHL 32

extern const __far uint8_t vorne[], sprites[], farben[], himmel_rg[], himmel_b[], ton[];
extern void truemmer_schritt(void);

volatile uint16_t bild_zaehler, bereit, verpasst, taste, taste_neu;
uint16_t karte_neu, rollen_x;
uint8_t  oam[544];
uint16_t karte[1024];

uint16_t tx[ANZAHL], ty[ANZAHL], tlebt[ANZAHL];
int16_t  tvx[ANZAHL], tvy[ANZAHL];

uint8_t  haus[HOCH][BREIT];  /* 0 weg, 1 angeschlagen, 2 heil */
int16_t  kugel_x, kugel_y;
uint16_t treffer, steine_weg, schritte;
static uint16_t t_naechster, zufall = 0xACE1;

__attribute__((noinline))
static void dma(uint8_t art, uint8_t ziel, const __far void *q, uint16_t n)
{
    uint32_t a = (uint32_t)q;
    R8(0x4300) = art;
    R8(0x4301) = ziel;
    R16(0x4302) = (uint16_t)a;
    R8(0x4304) = (uint8_t)(a >> 16);
    R16(0x4305) = n;
    MDMAEN = 1;
}

/* noinline: setzt cc65816 5.19 die Adresse direkt ein, bricht er mit
 * "illegal nesting of relocation operators" ab. */
__attribute__((noinline))
static void hdma(uint16_t kanal, uint8_t art, uint8_t ziel, const __far void *q)
{
    uint32_t a = (uint32_t)q;
    volatile uint8_t *k = &R8(0x4300) + kanal * 16;
    k[0] = art;
    k[1] = ziel;
    k[2] = (uint8_t)a;
    k[3] = (uint8_t)(a >> 8);
    k[4] = (uint8_t)(a >> 16);
}

/* Tonprogramm ueber das IPL-ROM des SPC700 nach $0200 laden und starten. */
#define TON_BYTES 0x120
static void ton_laden(void)
{
    uint16_t i;
    while (R16(0x2140) != 0xBBAA)
        ;
    R8(0x2141) = 1;
    R16(0x2142) = 0x0200;
    R8(0x2140) = 0xCC;
    while (R8(0x2140) != 0xCC)
        ;
    for (i = 0; i < TON_BYTES; i++) {
        R8(0x2141) = ton[i];
        R8(0x2140) = (uint8_t)i;
        while (R8(0x2140) != (uint8_t)i)
            ;
    }
    R8(0x2141) = 0;
    R16(0x2142) = 0x0200;
    i = (i + 2) | 1;
    R8(0x2140) = (uint8_t)i;
    while (R8(0x2140) != (uint8_t)i)
        ;
}

static uint16_t wuerfeln(void)
{
    zufall = (zufall >> 1) ^ (uint16_t)(-(int16_t)(zufall & 1) & 0xB400);
    return zufall;
}

static void karte_block(uint16_t x, uint16_t y, uint16_t kachel)
{
    uint16_t *k = &karte[(y * 2) * 32 + x * 2];
    k[0] = kachel;
    k[1] = kachel ? kachel + 1 : 0;
    k[32] = kachel ? kachel + 2 : 0;
    k[33] = kachel ? kachel + 3 : 0;
}

static void haus_zeichnen(uint16_t x, uint16_t y)
{
    static const uint16_t bild[3] = { 0, 5, 1 };
    karte_block(3 + x, 4 + y, bild[haus[y][x]]);
    karte_neu = 1;
}

static void brocken(uint16_t x, uint16_t y)
{
    uint16_t i, t;
    for (i = 0; i < 3; i++) {
        t = t_naechster;
        t_naechster = (t + 1) & (ANZAHL - 1);
        tx[t] = (48 + x * 16 + i * 4) << 8;
        ty[t] = (64 + y * 16 + i * 3) << 8;
        tvx[t] = (int16_t)(wuerfeln() & 511) - 256;
        tvy[t] = -(int16_t)(wuerfeln() & 511);
        tlebt[t] = 4;
    }
}

/* Ein Stein ohne Stein darunter faellt, ausser beide Nachbarn stehen selbst fest. */
void nachsacken(void)
{
    uint8_t *h = &haus[HOCH - 2][BREIT - 1];
    int16_t x, y;
    for (y = HOCH - 2; y >= 0; y--)
        for (x = BREIT - 1; x >= 0; x--, h--) {
            if (!h[0] || h[BREIT])
                continue;
            if (x > 0 && x < BREIT - 1 && h[-1] && h[1] && h[BREIT - 1] && h[BREIT + 1])
                continue;
            h[0] = 0;
            steine_weg++;
            haus_zeichnen(x, y);
            brocken(x, y);
            return;     /* hoechstens ein Stein je Aufruf: sieht nach Einsturz aus */
        }
}

static void schlagen(void)
{
    int16_t x = (kugel_x + 16 - 48) >> 4, y = (kugel_y + 16 - 64) >> 4;
    if (x < 0 || y < 0 || x >= BREIT || y >= HOCH || !haus[y][x])
        return;
    treffer++;
    R8(0x2140) = (uint8_t)(0x80 | treffer);   /* Rauschschlag */
    if (--haus[y][x] == 0) {
        steine_weg++;
        brocken(x, y);
    }
    haus_zeichnen(x, y);
}

void sprites_bauen(void)
{
    uint8_t *o = oam;
    uint16_t i;
    o[0] = (uint8_t)kugel_x;
    o[1] = (uint8_t)kugel_y;
    o[2] = 0;
    o[3] = 0x30;
    o += 4;
    for (i = 0; i < ANZAHL; i++, o += 4) {
        if (tlebt[i]) {
            o[0] = (uint8_t)(tx[i] >> 8);
            o[1] = (uint8_t)(ty[i] >> 8);
            o[2] = 4 + ((bild_zaehler >> 2) + i & 3) * 2;
            o[3] = 0x30;
        } else
            o[1] = 240;
    }
}

void warten(void)
{
    bereit = 1;
    while (bereit)
        ;
}

static void aufbauen(void)
{
    uint16_t x, y;

    VMAIN = 0x80;
    VMADD = 0x0000;
    dma(1, 0x18, vorne, 145 * 32);
    VMADD = 0x4000;
    dma(1, 0x18, sprites, 64 * 32);
    CGADD = 0;
    dma(0, 0x22, farben, 512);

    /* BG2: Haeuserzeile, Palette 1 */
    VMADD = 0x5400 + 18 * 32;
    for (y = 0; y < 8; y++)
        for (x = 0; x < 32; x++)
            R16(0x2118) = 0x0400 + 17 + y * 16 + (x & 15);

    for (x = 0; x < 16; x++) {
        karte_block(x, 13, 9);
        karte_block(x, 14, 13);
    }
    for (y = 0; y < HOCH; y++)
        for (x = 0; x < BREIT; x++) {
            haus[y][x] = 2;
            haus_zeichnen(x, y);
        }

    for (x = 0; x < 128; x++)
        oam[x * 4 + 1] = 240;
    oam[512] = 2;           /* Sprite 0 gross (32x32), alle anderen 16x16 */

    BGMODE = 1;
    BG1SC = 0x50;
    BG2SC = 0x54;
    BG12NBA = 0;
    OBSEL = 0x62;           /* 16x16 und 32x32, Kacheln ab Wort $4000 */
    TM = 0x13;
    CGWSEL = 0;
    CGADSUB = 0x20;         /* Mischfarbe nur auf den leeren Hintergrund */

    /* Himmel: Kanal 6 Rot+Gruen, Kanal 7 Blau */
    hdma(6, 2, 0x32, himmel_rg);
    hdma(7, 0, 0x32, himmel_b);
}

void spielschritt(void)
{
    if (taste & TASTE_LINKS  && kugel_x > 0)   kugel_x -= 2;
    if (taste & TASTE_RECHTS && kugel_x < 224) kugel_x += 2;
    if (taste & TASTE_HOCH   && kugel_y > 0)   kugel_y -= 2;
    if (taste & TASTE_RUNTER && kugel_y < 176) kugel_y += 2;
    if (taste_neu & TASTE_A)
        schlagen();
    if ((bild_zaehler & 3) == 0)
        nachsacken();
    truemmer_schritt();
    sprites_bauen();
    rollen_x = bild_zaehler >> 2;
    schritte++;
}

int main(void)
{
    kugel_x = 8;
    kugel_y = 40;
    ton_laden();
    aufbauen();
    bereit = 1;
    NMITIMEN = 0x81;
    while (bereit)
        ;
    HDMAEN = 0xC0;
    INIDISP = 0x0F;
    for (;;) {
        spielschritt();
        warten();
    }
}
