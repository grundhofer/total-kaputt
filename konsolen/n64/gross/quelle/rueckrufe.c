/* Was der Spielkern meldet, wird hier zu Bild: Raster, Netze, Risse, Staub, Splitter, Wackeln */
#include "welt.h"
#include "klang.h"
#include "kleid.h"
#include "zufuss.h"
#include "stahl_bild.h"
#include <string.h>
int blitz, stillstand; bool blitze_an = true; bool alles_neu, licht_noetig;
static int staub_frei, brueche; int stoesse, ruck; float neig_x, neig_z, setzung, einschlag, einschlag_ort[3]; front_t front[4];
static float atmen, nx_v, nz_v, nx_ziel, nz_ziel, setz_ziel;

#define ZX(c) ((c) % NX)
#define ZY(c) ((c) / ST_LAGE)
#define ZZ(c) ((c) / NX % NZ)
int still_max; int heiss = -1, heiss_last; static int still;      /* still: Ticks seit dem letzten hoerbaren Vorboten; heiss: ein Block nahe der hoechsten Last */
static struct { float o[3]; } knalle[4]; static int nknall;
static u16 wart_z[ST_ZELLEN]; static struct { u8 k; bool netz; u16 ab, n; } wart[6]; static int wart_n, wart_b;
void rueckrufe_bild(void) { staub_frei = 40; brueche = 10; }
static void dunst(float x, float y, float z, float r, int n, float w) { if (n > staub_frei) n = staub_frei; if (n > 0) { staub_frei -= n; staub(x, y, z, r, n, w); } }

void m_alles_neu(void) { alles_neu = true; wart_n = wart_b = nknall = 0; still = 0; heiss = -1; atmen = 0; neig_x = neig_z = nx_v = nz_v = setzung = nx_ziel = nz_ziel = setz_ziel = einschlag = 0; for (int i = 0; i < 4; i++) front[i].an = false; }
void m_zerstoert(u16 c, u8 s)
{
	int x = ZX(c), y = ZY(c), z = ZZ(c); (void)s; static int nr;
	splitter_von(x + .5f, y + .5f, z + .5f, block[I(x, y, z)], 6, .18f); if (nr++ % 3 == 0) dunst(x + .5f, y + .5f, z + .5f, 1, 2, .08f);
	if (ab_bau.stoff[c] == ST_BETON) { static const int16_t N[6] = {-1, 1, -NX, NX, -ST_LAGE, ST_LAGE}; for (int r = 0; r < 6; r++) { int d = c + N[r]; if (d >= 0 && d < ST_ZELLEN && ab_bau.stoff[d] == ST_BETON && koe_wem(d)) eisen_neu(d, r ^ 1); } }
	zelle_weg(x, y, z);
}
void m_riss(u16 c, u8 s)
{
	if (s < 2) return;      /* Stufe 1 (Haarriss) hat beim Umlagern fast jeder Block: erst ab 2 zeichnen */
	int x = ZX(c), y = ZY(c), z = ZZ(c), i = I(x, y, z); if (riss[i] == s || !block[i]) return;
	riss[i] = s; licht_riss(x, y, z); if (s > 2) rieseln(x + .5f, y, z - .1f, 2);
}
void getroffen(u16 c) { int x = ZX(c), y = ZY(c), z = ZZ(c), i = I(x, y, z); if (st_zelle(c) && block[i] && !riss[i]) { riss[i] = 1; licht_riss(x, y, z); } }
static void m_bruch(u16 c, u8 r)
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; stoesse++; int d = c + R[r][0] + R[r][1] * ST_LAGE + R[r][2] * NX; bool beton = ab_bau.stoff[c] == ST_BETON; if (beton && d >= 0 && d < ST_ZELLEN && ab_bau.stoff[d] == ST_BETON && !(zufall() & 3)) { eisen_neu(c, r); eisen_neu(d, r ^ 1); }
	if (brueche-- <= 0) return;
	float x = ZX(c) + .5f + R[r][0] * .5f, y = ZY(c) + .5f + R[r][1] * .5f, z = ZZ(c) + .5f + R[r][2] * .5f;
	splitter_von(x, y, z, block[I(ZX(c), ZY(c), ZZ(c))] ? block[I(ZX(c), ZY(c), ZZ(c))] : M_ZIEGEL, 3, .06f); dunst(x, y, z, .7f, 1, .03f);
}
static void m_knarren(u16 c, u16 last)      /* Rieseln kuendigt die Ueberlast an */
{
	(void)last; int m = block[I(ZX(c), ZY(c), ZZ(c))]; if (m && brueche-- > 0) splitter_von(ZX(c) + .5f, ZY(c) + .1f, ZZ(c) + .5f, m == M_PUTZ ? M_PUTZ : M_BETON, 2, .015f);
}
void m_ereignis(const StEreignis *e) { still = 0; if (e->art == ST_E_BRUCH) m_bruch(e->zelle, e->richtung); else if (e->art == ST_E_KNARREN) m_knarren(e->zelle, e->wert); stahl_bild_ereignis(e); klang_ereignis(e); }
void m_vor_tick(void) { stuecke_merken(); wi_tick(); }
/* Zwischen zwei Teilen aus Beton reisst die Bewehrung: beiderseits stehen Eisen heraus */
static void eisen_zwischen(u16 c, int wem)
{
	static const int16_t N[6] = {-1, 1, -NX, NX, -ST_LAGE, ST_LAGE}; if (ab_bau.stoff[c] != ST_BETON) return;
	for (int r = 0; r < 6; r++) { int d = c + N[r]; if (d >= 0 && d < ST_ZELLEN && ab_bau.stoff[d] == ST_BETON && koe_wem(d) == wem && zufall() & 1) { eisen_neu(c, r); eisen_neu(d, r ^ 1); } }
}
/* Ein grosses Stueck: sein Netz zu bauen dauert 25 bis 45 ms, das neue Netz des Resthauses noch einmal 12. Beides im selben Bild wie der Bruch gab einen Aussetzer.
 * Darum bleibt das Stueck zwei Bilder lang als Haus stehen, solange ruht der Kern (stueck_wartet). Er merkt davon nichts, das Ergebnis bleibt gleich */
enum { WARTEN_AB = 120, WARTENDE = 6 }; static void stueck_loesen(const u16 *z, u16 n);
void m_stueck(u8 k, const u16 *z, u16 n)
{
	if ((n >= WARTEN_AB || wart_n) && wart_n < WARTENDE) { memcpy(wart_z + wart_b, z, n * sizeof *z); wart[wart_n].k = k; wart[wart_n].ab = wart_b; wart[wart_n].n = n; wart[wart_n++].netz = false; wart_b += n; return; }
	for (int i = 0; i < n; i++) kerben_merken(ZX(z[i]), ZY(z[i]), ZZ(z[i]));
	stuecke_neu(k, z, n); stueck_loesen(z, n);
}
bool stueck_wartet(int k) { for (int i = 0; i < wart_n; i++) if (k < 0 || wart[i].k == k) return true; return false; }
void stuecke_warteschlange(void)      /* je Bild ein Schritt: erst die Netze, im letzten Bild verschwinden die Bloecke aus dem Haus */
{
	if (!wart_n) return; int m = 0; for (int i = 0; i < wart_n; i++) if (!wart[i].netz) {
		if (m && m + wart[i].n > 130) return; m += wart[i].n; const u16 *z = wart_z + wart[i].ab; for (int j = 0; j < wart[i].n; j++) kerben_merken(ZX(z[j]), ZY(z[j]), ZZ(z[j]));
		stuecke_neu(wart[i].k, z, wart[i].n); wart[i].netz = true;
	}
	if (m) return; int n = wart_n; wart_n = wart_b = 0; for (int i = 0; i < n; i++) stueck_loesen(wart_z + wart[i].ab, wart[i].n);
}
static void stueck_loesen(const u16 *z, u16 n)
{
	for (int i = 0; i < n; i++) {
		int x = ZX(z[i]), y = ZY(z[i]), q = ZZ(z[i]), m = block[I(x, y, q)]; zelle_weg(x, y, q);
		eisen_zwischen(z[i], 1);
		/* Staub nur an der Bruchkante, dort wo noch etwas steht */
		if (y && block[I(x, y - 1, q)]) { dunst(x + .5f, y, q + .5f, .8f, 1, .05f); if (i & 1) splitter_von(x + .5f, y, q + .5f, m, 2, .07f); }
	}
}
/* Zerdrueckte Bloecke: im selben Augenblick Splitter und Staub, sonst waeren sie bis zum naechsten Tick einfach weg */
void m_kruemel(const u16 *z, u16 n)
{
	for (int i = 0; i < n; i++) {
		int x = ZX(z[i]), y = ZY(z[i]), q = ZZ(z[i]), m = block[I(x, y, q)]; if (!m) continue;
		splitter_von(x + .5f, y + .5f, q + .5f, m, n < 40 ? 7 : 4, .13f); if (n < 24 || i & 1) dunst(x + .5f, y + .5f, q + .5f, 1.1f, 1, .06f); zelle_weg(x, y, q);
	}
}
void m_stoss(const KoeEreignis *e)
{
	static const uint8_t M[ST_STOFFE] = {M_ZIEGEL, M_ZIEGEL, M_HOLZ, M_BETON, M_GLAS, M_BETON}; float x = e->ort[0] / 256.f, y = e->ort[1] / 256.f, z = e->ort[2] / 256.f, w = e->staerke / 255.f;
	switch (e->art) {
	case KOE_E_AUFPRALL: {
		if (e->staerke < 24) break;
		/* Wucht nach Tempo und Groesse: 1 = halbes Haus aus voller Hoehe */
		float gr = sqrtf(e->wert) * (1.f / 21); if (gr > 1.3f) gr = 1.3f; float wucht = w * gr * 1.6f; if (wucht > 1) wucht = 1;
		splitter_von(x, y + .3f, z, M[e->stoff], 2 + w * 14, .05f + w * .2f); if (e->stoff == ST_BETON && w > .3f) funken(x, y + .2f, z, 5, .2f);
		if (e->wert >= 10) {
			const KoeKoerper *q = koe_koerper(e->koerper); float cx = q->pos[0] / 65536.f, cz = q->pos[2] / 65536.f, hx = q->radius * (.55f / 256), hz = hx; if (hx > 5) hx = hz = 5;
			int n = 4 + wucht * 28; if (n > staub_frei) n = staub_frei; if (n > 2) { staub_frei -= n; walze((x + cx) * .5f, y, (z + cz) * .5f, hx, hz, n, .10f + wucht * .42f); }
			if (wucht > .45f) staub_druck(cx, cz, hx + 5, wucht);
			stueck_getroffen(e->koerper, w); if (wucht > einschlag) { einschlag = wucht; einschlag_ort[0] = x; einschlag_ort[1] = y; einschlag_ort[2] = z; }
		} else dunst(x, y + .2f, z, .7f + w * 1.4f, 1 + w * 7, .03f + w * .2f);
		klang_aufprall(e); beben += wucht * .9f + w * w * .3f; if (beben > 1) beben = 1;
		break; }
	case KOE_E_GETEILT: stuecke_geteilt(e->koerper, e->wert); for (int i = 0; i < ab_bau.nh; i++) { u16 c = ab_bau.hz[i]; if (ab_bau.stoff[c] == ST_BETON && koe_wem(c) == e->koerper + 2) eisen_zwischen(c, e->wert + 2); } dunst(x, y, z, 1.4f, 4, .08f); splitter_von(x, y, z, M[e->stoff], 8, .13f); break;
	case KOE_E_BROCKEN: dunst(x, y, z, .6f, 1, .04f); break;
	case KOE_E_SCHUTT: stuecke_schutt(); break;
	}
}
static void schein_setzen(float x, float y, float z, float r)
{
	/* nur der Kasten um die Kugel, der Rand des Gitters (-1 und N) gehoert dazu */
	#define AB(v) ((v) - r < 0 ? -1 : (int)((v) - r))
	#define ZU(v, n) ((v) + r >= (n) ? (n) : (int)((v) + r))
	for (int cy = AB(y); cy <= ZU(y, NY); cy++) for (int cz = AB(z); cz <= ZU(z, NZ); cz++) for (int cx = AB(x); cx <= ZU(x, NX); cx++) { float dx = cx + .5f - x, dy = cy + .5f - y, dz = cz + .5f - z, d = dx * dx + dy * dy + dz * dz; if (d < r * r) (d < r * r * .3f ? schein2 : schein1)[cy + 1][cz + 1] |= 1u << (cx + 1); }
}
void knall_nachholen(void)      /* ein Bild nach dem Knall, je Bild einer: der Tick mit der Sprengung ist schon schwer genug */
{
	static bool frisch; if (!nknall) { frisch = true; return; } if (frisch) { frisch = false; return; }
	float x = knalle[0].o[0], y = knalle[0].o[1], z = knalle[0].o[2]; for (int i = 1; i < nknall; i++) knalle[i - 1] = knalle[i]; nknall--; schein_setzen(x, y, z, 5.2f); licht_noetig = true;
	/* nur der Kasten um die Kugel (Radius hoechstens 3,5): das ganze Gitter dauerte je Ladung 11 ms [G] */
	#define VON(v, r) ((v) - (r) < 0 ? 0 : (int)((v) - (r)))
	#define BIS(v, r, n) ((v) + (r) >= (n) - 1 ? (n) - 1 : (int)((v) + (r)))
	for (int cy = VON(y, 4.4f); cy <= BIS(y, 4.4f, NY); cy++) for (int cz = VON(z, 3.5f); cz <= BIS(z, 3.5f, NZ); cz++) for (int cx = VON(x, 3.5f); cx <= BIS(x, 3.5f, NX); cx++) { float dx = cx + .5f - x, dy = (cy + .5f - y) * .8f, dz = cz + .5f - z; if (dx * dx + dy * dy + dz * dz < 9 + (int)(zufall() & 7) - 4) russ[cy + 1][cz + 1] |= 2u << cx; }
	boden_russ(x, z, 4.2f);
}
void m_knall(u16 c, u8 seite)
{
	static const int8_t R[6][3] = {{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0}}; float x = ZX(c) + .5f, y = ZY(c) + .5f, z = ZZ(c) + .5f;
	zf_knall(x + R[seite][0] * .8f, y, z + R[seite][2] * .8f); klang_knall(c); walze(x, .4f, z, 1.2f, 1.2f, 20, .42f); staub(x, y, z, 2.2f, 8, .12f); funken(x, y + .3f, z, 26, .38f); feuerball(x + R[seite][0] * .7f, y + .5f, z + R[seite][2] * .7f); { extern volatile unsigned vi_nr; static unsigned letzter; if (vi_nr - letzter > 24) { blitz = blitze_an ? 150 : 0; letzter = vi_nr; } }      /* gestaffelte Ladungen: hoechstens zwei Blitze je Sekunde */
	beben = 1; stillstand = 2;
	brand_legen(x, y > 1 ? 1 : y, z, 150); if (nknall < 4) knalle[nknall++] = (typeof(knalle[0])){{x, y, z}};
	int f = 0; for (int i = 1; i < 4; i++) if (!front[i].an || front[i].r > front[f].r) f = i; front[f] = (front_t){{x, y, z}, 0, true};
}
void m_kugel(const s32 o[3], u8 s)
{
	static const uint8_t M[ST_STOFFE] = {M_BETON, M_ZIEGEL, M_HOLZ, M_BETON, M_GLAS, M_BETON}; float x = o[0] / 65536.f, y = o[1] / 65536.f, z = o[2] / 65536.f, q[3] = {x, y, z}; klang_hammer(s, 1, q);
	dunst(x, y, z, 1.2f, 4, .1f); splitter_von(x, y, z, M[s], 10, .24f); beben += s ? .35f : .1f; if (beben > 1) beben = 1;
}

/* ---- Das Haus arbeitet, bevor es faellt. Nichts davon wirkt auf den Kern zurueck ---- */
static void scheibe(u16 c, float vx, float vz)
{
	if (ab_bau.sicht[c] != M_GLAS || koe_wem(c) != 1) return;
	ab_bau.sicht[c] = M_SCHERBE; float o[3] = {ZX(c) + .5f + vx, ZY(c) + .5f, ZZ(c) + .5f + vz}; scheibe_kaputt(ZX(c), ZY(c), ZZ(c)); splitter_von(o[0], o[1], o[2], M_GLAS, 7, .13f);
	static uint32_t zuletzt; if (ab.tick - zuletzt > 2 || ab.tick < zuletzt) { zuletzt = ab.tick; klang(TON_BRUCH_GLAS, 110, o); }
}
/* Zwischen zwei Rissen rechnet die Statik manchmal sekundenlang, ohne etwas zu melden. Dann knarrt, rieselt und ruckt es trotzdem, und zwar dort,
 * wo die Last am hoechsten ist, und um so oefter und lauter, je naeher sie an 100 % (128) liegt. Steht das Haus wieder sicher, wird es selten */
static void stille_fuellen(void)
{
	if (ab.gefallen > 1 || !ab.kosten || heiss < 0 || heiss_last < 96) { still = 0; return; } still++;      /* unter drei Vierteln der Last ist wirklich Ruhe */
	 if (!ab_ruht() && still > still_max) still_max = still;
	int stufe = heiss_last >= 122 ? 2 : heiss_last >= 110 ? 1 : 0; static const int16_t PAUSE[3] = {56, 40, 24}; static int naechste; if (still < naechste || !st_zelle(heiss)) return;
	still = 0; naechste = PAUSE[stufe] * (ab_ruht() ? 4 : 1) + zufall() % 12; int x = ZX(heiss), y = ZY(heiss), z = ZZ(heiss); float o[3] = {x + .5f, y + .5f, z + .5f}; klang_arbeitet(st_zelle(heiss), stufe, o); stoesse += 1 + stufe;
	/* Haarrisse, die der Kern dort schon kennt, werden jetzt sichtbar (sonst zeichnet das Bild erst ab Stufe 2) */
	for (int d = 0; d < 27; d++) { int a = x + d % 3 - 1, b = y + d / 3 % 3 - 1, c = z + d / 9 - 1; if ((unsigned)a >= NX || (unsigned)b >= NY || (unsigned)c >= NZ) continue; int k = ST_IDX(a, b, c), i = I(a, b, c); if (st_zelle(k) && block[i] && !riss[i] && st_riss(k)) { riss[i] = 1; licht_riss(a, b, c); } }
	static const int8_t N[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}}; for (int r = 0; r < 4; r++) { if (block[I(x + N[r][0], y, z + N[r][1])]) continue; float px = o[0] + N[r][0] * .58f, pz = o[2] + N[r][1] * .58f; rieseln(px, y + .2f, pz, 3 + stufe * 2); if (stufe) splitter_von(px, y + .3f, pz, block[I(x, y, z)], stufe, .03f); if (stufe && staub_flaeche < 12000) staubstoss(px, y + .4f, pz, N[r][0] * .02f, -.02f, N[r][1] * .02f, .45f, 60 + stufe * 20); }
}
void haus_arbeitet(void)
{
	stille_fuellen();
	/* Druckwelle: laeuft je Tick einen Block weiter, die Scheiben springen an ihrem Rand */
	for (int f = 0; f < 4; f++) if (front[f].an) {
		float a = front[f].r, b = a + 1.15f; front[f].r = b; if (b > 11) { front[f].an = false; continue; } if (b > 8) continue;
		for (int i = 0; i < ab_bau.nh; i++) { int c = ab_bau.hz[i]; if (ab_bau.sicht[c] != M_GLAS) continue; float dx = ZX(c) + .5f - front[f].ort[0], dy = ZY(c) + .5f - front[f].ort[1], dz = ZZ(c) + .5f - front[f].ort[2], d = dx * dx + dy * dy + dz * dz; if (d < b * b && d >= a * a) scheibe(c, 0, 0); }
	}
	/* Stichprobe: wo die Last nahe am Bruch ist, rieselt es, und Scheiben neben gerissenen Steinen springen */
	if (ab.tick < 30) return;
	/* Danach: Stille, nur noch Nachrieseln, das in fuenf Sekunden seltener wird */
	if (ab.gefallen == 2 && ab.ruhig > 3 && ab.ruhig < 170 && zufall() % (5 + ab.ruhig / 5) == 0) for (int v = 0; v < 6; v++) {
		const KoeKoerper *q = koe_koerper(zufall() % KOE_KOERPER); if ((q->zustand != KOE_WACHT && q->zustand != KOE_RUHT) || q->n < 6) continue;
		float r = q->radius * (.5f / 256), o[3] = {q->pos[0] / 65536.f + zf(-r, r), q->pos[1] / 65536.f + r * .7f, q->pos[2] / 65536.f + zf(-r, r)}; if (o[1] < .5f) continue;
		rieseln(o[0], o[1], o[2], 6); splitter_von(o[0], o[1], o[2], M_ZIEGEL, 2, .03f); staubstoss(o[0], o[1] * .6f, o[2], 0, -.02f, 0, .5f, 70); if (!(zufall() & 1)) klang(TON_RIESELN, 78 - ab.ruhig / 4, o); break;
	}
	for (int k = 0; k < 14; k++) {
		u16 c = ab_bau.hz[zufall() % ab_bau.nh]; if (!st_zelle(c) || koe_wem(c) != 1) continue; int x = ZX(c), y = ZY(c), z = ZZ(c);
		if (ab_bau.sicht[c] == M_GLAS) { if ((y && riss[I(x, y - 1, z)] > 1) || riss[I(x, y + 1, z)] > 1) scheibe(c, 0, 0); continue; }
		if (st_last(c) < 112 || !y) continue;
		static const int8_t N[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}}; int r = zufall() & 3; float px = x + .5f + N[r][0] * .58f, pz = z + .5f + N[r][1] * .58f; if (block[I(x + N[r][0], y, z + N[r][1])]) continue;
		rieseln(px, y + .1f, pz, 3); if (riss[I(x, y, z)] > 1 && staub_flaeche < 12000 && (zufall() & 3) == 0) staubstoss(px, y + .4f, pz, N[r][0] * .02f, -.02f, N[r][1] * .02f, .45f, 80);
	}
}
/* Neigung: zum Schwerpunkt hin, weg von dem, was noch steif ist. Massgebend ist die weichste Lage der unteren Haelfte.
 * Jede reissende Fuge gibt einen Stoss, die Schwingung klingt ab */
void haus_schwingen(void)
{
	if (!(ab.tick & 7)) {
		static struct { float s, x, z; } l[NY]; memset(l, 0, sizeof l); float m = 0, mx = 0, mz = 0; int rot = 0, hoch = 0, spitze = 0, wahl = 0; for (int i = 0; i < ab_bau.nh; i++) { int q = st_last(ab_bau.hz[i]); if (q > spitze && koe_wem(ab_bau.hz[i]) == 1) spitze = q; }
		heiss = -1; heiss_last = spitze; for (int i = 0; i < ab_bau.nh; i++) { int c = ab_bau.hz[i]; if (koe_wem(c) == 1 && st_last(c) + 6 >= spitze && zufall() % ++wahl == 0) heiss = c; }
		for (int i = 0; i < ab_bau.nh; i++) { int c = ab_bau.hz[i]; if (koe_wem(c) != 1) continue; int x = ZX(c), y = ZY(c), z = ZZ(c), q = st_last(c); float s = q < 90 ? 1 : q < 116 ? .45f : .1f; rot += q >= 116; l[y].s += s; l[y].x += s * x; l[y].z += s * z; m++; mx += x; mz += z; if (y > hoch) hoch = y; }
		int w = 0; for (int y = 1; y <= hoch / 2; y++) if (l[y].s < l[w].s) w = y;
		nx_ziel = nz_ziel = setz_ziel = 0;
		if (m > 30 && l[w].s > 0 && rot > 2) { float n = rot > 60 ? 1 : rot / 60.f; nx_ziel = (mx / m - l[w].x / l[w].s) * .010f * n; nz_ziel = (mz / m - l[w].z / l[w].s) * .010f * n; if (nx_ziel > .022f) nx_ziel = .022f; if (nx_ziel < -.022f) nx_ziel = -.022f; if (nz_ziel > .022f) nz_ziel = .022f; if (nz_ziel < -.022f) nz_ziel = -.022f; setz_ziel = .010f * n; }
	}
	float st = stoesse > 6 ? 6 : stoesse; if (stoesse > 1) ruck = 2; stoesse = 0; if (st > 0) { nx_v += zf(-1, 1) * .0011f * st; nz_v += zf(-1, 1) * .0011f * st; }
	atmen = heiss_last > 100 && ab.gefallen < 2 && ab.kosten && !ab_ruht() ? atmen + .055f : 0; float at = fm_sinf(atmen) * (heiss_last > 128 ? 28 : heiss_last - 100) * .00012f;      /* unter hoher Last schwankt es langsam */
	nx_v += at * .09f; nz_v += at * .05f; nx_v += (nx_ziel - neig_x) * .09f; nz_v += (nz_ziel - neig_z) * .09f; nx_v *= .86f; nz_v *= .86f; neig_x += nx_v; neig_z += nz_v; setzung += (setz_ziel - setzung) * .06f;
	if (ab.tick < 3) neig_x = neig_z = nx_v = nz_v = setzung = nx_ziel = nz_ziel = setz_ziel = 0;
}
