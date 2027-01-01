#include "abriss.h"
#include <string.h>
/* Vorrat je Level: Gas (Stab 2, Stahlblock 12), Seile, Stuetzen, Schwuenge mit der Birne. Aus erweiterung/stahl/level/STAHL.md, Birne: eigenes Level */
static const u8 VORRAT[LV_ANZAHL][4] = {[12] = {8, 0, 0, 0}, [13] = {4, 1, 0, 0}, [14] = {16, 0, 2, 0}, [15] = {4, 0, 0, 0}, [16] = {0, 0, 0, 4}};
static const u16 ENERGIE[ST_STOFFE] = {0, 60, 40, 240, 4, 600};
static const s8 RX[4] = {-1, 1, 0, 0}, RZ[4] = {0, 0, -1, 1};
#define S (ab.stahl)
__attribute__((weak)) void m_schnitt(u8 nr) { (void)nr; }

void stahl_laden(void) { const LvLevel *l = ab_bau.l; for (int i = 0; i < l->stab_n; i++) { const LvStab *t = &l->stab[i]; st_stab(ST_IDX(t->x0, t->y0, t->z0), ST_IDX(t->x1, t->y1, t->z1), t->art); } }
static int welches(int w) { return w == LV_BRENNER ? 0 : w == LV_SEIL ? 1 : w == LV_STUETZE ? 2 : 3; }
/* Schadenskarten und Haeuser zum Hineingehen (Nummer ab 100) und das Spiel zu zweit (frei 2) haben ihre eigenen Regeln: dort gibt es diese Werkzeuge nicht */
u8 stahl_hat(int w) { return ab.haus >= LV_ANZAHL || ab.frei == 2 ? 0 : ab.frei ? w != LV_BRENNER || ab_bau.l->stab_n : VORRAT[ab.haus][welches(w)] != 0; }
int stahl_rest(int w) { return ab.haus >= LV_ANZAHL ? 0 : ab.frei ? -1 : VORRAT[ab.haus][welches(w)] - (w == LV_BRENNER ? S.gas : w == LV_SEIL ? S.seile : w == LV_STUETZE ? S.stuetzen : S.birnen); }
u8 stahl_offen(void) { return stahl_rest(LV_BRENNER) >= LV_K_STAB || stahl_rest(LV_SEIL) > 0 || S.seil || stahl_rest(LV_BIRNE) > 0 || S.b.phase; }
u16 stahl_rette_weg(u16 *alle)
{
	u16 n = 0, m = 0; const LvLevel *l = ab_bau.l;
	for (int i = 0; i < l->rette_n; i++) { const LvKasten *k = &l->rette[i]; for (int y = k->y0; y <= k->y1; y++) for (int z = k->z0; z <= k->z1; z++) for (int x = k->x0; x <= k->x1; x++) { u16 c = ST_IDX(x, y, z); if (!ab_bau.stoff[c]) continue; n++; m += !st_zelle(c); } }
	if (alle) *alle = n; return m;
}

/* ---- Schneidbrenner. Er wirkt nur alle paar Ticks: jeder Eingriff laesst den Kern von vorn rechnen ---- */
u8 ab_brennen(u8 art, u16 ziel)
{
	u16 k = art == 1 ? 0x8000 | ziel : ziel; int preis = art == 1 ? LV_K_STAB : LV_K_TRAEGER, da = 0;
	if (art == 1 ? !st_stab_lesen(ziel) || st_stab_lesen(ziel)->art == ST_STUETZE : st_zelle(ziel) != ST_STAHL) return 0;
	for (int i = 0; i < S.nbezahlt; i++) da |= S.bezahlt[i] == k;
	if (!da) {
		if (!ab.frei && stahl_rest(LV_BRENNER) < preis) return 0;
		ab_merken(); S.gas += preis; ab.kosten += preis; if (S.nbezahlt == AS_BEZAHLT) { memmove(S.bezahlt, S.bezahlt + 1, sizeof S.bezahlt - 2); S.nbezahlt--; } S.bezahlt[S.nbezahlt++] = k;
	}
	S.brennt = art; S.ziel = ziel; S.takt = 0; ab.ruhig = 0; return 1;
}
void ab_brennen_aus(void) { S.brennt = 0; }
static void brennen(void)
{
	if (!S.brennt || S.takt++ % (S.brennt == 1 ? 3 : 12)) return; ab.ruhig = 0;
	if (S.brennt == 1) { if (!st_stab_lesen(S.ziel)) S.brennt = 0; else if (st_stab_brennen(S.ziel, 13)) { S.brennt = 0; m_schnitt(S.ziel); } }
	else if (st_zelle(S.ziel) != ST_STAHL) S.brennt = 0; else { st_treffer(S.ziel, 6, 20); if (!st_zelle(S.ziel)) S.brennt = 0; }
}

/* ---- Seil und Winde ---- */
u8 ab_seil(u16 c, u8 r)
{
	if (r > ST_ZP || S.seil || !st_zelle(c) || !stahl_rest(LV_SEIL)) return 0;
	ab_merken(); S.seile++; ab.kosten += LV_K_SEIL; S.seil = 1; S.seil_c = c; S.seil_r = r; S.zug = 0; S.winde = 0; ab.ruhig = 0; return 1;
}
void ab_winde(u8 an) { S.winde = an && S.seil; }
void ab_seil_los(void) { if (S.seil && S.zug) st_seil(0, S.seil_c, 0, 0, 0); S.seil = S.winde = 0; S.zug = 0; }
static void ziehen(void)
{
	if (!S.seil) return; if (S.zug ? !st_seil_fest(0) : !st_zelle(S.seil_c)) { S.seil = S.winde = 0; S.zug = 0; return; }
	if (!S.winde || ab.tick % LV_WINDE_T || S.zug >= AS_WINDE_VOLL) return; ab.ruhig = 0;
	S.zug += LV_WINDE; st_seil(0, S.seil_c, RX[S.seil_r] * S.zug, RZ[S.seil_r] * S.zug, S.zug * (S.seil_c / ST_LAGE) / AS_WEIT);
}

/* ---- Stuetzen ---- */
u16 stahl_fuss(u16 c, int *unten)
{
	while (c >= ST_LAGE && st_zelle(c - ST_LAGE)) c -= ST_LAGE;
	int y = c / ST_LAGE - 1; if (y < 0) { *unten = -1; return c; }
	while (y > 0 && !st_zelle(ST_IDX(c % ST_NX, y, c / ST_NX % ST_NZ))) y--;
	*unten = y; return c;
}
int stahl_stuetze_an(u16 c) { for (int i = 0; i < ST_STAEBE; i++) { const StStab *t = st_stab_lesen(i); if (t && t->art == ST_STUETZE && t->a == c) return i; } return -1; }
int ab_stuetze(u16 c)
{
	int u; if (!st_zelle(c)) return -1; if (!stahl_rest(LV_STUETZE)) return -2; c = stahl_fuss(c, &u); if (u < 0 || stahl_stuetze_an(c) >= 0) return -1;
	ab_merken(); int nr = st_stab(c, ST_IDX(c % ST_NX, u, c / ST_NX % ST_NZ), ST_STUETZE); if (nr == 255) return -1;
	S.stuetzen++; ab.kosten += LV_K_STUETZE; ab.ruhig = 0; return nr;
}
u8 ab_stuetze_weg(u16 c) { int nr = stahl_stuetze_an(c); if (nr < 0) return 0; ab_merken(); st_stab_weg(nr); ab.ruhig = 0; return 1; }

/* ---- Abrissbirne: Punktmasse am Seil. Solange A gehalten wird, faehrt die Spitze des Auslegers dem Ausschlag entgegen und schaukelt sie auf.
 * Beim Loslassen laeuft das Seil frei, und sie fliegt mit genau dem Schwung weiter, den sie dann hat ---- */
static u32 wurzel(u32 v) { u32 r = 0, b = 1u << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
static s32 hoehe(s32 p, s32 s) { s32 d = (s - p) >> 5, l = BI_SEIL >> 5; return (s32)wurzel(l * l - d * d) << 5; }      /* so tief haengt sie unter der Spitze */
void birne_ort(const AbBirne *b, s32 s, s32 y, s32 o[3])
{
	int x = b->zelle % ST_NX, z = b->zelle / ST_NX % ST_NZ, plus = b->r & 1; s32 w = plus ? 65536 + s : -s;
	o[0] = x * 65536 + (b->r < 2 ? w : 32768); o[1] = y; o[2] = z * 65536 + (b->r < 2 ? 32768 : w);
}
static void aufstellen(AbBirne *b, u16 c, u8 r)
{
	memset(b, 0, sizeof *b); b->zelle = c; b->r = r; s32 tief = (c / ST_LAGE) * 65536 + 32768; if (tief < 78000) tief = 78000;
	b->p = b->p0 = BI_VOR; b->h = tief + BI_SEIL; b->s = b->p; b->y = tief;
}
u8 stahl_birne_platz(u16 c, u8 r)      /* im Schwenkbereich darf nichts stehen */
{
	AbBirne b; if (r > ST_ZP) return 0; aufstellen(&b, c, r);
	for (int s = 1; s < 18; s++) for (int q = -1; q < 2; q++) for (int y = 0; y < 5; y++) { s32 o[3]; birne_ort(&b, s * 65536 - 32768, b.y + y * 65536, o); int x = (o[0] >> 16) + (r < 2 ? 0 : q), z = (o[2] >> 16) + (r < 2 ? q : 0), h = o[1] >> 16; if ((u32)x < ST_NX && (u32)z < ST_NZ && h < ST_NY && st_zelle(ST_IDX(x, h, z)) && s > 1) return 0; }
	return 1;
}
u8 ab_birne_an(u16 c, u8 r)
{
	if (S.b.phase || !stahl_rest(LV_BIRNE) || !stahl_birne_platz(c, r)) return 0;
	ab_merken(); aufstellen(&S.b, c, r); S.b.phase = BP_ZIEHT; ab.ruhig = 0; return 1;
}
void ab_birne_los(void)
{
	AbBirne *b = &S.b; if (b->phase == BP_ZIEHT) { b->phase = BP_HOLT; b->seit = 0; b->von_s = b->s; b->von_y = b->y; return; }      /* angetippt: haengt wieder ruhig, kostet nichts */
	if (b->phase != BP_SCHWINGT) return; b->phase = BP_FLIEGT; b->seit = 0; S.birnen++; ab.kosten += LV_K_BIRNE; ab.ruhig = 0;
}
static u32 wucht(const AbBirne *b) { s32 a = b->vs >> 8, c = b->vy >> 8; return (u32)(a * a + c * c) * BI_MASSE / 2856; }      /* m v^2 / 2g: dieselbe Einheit wie die Stossenergie fallender Stuecke, 1/16 Blockgewicht mal Block */
static void schwingen(AbBirne *b)
{
	s32 d = b->s - b->p, alt = b->vs, v; int stark = b->weit < 104;      /* 6,5 Bloecke Ausschlag sind genug */
	v = d / (stark ? 80 : 500); b->p -= v; if (b->p > b->p0 + 90000) b->p = b->p0 + 90000; if (b->p < b->p0 - 90000) b->p = b->p0 - 90000;
	s32 s = b->s + b->vs, y = b->y + b->vy - KOE_G; s32 ds = (s - b->p) >> 5, dy = (y - b->h) >> 5; s32 l = wurzel(ds * ds + dy * dy), zu = l - (BI_SEIL >> 5);
	if (zu > 0) { s -= ds * zu / l * 32; y -= dy * zu / l * 32; }
	b->vs = s - b->s; b->vy = y - b->y; b->s = s; b->y = y; if ((alt ^ b->vs) < 0) { d = b->s - b->p; b->weit = (d < 0 ? -d : d) >> 12; }
}
/* Fuenf Punkte der Birne: Mitte, seitlich, oben und unten. Welche Zelle beruehrt sie? */
static int beruehrt(const AbBirne *b, s32 o[3])
{
	static const s32 Q[5][2] = {{0, 0}, {-36000, 0}, {36000, 0}, {0, -26000}, {0, 26000}};
	for (int i = 0; i < 5; i++) { birne_ort(b, b->s + (b->vs < 0 ? -BI_R : BI_R), b->y + Q[i][1], o); o[b->r < 2 ? 2 : 0] += Q[i][0]; int x = o[0] >> 16, y = o[1] >> 16, z = o[2] >> 16; if ((u32)x < ST_NX && (u32)y < ST_NY && (u32)z < ST_NZ && st_zelle(ST_IDX(x, y, z))) return ST_IDX(x, y, z); }
	return -1;
}
static void fliegen(AbBirne *b)
{
	b->vy -= KOE_G; int laut = 0;
	for (int i = 0; i < 8; i++) {
		s32 o[3]; b->s += b->vs / 8; b->y += b->vy / 8;
		if (b->y < BI_R) { b->y = BI_R; if (b->vy < -9000 && !laut++) { birne_ort(b, b->s, 0, o); m_kugel(o, 0); } b->vy = -b->vy / 6; b->vs -= b->vs / 4; if (b->vs > -2500 && b->vs < 2500) { b->phase = BP_LIEGT; b->seit = 0; return; } }
		birne_ort(b, b->s, b->y, o); int k = ab_koerper_bei(o);
		if (k >= 0) {      /* gegen ein loses Stueck: unelastisch, der Impuls bleibt erhalten */
			s32 m = koe_koerper(k)->masse, n = m + BI_MASSE, dv[3] = {0, 0, 0}, dw[3] = {0, 0, 0}, w = b->vs / n * BI_MASSE; dv[b->r < 2 ? 0 : 2] = b->r & 1 ? w : -w; dv[1] = b->vy / n * BI_MASSE;
			koe_anstoss(k, dv, dw); if (b->vs > 3000 || b->vs < -3000) if (!laut++) m_kugel(o, koe_koerper(k)->stoff); b->vs = w; b->vy = dv[1]; if (b->vs > -2500 && b->vs < 2500 && b->seit > 60) { b->phase = BP_LIEGT; b->seit = 0; return; } continue;
		}
		int c = beruehrt(b, o); if (c < 0) continue;
		u8 st = st_zelle(c); u32 e = wucht(b); if (!laut++) m_kugel(o, st); st_treffer(c, 255, e > 65535 ? 65535 : e);
		if (st_zelle(c) || e <= ENERGIE[st]) { b->vs = -b->vs / 6; b->vy /= 2; if (b->seit < 400) b->seit = 400; return; }      /* haelt: sie prallt ab */
		s32 q = wurzel((e - ENERGIE[st]) * 4096 / e * 16); b->vs = b->vs / 256 * q; b->vy = b->vy / 256 * q;      /* gebrochen: weiter mit der uebrigen Energie. q = 256 mal Wurzel des Rests */
	}
}
static void birne(void)
{
	AbBirne *b = &S.b; if (!b->phase) return; b->alter++; b->seit++; ab.ruhig = 0;
	switch (b->phase) {
	case BP_ZIEHT: b->s = b->p + BI_SEIL / 100 * 60 * b->seit / BI_ANZUG; b->y = b->h - hoehe(b->p, b->s); if (b->seit >= BI_ANZUG) { b->phase = BP_SCHWINGT; b->vs = b->vy = 0; } break;
	case BP_SCHWINGT: schwingen(b); break;
	case BP_FLIEGT: fliegen(b); if (b->seit > 520 && b->phase == BP_FLIEGT) { b->phase = BP_LIEGT; b->seit = 0; } break;
	case BP_LIEGT: if (b->y > BI_R) { b->vy -= KOE_G; b->y += b->vy; if (b->y < BI_R) b->y = BI_R; } if (b->seit > 25) { b->phase = BP_HOLT; b->seit = 0; b->von_s = b->s; b->von_y = b->y; } break;
	case BP_HOLT: { s32 t = b->seit, zs = b->p0, zy = b->h - BI_SEIL; b->s = b->von_s + (zs - b->von_s) / BI_HOLEN * t; b->y = b->von_y + (zy - b->von_y) / BI_HOLEN * t; if (t >= BI_HOLEN) b->phase = BP_KEINE; break; }
	}
}
int birne_vorschau(s32 (*ort)[3], int max, u16 *zelle)
{
	AbBirne b = S.b; int n = 0; *zelle = ST_KEINE; if (b.phase != BP_SCHWINGT) return 0;
	for (int t = 0; t < 90; t++) { b.vy -= KOE_G; for (int i = 0; i < 4; i++) { s32 o[3]; b.s += b.vs / 4; b.y += b.vy / 4; if (b.y < BI_R) return n; int c = beruehrt(&b, o); if (c >= 0) { *zelle = c; return n; } } if (n < max) birne_ort(&b, b.s, b.y, ort[n++]); }
	return n;
}
void stahl_tick(void) { brennen(); ziehen(); birne(); }
u8 stahl_laeuft(void) { return S.brennt || S.winde || S.b.phase; }
