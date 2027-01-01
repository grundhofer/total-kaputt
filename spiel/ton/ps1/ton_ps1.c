/* Bruchlast: Ton auf der PS1. Geraeusche und Musik auf den 24 Stimmen der SPU, Hall aus der SPU.
   Braucht die Kette (ps1.h) und ton_vb, den Inhalt von ton.vb im Hauptspeicher.
   Nach ton_start wird ton_vb nicht mehr gebraucht. Registerangaben nach psx-spx. */
#include "ps1.h"
#include "../ton.h"
#include "ton_tab.h"

#define STIMME(v, r) R16(0x1f801c00 + (v) * 16 + (r))
#define MUSIKSTIMMEN 6                  /* 0 bis 5 Musik, 6 bis 23 Geraeusche */
#define HALL_ANFANG 0x7c000             /* letzte 16 KB */

extern const u8 ton_vb[];

static struct { u8 nr, vorrang, alter; } st[24];
static struct { u16 ort; u8 warten, laenge, ins, laut, seite; } mu[MUSIKSTIMMEN];
static u8 mu_zahl, mu_tempo, mu_zeile, mu_blende;
static int mu_laut;
static u32 hall_maske, kon, kof;

/* gleiche Leistung auf beiden Seiten; Mitte = Seite 8 */
static const u8 links[16] = {127, 126, 124, 121, 117, 111, 105, 98, 90, 81, 71, 61, 49, 37, 25, 13};
static const u8 rechts[16] = {13, 25, 37, 49, 61, 71, 81, 86, 90, 98, 105, 111, 117, 121, 125, 127};
static const u16 stufen[16] = {2580, 2734, 2896, 3069, 3251, 3444, 3649, 3866, 4096, 4340, 4598, 4871, 5161, 5468, 5793, 6137};

/* In den Tonspeicher per DMA (Kanal 4). bytes: Vielfaches von 64, ton.vb ist so aufgefuellt.
   Nicht spu_laden: das bringt in PCSX-Redux grosse Mengen durcheinander. */
static void dma_laden(u32 ort, const void *daten, u32 bytes)
{
    u16 an = R16(0x1f801daa) & ~0x30;
    DPCR |= 0x000b0000;
    R16(0x1f801daa) = an;
    for (int i = 0; i < 10000 && (R16(0x1f801dae) & 0x30); i++) {}
    R16(0x1f801da6) = ort >> 3;
    R16(0x1f801daa) = an | 0x20;
    for (int i = 0; i < 10000 && (R16(0x1f801dae) & 0x30) != 0x20; i++) {}
    R32(0x1f8010c0) = (u32)daten;
    R32(0x1f8010c4) = 16 | (bytes / 64) << 16;
    R32(0x1f8010c8) = 0x01000201;
    while (R32(0x1f8010c8) & 0x01000000) {}
    for (int i = 0; i < 10000 && (R16(0x1f801dae) & 0x400); i++) {}
    R16(0x1f801daa) = an;
}

/* Hall: eigene Einstellung, kleiner Platz zwischen Haeusern. Laengen in Werten bei 22.050 Hz, Register zaehlen je 4. */
static void hall_start(void)
{
    enum { LS = 1400, RS = 1520, LD = 1180, RD = 1660, A1 = 340, A2 = 124,
           oLS = LS, oRS = oLS + 4 + RS, oLD = oRS + 4 + LD, oRD = oLD + 4 + RD,
           oLA1 = oRD + 4 + A1, oRA1 = oLA1 + 4 + A1, oLA2 = oRA1 + 4 + A2, oRA2 = oLA2 + 4 + A2 };
    static const s16 r[32] = {
        A1 / 4, A2 / 4, 0x4a00, 0x3c00, 0x3000, 0x2a00, -0x2400, 0x4e00, 0x4800, 0x4000,
        oLS / 4, oRS / 4, (oLS - 610) / 4, (oRS - 730) / 4, (oLS - 1130) / 4, (oRS - 1210) / 4,
        (oLS - LS) / 4, (oRS - RS) / 4, oLD / 4, oRD / 4, (oLD - 470) / 4, (oRD - 560) / 4, (oLD - 930) / 4, (oRD - 1390) / 4,
        (oLD - LD) / 4, (oRD - RD) / 4, oLA1 / 4, oRA1 / 4, oLA2 / 4, oRA2 / 4, 0x5000, 0x5000 };
    static const u32 still[256];
    u16 an = R16(0x1f801daa);
    R16(0x1f801daa) = an & ~0x80;
    R16(0x1f801d84) = 0; R16(0x1f801d86) = 0;
    R16(0x1f801da2) = HALL_ANFANG >> 3;
    for (int i = 0; i < 32; i++) R16(0x1f801dc0 + 2 * i) = (u16)r[i];
    vblank_warten(); vblank_warten();           /* erst muss der Hall am neuen Ort lesen, sonst knackt es beim Einschalten */
    for (u32 a = HALL_ANFANG; a < 0x80000; a += sizeof still) dma_laden(a, still, sizeof still);
    R16(0x1f801daa) = an | 0x80;
    vblank_warten(); vblank_warten();
    R16(0x1f801d84) = 0x1c00; R16(0x1f801d86) = 0x1c00;
}

void ton_start(void)
{
    dma_laden(TON_VB_ADRESSE, ton_vb, TON_VB_BYTES);
    hall_start();
    for (int i = 0; i < 24; i++) st[i].nr = 0;
    mu_zahl = 0; hall_maske = kon = kof = 0;
}

static void lautstaerke(int v, u32 laut, int seite)     /* laut bis 0x3fff */
{
    STIMME(v, 0) = (u16)(laut * links[seite & 15] >> 7);
    STIMME(v, 2) = (u16)(laut * rechts[seite & 15] >> 7);
}

static void anschlagen(int v, int hall)
{
    if (hall) hall_maske |= 1u << v; else hall_maske &= ~(1u << v);
    kon |= 1u << v; kof &= ~(1u << v);
}

void ton_spiele(u8 nr, u8 laut, u8 seite, s8 stufe)
{
    if (nr == 0 || nr >= TON_ANZAHL) return;
    const TonEff *e = &ton_eff[nr];
    int wahl = -1, gleich = 0, alt = -1, best = 1 << 16;
    for (int v = 23; v >= MUSIKSTIMMEN; v--) {
        if (st[v].nr == nr) { gleich++; if (alt < 0 || st[v].alter > st[alt].alter) alt = v; }
        int w = st[v].nr ? (st[v].vorrang << 8) + 255 - st[v].alter : -1;
        if (w < best) { best = w; wahl = v; }
    }
    if (gleich >= e->grenze) wahl = alt;                 /* oft genug: das aelteste ersetzen */
    else if (best >= 0 && (best >> 8) > e->vorrang) return;
    if (stufe < -8) stufe = -8;
    if (stufe > 7) stufe = 7;
    st[wahl].nr = nr; st[wahl].vorrang = e->vorrang; st[wahl].alter = 0;
    lautstaerke(wahl, (u32)e->laut * (laut > 127 ? 127 : laut) / 127, seite);
    STIMME(wahl, 4) = (u16)((u32)e->hoehe * stufen[stufe + 8] >> 12);
    STIMME(wahl, 6) = e->start; STIMME(wahl, 8) = e->adsr1; STIMME(wahl, 10) = e->adsr2;
    anschlagen(wahl, e->hall);
}

void ton_schleife(u8 nr, u8 laut)
{
    for (int v = MUSIKSTIMMEN; v < 24; v++)
        if (st[v].nr == nr) {
            if (laut) lautstaerke(v, (u32)ton_eff[nr].laut * laut / 127, 8);
            else {                                        /* klingt in rund 3 s aus; 255: Neustart nimmt eine andere Stimme */
                STIMME(v, 10) = 0x1fc0 | 0x20 | 13; kof |= 1u << v;
                st[v].nr = 255; st[v].vorrang = 0; st[v].alter = 0;
            }
            return;
        }
    if (laut) ton_spiele(nr, laut, 8, 0);
}

void ton_alles_aus(void)
{
    for (int v = MUSIKSTIMMEN; v < 24; v++) if (st[v].nr) { kof |= 1u << v; kon &= ~(1u << v); st[v].nr = 0; }
}

void ton_musik_aus(u8 schritt)
{
    if (schritt) { mu_blende = schritt; return; }
    for (int i = 0; i < mu_zahl; i++) kof |= 1u << i;
    mu_zahl = 0; mu_blende = 0;
}

void ton_musik(u8 stueck, u8 laut)
{
    ton_musik_aus(0);
    const u8 *p = ton_noten + ton_lied[stueck];
    mu_tempo = p[0]; mu_zahl = p[1]; mu_laut = laut; mu_zeile = 1;
    for (int i = 0; i < mu_zahl; i++) { mu[i].ort = (u16)(p[2 + 2 * i] | p[3 + 2 * i] << 8); mu[i].warten = 1; }
}

static void musiklaut(int i)
{
    lautstaerke(i, (u32)ton_ins[mu[i].ins].laut * mu[i].laut / 16 * (u32)mu_laut / 256, mu[i].seite);
}

static int lesen(int i)                 /* 0 = Stueck zu Ende */
{
    for (;;) {
        u8 b = ton_noten[mu[i].ort++];
        if (b <= 0x61) {
            mu[i].warten = mu[i].laenge;
            if (b == 0x61) kof |= 1u << i;
            else if (b < 0x60) {
                const TonIns *t = &ton_ins[mu[i].ins];
                musiklaut(i);
                STIMME(i, 4) = ton_hoehen[t->anfang + b - t->tief];
                STIMME(i, 6) = t->start; STIMME(i, 8) = t->adsr1; STIMME(i, 10) = t->adsr2;
                anschlagen(i, t->hall);
            }
            return 1;
        }
        if (b < 0xc0) mu[i].laenge = (b & 63) + 1;
        else if (b < 0xd0) mu[i].ins = b & 15;
        else if (b < 0xe0) mu[i].laut = b & 15;
        else if (b < 0xf0) mu[i].seite = b & 15;
        else if (b == 0xf0) mu[i].ort = (u16)(ton_noten[mu[i].ort] | ton_noten[mu[i].ort + 1] << 8);
        else { mu[i].ort--; mu[i].warten = 255; return 0; }
    }
}

void ton_takt(void)
{
    if (mu_zahl) {
        if (mu_blende) {
            mu_laut -= mu_blende;
            if (mu_laut <= 0) ton_musik_aus(0);
            else for (int i = 0; i < mu_zahl; i++) musiklaut(i);
        }
        if (mu_zahl && --mu_zeile == 0) {
            int ende = 0;
            mu_zeile = mu_tempo;
            for (int i = 0; i < mu_zahl; i++) if (--mu[i].warten == 0 && !lesen(i) && i == 0) ende = 1;
            if (ende) mu_zahl = 0;
        }
    }
    u32 fertig = R16(0x1f801d9c) | (u32)R16(0x1f801d9e) << 16;       /* Endmarke erreicht */
    for (int v = MUSIKSTIMMEN; v < 24; v++) {
        if (!st[v].nr) continue;
        if (st[v].alter < 255) st[v].alter++;
        if (st[v].alter > 3 && (st[v].nr == 255 || ton_eff[st[v].nr].schleife ? !STIMME(v, 12) : fertig >> v & 1)) st[v].nr = 0;
    }
    if (kof) { R16(0x1f801d8c) = (u16)kof; R16(0x1f801d8e) = (u16)(kof >> 16); }
    R16(0x1f801d98) = (u16)hall_maske; R16(0x1f801d9a) = (u16)(hall_maske >> 16);
    if (kon) { R16(0x1f801d88) = (u16)kon; R16(0x1f801d8a) = (u16)(kon >> 16); }
    kon = kof = 0;
}
