/* Erklaerung: schaden.h */
#include "schaden.h"
#define ZX(c) ((c) % ST_NX)
#define ZZ(c) ((c) / ST_NX % ST_NZ)
#define ZY(c) ((c) / ST_LAGE)
#define D sh_karte->ding
u8 sh_an, sh_laeuft, sh_ende, sh_kette; ShStand sh_stand[SH_MAX]; const ShKarte *sh_karte = SH_KARTE; u16 sh_knalle;
static u8 gehoert[ST_ZELLEN], r_an, r_ab, warum; static u32 summe, takt, letztes, geld_t, knall_t; static u16 ruhig, knall_wo; static ShEreignis ring[256];
static void melde(u8 art, u8 i, u16 c, u32 g) { u8 n = (u8)(r_an + 1); if (n == r_ab) return; ring[r_an] = (ShEreignis){art, i, c, g, takt}; r_an = n; }
u8 sh_ereignis(ShEreignis *e) { if (r_ab == r_an) return 0; *e = ring[r_ab]; r_ab = (u8)(r_ab + 1); return 1; }
static void zahle(u8 i, u16 c, u32 g, u8 art) { ShStand *s = &sh_stand[i]; if (sh_ende) return; if (!s->geld) { s->erst = takt; sh_kette++; } s->geld += g; s->teil[warum] += g; summe += g; geld_t = takt; melde(art, i, c, g); }
int sh_wem(u16 c) { return c < ST_ZELLEN ? gehoert[c] - 1 : -1; }
u8 sh_erlaubt(u16 c) { int i = sh_wem(c); return i >= 0 && D[i].art == SH_ZIEL; }
u32 sh_wert(int i) { const ShDing *d = &D[i]; return d->ganz + (u32)d->block * sh_stand[i].da + d->nass; }
void sh_start(u8 k) {
    sh_karte = &SH_KARTE[k]; summe = takt = letztes = geld_t = knall_t = 0; ruhig = 0; r_an = r_ab = 0; sh_laeuft = sh_ende = sh_kette = 0; sh_knalle = 0; for (int i = 0; i < SH_MAX; i++) sh_stand[i] = (ShStand){0};
    for (u16 c = 0; c < ST_ZELLEN; c++) { u8 s = st_zelle(c), x = (u8)ZX(c), y = (u8)ZY(c), z = (u8)ZZ(c); gehoert[c] = 0; if (!s) continue;
        for (u8 i = 0; i < sh_karte->n; i++) { const ShDing *d = &D[i]; if (x >= d->x0 && x <= d->x1 && y >= d->y0 && y <= d->y1 && z >= d->z0 && z <= d->z1 && (!d->stoff || d->stoff == s)) { gehoert[c] = (u8)(i + 1); sh_stand[i].da++; break; } } }
}
static u8 fern(int a0, int a1, int b0, int b1) { return (u8)(a0 > b1 ? a0 - b1 : b0 > a1 ? b0 - a1 : 0); }
static u8 grund(u16 c) {
    for (u8 i = 0; i < lv_feuer.n; i++) if (lv_feuer.b[i].zelle == c) return SG_FEUER;
    if (knall_t && takt - knall_t < 4) { int a = ZX(c) - ZX(knall_wo), b = ZY(c) - ZY(knall_wo), d = ZZ(c) - ZZ(knall_wo); if (a * a + b * b + d * d < 20) return SG_KNALL; }
    return SG_TRUEMMER;
}
static void lunte(u8 i, u16 c) { sh_stand[i].lunte = SH_KNALL; sh_stand[i].wo = c; melde(SE_LUNTE, i, c, 0); letztes = takt; }
static void hin(u8 i, u16 c) {               /* Totalschaden */
    const ShDing *d = &D[i]; ShStand *s = &sh_stand[i]; if (s->ganz) return; s->ganz = 1; s->voll = takt; letztes = takt; zahle(i, c, d->ganz, SE_TOTAL);
    if (d->art == SH_GAS || d->art == SH_ROT) lunte(i, c);
    if (d->art != SH_TANK) return; melde(SE_LECK, i, c, 0);      /* laeuft aus: Wasserschaden ringsum, und Braende in der Naehe sind geloescht */
    for (u8 j = 0; j < sh_karte->n; j++) { const ShDing *e = &D[j]; if (e->nass && !sh_stand[j].nass && fern(d->x0, d->x1, e->x0, e->x1) <= SH_FLUT && fern(d->z0, d->z1, e->z0, e->z1) <= SH_FLUT) { sh_stand[j].nass = 1; warum = SG_WASSER; zahle(j, ST_IDX((e->x0 + e->x1) / 2, e->y0, (e->z0 + e->z1) / 2), e->nass, SE_NASS); } }
    for (u8 k = 0; k < lv_feuer.n;) { u16 q = lv_feuer.b[k].zelle; if (fern(d->x0, d->x1, ZX(q), ZX(q)) <= SH_FLUT && fern(d->z0, d->z1, ZZ(q), ZZ(q)) <= SH_FLUT) lv_feuer.b[k] = lv_feuer.b[--lv_feuer.n]; else k++; }
}
void sh_weg(u16 c) {
    u8 i = gehoert[c]; if (!i || sh_ende) return; gehoert[c] = 0; i--; const ShDing *d = &D[i]; ShStand *s = &sh_stand[i]; s->weg++; warum = grund(c); if (d->block) zahle(i, c, d->block, SE_GELD);
    if (d->ganz && (d->art == SH_AUTO || d->art == SH_ROT || d->art == SH_GAS || (u32)s->weg * 100 >= (u32)s->da * SH_GANZ)) hin(i, c);
}
void sh_last(u16 c, u16 g, u16 e) { int i = sh_wem(c); if (i < 0 || sh_ende || (D[i].art != SH_AUTO && D[i].art != SH_ROT) || sh_stand[i].ganz || (g < 16 && e < 12)) return; warum = SG_TRUEMMER; hin((u8)i, c); }      /* ein Ziegel darauf oder ein ordentlicher Schlag */
void sh_takt(void (*knall)(u16, u8, u16)) {
    takt++; for (u8 i = 0; i < sh_karte->n; i++) if (sh_stand[i].lunte && !--sh_stand[i].lunte) { u16 c = sh_stand[i].wo; sh_knalle++; knall_wo = c; knall_t = letztes = takt; melde(SE_KNALL, i, c, 0); knall(c, SH_RADIUS, SH_ENERGIE); }
    if (lv_feuer.n && takt - letztes > SH_LOESCHEN) lv_feuer.n = 0;
}
u8 sh_offen(void) { for (u8 i = 0; i < sh_karte->n; i++) if (sh_stand[i].lunte) return 1; return 0; }
int sh_naechster(void) { int b = -1; for (int i = 0; i < sh_karte->n; i++) if (sh_stand[i].lunte && (b < 0 || sh_stand[i].lunte < sh_stand[b].lunte)) b = i; return b; }
void sh_fertig(u8 ruht, u8 gross) {
    if (!sh_laeuft || sh_ende) return; ruhig = (u16)(ruht && !sh_offen() ? ruhig + 1 : 0);
    sh_ende = ruhig >= SH_STILL || takt >= SH_ENDE || (!gross && !lv_feuer.n && !sh_offen() && takt - geld_t >= SH_ZAEH && takt - letztes >= SH_ZAEH && takt > 240);
}
u32 sh_uhr(void) { return takt; }
u32 sh_summe(void) { return summe; }
u8 sh_marken(u32 g) { u8 n = 0; while (n < 3 && g >= sh_karte->marke[n]) n++; return n; }
