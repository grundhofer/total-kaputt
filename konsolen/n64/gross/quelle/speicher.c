#include "speicher.h"
#include <string.h>
spielstand_t stand;

static uint32_t crc(const uint8_t *p, int n) { uint32_t c = ~0u; while (n--) { c ^= *p++; for (int i = 0; i < 8; i++) c = c >> 1 ^ (0xEDB88320u & -(c & 1)); } return ~c; }
static void w16(uint8_t *p, uint32_t v) { p[0] = v >> 8; p[1] = v; }
static void w32(uint8_t *p, uint32_t v) { w16(p, v >> 16); w16(p + 2, v); }
static uint32_t l16(const uint8_t *p) { return p[0] << 8 | p[1]; }
static uint32_t l32(const uint8_t *p) { return l16(p) << 16 | l16(p + 2); }

void sp_vorgabe(spielstand_t *s) { memset(s, 0, sizeof *s); s->optionen = SO_ALLE; }
/* Aufbau: 0 "BL", 2 Fassung, 3 Laenge/8, 4 Nummer, 8 Optionen, 9 Sprache, 10 frei, 12 gelernt, 16 Plaetze zu 3 Byte (Sterne, Bestwert), 160 Siege, 164 frei, 172 CRC ueber alles davor */
void sp_packen(const spielstand_t *s, uint8_t a[SP_BYTES])
{
	memset(a, 0, SP_BYTES); a[0] = 'B'; a[1] = 'L'; a[2] = SP_FASSUNG; a[3] = SP_BYTES / 8; w32(a + 4, s->nr); a[8] = s->optionen; a[9] = s->sprache; w32(a + 12, s->gelernt);
	for (int i = 0; i < SP_PLAETZE; i++) { a[16 + i * 3] = s->sterne[i]; w16(a + 17 + i * 3, s->best[i]); }
	w16(a + 160, s->siege[0]); w16(a + 162, s->siege[1]); w32(a + 172, crc(a, 172));
}
int sp_auspacken(const uint8_t e[SP_BYTES], spielstand_t *s)
{
	int gleich = 1; for (int i = 1; i < SP_BYTES; i++) gleich &= e[i] == e[0]; if (gleich && (e[0] == 0 || e[0] == 255)) return SP_LEER;
	if (e[0] != 'B' || e[1] != 'L' || l32(e + 172) != crc(e, 172)) return SP_KAPUTT;
	if (e[2] > SP_FASSUNG) return SP_NEUER;
	if (e[2] < 1 || e[3] != SP_BYTES / 8) return SP_KAPUTT;
	sp_vorgabe(s); s->nr = l32(e + 4); s->optionen = e[8] & SO_ALLE; s->sprache = e[9] & 1; s->gelernt = l32(e + 12);
	for (int i = 0; i < SP_PLAETZE; i++) { s->sterne[i] = e[16 + i * 3] & 7; s->best[i] = l16(e + 17 + i * 3); }
	s->siege[0] = l16(e + 160); s->siege[1] = l16(e + 162); return SP_GUT;
}
int sp_waehlen(const uint8_t e[SP_ABSCHRIFTEN][SP_BYTES], spielstand_t *s, int *naechste)
{
	spielstand_t t[2]; int l[2] = {sp_auspacken(e[0], &t[0]), sp_auspacken(e[1], &t[1])}; sp_vorgabe(s); *naechste = 0;
	if (l[0] == SP_NEUER || l[1] == SP_NEUER) return SP_NEUER;
	if (l[0] == SP_GUT || l[1] == SP_GUT) { int i = l[1] == SP_GUT && (l[0] != SP_GUT || (int32_t)(t[1].nr - t[0].nr) > 0); *s = t[i]; *naechste = !i; return SP_GUT; }
	return l[0] == SP_LEER && l[1] == SP_LEER ? SP_LEER : SP_KAPUTT;
}

#ifdef __mips__
#include <libdragon.h>
static int lage, ziel; static bool offen;
int speicher_lage(void) { return lage; }
int speicher_lesen(void)
{
	static uint8_t roh[SP_ABSCHRIFTEN][SP_BYTES]; sp_vorgabe(&stand); lage = SP_KEINER; if (eeprom_present() == EEPROM_NONE) return lage;
	eeprom_read_bytes(roh, 0, sizeof roh); return lage = sp_waehlen(roh, &stand, &ziel);
}
void speicher_schreiben(void) { if (lage != SP_KEINER && lage != SP_NEUER) offen = true; }
bool speicher_schreibt(void) { return offen || (lage != SP_KEINER && eeprom_is_busy()); }
void speicher_takt(void)
{
	/* erst wenn die vorige Abschrift ganz im EEPROM steht: sonst waeren nach einem Stromausfall womoeglich beide halb */
	if (!offen || eeprom_is_busy()) return; offen = false;
	uint8_t a[SP_BYTES]; stand.nr++; sp_packen(&stand, a); eeprom_write_bytes(a, ziel * SP_BYTES, SP_BYTES); ziel ^= 1;
}
void speicher_loeschen(void)
{
	spielstand_t neu; sp_vorgabe(&neu); neu.nr = stand.nr; neu.optionen = stand.optionen; neu.sprache = stand.sprache; stand = neu;
	if (lage != SP_KEINER) { lage = SP_GUT; offen = true; }      /* ausdruecklich gewuenscht: das ueberschreibt auch einen Stand aus einer neueren Fassung */
}
#endif
