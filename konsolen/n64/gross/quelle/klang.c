#include "klang.h"
#include "../../../../spiel/ton/ton_regeln.h"
#include <libdragon.h>
u8 klang_an = 1, musik_an = 1; float klang_winkel, klang_mitte[3]; static int laeuft = -1, kommt = -1; static unsigned seit; static unsigned zuletzt; static u8 wolke_alt, feuer_alt;
bool klang_fuss;
static u8 seite(float x, float z) { if (klang_fuss) { float a = x - klang_mitte[0], b = z - klang_mitte[2], l = sqrtf(a * a + b * b) + 1.5f; return (u8)(8.5f + (a * cosf(klang_winkel) + b * sinf(klang_winkel)) / l * 7); } float s = 8 + ((x - klang_mitte[0]) * cosf(klang_winkel) + (z - klang_mitte[2]) * sinf(klang_winkel)) * .5f; return s < 1 ? 1 : s > 15 ? 15 : (u8)s; }
static int nah(int laut, const float o[3]) { if (!klang_fuss || !o) return laut; float a = o[0] - klang_mitte[0], b = o[1] - klang_mitte[1], c = o[2] - klang_mitte[2], d = sqrtf(a * a + b * b + c * c), f = d < 3 ? 1 : 1 / (1 + (d - 3) * .07f); return laut * (f < .35f ? .35f : f); }
static u8 seite_zelle(u16 c) { return seite(c % ST_NX + .5f, c / ST_NX % ST_NZ + .5f); }
void klang_start(void) { ton_start(); mixer_set_vol(.52f); }      /* die lauteste gemessene Stelle (Einsturz der Bruecke, Auftrag 9) liegt damit bei -0,9 dBFS. Mit .94 schlug der Ton dort und im Stahl an */
void klang_takt(unsigned vi)
{
	unsigned n = vi - zuletzt; if (!n) n = 1; if (n > 12) n = 12; zuletzt = vi;
	/* xm64 haelt erst im naechsten Mischlauf an. Vorher darf auf diesen Kanaelen kein neues Stueck beginnen (sonst bricht libdragon ab) */
	if (kommt >= 0 && vi - seit > 12) { bool frei = true; for (int c = 0; c < 6; c++) frei &= !mixer_ch_playing(c); if (frei) { ton_musik(kommt, 200); kommt = -1; } }
	while (n--) ton_takt();
}
void klang_ereignis(const StEreignis *e) { if (klang_an) ton_ereignis(e, seite_zelle(e->zelle)); }
void klang_tick(void) { if (klang_an) ton_regeln_takt(); }
void klang_knall(u16 c) { if (klang_an) ton_sprengung(1, seite_zelle(c)); }
/* staerke ist logarithmisch: 16 mehr = doppelt so stark. ton_aufprall will 1/256 Block je Tick */
void klang_aufprall(const KoeEreignis *e) { if (klang_an) ton_aufprall(e->wert, e->staerke < 24 ? 8 : 16 + e->staerke, seite(e->ort[0] / 256.f, e->ort[2] / 256.f)); }
void klang(int nr, int laut, const float o[3]) { if (klang_an) ton_spiele(nr, nah(laut, o), o ? seite(o[0], o[2]) : 8, 0); }
void klang_hammer(u8 st, u8 stark, const float o[3])
{
	static const u8 K[ST_STOFFE] = {TON_HAMMER_BETON, TON_HAMMER_ZIEGEL, TON_HAMMER_HOLZ, TON_HAMMER_BETON, TON_BRUCH_GLAS, TON_HAMMER_BETON};
	if (klang_an) ton_spiele(K[st < ST_STOFFE ? st : 0], nah(stark ? 127 : 96, o), o ? seite(o[0], o[2]) : 8, stark ? -2 : 1);
}
void klang_arbeitet(u8 st, int stufe, const float o[3])
{
	static u8 folge; static const s8 T[5] = {-3, 0, -1, -4, 1}; if (!klang_an || st == ST_LEER || st >= ST_STOFFE) return;
	ton_spiele((st == ST_HOLZ ? TON_KNARREN_1 : st == ST_BETON ? TON_AECHZEN_1 : TON_KNISTERN_1) + stufe, nah(84 + stufe * 18, o), seite(o[0], o[2]), T[folge++ % 5]);
}
void klang_schleifen(int wolken, int braende, bool im_spiel)      /* im Spiel nie ganz still: die Staubschleife sehr leise als Wind */
{
	int w = wolken > 250 ? 110 : wolken * 110 / 250, f = braende ? 70 + braende * 7 : 0; if (w < 16) w = im_spiel ? 16 : 0; if (!klang_an) w = f = 0;
	w = (w + 7) & ~7; if (w != wolke_alt) { wolke_alt = w; ton_schleife(TON_STAUB, w); } if (f != feuer_alt) { feuer_alt = f; ton_schleife(TON_FEUER, f); }
}
void musik(int s) { if (s == laeuft) return; laeuft = s; if (s < 0) { ton_musik_aus(4); kommt = -1; } else if (musik_an) { ton_musik_aus(0); kommt = s; seit = zuletzt; } }
void musik_neu(int s) { laeuft = -2; musik(s); }
void klang_aus(void) { ton_alles_aus(); wolke_alt = feuer_alt = 0; }
