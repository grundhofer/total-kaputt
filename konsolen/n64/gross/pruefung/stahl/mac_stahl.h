/* Zusatz zu pruefung/spiel/mac.c: Schritte und Eingriffe der Stahlwerkzeuge. Zeiten wie kern2/level/spieler.c, die Eingaben gehen aber durch den Spielkern (ab_*) */
#if LV_ANZAHL > 8
#ifdef STAHL_SCHRITTE
void m_schnitt(u8 nr) { if (laut) printf("  t%u Stab %d durch\n", ab.tick, nr); }
static int stahl_schritt(const LvSchritt *q, u16 c)      /* 1 = war einer von diesen */
{
	switch (q->art) {
	case LV_SCHNITT: warten(spaeter(20)); if (!ab_brennen(1, q->richtung)) printf("Stab %d brennt nicht\n", q->richtung); while (ab.stahl.brennt) takt(); return 1;
	case LV_BRENNER: warten(spaeter(20)); if (!ab_brennen(2, c)) printf("Block %d brennt nicht\n", c); while (ab.stahl.brennt) takt(); return 1;
	case LV_SEIL: warten(spaeter(60)); if (!ab_seil(c, q->richtung)) printf("Seil haelt nicht\n"); ab_winde(1); for (int i = 0; i < 400 && ab.stahl.seil && ab.stahl.zug < q->wert * 32; i++) takt(); ab_winde(0); return 1;
	case LV_STUETZE: warten(spaeter(45)); if (ab_stuetze(c) < 0) printf("Stuetze passt nicht\n"); return 1;
	case LV_FORT: warten(spaeter(20)); if (!ab_stuetze_weg(c)) printf("keine Stuetze da\n"); return 1;
	case LV_BIRNE: warten(spaeter(45)); if (!ab_birne_an(c, q->richtung)) printf("Birne: kein Platz\n"); while (ab.stahl.b.phase && ab.stahl.b.alter < q->wert) takt(); { int v = streu ? (int)(zu() % 5) : 0; warten(v); } if (laut) printf("  t%u los: s %.2f y %.2f v %.3f %.3f\n", ab.tick, ab.stahl.b.s / 65536., ab.stahl.b.y / 65536., ab.stahl.b.vs / 65536., ab.stahl.b.vy / 65536.); ab_birne_los(); while (ab.stahl.b.phase) { takt(); } return 1;
	}
	return 0;
}
static void stahl_tat(char a, const long *p)
{
	switch (a) { case 'B': ab_brennen(p[0], p[1]); break; case 'b': ab_brennen_aus(); break; case 'W': ab_seil(p[0], p[1]); break; case 'w': ab_winde(p[0]); break; case 'x': ab_seil_los(); break;
	case 'T': ab_stuetze(p[0]); break; case 't': ab_stuetze_weg(p[0]); break; case 'A': ab_birne_an(p[0], p[1]); break; case 'a': ab_birne_los(); break; }
}
static void stahl_loslassen(void) { ab_brennen_aus(); ab_winde(0); ab_birne_los(); }
static int stahl_stoer(u16 c)      /* zufaellige Bedienung; in den alten Leveln nur im freien Spiel */
{
	if (!stahl_hat(LV_BRENNER) && !stahl_hat(LV_SEIL) && !stahl_hat(LV_STUETZE) && !stahl_hat(LV_BIRNE)) return 0; if (zu() % 3 == 0) return 0;
	switch (zu() % 11) { case 0: case 1: ab_brennen(1, zu() % ST_STAEBE); break; case 2: ab_brennen(2, c); break; case 3: ab_brennen_aus(); break; case 4: ab_seil(c, zu() % 4); break; case 5: case 6: ab_winde(zu() & 1); break; case 7: ab_seil_los(); break;
	case 8: if (zu() & 1) ab_stuetze(c); else ab_stuetze_weg(c); break; case 9: ab_birne_an(c, zu() % 4); break; default: ab_birne_los(); }
	return 1;
}
#else
/* mac.sh stahl 12 [Level]: Loesungen A bis C gewinnen in jedem Lauf, alle anderen Wege in keinem mit drei Sternen (Schaden am Nachbarn bis 10 % kostet nach der Spielregel nur den dritten) */
static int stahl_wege(int mal, int nur)
{
	int mist = 0; for (int h = 12; h < LV_ANZAHL; h++) for (int i = 0; i < LV[h].weg_n && (!nur || nur == h + 1); i++) {
		const LvWeg *w = &LV[h].weg[i]; int gut = 0, u = 101, o = -1, nb = 0, dr = 0, rw = 0, kn = 0, wa = 0; Erg e; for (int k = 0; k < mal; k++) { zz = k * 7919 + 99; for (int j = 0; j < 4; j++) zu(); streu = k ? 30 : 0; e = spielen(h, w); u16 al; int r = stahl_rette_weg(&al); if (r > rw) rw = r; gut += e.urteil == AB_GEWONNEN && e.blieb && (w->name <= 'C' || e.sterne == 7); if (e.liegt < u) u = e.liegt; if (e.liegt > o) o = e.liegt; if (e.nb > nb) nb = e.nb; if (e.draussen > dr) dr = e.draussen; if (e.last > kn) kn = e.last; if (e.wach > wa) wa = e.wach; }
		bool soll = w->name <= 'C', ok = soll ? gut == mal : !gut; mist += !ok; printf("%s%d%c gewonnen %d/%d liegt %d-%d %% Nachbar -%d Anbau -%d ausserhalb %d %% Kosten %d/%d heil %d %% blieb %d Sterne %d wach %d\n", ok ? "  " : "! ", h + 1, w->name, gut, mal, u, o, nb, rw, dr, e.kosten, LV[h].sparsam, kn, e.blieb, e.sterne, wa);
	}
	printf("%d Wege nicht wie geplant\n", mist); return mist != 0;
}
#endif
#elif defined STAHL_SCHRITTE
#define stahl_schritt(q, c) 0
#define stahl_tat(a, p) ((void)0)
#define stahl_stoer(c) 0
#define stahl_loslassen() ((void)0)
#else
#define stahl_wege(n, l) 0
#endif
