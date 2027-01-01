/* DIE Tabelle: Spielarten, Levellisten, Werkzeuge. Erklaerung in modus.h. Schwache Eintraege sind 0, solange ihre Datei fehlt */
#include "modus.h"

#define L(n) {n - 1, MERK_AUFTRAG + n - 1, T_L##n##_NAME, T_L##n##_SATZ, 0, T_L##n##_TIPP}
static const platz_t HAUPT[] = {L(1), L(2), L(3), L(4), L(5), {5, MERK_AUFTRAG + 5, T_L6_NAME, T_L6_SATZ, T_N64_SATZ6, T_L6_TIPP}, L(7), L(8)};
const liste_t liste_haupt = {HAUPT, 8};
/* Zu zweit nur die drei ausgeglichenen Haeuser (erweiterung/inhalt/LIESMICH.md, Abschnitt 4: der Erste gewinnt 45 bis 55 %). Haus 3 und 7 fallen durch eine einzige Ladung, da
 * gewaenne immer der Erste; 5 faellt fast nie. Gemerkt wird hier nichts, die Zeilen sind nur die Auswahl */
static const platz_t ZWEIT[] = {L(1), L(2), L(4)};
const liste_t liste_zweit = {ZWEIT, 3};

const modus_t modus_auftrag = {.nr = MO_AUFTRAG, .name = T_N64_MO_AUFTRAG, .satz = T_N64_MS_AUFTRAG, .liste = {&liste_haupt, &liste_haeuser, &liste_stahl, &liste_extra}, .auftakt = 1};
const modus_t modus_frei    = {.nr = MO_FREI, .name = T_N64_MO_FREI, .satz = T_N64_MS_FREI, .liste = {&liste_haupt, &liste_haeuser, &liste_stahl, &liste_extra}, .frei = 1};

static const modus_t *const TAFEL[MODI] = {&modus_auftrag, &modus_zufuss, &modus_schaden, &modus_zuzweit, &modus_frei};      /* Reihenfolge im Menue */
const modus_t *modus = &modus_auftrag;

int platz_zahl(const modus_t *m) { int n = 0; for (int i = 0; i < LISTEN; i++) if (m->liste[i]) n += m->liste[i]->n; return n > WAHL_HOECHSTENS ? WAHL_HOECHSTENS : n; }
const platz_t *platz_nr(const modus_t *m, int i) { for (int j = 0; j < LISTEN; j++) if (m->liste[j]) { if (i < m->liste[j]->n) return &m->liste[j]->platz[i]; i -= m->liste[j]->n; } return &HAUPT[0]; }
int modi_da(void) { int n = 0; for (int i = 0; i < MODI; i++) n += TAFEL[i] && platz_zahl(TAFEL[i]); return n; }
const modus_t *modus_nr(int i) { for (int j = 0; j < MODI; j++) if (TAFEL[j] && platz_zahl(TAFEL[j]) && !i--) return TAFEL[j]; return &modus_auftrag; }

static const werkzeug_t HAMMER = {.nr = LV_HAMMER, .art = BI_WERKZEUG, .bild = 0, .hilfe = T_HILF_TUN}, KANONE = {.nr = LV_KANONE, .art = BI_WERKZEUG, .bild = 1, .hilfe = T_N64_SCHUSS}, LADUNG = {.nr = LV_LADUNG, .art = BI_WERKZEUG, .bild = 2, .hilfe = T_HILF_LEGEN};
const werkzeug_t *const WERKZEUG[WERKZEUGE] = {&HAMMER, &KANONE, &LADUNG, &werkzeug_brenner, &werkzeug_seil, &werkzeug_stuetze, &werkzeug_birne};
const werkzeug_t *werkzeug_mit(int nr) { for (int i = 0; i < WERKZEUGE; i++) if (WERKZEUG[i] && WERKZEUG[i]->nr == nr) return WERKZEUG[i]; return &HAMMER; }
int werkzeug_rest(const werkzeug_t *w) { return modus->rest ? modus->rest(w->nr) : w->rest ? w->rest() : ab_rest(w->nr); }
bool werkzeug_dabei(const werkzeug_t *w)
{
	if (!w) return false; if (w->dabei) return w->dabei(); const LvLevel *l = ab_bau.l;
	return ab.frei || (w->nr == LV_HAMMER ? l->hammer : w->nr == LV_KANONE ? l->kanone : l->ladung);
}
