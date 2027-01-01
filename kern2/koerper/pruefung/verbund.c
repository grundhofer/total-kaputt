/* Statikkern und Koerper zusammen: Haus laden, Erdgeschoss aufsprengen, Stuecke uebergeben, Aufprall zurueckmelden.
   Prueft je Tick, dass kein Block verloren geht oder doppelt da ist. verbund [Zahl der Laeufe] */
#include <stdio.h>
#include <stdlib.h>
#include "statik.h"
#include "koerper.h"
enum { BX = 12, BY = 10, BZ = 10, OX = 1, OZ = 1 };
static u8 plan[BX * BY * BZ]; static u32 zz = 1; static u32 zuf(u32 n) { zz = zz * 1664525u + 1013904223u; return (zz >> 16) % n; }
static u16 hin(u16 c) { int x = c % ST_NX, r = c / ST_NX, z = r % ST_NZ, y = r / ST_NZ; return (u16)KOE_IDX(x, y, z); }
static int her(u16 c) { int x = c % KOE_NX, r = c / KOE_NX, z = r % KOE_NZ, y = r / KOE_NZ; return x < ST_NX && z < ST_NZ && y < ST_NY ? ST_IDX(x, y, z) : -1; }
int main(int n, char **v) {
  int spaet = 0, laeufe = n > 1 ? atoi(v[1]) : 1, zerst = 0, stuecke = 0, last = 0, treffer = 0, groesstes = 0;
  for (int l = 0; l < laeufe; l++) { int neu = 0, ruhe = 0, soll = 0, weg = 0, offen = 0, k = 255, bl = 0; StStueck s; zz = (u32)l * 7919 + 1;
    for (int y = 0; y < BY; y++) for (int z = 0; z < BZ; z++) for (int x = 0; x < BX; x++) { int rand = x == 0 || z == 0 || x == BX - 1 || z == BZ - 1, st = y == 4 || y == BY - 1 ? ST_HOLZ : rand ? ST_ZIEGEL : ST_LEER; plan[x + BX * (z + BZ * y)] = (u8)st; }
    StHaus h = {BX, BY, BZ, OX, OZ, plan}; st_laden(&h); koe_start();
    for (int i = 0; i < ST_ZELLEN; i++) if (st_zelle((u16)i)) { koe_steht(hin((u16)i), st_zelle((u16)i)); soll++; }
    for (int t = 0; t < 1500; t++) { StEreignis e; StBlock b; KoeLast q; KoeEreignis ke;
      if (t >= 30 && t < 30 + 2 * 16) {                                    /* ringsum laden, die Seite x = 0 bleibt stehen */
        static const u8 P[16][2] = {{11, 1}, {11, 3}, {11, 5}, {11, 7}, {11, 9}, {9, 0}, {9, 9}, {7, 0}, {7, 9}, {5, 0}, {5, 9}, {3, 0}, {3, 9}, {11, 0}, {8, 0}, {8, 9}}; int p = (t - 30) / 2;
        if (!(t & 1) && p < 8 + l % 9) st_sprengung(ST_IDX(OX + P[p][0], 1 + (l / 9 & 1), OZ + P[p][1]), (u8)(3 + l % 3), (u16)(3000 + zuf(3000))); }
      if (!offen) st_tick(ST_BUDGET);                                    /* solange ein Stueck abgeholt wird, ruht die Statik */
      while (st_ereignis(&e)) if (e.art == ST_E_ZERSTOERT) { koe_weg(hin(e.zelle)); neu = t; weg++; zerst++; }
      for (int m = 100; m > 0;) {                                          /* hoechstens 100 Bloecke je Tick */
        if (!offen) { if ((k = koe_neu()) == 255) break; if (!st_stueck(&s)) { koe_neu_fertig(0, 0, 0); break; } offen = 1; bl = 0; stuecke++; }
        while (m > 0 && st_stueck_block(&b)) { koe_neu_block(hin(b.zelle)); m--; bl++; }
        if (m <= 0) break;
        koe_neu_fertig(s.kx, s.kz, s.kippt); offen = 0; neu = t; if (bl != s.bloecke) { printf("Lauf %d Tick %d: Stueck mit %d statt %d Bloecken\n", l, t, bl, s.bloecke); return 1; } if (bl > groesstes) groesstes = bl; }
      koe_tick(0);
      while (koe_ereignis(&ke)) ;
      while (koe_last(&q)) { int c = her(q.zelle); if (c < 0 || !st_zelle((u16)c)) continue; if (q.energie) { st_treffer((u16)c, q.richtung, q.energie); treffer++; } else { st_auflast((u16)c, q.gewicht, q.dauer); last++; } }
      for (int i = 0; i < KOE_KOERPER; i++) { int zu = koe_koerper((u8)i)->zustand; if (zu == KOE_WACHT || zu == KOE_BAUT || zu == KOE_ZERFAELLT) ruhe = t; }
      int da = 0, steht = 0, st = 0; for (int i = 0; i < KOE_ZELLEN; i++) { da += koe_wem((u16)i) != 0; steht += koe_wem((u16)i) == 1; } for (int i = 0; i < ST_ZELLEN; i++) st += st_zelle((u16)i) != 0;
      const KoeZaehler *z = koe_zaehler(); da += (int)(z->brocken + z->schutt + z->draussen + z->staub);
      if (da + weg != soll) { printf("Lauf %d Tick %d: %d Bloecke statt %d\n", l, t, da + weg, soll); return 1; }
      if (!offen && steht != st) { StEreignis f; if (!st_ruht() || st_ereignis(&f)) continue; printf("Lauf %d Tick %d: Koerper kennen %d stehende, Statik %d\n", l, t, steht, st); return 1; }
      if (laeufe == 1 && t % 60 == 0) printf("Tick %3d: steht %d, zerstoert %d, Brocken %u, Schutt %u\n", t, st, weg, z->brocken, z->schutt); }
if (ruhe - neu > spaet) spaet = ruhe - neu; if (ruhe >= 1498) { printf("Lauf %d kommt nicht zur Ruhe\n", l); return 1; } }
  printf("%d Laeufe: %d Stuecke, groesstes %d Bloecke, %d zerstoert, %d Lasten, %d Treffer, kein Block verloren, Ruhe spaetestens %d Ticks nach der letzten Uebergabe\n", laeufe, stuecke, groesstes, zerst, last, treffer, spaet); return 0;
}
