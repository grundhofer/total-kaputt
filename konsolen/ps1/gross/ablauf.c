/* Ablauf des Spiels. Gemalt wird in bild.c.
   Ausser im Zustand Pause laeuft die Szene immer weiter: Hinter Menue und Ergebnis faellt und raucht, was gerade faellt und raucht. */
#include "welt.h"
#include "level.h"
#include "klang.h"
#include "ablauf.h"
#include "karte.h"
#include "modi.h"
#include "schaden.h"
const LvLevel *haus_level(int nr);
volatile u32 zustand, uhr, punkt_nr, level_wahl = 1, wahl_an[O_ANZAHL] = {0, 1, 1, 1, 1, 1, 1, 0}, meld_text = KEIN_TEXT, meld_rest, erg_gewonnen, erg_sterne, erg_punkte, erg_grund, sterne_[SPIEL_LV], bestwert[SPIEL_LV], fehlversuche[SPIEL_LV], eingefroren, start_halten, tipp_an, hinweis_text = KEIN_TEXT, n_neustart;
volatile s32 balken; static int ruhig, geduld, leer_t, gemeldet, geklungen, hinweis_t, geknarrt; int start_zu; static s32 basis; static u32 alt_best, alt_sterne, fehl_alt, wert_gef, wert_nach, wert_band; volatile u32 erg_offen; static int untaetig;     /* erg_offen: gewertet, obwohl noch Werkzeug da ist; der Spieler darf weitermachen */

volatile u32 modus; u32 pause_her = Z_SPIEL;
static const u8 MENUE_M[6] = {M_HAUPT, M_SCHADEN, M_ZWEI, M_INNEN, M_HAUPT, M_HAUPT};     /* bild.c: menue */
void stand_sichern(void) { Stand s = {0}; for (int i = 0; i < 2; i++) s.geld[i] = (u16)geld_best[i]; for (int i = 0; i < 3; i++) { s.innen[i] = (u16)in_best[i]; s.innen_sterne[i] = (u8)in_sterne[i]; } for (int i = 0; i < SPIEL_LV; i++) { s.best[i] = (u16)bestwert[i]; s.sterne[i] = (u8)sterne_[i]; if (i < 8) s.wahl[i] = (u8)wahl_an[i]; } s.version = 3; karte_sichern(&s); }
/* Sprachfrage: kommt nur ohne gueltigen Stand. Die Tests setzen pruef_ohne_frage beim Einsprung ins Programm auf 1 (test/lauf.py), darum .data: start.S loescht es nicht */
volatile u32 pruef_ohne_frage __attribute__((section(".data"))) = 0; static int stand_da;
int stand_laden(void) {
    Stand s; if (!karte_laden(&s) || s.version != 3) return 0; stand_da = 1; for (int i = 0; i < 2; i++) geld_best[i] = s.geld[i]; for (int i = 0; i < 3; i++) { in_best[i] = s.innen[i]; in_sterne[i] = s.innen_sterne[i] & 7u; } for (int i = 0; i < SPIEL_LV; i++) { bestwert[i] = s.best[i]; sterne_[i] = s.sterne[i] & 7; if (i < O_ZURUECK) wahl_an[i] = s.wahl[i] & 1; } sprache = wahl_an[O_SPRACHE]; musik_an = wahl_an[O_MUSIK]; ton_an = wahl_an[O_TON]; return 1;
}
void wechsel(u32 z) { zustand = z; uhr = 0; punkt_nr = 0; eingefroren = 0; start_halten = 0; }
void meldung(int t) { meld_text = (u32)t; meld_rest = 60; }
void ablauf_schuss(void) { klang_musik_aus(4); }
static void versuch(int auftakt) {           /* Haus frisch hinstellen */
    neu_laden((int)level_wahl); ruhig = geduld = leer_t = gemeldet = geklungen = hinweis_t = geknarrt = untaetig = 0; meld_rest = 0; balken = 0; tipp_an = 0; hinweis_text = KEIN_TEXT; start_halten = 0; klang_still(); klang_musik(MUSIK_PLANUNG); if (auftakt) { wechsel(Z_AUFTAKT); anfahrt(56); } else { wechsel(Z_SPIEL); n_neustart++; }
}
static void misslungen(void) { if (!frei_spiel && n_eingriffe && level_wahl && fehlversuche[level_wahl - 1] < 9) fehlversuche[level_wahl - 1]++; }
static void zum_menue(void) { wechsel(Z_MENUE); if (n_musik != MUSIK_TITEL + 1) klang_musik(MUSIK_TITEL); }
int modus_level(int n) {
    static const u8 L[3][4] = {{13, 14}, {1, 2, 4}, {15, 16, 17}}, A[3] = {2, 3, 3}; if (modus == M_HAUPT) return n || level_wahl > SPIEL_LV ? (int)(level_wahl > SPIEL_LV ? 1 : (level_wahl - 1 + (u32)(n + SPIEL_LV)) % SPIEL_LV + 1) : (int)level_wahl;
    const u8 *l = L[modus - 1]; int a = A[modus - 1], i = 0; while (i < a && l[i] != level_wahl) i++; return i == a ? l[0] : l[(i + n + a) % a];
}
void zur_wahl(void) { innen_an = innen_schnitt = 0; level_wahl = (u32)modus_level(0); sh_an = modus == M_SCHADEN ? (u8)(level_wahl - SH_LV + 1) : 0; neu_laden((int)level_wahl); basis = winkel; wechsel(Z_WAHL); if (n_musik != MUSIK_TITEL + 1) klang_musik(MUSIK_TITEL); }
void wahlton(void) { klang(TON_MENUE_WAHL, 110, 160, 0); }
void okton(void) { klang(TON_MENUE_OK, 120, 160, 0); }
static void blaettern(u32 ne, u32 n) { if (ne & P_HOCH) { punkt_nr = (punkt_nr + n - 1) % n; wahlton(); } if (ne & P_RUNTER) { punkt_nr = (punkt_nr + 1) % n; wahlton(); } }
static void schwenk(s32 mitte_, s32 weit) { winkel = mitte_ + (sinus((s32)(bild_nr * 7)) * weit >> 12); }

void ablauf_start(void) {
#ifdef PLAN                                  /* Pruefbau: gleich ins freie Spiel, ohne Titel und ohne Feuer */
    level_wahl = PLAN; frei_spiel = 1; wahl_an[O_REGIE] = 0; neu_laden(PLAN); wechsel(Z_SPIEL);
#else
    frei_spiel = 0; neu_laden(1); abstand = 1760; hoehe = 430; neig = 70; basis = winkel; if (!stand_da && !pruef_ohne_frage) wechsel(Z_FRAGE); else { wechsel(Z_TITEL); klang_musik(MUSIK_TITEL); }
#endif
}
KALT int pause_liste(u8 *l) { int n = 0; if (modus) { l[0] = T_PAUSE_WEITER; l[1] = T_PAUSE_NOCHMAL; l[2] = T_PAUSE_WAHL; return 3; } l[n++] = T_PAUSE_WEITER; l[n++] = frei_spiel ? T_FREI_NEU : T_PAUSE_NOCHMAL; if (!frei_spiel && level_wahl && fehlversuche[level_wahl - 1] >= 2) l[n++] = T_PAUSE_TIPP; l[n++] = frei_spiel ? T_FREI_ANDERES : T_PAUSE_WAHL; return n; }

static void rechnen(int grund) {             /* Sterne und Punkte aus dem jetzigen Stand; alt_: Bestwert und Sterne vor diesem Versuch */
    const LvLevel *l = haus_level((int)level_wahl); int nr = (int)level_wahl - 1; wert_gef = gefallen; wert_nach = nachbar_weg; erg_grund = (u32)grund; erg_gewonnen = !grund; erg_sterne = grund ? 0 : lv_sterne(l, (u8)gefallen, (u16)kosten, (u16)nachbar_weg); erg_punkte = grund ? 0 : lv_punkte(l, (u8)gefallen, (u16)kosten, (u16)nachbar_weg);
    if (!grund) band_pruefen(1); wert_band = band_ab; if (band_ab && erg_sterne & 4) { erg_sterne &= ~4u; erg_punkte = erg_punkte > 500 ? erg_punkte - 500 : 0; }     /* Absperrband: Schutt ausserhalb kostet denselben Stern wie ein getroffener Nachbar */
    sterne_[nr] = alt_sterne | erg_sterne; bestwert[nr] = erg_punkte > alt_best ? erg_punkte : alt_best;
}
static void werten(int grund) {              /* 0 geschafft, 1 steht noch, 2 Nachbar */
    int nr = (int)level_wahl - 1; erg_offen = grund == 1 && !spiel_leer(); if (zustand == Z_SPIEL) { alt_sterne = sterne_[nr]; alt_best = bestwert[nr]; fehl_alt = fehlversuche[nr]; } rechnen(grund); if (!grund) fehlversuche[nr] = 0; else misslungen(); regie_aus(20); klang_feuer(0); klang_musik(grund ? MUSIK_VERLOREN : MUSIK_GEWONNEN); if (!grund) stand_sichern(); wechsel(Z_ERGEBNIS); lastsicht = 0;
}
/* Faellt nach der Wertung doch noch etwas, gilt der neue Stand: Ein Stern fuer den heilen Nachbarn bleibt nicht stehen, wenn dieser noch getroffen wird */
static void nachwerten(void) {
    const LvLevel *l = haus_level((int)level_wahl); if (erg_gewonnen) band_pruefen(1); if (gefallen == wert_gef && nachbar_weg == wert_nach && band_ab == wert_band) return; wert_band = band_ab; wert_gef = gefallen; wert_nach = nachbar_weg; int grund = nachbar_weg * 10 > nachbar_n ? 2 : gefallen >= l->ziel ? 0 : 1;
    if ((u32)grund != erg_grund) { if (!grund) fehlversuche[level_wahl - 1] = fehl_alt; werten(grund); } else if (!grund) { rechnen(0); stand_sichern(); }     /* auch eine Niederlage wird zum Sieg, wenn das Haus doch noch faellt */
}
/* Was hilft gerade? Jeder Hinweis verschwindet, sobald man es einmal getan hat; die nicht noetigen auch nach 6 s */
static u32 hinweis(void) {
    static u32 vorbei, alt; if (frei_spiel || zuend >= 0) return KEIN_TEXT; if (einsturz) return ruhig > 240 ? T_MEL_NEUSTART : KEIN_TEXT; u32 h = (u32)hilfe_getan | vorbei, t = KEIN_TEXT, weg = 0; int la = werkzeug == LADUNG;
    if (la) { if (level_wahl == 6 && !(h & H_STUFE)) t = T_HILF_STUFE; else if (lad_n && (!vorrat[LADUNG] || !(h & H_ZUEND))) t = T_HILF_ZUENDEN; else if (lad_n && auf_ladung && !(h & H_NEHMEN)) t = T_HILF_NEHMEN; else if (!lad_n && !(h & H_LADUNG)) t = T_HILF_LEGEN; }
    else if (lad_n) t = T_HILF_ZUENDEN;
    else if (werkzeug == HAMMER && !(h & (H_LEICHT | H_STARK))) t = T_HILF_TUN; else if (werkzeug == HAMMER && !(h & H_STARK)) t = T_HILF_HALTEN; else if (werkzeug == KANONE && !(h & H_KANONE)) t = T_HILF_KANONE;
    if (t == KEIN_TEXT && n_eingriffe) { if (!(h & H_LAST)) { t = T_HILF_LAST; weg = H_LAST; } else if (!(h & H_DREH)) { t = T_HILF_DREHEN; weg = H_DREH; } else if (!(h & H_NEIGEN)) { t = T_HILF_NEIGEN; weg = H_NEIGEN; } else if (!(h & H_ZURUECK) && bruecke_kann_zurueck() && bruecke_ruht()) { t = T_HILF_ZURUECK; weg = H_ZURUECK; } }
    if (t == KEIN_TEXT && !(h & H_WERKZEUG) && (level_wahl > 1 || n_eingriffe)) { t = T_HILF_WERKZEUG; weg = H_WERKZEUG; }
    if (n_eingriffe && ruhig > 240 && !lad_n && (bild_nr >> 6 & 1 || t == KEIN_TEXT)) return T_MEL_NEUSTART;     /* 8 s ist nichts mehr passiert: Wer nicht weiterweiss, erfaehrt, wie es von vorn geht */
    if (t != alt) { alt = t; hinweis_t = 0; } else if (weg && ++hinweis_t > 180) vorbei |= weg; return t;
}
static void im_spiel(u32 ta, u32 ne, u32 los) {
    const LvLevel *l = haus_level((int)level_wahl);
    if (ta & P_START && !start_zu) { if (++start_halten == 15) { misslungen(); start_zu = 1; versuch(0); return; } } else if (!(ta & P_START)) { int kurz = start_halten > 0; start_halten = 0; start_zu = 0; if (kurz) { okton(); halte = 0; pause_her = Z_SPIEL; wechsel(Z_PAUSE); eingefroren = 1; klang_feuer(0); tipp_an = 0; return; } }
    if (ne & P_SELECT) { hilfe_getan |= H_ZURUECK; if (spiel_zurueck()) klang(TON_MENUE_WAHL, 120, 160, -5); else meldung(erstes_stueck ? T_MEL_KEINZURUECK : T_MEL_NICHTS); }
    static u32 vor_feuer, knarr_alt; if (!uhr) vor_feuer = knarr_alt = 0; if (knarr_alt > n_ereignisse[ST_E_KNARREN]) knarr_alt = 0; spiel_schritt(ta, ne, los); hinweis_text = hinweis();
    if (lv_feuer.n && !vor_feuer) meldung(T_MEL_BRENNT); vor_feuer = lv_feuer.n; if (nachbar_weg && !(gemeldet & 1)) { gemeldet |= 1; meldung(T_MEL_NACHBAR); } if (n_ereignisse[ST_E_KNARREN] != knarr_alt && !erstes_stueck && n_eingriffe) { knarr_alt = n_ereignisse[ST_E_KNARREN]; if (!meld_rest && ++geknarrt % 2 == 1) meldung(T_MEL_KNARRT); }     /* solange es arbeitet, immer wieder */
    { const LvLevel *q = haus_level((int)level_wahl); if (haus_lose && (!q || gefallen < q->ziel) && ohne_koerper > 20 && !(gemeldet & 8)) { gemeldet |= 8; meld_text = T_MEL_LOSE; meld_rest = 150; } if (!haus_lose) gemeldet &= ~8; }
    if (einsturz && meld_text == T_MEL_KNARRT) meld_rest = 0;
    if (band_pruefen(0) && !frei_spiel && !nachbar_weg) { meld_text = T_MEL_BAND; meld_rest = 110; }
    if (frei_spiel || !l) return;
    /* Aussichtslos: Es ist gefallen, was fallen wollte, nichts arbeitet mehr, und seit 20 s ist keine Taste gedrueckt. Dann sagt das Spiel es deutlich, auch wenn noch Werkzeug da ist */
    if (ta || !(zuendungen || erstes_stueck) || lad_n || zuend >= 0 || arbeitet_nicht < 60 || gefallen >= l->ziel || spiel_leer()) untaetig = 0; else if (++untaetig > 600) { untaetig = 0; werten(nachbar_weg * 10 > nachbar_n ? 2 : 1); return; }
    if (ruhig == 150 && zuend < 0 && !lad_n && n_eingriffe && (zuendungen || erstes_stueck) && gefallen < l->ziel && !spiel_leer()) { meld_text = T_ERG_STEHT; meld_rest = 120; }     /* 5 s Ruhe unter dem Ziel: sagen, dass es nicht gereicht hat */
    /* Ziel erreicht und 1,7 s bewegt sich nichts mehr: Im Schutt darf es ruhig noch knacken */
    if ((spiel_ruht() || (gefallen >= l->ziel && ohne_koerper > 50 && zuend < 0)) && !halte && !zuend_halten) ruhig++; else ruhig = 0;
    if (zuend >= 0 || !n_eingriffe) geduld = 0; else if (gefallen >= l->ziel) geduld += es_rutscht ? 2 : 3; else if (spiel_leer() && arbeitet_nicht > 60) geduld += 3; else if (!spiel_leer()) geduld = leer_t = 0; if (spiel_leer() && ++leer_t > 3600) geduld = 900;     /* rutscht Schutt nicht aus: nach 10 s ueber dem Ziel (15 s, solange noch grosse Stuecke rutschen) wird trotzdem gewertet, spaeter Gefallenes zaehlt nach. Unter dem Ziel zaehlt nur Zeit, in der nichts brennt, bricht oder faellt: Eine Niederlage steht erst fest, wenn nichts mehr kommt, spaetestens nach 2 min ohne Werkzeug */
    /* solange noch ein grosses Stueck faellt oder rutscht, zaehlt die Geduld nur einfach */
    if ((ruhig < 24 && geduld < 900) || !n_eingriffe) return;     /* alle Zaehler sind nach 8 Bildern frisch */
    if (nachbar_weg * 10 > nachbar_n) werten(2); else if (gefallen >= l->ziel) werten(0); else if (spiel_leer()) werten(1);
}
/* Die Sprachfrage steht hier und nicht im switch von oben_bild, damit dort kein Befehl verrutscht (platte/ps1.ld) */
void NI oben_malen(u32 *o) { if (zustand == Z_FRAGE) frage(o); else oben_bild(o); }
static KALT void sprachfrage(u32 ne) {
    schwenk(basis, 170); spiel_weiter(1); if (ne & (P_HOCH | P_RUNTER | P_LINKS | P_RECHTS)) { punkt_nr ^= 1; wahlton(); }
        if (ne & (P_KREUZ | P_START)) { u32 s = punkt_nr; if (karte_zustand == KARTE_KEINE) { laedt = 1; stand_laden(); }      /* Karte erst jetzt gesteckt: ihren Stand uebernehmen, nicht ueberschreiben */ sprache = wahl_an[O_SPRACHE] = s; okton(); stand_sichern(); wechsel(Z_TITEL); klang_musik(MUSIK_TITEL); }
}
void ablauf_schritt(u32 ta, u32 ne, u32 los) {
    uhr++; if (meld_rest) meld_rest--; balken += (s32)gefallen * 16 > balken ? ((s32)gefallen * 16 - balken + 7) / 8 : ((s32)gefallen * 16 - balken - 7) / 8; const u32 ok = P_KREUZ, zurueck = P_KREIS;
    switch (zustand) {
    case Z_FRAGE: sprachfrage(ne); break;
    case Z_TITEL: schwenk(basis, 170); lastsicht = uhr % 270 >= 150 && uhr % 270 < 225; { static u8 gleich; if (ne & (P_START | P_KREUZ) && lastsicht) { last_runde(MAXFL); gleich = 1; lastsicht = 0; }      /* alles umfaerben und knallen in einem Bild waeren 111 %: der Knall kommt ein Bild spaeter */ else if (ne & (P_START | P_KREUZ) || gleich) { gleich = 0; lastsicht = 0; ablauf_schuss(); spiel_titelknall(); wechsel(Z_KNALL); } } spiel_weiter(1); break;
    case Z_KNALL: spiel_weiter(1); if ((erstes_stueck && uhr >= 60 && bild_nr - erstes_stueck > 34) || uhr >= 130) zum_menue(); break;
    case Z_MENUE: spiel_weiter(1); blaettern(ne, 6); if (ne & (ok | P_START)) { okton(); if (punkt_nr == 5) wechsel(Z_OPTIONEN); else { frei_spiel = punkt_nr == 4; modus = MENUE_M[punkt_nr]; if (modus == M_SCHADEN) schaden_neue_karte(); zur_wahl(); } } break;
    case Z_OPTIONEN: spiel_weiter(1); blaettern(ne, O_ANZAHL); if (ne & zurueck || (ne & (ok | P_START) && punkt_nr == O_ZURUECK)) { okton(); stand_sichern(); wechsel(Z_MENUE); punkt_nr = 5; }
        else if (ne & (ok | P_LINKS | P_RECHTS) && punkt_nr < O_ZURUECK) { u32 n = punkt_nr; wahl_an[n] ^= 1; if (n == O_SPRACHE) sprache = wahl_an[n]; if (n == O_MUSIK) { musik_an = wahl_an[n]; if (musik_an) klang_musik(MUSIK_TITEL); else klang_musik_aus(0); } if (n == O_TON) { ton_an = wahl_an[n]; if (!ton_an) klang_still(); } if (n == O_RUETTLER && wahl_an[n]) wackel = 8; wahlton(); } break;
    case Z_WAHL: if (ne & (P_LINKS | P_RECHTS)) { level_wahl = (u32)modus_level(ne & P_RECHTS ? 1 : -1); wahlton(); schaden_neue_karte(); zur_wahl(); } schwenk(basis, 120); spiel_weiter(1);
        if (ne & zurueck) { okton(); u32 f = frei_spiel ? 4 : modus; sh_an = 0; zum_menue(); punkt_nr = f; } else if (ne & (ok | P_START)) { okton(); start_zu = 1; if (modus == M_SCHADEN) schaden_los(); else if (modus == M_ZWEI) duell_los(1); else if (modus == M_INNEN) innen_los(); else versuch(1); } break;
    case Z_AUFTAKT: if (ne || uhr >= 60) { regie_aus(0); start_zu = 1; wechsel(Z_SPIEL); } spiel_weiter(1); break;
    case Z_SPIEL: im_spiel(ta, ne, los); break;
    case Z_PAUSE: { u8 l[6]; int n = pause_liste(l); spiel_weiter(0); if (tipp_an && ne & (ok | zurueck)) { tipp_an = 0; okton(); break; } blaettern(ne, (u32)n); int w = l[punkt_nr];
        if (ne & (zurueck | P_START) || (ne & ok && w == T_PAUSE_WEITER)) { okton(); start_zu = 1; wechsel(pause_her); uhr = 1; } else if (ne & ok) { okton(); if (w == T_PAUSE_TIPP) tipp_an = 1; else if (modus == M_SCHADEN && w == T_PAUSE_NOCHMAL) schaden_los(); else if (modus == M_ZWEI && w == T_PAUSE_NOCHMAL) duell_los(1); else if (modus == M_INNEN && w == T_PAUSE_NOCHMAL) innen_los(); else if (w == T_PAUSE_NOCHMAL || w == T_FREI_NEU) { misslungen(); start_zu = 1; versuch(0); } else zur_wahl(); } } break;
    case Z_ERGEBNIS: spiel_weiter(1); nachwerten(); { static const u8 p[3] = {1, 2, 4}; for (u32 i = 0; i < 3; i++) if (uhr == 18 + 12 * i && erg_sterne & p[i]) klang(TON_STERN, 127, (int)(80 + 80 * i), (int)i * 3); }
        if (ne & P_START && !erg_gewonnen && fehlversuche[level_wahl - 1] >= 2) { okton(); tipp_an ^= 1; }
        if (ne & ok) { okton(); start_zu = 1; versuch(0); } else if (ne & zurueck && erg_offen && !erg_gewonnen) { okton(); fehlversuche[level_wahl - 1] = fehl_alt; tipp_an = 0; ruhig = geduld = leer_t = untaetig = 0; klang_musik(MUSIK_PLANUNG); wechsel(Z_SPIEL); uhr = 1; } else if (ne & zurueck) { okton(); if (erg_gewonnen || level_wahl < SPIEL_LV) level_wahl = level_wahl % SPIEL_LV + 1; zur_wahl(); } else if (ta & (P_L1 | P_L2 | P_R2)) wechsel(Z_ANSEHEN); break;
    case Z_SH_PLAN: case Z_SH_LAUF: case Z_SH_ENDE: schaden_schritt(ta, ne, los); break;
    case Z_ZW_SPIEL: case Z_ZW_RUNDE: duell_schritt(ta, ne); break;
    case Z_IN_GEHEN: case Z_IN_FALL: case Z_IN_ENDE: innen_schritt(ta, ne); break;
    case Z_ANSEHEN: kamera_tasten(ta); spiel_weiter(1); nachwerten(); if (ne & (ok | zurueck | P_START)) { okton(); wechsel(Z_ERGEBNIS); uhr = 60; } break;
    }
}
