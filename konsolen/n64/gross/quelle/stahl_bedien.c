/* Bedienung der Stahlwerkzeuge und der Birne mit dem Controller, dazu ihre Anzeige im Bild. Regeln: stahl.c, Formen: stahl_bild.c */
#include "welt.h"
#include "klang.h"
#include "anzeige.h"
#include "stahl_bild.h"
#include <stdio.h>
#include <string.h>
#define TAT(...) do { if (pruef_schreiben) debugf("TAT " __VA_ARGS__); } while (0)      /* wie in main.c */
extern volatile int pruef_schreiben;
int stahl_meldung, stahl_meldung_gut;
static void sagen(int t, int gut) { stahl_meldung = t; stahl_meldung_gut = gut; }
static const uint8_t NEU[4] = {LV_BRENNER, LV_SEIL, LV_STUETZE, LV_BIRNE};

int level_text(int h, int was) { return (h < 12 ? T_L1_NAME + h * 3 : T_S1_NAME + (h - 12) * 3) + was; }
int level_naechster(int h, int d) { do h = (h + d + LV_ANZAHL) % LV_ANZAHL; while (!LV[h].haus_n); return h; }
static bool gibt_es(int w)
{
	const LvLevel *l = ab_bau.l; if (w == LV_HAMMER) return ab.frei || l->hammer; if (w == LV_KANONE) return ab.frei || l->kanone; if (w == LV_LADUNG) return ab.frei || l->ladung; return stahl_hat(w);
}
int stahl_naechstes(int w)
{
	static const uint8_t W[7] = {LV_HAMMER, LV_KANONE, LV_LADUNG, LV_BRENNER, LV_SEIL, LV_STUETZE, LV_BIRNE}; int i = 0; while (i < 6 && W[i] != w) i++;
	for (int n = 0; n < 7; n++) { i = (i + 1) % 7; if (gibt_es(W[i])) break; } return W[i];
}

/* ---- Zielen. Ein Stab ist zu duenn fuer den Strahl: es gilt der naechste im Bild, bis zehn Punkte daneben. Mauern verdecken ihn, Stahl nicht.
 * Zeigt das Kreuz selbst auf einen Stahltraeger, muss der Stab davor liegen und fast getroffen sein, sonst ist der Traeger gemeint ---- */
static bool zu_sehen(const float a[3], const float b[3], int traeger)
{
	float d[3], l = 0; for (int i = 0; i < 3; i++) { d[i] = b[i] - a[i]; l += d[i] * d[i]; } int n = sqrtf(l) * 2.5f;
	for (int i = 1; i < n - 1; i++) { float t = (float)i / n; int x = (int)floorf(a[0] + d[0] * t), y = (int)floorf(a[1] + d[1] * t), z = (int)floorf(a[2] + d[2] * t); if ((unsigned)x < NX && (unsigned)y < NY && (unsigned)z < NZ) { int m = block[I(x, y, z)]; if (m && (m != M_STAHL || ST_IDX(x, y, z) == traeger)) return false; } }
	return true;
}
static void stab_suchen(const kamera_t *k, float zx, float zy, int traeger)
{
	static const float N[3] = {0, 0, 0}; float auge[3], m[3], best = 10, nah = traeger < 0 ? 10 : 4; kamera_ort(k, auge, m);
	for (int i = 0; i < ST_STAEBE; i++) {
		const StStab *q = st_stab_lesen(i); if (!q || q->art == ST_STUETZE) continue; float a[3], b[3]; stahl_punkt(q->a, N, a); stahl_punkt(q->b, N, b); if (q->zu & ST_S_FUSS && !st_zelle(q->b)) { b[0] = q->b % NX + .5f; b[1] = 0; b[2] = q->b / NX % NZ + .5f; }
		float x0 = 0, y0 = 0; bool da = false; for (int j = 0; j <= 8; j++) {
			float t = .1f + j * .1f, p[3], x, y; for (int c = 0; c < 3; c++) p[c] = a[c] + (b[c] - a[c]) * t; if (!ziel_punkt(k, p, &x, &y)) { da = false; continue; }
			if (da) {
				float dx = x - x0, dy = y - y0, u = ((zx - x0) * dx + (zy - y0) * dy) / (dx * dx + dy * dy + .01f); u = u < 0 ? 0 : u > 1 ? 1 : u; float ex = x0 + dx * u - zx, ey = y0 + dy * u - zy, s = sqrtf(ex * ex + ey * ey); if (s > nah) goto weiter;
				float tt = t - .1f + u * .1f, o[3], w = 0; for (int c = 0; c < 3; c++) { o[c] = a[c] + (b[c] - a[c]) * tt; w += (o[c] - auge[c]) * (o[c] - auge[c]); } s += sqrtf(w) * .12f - 3; if (s < best && zu_sehen(auge, o, traeger)) { best = s; stahlziel.art = SZ_STAB; stahlziel.nr = i; stahlziel.t = tt; memcpy(stahlziel.ort, o, sizeof o); }
			}
		weiter: x0 = x; y0 = y; da = true;
		}
	}
}
/* Zum Betrachter hin, wenn die angepeilte Flaeche oben liegt */
static int waagrecht(int seite, float winkel) { if (seite <= ST_ZP) return seite; float x = fm_sinf(winkel), z = -fm_cosf(winkel); return fabsf(x) > fabsf(z) ? x > 0 ? ST_XP : ST_XM : z > 0 ? ST_ZP : ST_ZM; }
void stahl_zielen(const kamera_t *k, float zx, float zy, const treffer_t *z, int werkzeug)
{
	stahl_werkzeug = werkzeug >= LV_BRENNER ? werkzeug : 0; if (!stahl_werkzeug) { stahlziel.art = SZ_NICHTS; return; }
	if (ab.stahl.brennt || (ab.stahl.b.phase && ab.stahl.b.phase < BP_FLIEGT)) return;      /* bleibt am angefangenen Ziel */
	stahlziel.art = SZ_NICHTS; u16 c = z->art == 1 ? ST_IDX(z->z[0], z->z[1], z->z[2]) : 0;
	if (werkzeug == LV_BRENNER) {
		stab_suchen(k, zx, zy, z->art == 1 && st_zelle(c) == ST_STAHL ? c : -1); if (stahlziel.art == SZ_STAB) return;
		if (z->art == 1 && st_zelle(c) == ST_STAHL) { stahlziel.art = SZ_BLOCK; stahlziel.zelle = c; stahl_punkt(c, (float[3]){0, 0, 0}, stahlziel.ort); }
	} else if (z->art == 1 && !(werkzeug == LV_SEIL && ab.stahl.seil)) {
		if (werkzeug == LV_STUETZE && !ab_rest(LV_STUETZE)) { int u; if (stahl_stuetze_an(stahl_fuss(c, &u)) < 0) return; }
		stahlziel.art = SZ_ZELLE; stahlziel.zelle = c; stahlziel.r = waagrecht(z->seite, k->winkel);
	}
}

/* ---- Druecken, halten, loslassen ---- */
static bool erledigt;      /* A ist noch unten, aber das Ziel ist durchgebrannt oder es ging nicht: erst loslassen */
bool stahl_bedienen(int w, int tun, int getan, bool loesen, bool gesperrt)
{
	AbStahl *s = &ab.stahl; bool los = false; static bool brannte; if (gesperrt) tun = getan = 0;
	/* Was am gedrueckten A haengt, endet mit ihm, auch nach Pause oder Werkzeugwechsel */
	if (brannte && !s->brennt) { erledigt = true; if (tun) { sagen(T_STAHL_DURCH, 1); klang(TON_MENUE_OK, 100, NULL); } } brannte = false;
	if (s->brennt && (!tun || w != LV_BRENNER)) { TAT("%lu b\n", ab.tick); ab_brennen_aus(); }
	if (s->winde && (!tun || w != LV_SEIL)) { TAT("%lu w 0\n", ab.tick); ab_winde(0); }
	if ((s->b.phase == BP_ZIEHT || s->b.phase == BP_SCHWINGT) && (!tun || w != LV_BIRNE)) { TAT("%lu a\n", ab.tick); los = s->b.phase == BP_SCHWINGT; ab_birne_los(); if (los) klang(TON_KNARREN_3, 110, NULL); erledigt = false; return los; }
	if (!tun && !getan) erledigt = false;
	if (loesen && s->seil && !gesperrt) { TAT("%lu x\n", ab.tick); ab_seil_los(); klang(TON_LADUNG, 100, NULL); return false; }
	if ((!tun && !getan) || erledigt) return false;
	switch (w) {
	case LV_BRENNER:
		if (!tun || s->brennt) break;
		if (stahlziel.art != SZ_STAB && stahlziel.art != SZ_BLOCK) { erledigt = true; sagen(T_STAHL_KEINSTAHL, 0); break; }
		{ int art = stahlziel.art == SZ_STAB ? 1 : 2, nr = art == 1 ? stahlziel.nr : stahlziel.zelle; if (ab_brennen(art, nr)) { TAT("%lu B %d %d\n", ab.tick, art, nr); los = true; } else { erledigt = true; sagen(T_STAHL_GAS, 0); klang(TON_MENUE_WAHL, 127, NULL); } }
		break;
	case LV_SEIL:
		if (s->seil) { if (tun && !s->winde) { TAT("%lu w 1\n", ab.tick); ab_winde(1); los = true; } break; }
		if (!getan) break;
		if (!ab_rest(LV_SEIL)) sagen(T_MEL_AUFGEBRAUCHT, 0); else if (stahlziel.art != SZ_ZELLE) sagen(T_N64_NICHTS, 0);
		else if (ab_seil(stahlziel.zelle, stahlziel.r)) { TAT("%lu W %d %d\n", ab.tick, stahlziel.zelle, stahlziel.r); klang(TON_LADUNG, 127, NULL); }
		break;
	case LV_STUETZE:
		if (!getan) break; if (stahlziel.art != SZ_ZELLE) { sagen(ab_rest(LV_STUETZE) ? T_N64_NICHTS : T_MEL_AUFGEBRAUCHT, 0); break; }
		{ int u; u16 f = stahl_fuss(stahlziel.zelle, &u); if (stahl_stuetze_an(f) >= 0) { TAT("%lu t %d\n", ab.tick, f); ab_stuetze_weg(f); klang(TON_LADUNG, 110, NULL); los = true; break; }
		int n = ab_stuetze(f); if (n >= 0) { TAT("%lu T %d\n", ab.tick, f); klang(TON_HAMMER_BETON, 96, NULL); } else sagen(n == -2 ? T_MEL_AUFGEBRAUCHT : T_STAHL_KEINESTUETZE, 0); }
		break;
	case LV_BIRNE:
		if (!tun || (s->b.phase && s->b.phase < BP_FLIEGT)) break; erledigt = true;
		if (s->b.phase) sagen(T_STAHL_UNTERWEGS, 0); else if (!ab_rest(LV_BIRNE)) sagen(T_MEL_AUFGEBRAUCHT, 0); else if (stahlziel.art != SZ_ZELLE) sagen(T_N64_NICHTS, 0);
		else if (ab_birne_an(stahlziel.zelle, stahlziel.r)) { TAT("%lu A %d %d\n", ab.tick, stahlziel.zelle, stahlziel.r); erledigt = false; klang(TON_KNARREN_2, 110, NULL); } else sagen(T_STAHL_KEINPLATZ, 0);
	}
	brannte = s->brennt; return los;
}

/* ---- Anzeige ---- */
static void balken_(int x, int y, int b, int voll, uint32_t f) { kasten(x - 2, y - 2, x + b + 2, y + 7, 0x14101CD0); kasten(x, y, x + b, y + 5, 0x4A4654FF); if (voll > b) voll = b; kasten(x, y, x + voll, y + 5, f); kasten(x, y, x + voll, y + 2, 0xFFFFFF50); }
static void schild(int x, int y, uint32_t f, const char *s) { int b = text_breite(s, false) / 2 + 5; x = x < b + 4 ? b + 4 : x > 316 - b ? 316 - b : x; kasten(x - b, y - 4, x + b, y + 11, 0x14101CD0); text(x, y, MITTE, f, s); }
static void punkt2(int x, int y, int r, uint32_t f) { kasten(x - r - 1, y - r - 1, x + r + 1, y + r + 1, 0x201820FF); kasten(x - r, y - r, x + r, y + r, f); }
static bool gut_getroffen;      /* jetzt losgelassen, wuerde die Birne nah am Ziel einschlagen */
int stahl_hud(const kamera_t *k, float zx, float zy, int x, int w, int tun)
{
	const AbStahl *s = &ab.stahl; char b[16]; for (int i = 0; i < 4 && x >= 0; i++) {
		if (!stahl_hat(NEU[i])) continue; bool g = w == NEU[i]; int r = ab_rest(NEU[i]); kasten(x - 1, 195, x + 33, 229, g ? 0xF4BE28FF : 0x14101C90); kasten(x + 1, 197, x + 31, 227, g ? 0x3A3448F0 : 0x282430A0);
		zeichenbild(BI_STAHL, i, x + 3, 198, r ? g ? ~0u : 0xB0B0B8FF : 0x605C68FF, 1); if (r >= 0) { snprintf(b, sizeof b, "%d", r); text(x + 30, 218, RECHTS, r ? F_HELL : F_ROT, b); } x += 37;
	}
	int sy = zy > 150 ? zy - 32 : zy + 20;
	if (w == LV_BRENNER) {
		if (s->brennt == 1) { const StStab *t = st_stab_lesen(s->ziel); if (t) balken_(zx - 24, sy, 48, t->schnitt * 48 / 255, 0xFF9028FF); }
		else if (s->brennt == 2) { int n = st_riss(s->ziel); balken_(zx - 24, sy, 48, n * 16 + 4 + (ab.tick & 7), 0xFF9028FF); }
		else if (licht_modus == 1 && stahlziel.art == SZ_STAB) {      /* Kraft im Stab, in Blockgewichten */
			const StStab *q = st_stab_lesen(stahlziel.nr); if (q) { int n = (abs(q->n) + 8) / 16; int v = stahl_verband(stahlziel.nr), z2 = sy + (zy > 150 ? -16 : 16); schild(zx, sy, !n && v >= 100 ? 0x78C0FFFF : q->last > 114 ? F_ROT : q->last > 76 ? F_GELB : F_GRUEN, !n ? t(v >= 100 ? T_STAHL_GERADE : T_STAHL_LEER) : tn(q->n < 0 ? T_STAHL_ZUG : T_STAHL_DRUCK, n)); if (n) schild(zx, z2, F_HELL, tn(T_STAHL_LAST, q->last * 100 / 128)); else if (v) schild(zx, z2, F_HELL, tn(T_STAHL_OHNE, v)); }
		} else if (licht_modus == 1 && stahlziel.art == SZ_BLOCK) schild(zx, sy, F_HELL, tn(T_STAHL_LAST, st_last(stahlziel.zelle) * 100 / 128));
	}
	if (licht_modus == 1 && ab_bau.l->stab_n) { kasten(212, 92, 308, 104, 0x14101CC8); kasten(218, 90, 226, 97, 0x48A8FFFF); text(231, 90, LINKS, F_HELL, t(T_STAHL_STUETZT)); }
	if (s->seil) { int z = s->zug / 16, gx = x > 200 ? 84 : 140; balken_(gx - 40, 178, 80, s->zug * 80 / AS_WINDE_VOLL, s->zug > AS_WINDE_VOLL * 3 / 4 ? 0xFF5030FF : 0xF4BE28FF); schild(gx, 164, F_HELL, tn(T_STAHL_WINDE, z)); }
	if (w == LV_BIRNE && s->b.phase == BP_SCHWINGT) {      /* wohin sie jetzt fliegen wuerde */
		s32 o[40][3]; u16 c; int n = birne_vorschau(o, 40, &c); float p[3], px, py; for (int i = 0; i < n; i += 2) { for (int j = 0; j < 3; j++) p[j] = o[i][j] / 65536.f; if (ziel_punkt(k, p, &px, &py)) punkt2(px, py, 1, 0xFFE850FF); }
		gut_getroffen = c != ST_KEINE && s->b.vs < -9000 && abs(c / ST_LAGE - s->b.zelle / ST_LAGE) <= 1; if (c != ST_KEINE) { float q[3] = {c % NX + .5f, c / ST_LAGE + .5f, c / NX % NZ + .5f}; if (ziel_punkt(k, q, &px, &py)) { punkt2(px, py, 4, gut_getroffen ? 0x9CE860FF : 0xFF6A50FF); punkt2(px, py, 1, 0xFFFFFFFF); } }
		if (tun) { bool gleich = s->b.vs < -14000 && s->b.s > 5 * 65536; schild(160, 160, gut_getroffen ? F_GRUEN : gleich ? F_GELB : F_GRAU, t(gut_getroffen ? T_STAHL_LOS : gleich ? T_STAHL_GLEICH : T_STAHL_WARTEN)); }
	}
	return x;
}
int stahl_hinweis(int w)
{
	if (w == LV_BRENNER) return T_STAHL_BRENNEN; if (w == LV_SEIL) return ab.stahl.seil ? T_STAHL_ZIEHEN : T_STAHL_SEIL;
	if (w == LV_STUETZE) { int u; return stahlziel.art == SZ_ZELLE && stahl_stuetze_an(stahl_fuss(stahlziel.zelle, &u)) >= 0 ? T_STAHL_FORT : T_STAHL_STUETZE; }
	return T_STAHL_BIRNE;
}
bool stahl_weiter(int w)
{
	if (w == LV_SEIL) return ab.stahl.seil; if (w == LV_STUETZE) return stahlziel.art == SZ_ZELLE; if (w != LV_BRENNER) return false; if (ab.stahl.brennt) return true;
	int k = stahlziel.art == SZ_STAB ? 0x8000 | stahlziel.nr : stahlziel.art == SZ_BLOCK ? stahlziel.zelle : -1; for (int i = 0; i < ab.stahl.nbezahlt; i++) if (ab.stahl.bezahlt[i] == k) return true; return false;
}
int stahl_hilfe(int w, bool last)
{
	static bool last_kennt; if (last && w == LV_BRENNER) last_kennt = true; if (ab.frei || ab.gefallen) return -1;
	if (w == LV_BRENNER && !last_kennt && !ab.stahl.gas) return T_STAHL_LASTHILF; if (w == LV_SEIL && ab.stahl.seil && ab.stahl.zug < 64) return T_STAHL_ZIEHEN; if (w == LV_BIRNE && !ab.stahl.birnen && !ab.stahl.b.phase) return T_STAHL_BIRNE; return -1;
}
