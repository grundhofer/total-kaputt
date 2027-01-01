/* Bruchlast: Ton auf dem N64 ueber libdragon (Mixer, wav64, xm64). Dateien aus n64/dfs/ton muessen im ROM-Dateisystem
   unter rom:/ton liegen. Das Makefile braucht LIBDRAGON_PREVIEW = 2. */
#include <libdragon.h>
#include "../ton.h"
#include "ton_tab.h"

#define MUSIKKANAELE 6                 /* 0 bis 5 Musik */
#define KANAELE 18                     /* 6 bis 17 Geraeusche */
#ifndef TON_HZ
#define TON_HZ 22050                   /* wie die Klaenge: der Mixer muss nicht umrechnen */
#endif

static wav64_t *klang[TON_ANZAHL][2];
static struct { uint8_t nr, vorrang; uint16_t alter; } st[KANAELE];
static xm64player_t lied[MUSIK_ANZAHL];
static int mu = -1, mu_blende;
static float mu_laut;
static uint32_t wuerfel = 0x2545F491;

void ton_start(void)
{
	audio_init(TON_HZ, AUDIO_DEFAULT_LATENCY);
	mixer_init(KANAELE);
	for (int i = 1; i < TON_ANZAHL; i++)
		for (int k = 0; k < 2; k++)
			if (ton_eff[i].datei[k]) klang[i][k] = wav64_load(ton_eff[i].datei[k], NULL);
	for (int i = 0; i < MUSIK_ANZAHL; i++) {
		xm64player_open(&lied[i], ton_lied[i]);
		xm64player_set_loop(&lied[i], i == MUSIK_TITEL || i == MUSIK_PLANUNG);
	}
	/* Speicher der Kanaele: hoechste Rate mal groesste Stufe */
	for (int c = MUSIKKANAELE; c < KANAELE; c++) mixer_ch_set_limits(c, 16, TON_HZ * 1.5f, 0);
}

static void lautstaerke(int c, float v, int seite)
{
	static const uint8_t l[16] = {127, 126, 124, 121, 117, 111, 105, 98, 90, 81, 71, 61, 49, 37, 25, 13};
	static const uint8_t r[16] = {13, 25, 37, 49, 61, 71, 81, 86, 90, 98, 105, 111, 117, 121, 125, 127};
	/* Dauer 0: sonst laeuft die Lautstaerke 6 ms vom alten Wert her und verdirbt den Anschlag */
	mixer_ch_set_vol_ramp(c, v * l[seite & 15] / 127.0f, v * r[seite & 15] / 127.0f, 0);
}

void ton_spiele(uint8_t nr, uint8_t laut, uint8_t seite, int8_t stufe)
{
	static const float stufen[16] = {.62996f, .66742f, .70711f, .74915f, .79370f, .84090f, .89090f, .94387f, 1.f, 1.05946f, 1.12246f, 1.18921f, 1.25992f, 1.33484f, 1.41421f, 1.49831f};
	if (nr == 0 || nr >= TON_ANZAHL) return;
	const ton_eff_t *e = &ton_eff[nr];
	int wahl = -1, gleich = 0, alt = -1, best = INT32_MAX;
	for (int c = KANAELE - 1; c >= MUSIKKANAELE; c--) {
		if (st[c].nr == nr) { gleich++; if (alt < 0 || st[c].alter > st[alt].alter) alt = c; }
		int w = st[c].nr ? (st[c].vorrang << 16) + 65535 - st[c].alter : -1;
		if (w < best) { best = w; wahl = c; }
	}
	if (gleich >= e->grenze) wahl = alt;                    /* oft genug: das aelteste ersetzen */
	else if (best >= 0 && (best >> 16) > e->vorrang) return;
	if (stufe < -8) stufe = -8;
	if (stufe > 7) stufe = 7;
	wuerfel ^= wuerfel << 13; wuerfel ^= wuerfel >> 17; wuerfel ^= wuerfel << 5;
	st[wahl].nr = nr; st[wahl].vorrang = e->vorrang; st[wahl].alter = 0;
	lautstaerke(wahl, e->laut * (laut > 127 ? 127 : laut) / 127.0f, seite);
	wav64_play(klang[nr][klang[nr][1] ? wuerfel >> 31 : 0], wahl);
	mixer_ch_set_freq(wahl, e->rate * stufen[stufe + 8]);
}

void ton_schleife(uint8_t nr, uint8_t laut)
{
	for (int c = MUSIKKANAELE; c < KANAELE; c++)
		if (st[c].nr == nr) {
			float v = ton_eff[nr].laut * laut / 127.0f * .70866f;
			mixer_ch_set_vol_ramp(c, v, v, laut ? TON_HZ / 8 : TON_HZ);
			if (!laut) { st[c].alter = 0; st[c].vorrang = 0; st[c].nr = 255; }      /* klingt 1 s aus, dann frei */
			return;
		}
	if (laut) ton_spiele(nr, laut, 8, 0);
}

void ton_alles_aus(void)
{
	for (int c = MUSIKKANAELE; c < KANAELE; c++) if (st[c].nr) { mixer_ch_stop(c); st[c].nr = 0; }
}

void ton_musik_aus(uint8_t schritt)
{
	if (schritt) { mu_blende = schritt; return; }
	if (mu >= 0) xm64player_stop(&lied[mu]);
	mu = -1; mu_blende = 0;
}

#define MUSIKPEGEL 2.3f                 /* gleicht den XM-Pegel an SNES und PS1 an, gemessen */
void ton_musik(uint8_t stueck, uint8_t laut)
{
	ton_musik_aus(0);
	mu = stueck; mu_laut = laut;
	xm64player_set_vol(&lied[mu], mu_laut / 256.0f * MUSIKPEGEL);
	xm64player_seek(&lied[mu], 0, 0, 0);
	for (int c = 0; c < MUSIKKANAELE; c++) mixer_ch_set_vol_ramp(c, 0, 0, 0);     /* sonst knallt der erste Ton in voller Lautstaerke */
	xm64player_play(&lied[mu], 0);
}

void ton_takt(void)
{
	if (mu >= 0 && mu_blende) {
		mu_laut -= mu_blende;
		if (mu_laut <= 0) ton_musik_aus(0);
		else xm64player_set_vol(&lied[mu], mu_laut / 256.0f * MUSIKPEGEL);
	}
	for (int c = MUSIKKANAELE; c < KANAELE; c++) {
		if (!st[c].nr) continue;
		if (st[c].alter < 65535) st[c].alter++;
		if (st[c].nr == 255 && st[c].alter > 66) { mixer_ch_stop(c); st[c].nr = 0; }
		else if (st[c].alter > 1 && !mixer_ch_playing(c)) st[c].nr = 0;
	}
	mixer_try_play();
}
