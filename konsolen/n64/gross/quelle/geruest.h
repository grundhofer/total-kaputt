/* Teil von main.c, dort einmal eingebunden (keine gewoehnliche Kopfdatei): Menue, Optionen, Levelwahl und die sp_-Funktionen fuer die Spielarten.
 * Steht in einer eigenen Datei, damit main.c klein bleibt */

/* ---- Zugriff fuer die Spielarten (modus.h) ---- */
kamera_t *sp_kamera(void) { return &kam; }
pad_t *sp_pad(void) { return &pad; }
treffer_t *sp_ziel(void) { return &ziel; }
void sp_zeiger(float *x, float *y) { *x = zx; *y = zy; }
void sp_zeiger_setzen(float x, float y) { zx = x; zy = y; }
int  sp_werkzeug(void) { return werkzeug; }
void sp_werkzeug_setzen(int nr) { werkzeug = nr; stufe = 1; }
int  sp_zustand(void) { return zustand; }
int  sp_zeit(void) { return zt; }
void sp_szene(int p, const float *auge) { if (modus->szene && zustand >= AUFTAKT) modus->szene(p, auge); }
unsigned sp_vi(void) { return vi_nr - vi_los; }
int  sp_vis(void) { return vis; }
int  sp_platz(void) { return platz; }
int  sp_last(void) { return last_max; }
bool sp_film(void) { return ab.lupe || regie.mix > .5f; }
void sp_ziel_heim(const kamera_t *k) { ziel_heim(k); }
void sp_spielen(const kamera_t *k) { spielen(k); }
void sp_schauen(const kamera_t *k) { nur_schauen = true; spielen(k); los_gelassen = false; }      /* was jetzt gedrueckt ist, darf danach nicht als Schlag zaehlen */
void sp_hud(const kamera_t *k) { hud(k); }
void sp_anwenden(const kamera_t *k, bool stark) { if (ziel.art == 1) ziel_flaeche(ziel.z[0], ziel.z[1], ziel.z[2], ziel.seite, zeiger3d.ort, zeiger3d.n); anwenden(k, stark); }
void sp_melden(int t, uint32_t f, int d) { melden(t, f, d); }
void sp_meldung_zeichnen(void) { meldung_zeichnen(); }
bool sp_meldung_da(void) { return meldung_zeit; }
void sp_ton(int nr) { ton(nr); }
void ton_piep(int stufe_) { if (klang_an) ton_spiele(TON_PIEP, 120, 8, stufe_); }
void sp_zuenden(void) { TAT("%lu Z\n", ab.tick); if (ab_zuenden()) { erster_schuss(); ton_piep(5); } }
void sp_ruhe(void) { if (geschossen) { geschossen = false; musik(MUSIK_PLANUNG); } }
void sp_nochmal(void) { nochmal(); }
void sp_pads(uint8_t bits) { pad_wer = bits; }
bool sp_pad_da(int i) { return joypad_is_connected(i ? JOYPAD_PORT_2 : JOYPAD_PORT_1); }
void sp_wahl(void) { if (modus->ende) modus->ende(); pad_wer = 1; klang_aus(); wunsch = platz; wunsch_zeit = 0; laden(platz); musik(MUSIK_TITEL); blende = 255; gehe(WAHL); }
void sp_menue(void) { if (modus->ende) modus->ende(); pad_wer = 1; klang_aus(); musik(MUSIK_TITEL); gehe(MENUE); }
bool sp_sterne(int m, uint8_t s, uint16_t p) { if ((unsigned)m >= MERK_PLAETZE) return false; bool neu = p > stand.best[m]; if (neu || (stand.sterne[m] | s) != stand.sterne[m]) { stand.sterne[m] |= s; if (neu) stand.best[m] = p; stand.gelernt = gelernt; speicher_schreiben(); } return neu; }

/* ---- Spielstand ---- */
static int stand_meldung, stand_zeit; static bool frage;      /* frage: kein gueltiger Spielstand, also erst nach der Sprache fragen */
static void stand_anwenden(int lage)
{
	sprache = stand.sprache; gelernt = stand.gelernt; uint8_t o = stand.optionen; musik_an = !!(o & SO_MUSIK); klang_an = !!(o & SO_TON); blitze_an = o & SO_BLITZE; an_wackeln = !!(o & SO_WACKELN); an_ruettler = !!(o & SO_RUETTLER); an_regie = !!(o & SO_REGIE);
	stand_meldung = lage == SP_KAPUTT ? T_SP_KAPUTT : lage == SP_NEUER ? T_SP_NEUER : 0; stand_zeit = 400; frage = lage != SP_GUT;
}
static void stand_merken(void)
{
	uint8_t o = musik_an * SO_MUSIK | klang_an * SO_TON | blitze_an * SO_BLITZE | an_wackeln * SO_WACKELN | an_ruettler * SO_RUETTLER | an_regie * SO_REGIE;
	if (o != stand.optionen || sprache != stand.sprache) { stand.optionen = o; stand.sprache = sprache; speicher_schreiben(); }
}
/* Vor dem Titel, solange es keinen gueltigen Spielstand gibt. Die Wahl wird sofort gespeichert, auch wenn sie der Vorgabe entspricht */
static void sprache_fragen(void)
{
	if (pad.neu & (SL | SR)) pad.neu |= SU;      /* zwei Zeilen: seitlich wechselt genauso */
	bool ok = waehlen(2); char s[40]; snprintf(s, sizeof s, "%s / %s", TEXT[0][T_OPT_SPRACHE], TEXT[1][T_OPT_SPRACHE]);
	tafel(74, 66, 246, 168); text(160, 78, MITTE, F_GELB, s);
	for (int i = 0; i < 2; i++) { int y = 99 + i * 26; if (i == zeile) kasten(84, y - 4, 236, y + 20, 0xF4BE28FF); text_gross(160, y, MITTE, i == zeile ? F_HELL : F_GRAU, TEXT[i][T_OPT_SPRACHE_WERT]); }
	text(160, 153, MITTE, F_HELL, "\1 OK");
	if (ok) { sprache = stand.sprache = zeile; speicher_schreiben(); frage = false; gehe(TITEL); blende = 255; }
}
static int stern_zahl(int s) { return (s & 1) + (s >> 1 & 1) + (s >> 2 & 1); }
static void alle_sterne(char b[40]) { int s = 0, n = platz_zahl(modus); for (int i = 0; i < n; i++) { int m = platz_nr(modus, i)->merk; if (m < MERK_PLAETZE) s += stern_zahl(stand.sterne[m]); } if (n == 8) snprintf(b, 40, "%s", tn(T_ERG_ALLE, s)); else snprintf(b, 40, "\11 %d / %d", s, n * 3); }

/* ---- Menue ---- */
static void menue(void)
{
	static int T[MODI + 1]; int n = modi_da(); for (int i = 0; i < n; i++) T[i] = modus_nr(i)->name; T[n] = T_MENUE_OPTIONEN; bool ok = waehlen(n + 1); int y = 88;
	tafel(74, y - 12, 246, y + n * 17 + 18); text_gross(160, 34, MITTE, F_HELL, t(T_TITEL_NAME)); liste(T, n + 1, y, 82, 238);
	if (zeile < n) { const char *s = t(modus_nr(zeile)->satz); int b = text_breite(s, false) / 2 + 9; kasten(160 - b, 206, 160 + b, 224, 0x14101CC8); text(160, 211, MITTE, F_GELB, s); }
	if (stand_meldung && stand_zeit > 0) { stand_zeit -= vis; const char *s = t(stand_meldung); int b = text_breite(s, false) / 2 + 9; kasten(160 - b, 6, 160 + b, 22, 0x14101CE0); text(160, 10, MITTE, F_ROT, s); }
	if (!ok) return;
	if (zeile == n) { gehe(OPTIONEN); return; }
	modus = modus_nr(zeile); if (modus->nr == MO_ZUZWEIT) duell_neu(); wunsch = 0; wunsch_zeit = 0; laden(0); blende = 255; gehe(WAHL); musik(MUSIK_TITEL);
}
static void optionen(void)
{
	static const int T[] = {T_OPT_SPRACHE, T_OPT_MUSIK, T_OPT_TON, T_OPT_BLITZE, T_OPT_WACKELN, T_OPT_RUETTLER, T_OPT_REGIE, T_SP_STAND, T_WORT_ZURUECK}; enum { N = 9, STAND = 7 }; static int halten, weg;
	if (zt <= vis) halten = weg = 0;
	bool ok = waehlen(N), dr = pad.neu & (SL | SR), da = speicher_lage() != SP_KEINER; if (dr && zeile < STAND) ton(TON_MENUE_WAHL);
	if (ok || dr) switch (zeile) {
	case 0: sprache ^= 1; break;
	case 1: musik_an ^= 1; if (musik_an) musik_neu(MUSIK_TITEL); else ton_musik_aus(0); break;
	case 2: klang_an ^= 1; if (!klang_an) klang_aus(); break;
	case 3: blitze_an = !blitze_an; break;
	case 4: an_wackeln ^= 1; break;
	case 5: an_ruettler ^= 1; if (an_ruettler) beben = 1; break;
	case 6: an_regie ^= 1; break;
	case STAND: break;
	default: if (ok) goto zurueck;
	}
	/* Loeschen: A anderthalb Sekunden halten, vorher loslassen aendert nichts */
	if (zeile == STAND && da && !weg && pad.halten & TA) { halten += vis; if (halten >= 90) { weg = 1; halten = 0; speicher_loeschen(); gelernt = 0; kennt_neigen = false; memset(fehl, 0, sizeof fehl); stand_meldung = 0; ton(TON_STERN); } } else halten = 0;
	if (zeile != STAND) weg = 0;
	if (pad.neu & TB) { ton(TON_MENUE_WAHL); zurueck: stand_merken(); gehe(MENUE); zeile = modi_da(); return; }
	tafel(52, 30, 268, 218); text_gross(160, 38, MITTE, F_HELL, t(T_MENUE_OPTIONEN)); int w[7] = {0, musik_an, klang_an, blitze_an, an_wackeln, an_ruettler, an_regie};
	for (int i = 0; i < N; i++) {
		int y = 64 + i * 17; bool g = i == zeile; if (g) kasten(60, y - 4, 260, y + 12, 0xF4BE28FF); uint32_t f = g ? F_HELL : F_GRAU; if (i == N - 1) { text(160, y, MITTE, f, t(T[i])); break; }
		if (i == STAND && g && halten) kasten(60, y - 4, 60 + halten * 200 / 90, y + 12, 0xE03C28FF);
		text(68, y, LINKS, f, t(T[i])); if (i == STAND) { text(252, y, RECHTS, !da ? g ? F_HELL : F_DUNKEL : weg ? F_GRUEN : g ? F_HELL : F_GRAU, t(!da ? T_SP_FEHLT : weg ? T_SP_WEG : g ? T_SP_HALTEN : T_SP_LOESCHEN)); continue; }
		text(252, y, RECHTS, i ? w[i] ? F_GRUEN : F_ROT : F_HELL, i ? t(w[i] ? T_WORT_AN : T_WORT_AUS) : t(T_OPT_SPRACHE_WERT));
	}
}

/* ---- Levelwahl: oben das Haus in 3D, darunter die Karten einer Seite ---- */
enum { KARTEN_Y = 134 };
static void wahl_blick(kamera_t *k) { k->abstand *= 1.72f; k->my -= k->abstand * .09f; }      /* das Haus gehoert zwischen Kopf und Karten */
static void pfeil(int x, int y, int r, uint32_t f) { for (int i = 0; i < 6; i++) { int a = r > 0 ? x + i : x - i - 1; kasten(a, y - 5 + i, a + 1, y + 6 - i, f); } }
static void wahl(void)
{
	if (zt <= vis) will_los = false;
	if (will_los) pad.neu = 0;      /* bestaetigt: nur noch warten, bis das Haus steht. Das Bild laeuft weiter */
	int n = platz_zahl(modus), a = wunsch; if (pad.neu & SL) wunsch = (wunsch + n - 1) % n;
	if (pad.neu & SR) wunsch = (wunsch + 1) % n;
	if (n > WAHL_SEITE && pad.neu & (SO | CL | SU | CR)) { int s = (n + WAHL_SEITE - 1) / WAHL_SEITE, q = (wunsch / WAHL_SEITE + (pad.neu & (SU | CR) ? 1 : s - 1)) % s; wunsch = q * WAHL_SEITE + wunsch % WAHL_SEITE; if (wunsch >= n) wunsch = n - 1; }
	if (a != wunsch) { ton(TON_MENUE_WAHL); wunsch_zeit = 0; } wunsch_zeit += vis;
	if (pad.neu & TB) { ton(TON_MENUE_WAHL); int z = 0; while (z < modi_da() - 1 && modus_nr(z) != modus) z++; if (modus->ende) modus->ende(); pad_wer = 1; gehe(MENUE); zeile = z; return; }
	bool los = pad.neu & (TA | TSTART); if (wunsch != platz && (wunsch_zeit > 14 || los)) { laden(wunsch); blende = 255; }
	if (los) { ton(TON_MENUE_OK); will_los = true; } if (will_los && !eingeschwungen && !alles_neu) eingeschwungen = ab_einschwingen(4);
	if (will_los && eingeschwungen) {
		will_los = false; blick_heim(); werkzeug = LV_HAMMER; for (int i = 0; i < WERKZEUGE; i++) if (WERKZEUG[i] && WERKZEUG[i]->nr != LV_KANONE && werkzeug_dabei(WERKZEUG[i])) { werkzeug = WERKZEUG[i]->nr; break; }
		stufe = 1; if (modus->nr == MO_ZUFUSS) { gehe(FUSS); zf_beginnen(&fuss, platz); return; } if (!modus->auftakt) { neu_beginnen(); return; } ab_neustart(); eingeschwungen = true; blende = 160; musik_neu(MUSIK_PLANUNG); gehe(AUFTAKT); return;
	}
	if (!will_los && !eingeschwungen && wunsch == platz && wunsch_zeit > 20) eingeschwungen = ab_einschwingen(3);
	const platz_t *p = platz_nr(modus, wunsch); const LvLevel *l = haus_level(p->haus); char s[24]; int seite = wunsch / WAHL_SEITE, seiten = (n + WAHL_SEITE - 1) / WAHL_SEITE; karten_takt(modus, seite);
	kasten(0, 0, 320, 50, 0x14101CB0); snprintf(s, sizeof s, "%d/%d", wunsch + 1, n); text(16, 13, LINKS, F_GELB, s); text(304, 13, RECHTS, F_GRAU, t(modus->nr == MO_FREI ? T_FREI_KOPF : modus->nr == MO_AUFTRAG ? T_WAHL_KOPF : modus->name));
	text_gross(160, 26, MITTE, F_HELL, t(p->name));
	/* Stempel */
	const char *q = t(T_WAHL_LEER); int br = text_breite(q, false); kasten(304 - br - 8, 54, 304, 72, 0x14101CD0); kasten(304 - br - 8, 54, 304, 56, 0xE03C28FF); kasten(304 - br - 8, 70, 304, 72, 0xE03C28FF); kasten(304 - br - 8, 54, 304 - br - 6, 72, 0xE03C28FF); kasten(302, 54, 304, 72, 0xE03C28FF); text(300, 59, RECHTS, 0xFF6448FF, q);
	/* Karten */
	kasten(0, KARTEN_Y - 4, 320, 240, 0x14101CC0); int erste = karten_ab(n, seite), da = n - erste; if (da > WAHL_SEITE) da = WAHL_SEITE; int x0 = 160 - da * 19;
	for (int i = 0; i < da; i++) {
		int x = x0 + i * 38, nr = erste + i, m = platz_nr(modus, nr)->merk; bool g = nr == wunsch; kasten(x, KARTEN_Y, x + 38, KARTEN_Y + 41, g ? 0xF4BE28FF : 0x14101CFF); kasten(x + 1, KARTEN_Y + 1, x + 37, KARTEN_Y + 29, g ? 0x8CB4D8FF : 0x3C4458FF); kasten(x + 1, KARTEN_Y + 29, x + 37, KARTEN_Y + 40, g ? 0x3A3448FF : 0x201C2CFF);
		zeichenbild(BI_KARTE, i, x + 1, KARTEN_Y + 1, g ? ~0u : 0xA8A8B4FF, 1); if (m < MERK_PLAETZE && !modus->frei) { kasten(x + 1, KARTEN_Y + 29, x + 37, KARTEN_Y + 40, g ? 0x6A6480FF : 0x4C4660FF); for (int j = 0; j < 3; j++) zeichenbild(BI_STERN, stand.sterne[m] >> j & 1 ? 0 : 1, x + 2 + j * 12, KARTEN_Y + 30, ~0u, .6f); } else { snprintf(s, sizeof s, "%d", nr + 1); text(x + 19, KARTEN_Y + 31, MITTE, g ? F_HELL : F_GRAU, s); }
	}
	if (seiten > 1) { pfeil(4, KARTEN_Y + 15, -1, 0); pfeil(8, KARTEN_Y + 15, -1, F_GELB); pfeil(312, KARTEN_Y + 15, 1, F_GELB); }
	if (modus->wahl) modus->wahl(p);
	else if (modus->frei) text(160, 194, MITTE, F_HELL, t(modus->satz));
	else { if (p->satz) text(160, p->satz2 ? 179 : 182, MITTE, F_GELB, t(p->satz)); if (p->satz2) text(160, 190, MITTE, F_GELB, t(p->satz2)); int m = p->merk < MERK_PLAETZE ? stand.best[p->merk] : 0; text(16, 203, LINKS, F_HELL, tn(T_WAHL_ZIEL, l->ziel)); text(16 + text_breite(tn(T_WAHL_ZIEL, l->ziel), false) + 12, 203, LINKS, F_HELL, tn(T_WAHL_SPARSAM, l->sparsam)); if (m) text(304, 203, RECHTS, F_GELB, tn(T_ERG_BESTWERT, m)); }
	text(16, 220, LINKS, F_HELL, "\1"); text(33, 220, LINKS, F_HELL, t(T_N64_WAEHLEN)); text(134, 220, LINKS, F_HELL, "\3"); text(151, 220, LINKS, F_HELL, t(T_WORT_ZURUECK)); text(304, 220, RECHTS, F_HELL, t(T_N64_BLAETTERN)); int x = 304 - text_breite(t(T_N64_BLAETTERN), false) - 12; pfeil(x - 3, 224, -1, F_GELB); pfeil(x + 1, 224, 1, F_GELB);
}

/* Fuer das Pruefprogramm */
volatile int pruef_frage, pruef_modus, pruef_platz, pruef_modi, pruef_sp_lage, pruef_sp_nr, pruef_sp_schreibt, pruef_sterne_alle; void duell_pruef(void);
static void pruef_werte(void) { pruef_frage = frage; pruef_modus = modus->nr; pruef_platz = platz; pruef_modi = modi_da(); pruef_sp_lage = speicher_lage(); pruef_sp_nr = stand.nr; pruef_sp_schreibt = speicher_schreibt(); int s = 0; for (int i = 0; i < MERK_PLAETZE; i++) s += stern_zahl(stand.sterne[i]); pruef_sterne_alle = s; duell_pruef(); }
