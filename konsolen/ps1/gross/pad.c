/* pad_lesen aus der Kette nimmt nur digitale Pads an: Ein DualShock mit rotem Licht waere tot. Deshalb hier selbst. Ablauf nach psx-spx.
   Ruettler: Das Pad braucht einmal drei Einstellbefehle (43h, 4Dh, 43h), je Bild einer. Ein digitales Pad bestaetigt sie nicht, dann passiert nichts. */
#include "pad.h"
u8 pad_gross, pad_klein; static u8 ein[9]; static int stufe;
static int warten = 400;
static int byte(u8 aus, int letztes) {
    for (int i = 0; !(R16(0x1f801044) & 1); i++) if (i > warten) return -1; I_STAT = ~0x80u; R8(0x1f801040) = aus;
    for (int i = 0; !(R16(0x1f801044) & 2); i++) if (i > warten) return -1; int e = R8(0x1f801040); if (letztes) return e;
    for (int i = 0; !(I_STAT & 0x80); i++) if (i > warten) return -1; for (int i = 0; R16(0x1f801044) & 0x80; i++) if (i > warten) return -1;
    R16(0x1f80104a) |= 0x10; return e;
}
int pad_byte(u8 aus, int letztes, int geduld_) { warten = geduld_; int e = byte(aus, letztes); warten = 400; return e; }     /* fuer die Speicherkarte: haengt am selben Anschluss */
void pad_waehlen(int an_) { if (!an_) { R16(0x1f80104a) = 0; return; } R16(0x1f80104a) = 0x1003; (void)R8(0x1f801040); Zeit an = zeit(); while ((u16)(T2_WERT - an.fein) < 1355) {} }
static int schacht = 0x1003;
static int tausch(const u8 *aus) {           /* Rueckgabe: gelesene Bytes */
    int n = 5, i = 0; R16(0x1f80104a) = (u16)schacht; (void)R8(0x1f801040); Zeit an = zeit(); while ((u16)(T2_WERT - an.fein) < 1355) {}
    for (; i < n; i++) { int e = byte(aus[i], i == n - 1); if (e < 0) break; ein[i] = (u8)e; if (i == 1) { n = 3 + 2 * (e & 15); if (n > 9 || n < 5) n = 5; } }
    R16(0x1f80104a) = 0; return i == n ? n : 0;
}
u32 pad_alles(void) {
    static const u8 b[3][9] = {{1, 0x43, 0, 1}, {1, 0x4d, 0, 0, 1, 255, 255, 255, 255}, {1, 0x43, 0, 0}}; u8 a[9] = {1, 0x42, 0, pad_klein, pad_gross};
    if (stufe >= 1 && stufe <= 3) { tausch(b[stufe - 1]); stufe++; return ~0u; }     /* ~0 = dieses Bild nichts gelesen */
    int n = tausch(a); if (!n || ein[2] != 0x5a) { stufe = 0; return 0; } if (!stufe) stufe = 1;
    u32 t = (u16)~(ein[3] | ein[4] << 8);
    if (n == 9 && (ein[1] == 0x73 || ein[1] == 0x53)) { if (ein[7] < 56) t |= P_LINKS; if (ein[7] > 200) t |= P_RECHTS; if (ein[8] < 56) t |= P_HOCH; if (ein[8] > 200) t |= P_RUNTER; if (ein[5] < 56) t |= P_L1; if (ein[5] > 200) t |= P_L2; }
    return t;
}
/* Zweites Pad in Schacht 2, nur lesen, ohne Ruettler. ~0 = keines da */
u32 pad_zwei(void) {
    static const u8 a[9] = {1, 0x42}; schacht = 0x3003; int n = tausch(a); schacht = 0x1003; if (!n || ein[2] != 0x5a) return ~0u; u32 t = (u16)~(ein[3] | ein[4] << 8);
    if (n == 9 && (ein[1] == 0x73 || ein[1] == 0x53)) { if (ein[7] < 56) t |= P_LINKS; if (ein[7] > 200) t |= P_RECHTS; if (ein[8] < 56) t |= P_HOCH; if (ein[8] > 200) t |= P_RUNTER; if (ein[5] < 56) t |= P_L1; if (ein[5] > 200) t |= P_L2; } return t;
}
