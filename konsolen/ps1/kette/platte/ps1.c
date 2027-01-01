#include "ps1.h"

volatile u32 vblank_zahl;
extern const u32 irq_sprung[4];
void cache_leeren(void);

void irq_c(void) {
    u32 an = I_STAT & I_MASK;
    I_STAT = ~an;
    if (an & 1) vblank_zahl++;
}

#define SPUCNT R16(0x1f801daa)
#define SPUSTAT R16(0x1f801dae)

static void spu_start(void) {
    R32(0x1f801014) = 0x200931e1;            /* Zeitvorgabe des SPU-Busses wie im BIOS */
    R16(0x1f801d80) = 0; R16(0x1f801d82) = 0;
    SPUCNT = 0;
    for (int i = 0; i < 24; i++) {
        volatile u16 *s = (volatile u16 *)(0x1f801c00 + i * 16);
        for (int j = 0; j < 7; j++) s[j] = 0;
        s[3] = 0x200;
    }
    R16(0x1f801d8c) = 0xffff; R16(0x1f801d8e) = 0xff;      /* alle Stimmen aus */
    R16(0x1f801d90) = 0; R16(0x1f801d92) = 0;
    R16(0x1f801d94) = 0; R16(0x1f801d96) = 0;
    R16(0x1f801d98) = 0; R16(0x1f801d9a) = 0;
    R16(0x1f801dac) = 4;
    SPUCNT = 0xc000;
    R16(0x1f801d80) = 0x3fff; R16(0x1f801d82) = 0x3fff;
}

void spu_laden(u32 adresse, const void *daten, int bytes) {
    const u16 *d = daten;
    u16 an = SPUCNT & ~0x30;
    SPUCNT = an;
    for (int i = 0; i < 2000 && (SPUSTAT & 0x30); i++) {}
    R16(0x1f801da6) = adresse >> 3;
    for (; bytes > 0; bytes -= 64) {
        for (int i = 0; i < 32; i++) R16(0x1f801da8) = i * 2 < bytes ? *d++ : 0;
        SPUCNT = an | 0x10;
        for (int i = 0; i < 2000 && (SPUSTAT & 0x400); i++) {}
    }
    SPUCNT = an;
}

void ps1_start(void) {
    __asm__ volatile("mtc0 $zero, $12\n\tnop");
    I_MASK = 0; I_STAT = 0;
    volatile u32 *ziel = (volatile u32 *)0x80000080;
    for (int i = 0; i < 4; i++) ziel[i] = irq_sprung[i];
    cache_leeren();

    /* DMA: nur GPU (2) und Sortiertabelle (6) an */
    DPCR = 0x0b000b00;
    /* Zaehler: 1 zaehlt Zeilen, 2 zaehlt Takte */
    T1_MODUS = 0x100; T2_MODUS = 0;

    GP1 = 0x00000000;                        /* Neustart, Bild aus */
    GP1 = 0x08000001;                        /* 320x240, NTSC, 15 Bit */
    GP1 = 0x06000000 | 0x260 | ((0x260 + 320 * 8) << 12);
    GP1 = 0x07000000 | 0x10 | (0x100 << 10);
    GP1 = 0x05000000;
    GP1 = 0x04000002;                        /* DMA zur GPU */
    GP0 = 0x02000000; GP0 = 0; GP0 = XY(1008, 511);        /* VRAM loeschen */

    /* Pad-Schnittstelle: 250 kHz, 8 Bit */
    R16(0x1f80104a) = 0x40; R16(0x1f801048) = 0x0d; R16(0x1f80104e) = 0x88;
    spu_start();

    I_MASK = 1;
    /* Unterbrechungen an (Hardware 0x400), GTE an (Bit 30) */
    __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop" : : "r"(0x40000401));
    vblank_warten();
    vblank_warten();
    ctc2(24, 160 << 16); ctc2(25, 120 << 16); /* Bildmitte */
    ctc2(29, 0x155); ctc2(30, 0x100);         /* Mittelung der Tiefe ueber 3 und 4 Punkte */
    ctc2(26, 320);                            /* Brennweite */
    GP1 = 0x03000000;                        /* Bild an */
}

static int pad_byte(u8 aus, int letztes) {
    while (!(R16(0x1f801044) & 1)) {}
    I_STAT = ~0x80u;
    R8(0x1f801040) = aus;
    for (int i = 0; !(R16(0x1f801044) & 2); i++) if (i > 400) return -1;
    int ein = R8(0x1f801040);
    if (letztes) return ein;
    for (int i = 0; !(I_STAT & 0x80); i++) if (i > 400) return -1;      /* Quittung des Pads */
    while (R16(0x1f801044) & 0x80) {}
    R16(0x1f80104a) |= 0x10;
    return ein;
}

u16 pad_lesen(void) {
    static const u8 aus[5] = {0x01, 0x42, 0, 0, 0};
    int ein[5];
    R16(0x1f80104a) = 0x1003;
    (void)R8(0x1f801040);                    /* Empfang leeren; ohne das bleibt mednafen stumm */
    Zeit an = zeit();                        /* 40 us, damit ein echtes Pad die Auswahl bemerkt */
    while ((u16)(T2_WERT - an.fein) < 1355) {}
    int i;
    for (i = 0; i < 5; i++) if ((ein[i] = pad_byte(aus[i], i == 4)) < 0) break;
    R16(0x1f80104a) = 0;
    if (i < 5 || ein[2] != 0x5a) return 0;
    return (u16)~(ein[3] | (ein[4] << 8));
}

void vram_laden(int x, int y, int w, int h, const void *daten) {
    gpu_warten();
    const u32 *d = daten;
    int n = w * h / 2;
    GP0 = 0x01000000; GP0 = 0xa0000000; GP0 = XY(x, y); GP0 = XY(w, h);
    while (n--) { while (!(GPUSTAT & (1u << 25))) {} GP0 = *d++; }
}

void ot_leeren(u32 *ot, int n) {
    D6_MADR = (u32)&ot[n - 1]; D6_BCR = n; D6_CHCR = 0x11000002;
    while (D6_CHCR & (1u << 24)) {}
}

void ot_zeichnen(const u32 *kopf) {
    D2_MADR = (u32)kopf; D2_BCR = 0; D2_CHCR = 0x01000401;
}

void gpu_warten(void) {
    while (D2_CHCR & (1u << 24)) {}
    while (!(GPUSTAT & (1u << 26))) {}
}

void bild_zeigen(int puffer) { GP1 = 0x05000000 | ((puffer ? 256 : 0) << 10); }

void vblank_warten(void) { u32 v = vblank_zahl; while (v == vblank_zahl) {} }

u32 takte(Zeit a, Zeit b) {
    u32 grob = (u32)(u16)(b.zeilen - a.zeilen) * 2153u, fein = (u16)(b.fein - a.fein);
    return fein + ((grob - fein + 0x8000u) & 0xffff0000u);
}

void gte_matrix(const Mat *m) {
    const u16 (*w)[3] = (const u16 (*)[3])m->m;
    ctc2(0, w[0][0] | (u32)w[0][1] << 16); ctc2(1, w[0][2] | (u32)w[1][0] << 16);
    ctc2(2, w[1][1] | (u32)w[1][2] << 16); ctc2(3, w[2][0] | (u32)w[2][1] << 16);
    ctc2(4, (s32)(s16)w[2][2]);
}

void gte_versatz(s32 x, s32 y, s32 z) { ctc2(5, x); ctc2(6, y); ctc2(7, z); }

/* Parabel mit Nachbesserung, Fehler unter 0,2 % des Vollausschlags. */
s32 sinus(s32 w) {
    w &= 4095;
    s32 h = w & 2047, y = (h * (2048 - h)) >> 8;           /* 0..4096 */
    y = (y * (3174 + ((922 * y) >> 12))) >> 12;
    return w & 2048 ? -y : y;
}
