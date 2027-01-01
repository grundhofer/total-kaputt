/* Haupt-CPU: Pad, Sprites, Staub, Uebergabe an die Grafik; der SA-1 rechnet das Spiel. Laeuft vollstaendig aus dem WRAM (Abschnitt wcode). */
#pragma clang section text="wcode"
#include "haupt.h"
#define SPL 48
extern const volatile __far uint16_t LEVEL_START;
extern void sa1_starten(void), splitter(void), staub_a(uint16_t sinken), staub_b(uint16_t zeile);
uint8_t oam[544], feld[18 * 16], neu[18 * 16], blitz_r, blitz_g, blitz_b, hdma_an, helligkeit;
uint16_t karte3[448], wahl3[416], feld_da, feld_fertig, farb_da;      /* karte3: eine leere Zeile Vorlauf, uebertragen wird ab der zweiten */
uint16_t sx[SPL], sy[SPL], svx[SPL], svy[SPL], sg[SPL], sl[SPL], st[SPL], sf[SPL], sa[SPL], zeil[18], spl_max;
volatile uint16_t bild_zaehler, phase, verpasst, fertig, farb_quelle;
int16_t wack_x, wack_y;
volatile uint16_t pad, pad2; volatile uint8_t pad2_da; static __far uint16_t dran_alt; uint16_t zwei;
static uint16_t pad2_hat; uint16_t zwei_pads(void) { return pad2_hat; }      /* das zweite Pad zaehlt erst, wenn darauf gedrueckt wurde: viele Emulatoren melden dort immer eins, dann ginge das Weitergeben nicht */
uint16_t ring_lese, naechster, wackel, blitz, blitz_x, blitz_y, kugel, hammer, hx, hy, zufall_h, taste_alt, staub_an, geschwenkt, staub_takt, anzeige;
int16_t kx, ky, kdx, kdy;
__far uint8_t st27[64], st9[64], st3[64], st1[64];
__far uint16_t muster[1296]; __far uint8_t rausch[18 * 13 + 66];
#define WELLE  0x7e7800UL
volatile uint16_t halt, auf_n, auf_ziel; volatile uint32_t auf_quelle;      /* halt: kein neuer Takt. auf_*: Kacheln nachladen, der IRQ setzt auf_n auf 0 */
uint16_t taste, neu_t, steuern, zusatz, dunkel, zeig, meldung;      /* steuern: 0 nichts, 1 alles, 2 nur drehen und Last ansehen. zeig: Werkzeug und Zielkreuz im Bild */
uint16_t o_musik, o_ton, o_blitze, o_wackeln;

__attribute__((noinline)) static void dma(uint8_t art, uint8_t ziel, uint32_t q, uint16_t n)
{ R8(0x4300) = art; R8(0x4301) = ziel; R16(0x4302) = (uint16_t)q; R8(0x4304) = (uint8_t)(q >> 16); R16(0x4305) = n; MDMAEN = 1; }
static uint16_t zuf(void) { zufall_h ^= zufall_h << 7; zufall_h ^= zufall_h >> 9; zufall_h ^= zufall_h << 8; return zufall_h; }
void sprite(uint16_t n, uint16_t x, uint16_t y, uint16_t t) { uint16_t *o = (uint16_t *)(oam + (n << 2)); o[0] = (y - 1) << 8 | (x & 255); o[1] = t; }

void weg(uint16_t n) { sprite(n, 0, 225, 0); }

/* Arten 0 bis 2 Splitter, 3 Glas, 4 bis 6 ganzer Block, 7 Rieselkorn, 8 Funke */
static void neu_splitter(uint16_t art, int16_t x, int16_t y, uint16_t g)
{
    static const __far uint16_t kachel[9] = {0x3360, 0x3380, 0x33a0, 0x31cc, 0x3300, 0x3320, 0x3328, 0x33ec, 0x36ec};
    static const __far uint16_t maske[9] = {0x000c, 0x000c, 0x000c, 0x0004, 0x001c, 0x000c, 0x000c, 0x8004, 0x0004};
    uint16_t i = naechster, r = zuf(); int16_t vx, vy; uint16_t *o = (uint16_t *)(oam + 32 + (i << 2));
    x -= 8; y -= 8;
    if (x < 0 || x > 240) return;
    naechster = i + 1 == SPL ? 0 : i + 1;
    vx = (int16_t)(r & 63) - 32; vy = -(int16_t)(r >> 6 & 63) - 14; sa[i] = 5; sl[i] = 44 + (r >> 11);
    if (art == 7) { vx = 0; vy = (int16_t)(r & 7); sa[i] = 2; sl[i] = 60; x += (int16_t)(r >> 4 & 7) - 4; }
    else if (art == 8) { vx >>= 1; vy = -(int16_t)(r >> 6 & 31) - 8; sa[i] = 0xffff; sl[i] = 18 + (r >> 12); }
    else if (art > 3) { vx >>= 1; vy >>= 1; sl[i] = 70 + (r >> 10); }
    sx[i] = x << 4; sy[i] = y << 4; svx[i] = vx; svy[i] = vy; sg[i] = art == 8 ? 0x7000 : (g - 8) << 4;
    if ((int16_t)sg[i] <= (int16_t)sy[i]) sg[i] = sy[i] + 32;
    st[i] = kachel[art]; sf[i] = maske[art]; o[1] = kachel[art];
}
static void staubquelle(int16_t x, int16_t y, uint16_t menge)
{
    int16_t cx = (x + 8) >> 4, cy = (y + 8) >> 4; uint8_t *p;
    if (cx < 1 || cx > 15 || cy < 1 || cy > 12) return;
    p = feld + 18 + 1 + cx; while (cy--) p += 18;
    if (p[0] < menge) p[0] = menge;
    if (menge < 21) menge = 21;
    if (p[-1] < menge - 14) p[-1] = menge - 14;
    if (p[1] < menge - 14) p[1] = menge - 14;
    if (p[-18] < menge - 20) p[-18] = menge - 20;
    staub_an = 220;
}
/* Quellen, die nachquellen: E_STAUB mit Menge ueber 63, obere Bits = Dauer in Achtelsekunden */
#define QUELLEN 12
static int16_t qx[QUELLEN], qy[QUELLEN]; static uint16_t qm[QUELLEN], qt[QUELLEN], q_n;
static void neue_quelle(int16_t x, int16_t y, uint16_t g) { uint16_t i = q_n; q_n = i + 1 == QUELLEN ? 0 : i + 1; qx[i] = x; qy[i] = y; qm[i] = g & 63; qt[i] = g >> 6 << 1; }
static void quellen(void)
{
    uint16_t i;
    for (i = 0; i < QUELLEN; i++) if (qt[i]) { qt[i]--; staubquelle(qx[i], qy[i] - (int16_t)(zuf() & 24), qm[i]); if (qm[i] > 26 && qt[i] < 8) qm[i] -= 4; if (qt[i] & 1) qy[i] -= 3; }
}
/* Druckwelle: Kranz aus Staubstoessen am Boden, dazu eine Bodenwelle, die mit ihm nach aussen laeuft: BG1 und BG2 je Zeile senkrecht versetzt (HDMA 0 und 5). Kanal 0 macht auch die DMA, der IRQ stellt ihn danach jedes Mal neu */
#define KRANZ 12
static int16_t rx[KRANZ], ry[KRANZ], rvx[KRANZ], rvy[KRANZ], r_puls[10]; static uint16_t rt, r_kraft; static int16_t r_y;      /* Tempo und Puls stehen im nahen Speicher, die Tafel wird wortweise geschrieben: sonst kostet die Welle ein Drittel des Bilds */
static __far uint8_t wellen[2][2][80]; static uint16_t w_seite; uint16_t wellen_tafel;
static uint16_t kranz_nr(uint16_t i) { return i < 5 ? 68 + i : 92 + i; }
static void neue_welle(int16_t x, int16_t y, uint16_t kraft)
{
    static const __far int8_t cx[KRANZ] = {64, 55, 32, 0, -32, -55, -64, -55, -32, 0, 32, 55}, cy[KRANZ] = {0, 16, 28, 32, 28, 16, 0, -16, -28, -32, -28, -16};
    static const __far int8_t puls[2][10] = {{1, 1, 2, 2, 1, 0, -1, -1, -1, 0}, {1, 2, 3, 3, 2, 0, -2, -2, -1, -1}};
    uint16_t i; if (rt && r_kraft > kraft) return;
    rt = kraft > 1 ? 22 : 16; r_kraft = kraft; r_y = y;
    for (i = 0; i < KRANZ; i++) { int16_t a = cx[i], b = cy[i]; rx[i] = (x - 8) << 4; ry[i] = (y - 8) << 4; rvx[i] = (a << 1) + (kraft > 1 ? a : 0); rvy[i] = (b << 1) + (kraft > 1 ? b : 0); }
    for (i = 0; i < 10; i++) r_puls[i] = puls[kraft > 1][i];
}
#define WORT(p) (*(uint16_t __far *)(p))
static uint8_t __far *zeilen_halten(uint8_t __far *p, uint16_t n, uint16_t v) { while (n) { uint16_t k = n > 120 ? 120 : n; *p = (uint8_t)k; WORT(p + 1) = v; p += 3; n -= k; } return p; }
static void druckwelle(void)
{
    static const __far int8_t matt[10] = {0, 1, 1, 1, 0, 0, -1, -1, 0, 0};
    uint16_t i, l, t = rt, s; int16_t a, b;
    if (!t) return;
    rt = --t;
    if (!t) { for (i = 0; i < KRANZ; i++) weg(kranz_nr(i)); hdma_an &= 0xde; return; }
    if (t & 1) {                                        /* ein Bild der Kranz, das andere die Bodenwelle: zusammen waere es zu viel */
      static uint8_t rz[16]; uint8_t voll = X_FELD ? 3 : 7;      /* so viele Staubstoesse vertraegt eine Zeile neben Stueck und Splittern */
      for (i = 0; i < 16; i++) rz[i] = 0;
      uint16_t bild_nr = t > 12 ? 0x33ae : t > 6 ? 0x32e6 : 0x32ea, *o = (uint16_t *)(oam + (68 << 2));
      for (i = 0; i < KRANZ; i++, o += 2) {
        uint16_t x = (uint16_t)(rx[i] += rvx[i]), y = (uint16_t)(ry[i] += rvy[i]), z = y >> 8;      /* ohne Vorzeichen: links oder oben hinaus ist dann auch zu gross */
        if (i == 5) o = (uint16_t *)(oam + (97 << 2));      /* kranz_nr() */
        if (x > 240 << 4 || y > 200 << 4 || rz[z] >= voll || rz[z + 1] >= voll) { o[0] = 0xe000; continue; }
        rz[z]++; rz[z + 1]++; o[0] = ((y >> 4) - 1) << 8 | x >> 4; o[1] = bild_nr;
      }
      return;
    }
    if (!o_wackeln) return;                             /* der Boden bleibt ruhig, der Staubkranz laeuft */
    s = w_seite ^= 1; a = (ry[9] >> 4) + 4; b = (ry[3] >> 4) + 4; if (a < 1) a = 1; if (b > 194) b = 194; if (t == 6) for (i = 0; i < 10; i++) r_puls[i] = matt[i]; if (b < a + 11) b = a + 11;
    for (l = 0; l < 2; l++) {
        uint8_t __far *p = wellen[s][l]; int16_t g = (l ? 3 : 7) + wack_y;
        p = zeilen_halten(p, a, g); *p++ = 0x8a; for (i = 10; i--; p += 2) WORT(p) = g + r_puls[i];
        p = zeilen_halten(p, b - a - 10, g); *p++ = 0x8a; for (i = 0; i < 10; i++, p += 2) WORT(p) = g + r_puls[i];
        *p++ = 1; *p++ = (uint8_t)g; *p++ = (uint16_t)g >> 8; *p = 0;
    }
    wellen_tafel = (uint16_t)wellen[s][0];             /* Kanal 0 und 5 stellt der IRQ, beide im selben Bild */
    hdma_an |= 0x21;
}
static void ring(void)
{
    uint16_t w = X_RING, n = rt ? 3 : 5;      /* je Eintrag bis zu 11 Zeilen; beim Aufprall kommen ueber 30 auf einmal, sie duerfen sich auf ein paar Bilder verteilen */
    if (w - ring_lese > 60) ring_lese = w - 60;         /* ueberholt: Altes fallen lassen */
    while (ring_lese != w && n--) {
        volatile __far uint16_t *r = (volatile __far uint16_t *)(RING_ADR + ((ring_lese & 63) << 3));
        uint16_t a = r[0], g = r[3]; int16_t x = r[1], y = r[2];
        ring_lese++;
        if (a == E_TON) { n++; if (o_ton) ton_spiele((uint8_t)x, (uint8_t)((uint16_t)x >> 8), (uint8_t)y, (int8_t)g); }
        else if (a == E_MELDUNG) meldung = x;
        else if (a < 7) { neu_splitter(a, x, y, g); if (!(a & 4)) { neu_splitter(a, x + 3, y - 4, g + 3); } }
        else if (a == E_RIESEL) neu_splitter(7, x, y, g);
        else if (a == E_FUNKE) neu_splitter(8, x, y, g);
        else if (a == E_WELLE) neue_welle(x, y, g);
        else if (a == E_STAUB) { if (g > 63) neue_quelle(x, y, g); else staubquelle(x, y, g); }
        else if (a == E_WACKEL) { if (wackel < (uint16_t)x << 3) wackel = x << 3; }
        else if (a == E_BLITZ) { blitz = 14; blitz_x = x; blitz_y = y; }
        else if (a == E_KUGEL) { kugel = 16; kx = 4 << 4; ky = 196 << 4; kdx = x - 12; kdy = y - 204; }
        else if (a == E_HAMMER) { hammer = 12; hx = x; hy = y; }
    }
}
static void werkzeuge(void)
{
    static const __far uint8_t bogen[17] = {0, 5, 9, 13, 16, 18, 20, 21, 21, 21, 20, 18, 16, 13, 9, 5, 0};
    if (blitz) {
        blitz--;
        blitz_r = blitz > 10 ? 18 : blitz << 1 > 14 ? 14 : blitz << 1; blitz_g = blitz > 10 ? 13 : blitz >> 1; blitz_b = blitz > 10 ? 6 : 0;
        if (!o_blitze) blitz_r = blitz_g = blitz_b = 0;
        sprite(2, blitz_x - 16, blitz_y - 16, blitz > 8 ? 0x31c4 : 0x31c0);
        if (!blitz) { sprite(2, 0, 225, 0); blitz_r = blitz_g = blitz_b = 0; }
        if (blitz_r) hdma_an &= 0xef; else if (band) hdma_an |= 0x10;      /* das Schriftband haelt die Festfarbe, die der Blitz braucht */
    }
    if (kugel) {                                        /* Kanonenkugel von links unten, 16 Bilder */
        kugel--; kx += kdx; ky += kdy;
        if (kugel) sprite(1, kx >> 4, (ky >> 4) - bogen[kugel], 0x31aa); else sprite(1, 0, 225, 0);
    }
    if (hammer) {
        hammer--;
        sprite(4, hx - (hammer > 6 ? 26 : 18), hy - 20 - (hammer > 6 ? hammer << 1 : 0), 0x31c8);
        if (!hammer) sprite(4, 0, 225, 0);
    }
    if (wackel) {
        uint16_t r = zuf(), a = o_wackeln ? wackel >> 3 : 0;
        wackel--;
        wack_y = r & 4 ? 0 : -(int16_t)a;           /* nur nach unten: unter dem Bild gibt es keine Karte */
         wack_x = r & 16 ? (int16_t)(a >> 1) : -(int16_t)(a >> 1);
    } else wack_x = wack_y = 0;
}
static void tasten(void)
{
    uint16_t t = pad, n, z = pad2; static uint16_t halte, sperr, z_alt, r_zeit, r_fest;
    if (z & 15) z = z_alt; z_alt = z;      /* unten stehen bei einem Pad immer Nullen. Sonst fiel das Lesen von $4017 beim Laden in die laufende Abfrage und alles ist um ein Bit verschoben */
    if (pad2_da & 1 && z) pad2_hat = 1;
    if (pad2_hat) { if (!zwei) t |= z; else if (X_DRAN) t = z | (t & T_JOY_START); else t |= z & T_JOY_START; }      /* Pause duerfen beide */
    if (zwei && X_DRAN != dran_alt) { taste_alt = t; sperr |= t; } dran_alt = X_DRAN;      /* was der andere noch haelt, gilt nicht */
    n = t & ~taste_alt; taste_alt = t; neu_t = n; if (steuern) sperr &= t; else sperr = t;      /* was schon vor dem Spiel oder in der Pause gedrueckt war, gilt erst nach dem Loslassen */
    taste = t &= ~sperr;
    if (steuern == 1) {
        if (t & 0x0f00) halte++; else halte = 0;
        { uint16_t v = halte > 12 ? 2 : 1;
          if (t & 0x0100 && X_MX < 248) X_MX += v; if (t & 0x0200 && X_MX > 8) X_MX -= v;
          if (t & 0x0400 && X_MY < 200) X_MY += v; if (t & 0x0800 && X_MY > 8) X_MY -= v; }
    } else { halte = 0; if (steuern == 2) { t &= T_JOY_L | T_JOY_R | T_JOY_LINKS; n &= T_JOY_L; } else t = n = 0; }
    if (!steuern) { r_zeit = 0; if (!halt) r_fest = 0; }      /* neues Haus, Wertung: wieder normal. Die Pause aendert nichts */
    else if (t & T_JOY_R) { if (r_zeit < 15) r_zeit++; }
    else if (r_zeit) { r_fest = !r_fest && r_zeit < 15; r_zeit = 0; }      /* kurz getippt (unter 15 Bilder) bleibt die Last an, der naechste Druck schaltet sie aus. Laenger gehalten gilt sie nur so lange */
    if (r_fest) t |= T_JOY_R;
    X_TASTE = t | zusatz; geschwenkt |= n;
    if (!steuern) geschwenkt = 0;
    if (geschwenkt && !X_NEU) { X_NEU = geschwenkt; geschwenkt = 0; }      /* der SA-1 liest und setzt auf 0: so kommt jeder Druck genau einmal an, auch wenn eine Seite sich verspaetet */
}
static void aufbau(void)
{
    uint16_t i, k;
    VMAIN = 0x80;
    VMADD = 0x4000; dma(1, 0x18, A_OBJ, 16384);
    VMADD = 0x6000; dma(1, 0x18, A_STAUB, 8192);
    kleid_laden(LEVEL_START ? LEVEL_START - 1 : 0);
    for (i = 0; i < 768; i++) FERN8(WELLE + i) = FERN8(A_WELLE + i);
    for (i = 0; i < 64; i++) { uint8_t s = i > 33 ? 2 : i > 9 ? 1 : 0; st1[i] = s; st3[i] = s + s + s; st9[i] = st3[i] + st3[i] + st3[i]; st27[i] = st9[i] + st9[i] + st9[i]; }
    for (i = 0; i < 1296; i++) muster[i] = FERN16(A_STAUBMUSTER + (i << 1));
    for (i = 0; i < 416; i++) wahl3[i] = ((i & 1) + ((zuf() >> 5 & 3) << 1)) * 162;      /* jede zweite Spalte gespiegelt, dichte Zellen in vier Zeichnungen */
    { static const __far uint8_t runde[8] = {0, 0, 0, 1, 1, 1, 2, 3}; for (i = 0; i < sizeof rausch; i++) rausch[i] = runde[zuf() >> 6 & 7]; }
    for (i = 0; i < 128; i++) sprite(i, 0, 225, 0);
    for (i = 512; i < 544; i++) oam[i] = 0;
    oam[512] = 0x20; oam[513] = 0x82; for (i = 526; i < 529; i++) oam[i] = 0xaa; oam[538] = 0xaa; oam[539] = 0x2a; oam[542] = 0x80; oam[543] = 0xaa;      /* Sprites zu 32x32: 2, 4, 7, Feld 56 bis 67, Schriftzug 104 bis 110, Baeume 123 bis 127 */
    for (i = 0; i < 12; i++) sprite(56 + i, 0, 225, 0x2800 | (i >> 2) << 6 | (i & 3) << 2);
    for (i = 0; i < 8; i++) sprite(115 + i, 0, 225, 0x28c0 | i << 1);
    BGMODE = 0x49; BG1SC = 0x70; BG2SC = 0x74; R8(0x2109) = 0x78; BG12NBA = 0; R8(0x210c) = 6;
    R8(0x2112) = 0xff; R8(0x2112) = 3;
    OBSEL = 0x62; TM = 0x17; TS = 0x04; CGADSUB = 0x73;
    R8(0x2125) = 0x20; R8(0x2126) = 4; R8(0x2127) = 251; CGWSEL = 0x52;      /* links und rechts 4 Punkte schwarz: beim Wackeln laege dort der andere Bildrand */
    R8(0x4310) = 3; R8(0x4311) = 0x21; R16(0x4312) = (uint16_t)HIMMEL; R8(0x4314) = 0x7e;
    R8(0x4350) = 2; R8(0x4351) = 0x10; R8(0x4354) = 0x7e;      /* Bodenwelle auf BG2, die Tafel dazu stellt der IRQ */
    text_start(); hdma_an = 0xce;
}
static uint16_t req_blick; static int16_t req_wx, req_wy; static __far uint8_t req[15];
static void requisiten_malen(void)                      /* sie wackeln mit dem Boden */
{
    uint16_t i, k; req_wx = wack_x; req_wy = wack_y;
    for (i = k = 0; i < 5; i++, k += 3) if (req[k + 1] < 224) { int16_t x = (int16_t)req[k] - wack_x; sprite(123 + i, x < 0 ? 0 : x, req[k + 1] - wack_y, req[k + 2] ? 0x2b6c : 0x2b68); } else weg(123 + i);
}
void requisiten(void)                                   /* Baeume und Absperrung, je Blick */
{
    uint32_t q = ORT[X_LEVEL - 1].req; uint16_t i; req_blick = X_BLICK;
    for (i = req_blick; i; i--) q += 15;
    for (i = 0; i < 15; i++) req[i] = FERN8(q + i);
    requisiten_malen();
}
/* Seil: acht Punkte vom Haken zur Winde, gespannt. Die Winde darf ausserhalb des Bilds stehen */
static __far uint16_t seil_da;
static void seil_malen(void)
{
    uint16_t i, n; int32_t x, y, a, b;
    if (!X_SEILX) { if (seil_da) { seil_da = 0; for (i = 104; i < 112; i++) weg(i); } return; }
    seil_da = 1; x = (int32_t)(int16_t)X_SEILX << 8; y = (int32_t)(int16_t)X_SEILY << 8; a = (((int32_t)(int16_t)X_WINDEX << 8) - x) >> 3; b = (((int32_t)(int16_t)X_WINDEY << 8) - y) >> 3;
    for (i = 104, n = 0; n < 8; n++, i++) { int16_t p, q; x += a; y += b; p = (int16_t)(x >> 8) - 8 - wack_x; q = (int16_t)(y >> 8) - 8 - wack_y; if (p < 0 || p > 240 || q < 0 || q > 190) weg(i); else sprite(i, p, q, n == 7 ? 0x3320 : 0x32e8); }
}
void sprites_klein(void) { uint16_t i; for (i = 104; i < 112; i++) weg(i); oam[538] = oam[539] = 0; }
/* Werkzeug oben links, Ladungen mit Stufe, Flammen, Flugbahn, Farben der Lastansicht */
uint16_t farb_ist; static uint16_t lad_alt, brand_alt, bahn_alt;
static void anzeigen(void)
{
    static const __far uint8_t bogen[17] = {0, 5, 9, 13, 16, 18, 20, 21, 21, 21, 20, 18, 16, 13, 9, 5, 0};
    uint16_t w = X_WERKZEUG, i, n = X_LAD_N, f = dunkel ? 3 : X_ANSICHT ? (bild_zaehler & 16 ? 2 : 1) : 0; volatile __far uint16_t *p = (volatile __far uint16_t *)LAD_ADR;
    if (zeig) sprite(0, X_MX - 8, X_MY - 8, zwei && X_DRAN ? 0x37a8 : 0x35a8); else weg(0);
    if (!zeig || X_STURZ == 1 || w == 4) { weg(3); weg(7); } else if (w == 0) { sprite(7, 5, 2, 0x31c8); weg(3); } else { sprite(3, 10, 8, w == 1 ? 0x31aa : w == 3 ? 0x3320 : 0x31ac); weg(7); }
    seil_malen();
    if (n > LADUNGEN) n = LADUNGEN;
    for (i = 0; i < n; i++, p += 4) {
        if (X_ZUEND && bild_zaehler & 4) weg(81 + i); else sprite(81 + i, p[0] - 8 - wack_x, p[1] - 8 - wack_y, 0x31ac);
        sprite(73 + i, p[0] - 1 - wack_x, p[1] - 15 - wack_y, 0x3740 + (p[2] << 1));
    }
    for (; i < lad_alt; i++) { weg(81 + i); weg(73 + i); }
    lad_alt = n; n = X_BRAND_N; if (n > BRAENDE) n = BRAENDE; p = (volatile __far uint16_t *)BRAND_ADR;
    for (i = 0; i < n; i++, p += 2) sprite(89 + i, p[0] - 8 - wack_x, p[1] - 14 - wack_y, 0x3748 + (((bild_zaehler >> 3) + i & 3) << 1));
    for (; i < brand_alt; i++) weg(89 + i);
    brand_alt = n;
    if (zeig && X_BAHN && X_ZIELT != KEIN) {
        uint16_t c = X_ZIELT; int16_t dx = 128 + (((int16_t)(c & 15) - (int16_t)(c >> 4 & 15)) << 3) - 12, dy = 72 + (((c & 15) + (c >> 4 & 15)) << 2) - (int16_t)(c >> 8 << 3) - 204, x = 0, y = 0;
        for (i = 0, n = 0; i < 6; i++) { n += 2; x += dx; y += dy; sprite(97 + i, 4 + (x >> 3), 196 + (y >> 3) - bogen[16 - n], 0x32e8); }
        bahn_alt = 1;
    } else if (bahn_alt) { bahn_alt = 0; for (i = 97; i < 103; i++) weg(i); }
    if (X_BLICK != req_blick) requisiten(); else if (wack_x != req_wx || wack_y != req_wy) requisiten_malen();
    if (f != farb_ist && !farb_quelle) {
        if (f == 3) R16(0x4312) = (uint16_t)HIMMEL_D; else if (farb_ist == 3) R16(0x4312) = (uint16_t)HIMMEL;
        farb_ist = f; farb_quelle = (uint16_t)FARBEN_R + (f << 9);
    }
}
/* Dauerklaenge: Staubwolke und Feuer. Nur bei Aenderung schicken */
static void dauerklang(void)
{
    static uint16_t s_alt, f_alt; uint16_t s, f;
    if (bild_zaehler & 7) return;
    s = o_ton && !halt ? staub_an >> 1 & 0x70 : 0; if (s > 0x60) s = 0x60; f = o_ton && !halt && X_BRAND_N ? 60 + (X_BRAND_N << 2) : 0;
    if (s != s_alt) { s_alt = s; ton_schleife(TON_STAUB, (uint8_t)s); }
    if (f != f_alt) { f_alt = f; ton_schleife(TON_FEUER, (uint8_t)f); }
}
void alles_weg(void)                                    /* vor einem neuen Haus: nichts Altes fliegt weiter */
{
    uint16_t i;
    for (i = 0; i < SPL; i++) { sl[i] = 0; sprite(8 + i, 0, 224, 0); }
    for (i = 0; i < 18 * 16; i++) feld[i] = neu[i] = 0;
    for (i = 0; i < 448; i++) karte3[i] = 0;
    for (i = 0; i < QUELLEN; i++) qt[i] = 0;
    if (rt) { rt = 1; druckwelle(); }
    staub_an = wackel = blitz = kugel = hammer = 0; blitz_r = blitz_g = blitz_b = 0; weg(1); weg(2); weg(4); ring_lese = X_RING; meldung = 0;
}
static void staub(void)
{
    uint16_t t = staub_takt & 3;
    if (!staub_an) return;
    { uint16_t r = zuf(), k = r & 0x1ff; if (k > 415) k -= 416; wahl3[k] = ((k & 1) + (r >> 9 & 6)) * 162; }      /* eine Zelle je Bild wechselt die Zeichnung: die Wolke brodelt */
    if (t == 0) { quellen(); staub_a((staub_takt & 8) >> 3 | (staub_takt << 1 & 0x38) | (staub_takt & 4)); for (t = 18; t < 54; t += 2) *(uint16_t *)(neu + t) = 0; }      /* unter der Schrift bleibt kein Rest stehen */
    else if (t == 1) staub_b(0);
    else if (t == 2) staub_b(1);
    else { staub_b(2); staub_an--; }
    staub_takt++;
}
uint16_t staub_dicht(void)                              /* so viele von 104 Stichproben sind noch zu */
{
    uint16_t i, n = 0; if (!staub_an) return 0;
    for (i = 32; i < 448; i += 4) if (karte3[i] & 0x3ff) n++;
    return n;
}
volatile uint16_t spur, haupt_fehlt;                    /* nur zum Messen */
/* Ein Bild der Haupt-CPU: alles Laufende versorgen, dann auf das naechste Bild warten */
void bild(void)
{
    static uint16_t b;
    if (fertig != 4711) { fertig = 4711; b = bild_zaehler; }
    spur = 0;
    if (b != bild_zaehler) haupt_fehlt++;               /* Arbeit reichte in das naechste Bild */
    b = bild_zaehler;
    while (b == bild_zaehler) ;
    b = bild_zaehler; spur = 1;
    if (helligkeit < 15) helligkeit++;
    welle(); tasten(); ring(); if (!halt) { werkzeuge(); druckwelle(); spl_max = X_FELD ? (rt ? 3 : 7) : rt ? 8 : 13; splitter(); staub(); } anzeigen(); dauerklang(); ton_takt();
}
int main(void)
{
    zufall_h = 0x1d3b;
    aufbau();
    sa1_starten();
    X_MX = 156; X_MY = 132; X_MODUS = 2; X_LEVEL = LEVEL_START ? LEVEL_START : 1;
    while (X_BEREIT != 4711) ;
    requisiten(); ring_lese = X_RING; o_musik = o_ton = o_blitze = o_wackeln = 1;
    R16(0x4207) = 224; R16(0x4209) = 204; NMITIMEN = 0x31;
    __asm(" cli");
    ablauf();
    return 0;
}
