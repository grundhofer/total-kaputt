/* Speicherkarte in Schacht 1, Ablauf nach psx-spx: ein Block (8 KB) mit Kopf, Bildchen und einem Satz Spielstand. Je Aufruf ein Sektor (128 Byte, rund ein Fuenftel eines Bildes).
   Eine unformatierte Karte bleibt unberuehrt, fremde Dateien auch. Jeder Stand traegt eine Pruefsumme: Ein kaputter gilt als keiner. */
#include "welt.h"
#include "karte.h"
#include "pad.h"
enum { FREI = 0xa0, ERSTER = 0x51 };
static const char NAME[] = "BESLES-00000BRUCHLA"; static u8 s_[128]; static int block; volatile u32 karte_zustand;     /* block: 1..15, 0 = noch keiner */
static int b_(u8 aus, int letztes) { return pad_byte(aus, letztes, 4000); }     /* die Karte antwortet nach dem Schreiben deutlich spaeter als ein Pad */
static int anfang(u8 befehl, int nr) {
    static const s16 soll[2] = {0x5a, 0x5d}; pad_waehlen(1); if (b_(0x81, 0) < 0 || b_(befehl, 0) < 0) return 0; for (int i = 0; i < 2; i++) if (b_(0, 0) != soll[i]) return 0; return b_((u8)(nr >> 8), 0) >= 0 && b_((u8)nr, 0) >= 0;
}
static int lesen(int nr) {
    int gut = 0; u8 x = (u8)(nr >> 8 ^ nr); if (anfang(0x52, nr) && b_(0, 0) == 0x5c && b_(0, 0) == 0x5d && b_(0, 0) == nr >> 8 && b_(0, 0) == (nr & 255)) { int i = 0; for (; i < 128; i++) { int e = b_(0, 0); if (e < 0) break; s_[i] = (u8)e; x ^= (u8)e; } if (i == 128) gut = b_(0, 0) == x && b_(0, 1) == 0x47; } pad_waehlen(0); return gut;
}
static int schreiben(int nr) {
    int gut = 0, i = 0; u8 x = (u8)(nr >> 8 ^ nr); if (anfang(0x57, nr)) { for (; i < 128; i++) { x ^= s_[i]; if (b_(s_[i], 0) < 0) break; } if (i == 128) gut = b_(x, 0) >= 0 && b_(0, 0) == 0x5c && b_(0, 0) == 0x5d && b_(0, 1) == 0x47; } pad_waehlen(0); return gut;
}
static int versuche(int (*f)(int), int nr) { return f(nr) || f(nr) || f(nr); }
static void leer(void) { for (int i = 0; i < 128; i++) s_[i] = 0; }
typedef struct { u32 summe; u16 best[8]; u8 sterne[8], wahl[8], version; } Stand1; typedef struct { u32 summe; u16 best[12]; u8 sterne[12], wahl[8], version; } Stand2;
static u32 summe_(const void *s, u32 n) { const u8 *p = s; u32 u = 0x42525543; for (u32 i = 4; i < n; i++) u = u * 33 + p[i]; return u; }
static u32 summe(const Stand *s) { return summe_(s, sizeof *s); }
static int finden(int *frei_) {              /* Block mit unserem Namen; frei_: erster freier */
    *frei_ = 0; if (!versuche(lesen, 0) || s_[0] != 'M' || s_[1] != 'C') return -1; for (int n = 1; n < 16; n++) { if (!versuche(lesen, n)) return -1; if (s_[0] == FREI && !*frei_) *frei_ = n; if (s_[0] == ERSTER) { int i = 0; while (NAME[i] && s_[10 + i] == (u8)NAME[i]) i++; if (!NAME[i]) return n; } } return 0;
}
int karte_laden(Stand *z) {
    int f, n = finden(&f); if (n < 0) { karte_zustand = KARTE_KEINE; return 0; } karte_zustand = KARTE_DA; if (!n) return 0; block = n; if (!versuche(lesen, n * 64 + 2)) return 0; Stand t; for (u32 i = 0; i < sizeof t; i++) ((u8 *)&t)[i] = s_[i]; if (t.summe != summe(&t)) {
        Stand1 a; Stand2 c; Stand n_ = {0}; for (u32 i = 0; i < sizeof a; i++) ((u8 *)&a)[i] = s_[i]; for (u32 i = 0; i < sizeof c; i++) ((u8 *)&c)[i] = s_[i];
        if (a.summe == summe_(&a, sizeof a) && a.version == 1) for (int i = 0; i < 8; i++) { n_.best[i] = a.best[i]; n_.sterne[i] = a.sterne[i]; n_.wahl[i] = a.wahl[i]; }
        else if (c.summe == summe_(&c, sizeof c) && c.version == 2) for (int i = 0; i < 12; i++) { n_.best[i] = c.best[i]; n_.sterne[i] = c.sterne[i]; if (i < 8) n_.wahl[i] = c.wahl[i]; }
        else return 0;
        n_.version = 3; t = n_; } *z = t; return 1;
}
static Stand warte_; static int schritt_, ziel_, titel_neu;     /* titel_neu: Name und Bildchen stehen seit dem Einschalten einmal frisch auf der Karte (alte Staende tragen noch den Arbeitstitel) */
KALT void karte_sichern(const Stand *s) { warte_ = *s; warte_.summe = summe(&warte_); schritt_ = 1; }
static KALT void titel_legen(void) { static const char t[] = "TOTAL KAPUTT"; for (int i = 0; t[i]; i++) { s_[4 + i * 2] = t[i] == ' ' ? 0x81 : 0x82; s_[5 + i * 2] = t[i] == ' ' ? 0x40 : (u8)(0x60 + t[i] - 'A'); } }
/* Neu angelegt wird erst der Inhalt, ganz zuletzt der Eintrag im Verzeichnis: Wird die Karte vorher gezogen, ist der Block noch frei */
void karte_schritt(void) {
    int gut = 1;
    switch (schritt_) {
    case 0: return;
    case 1: ziel_ = 0; if (!versuche(lesen, 0) || s_[0] != 'M' || s_[1] != 'C') { karte_zustand = KARTE_KEINE; block = 0; schritt_ = 0; return; } karte_zustand = KARTE_DA; schritt_ = 2; return;
    case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: {     /* Verzeichnis, ein Eintrag je Bild */
        int n = schritt_ - 1; if (!versuche(lesen, n)) { gut = 0; break; } int i = 0; if (s_[0] == ERSTER) { while (NAME[i] && s_[10 + i] == (u8)NAME[i]) i++; if (!NAME[i]) { block = ziel_ = n; schritt_ = titel_neu ? 19 : 17; return; } } if (s_[0] == FREI && !ziel_) ziel_ = n;
        if (n == 15) { if (!ziel_) { karte_zustand = KARTE_VOLL; schritt_ = 0; return; } schritt_ = 17; } else schritt_++; return; }
    case 17: leer(); s_[0] = 'S'; s_[1] = 'C'; s_[2] = 0x11; s_[3] = 1; titel_legen(); s_[0x62] = 0x0e; s_[0x63] = 0x19; s_[0x64] = 0x9c; s_[0x65] = 0x73; s_[0x66] = 0x29; s_[0x67] = 0x25; gut = versuche(schreiben, ziel_ * 64); schritt_++; break;     /* Titel in Shift-JIS, Farben Ziegel, Fuge, Dunkel */
    case 18: for (int y = 0; y < 16; y++) for (int i = 0; i < 8; i++) s_[y * 8 + i] = y % 4 == 3 ? 0x22 : i % 4 == (y / 4 & 1 ? 1 : 3) ? 0x21 : 0x11;     /* Mauerwerk */ gut = versuche(schreiben, ziel_ * 64 + 1); titel_neu = 1; schritt_++; break;
    case 19: leer(); for (u32 i = 0; i < sizeof warte_; i++) s_[i] = ((const u8 *)&warte_)[i]; gut = versuche(schreiben, (ziel_ && !block ? ziel_ : block) * 64 + 2); schritt_++; break;
    case 20: if (block) { karte_zustand = KARTE_GESICHERT; schritt_ = 0; return; } leer(); s_[0] = ERSTER; s_[5] = 0x20; s_[8] = s_[9] = 0xff; for (int i = 0; NAME[i]; i++) s_[10 + i] = (u8)NAME[i]; for (int i = 0; i < 127; i++) s_[127] ^= s_[i]; gut = versuche(schreiben, ziel_); if (gut) { block = ziel_; karte_zustand = KARTE_GESICHERT; schritt_ = 0; } break;
    }
    if (!gut) { karte_zustand = KARTE_FEHLER; block = 0; schritt_ = 0; }
}
