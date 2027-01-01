/* Bindet koerper.c unveraendert ein (Stand in fremd/, siehe LIESMICH) und ergaenzt eine Tuer:
   Ein STEHENDER Block, den der Statikkern zerstoert hat, faellt als loser Block weiter. So geht keine Masse verloren. */
/* Einzige Aenderung an der Kopie: Ab welchem Stoss je Kontakt das Haus einen TREFFER bekommt, steht hier statt fest 7 im Text.
   Gemessen: Ein stuerzendes Haus verteilt seinen Aufprall auf mehrere Kontakte, je Kontakt hoechstens 4,4 g. Mit 7 kam nie ein Treffer im Kern an.
   Ruhende Last kommt je Kontakt nicht ueber 1 g, also trennt 2 sauber. */
#ifndef KOE_SCHLAG_AB
#define KOE_SCHLAG_AB 2
#endif
#include "haerte.h"     /* Bruchverhalten fuer das Spiel */
#include "koerper.c"
void koe_ab(u16 c, const s32 *v) {
    int x, y, z; if (c >= KOE_ZELLEN || S.wem[c] != STEHT) return; xyz(c, &x, &y, &z); s32 p[3] = {x * 65536 + 32768, y * 65536 + 32768, z * 65536 + 32768}; int st = S.stoff[c];
    koe_weg(c); brocken_neu(p, v, c, st);
}
/* Werkzeuge gegen Bruchstuecke. Ein geloestes Haus kann auf seinen Fuessen stehen bleiben: Der Statikkern fuehrt es nicht mehr, also muss der Schlag
   hier ankommen. Schaden je Block wie schlag() im Kern: in 1/255 der Bruchenergie; ist sie verbraucht, reisst der Block ab. Hoechstens 6 je Bild
   (abplatzen kostet rund 6.000 Takte), der Rest wartet. Danach wird das Stueck neu vermessen: Was keine Verbindung mehr hat, faellt auseinander. */
enum { AB_PLATZ = 128 }; static u8 wunde[KOE_ZELLEN]; static u16 ab_zelle[AB_PLATZ]; static u8 ab_an, ab_n; static u16 nach;
void koe_wunden_leeren(void) { for (int i = 0; i < KOE_ZELLEN; i++) wunde[i] = 0; ab_an = ab_n = 0; nach = 0; }
static u32 hieb(u16 c, u32 e) {              /* Rueckgabe: uebrige Energie */
    if (S.wem[c] < 2 || wunde[c] == 255 || !e) return 0; K *k = &S.k[S.wem[c] - 2]; if (k->zustand != KOE_WACHT && k->zustand != KOE_RUHT) return 0; u32 voll = ST_STOFF[S.stoff[c]].bruchenergie, h = (u32)wunde[c] * voll / 255;
    if (e < voll - h) { h = (h + e) * 255 / voll; wunde[c] = (u8)(h > 254 ? 254 : h); return 0; } if (ab_n >= AB_PLATZ) return 0;
    wunde[c] = 255; ab_zelle[(ab_an + ab_n++) % AB_PLATZ] = c; return e - (voll - h);
}
int koe_wunde(u16 c) { return wunde[c]; }    /* 255 = reisst gleich ab */
int koe_treffer(u16 c, u8 r, u16 energie) {  /* wie st_treffer: durchschlaegt in Richtung r (Raster des Stuecks), je Block halbiert. 1 = der getroffene Block ist hin */
    static const s8 sx[6] = {-1, 1, 0, 0, 0, 0}, sz[6] = {0, 0, -1, 1, 0, 0}, sy[6] = {0, 0, 0, 0, -1, 1}; int x, y, z, w; u32 e = energie; if (c >= KOE_ZELLEN || (w = S.wem[c]) < 2) return 0; xyz(c, &x, &y, &z);
    { K *k = &S.k[w - 2]; s32 dv[3], dw[3] = {0, 0, 0}, st = (s32)energie * 1100 / k->n; if (st > 16000) st = 16000; for (int i = 0; i < 3; i++) dv[i] = r < 6 ? (k->R[i][0] * sx[r] + k->R[i][1] * sy[r] + k->R[i][2] * sz[r]) * (st >> 4) >> 10 : 0; koe_anstoss((u8)(w - 2), dv, dw); }
    int hin = 0; for (int n = 0; e; n++) { e = hieb((u16)KOE_IDX(x, y, z), e) >> 1; if (!n) hin = wunde[c] == 255; if (r > 5) break; x += sx[r]; y += sy[r]; z += sz[r]; if ((u32)x >= KOE_NX || (u32)y >= KOE_NY || (u32)z >= KOE_NZ || S.wem[KOE_IDX(x, y, z)] != w) break; }
    return hin;
}
void koe_sprengung(const s32 *ort, int rh, int energie) {     /* ort: 1/65536 Block in der Welt, rh: halbe Bloecke. Abnahme mit der Entfernung wie st_sprengung */
    int r = (rh + 1) >> 1; for (int i = 0; i < KOE_KOERPER; i++) { K *k = &S.k[i]; if (k->zustand != KOE_WACHT && k->zustand != KOE_RUHT) continue; int g[3], fern = 0;
        for (int a = 0; a < 3; a++) { if (ort[a] < k->unten[a] - r * 65536 || ort[a] > k->oben[a] + r * 65536) fern = 1; } if (fern) continue;
        for (int a = 0; a < 3; a++) { s32 l = 0; for (int b = 0; b < 3; b++) l += k->R[b][a] * ((ort[b] - k->pos[b]) >> 8) >> 14; g[a] = (l * 4 + k->cm[a]) >> 10; }
        for (int y = g[1] - r; y <= g[1] + r; y++) for (int z = g[2] - r; z <= g[2] + r; z++) for (int x = g[0] - r; x <= g[0] + r; x++) { if ((u32)x >= KOE_NX || (u32)y >= KOE_NY || (u32)z >= KOE_NZ) continue;
            int q = (x - g[0]) * (x - g[0]) + (y - g[1]) * (y - g[1]) + (z - g[2]) * (z - g[2]), a = 0; if (4 * q >= rh * rh || S.wem[KOE_IDX(x, y, z)] != i + 2) continue; while (a * a < 4 * q) a++; if (a >= rh) a = rh - 1; hieb((u16)KOE_IDX(x, y, z), (u32)(energie / rh * (rh - a))); } }
}
void koe_abreissen(u16 c) { if (S.wem[c] > 1 && wunde[c] != 255 && ab_n < AB_PLATZ) { wunde[c] = 255; ab_zelle[(ab_an + ab_n++) % AB_PLATZ] = c; } }
u32 koe_wunden(void) {                      /* einmal je Tick. Rueckgabe: diese Stuecke (1 Bit je Koerper) haben Bloecke verloren und sind damit fertig */
    static u16 offen_; for (int n = ab_n < 6 ? ab_n : 6; n > 0; n--) { u16 c = ab_zelle[ab_an]; ab_an = (u8)((ab_an + 1) % AB_PLATZ); ab_n--; int w = S.wem[c]; if (w < 2) { wunde[c] = 0; continue; } int i = w - 2; K *k = &S.k[i];
        if (k->zustand == KOE_BAUT || k->halten || (S.j.phase > P_SUMME && S.j.a.k == i)) { ab_zelle[(ab_an + ab_n++) % AB_PLATZ] = c; continue; }     /* wird gerade geteilt: spaeter */
        if (k->n <= 6) { koe_zerbroeseln((u8)i); continue; } if (k->zustand == KOE_RUHT) wecken(i); S.letzt = S.tick; abplatzen(i, c); nach |= (u16)(1u << i); offen_ |= (u16)(1u << i); }
    for (int i = 0; nach >> i; i++) if (nach >> i & 1 && (S.k[i].zustand != KOE_WACHT || auftrag(i, A_NEU))) { nach &= (u16)~(1u << i); S.k[i].verlust = 0; }
    if (ab_n) return 0; u32 m = offen_; offen_ = 0; return m;
}
#ifdef PRUEFEN
int koe_wartend(void) { return S.ha_n; }      /* Bloecke, die noch auf ihren Platz im Haufen warten */
#endif
