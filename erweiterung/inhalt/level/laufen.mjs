// Rechnet, ob und wie schnell die Figur zu Fuss ueberall hinkommt. Regeln aus konsolen/n64/gross/quelle/figur.c und ziel.c, nachgebaut auf einem Netz von halben Bloecken:
// 3,55 hoch, halbe Breite 0,5, Stufen bis 1 Block, Auge 3,2, Reichweite 4,4, 0,113 Block je VI. Fallen darf sie hoechstens 4 Bloecke (ab 4,5 tut es weh).
// Nicht nachgebaut: Truemmer unter den Fuessen, Anlauf, Drehen. Dafuer rechnet UMWEG jede Strecke laenger [A].
import fs from 'node:fs'; import path from 'node:path'; import {HIER, BRUCH} from './plan.mjs';
export const UMWEG = 1.35, VI = .113, AUGE = 3.2, REICH = 4.4, TAT = {H: 28, K: 60, L: 40};      // TAT: VI je starkem Schlag oder Ladung samt Zielen [A]
const G = {x0: -11, x1: 34, z0: -10.5, z1: 34}, W = (G.x1 - G.x0) * 2 + 1, KOPF = [1.12, 1.9, 2.7, 3.55], R8 = [[-.49, 0], [.49, 0], [0, -.49], [0, .49], [-.34, -.34], [.34, -.34], [-.34, .34], [.34, .34]], P5 = [[0, 0], [-.3, -.3], [.3, -.3], [-.3, .3], [.3, .3]], D6 = [[-1, 0, 0], [1, 0, 0], [0, 0, -1], [0, 0, 1], [0, -1, 0], [0, 1, 0]];
export function zufuss(datei = path.join(HIER, 'zufuss.txt')) {      // @21 N64  start=x/z deckung=x/z lunte=s
  const o = {}; if (fs.existsSync(datei)) for (const z of fs.readFileSync(datei, 'utf8').split('\n')) { const m = z.match(/^@(\d+) (\w+) (.*?)(#.*)?$/); if (m) o[m[1] + m[2]] = lesen(m[3]); } return o; }
export const lesen = t => { const g = Object.fromEntries(t.trim().split(/\s+/).map(q => q.split('='))), p = s => s.split('/').map(Number); return {start: p(g.start), deckung: p(g.deckung), lunte: +g.lunte}; };
export class Welt {
  constructor(l) { this.l = l; this.m = new Map(); for (const M of [l.nbZellen, l.zellen]) for (const [k, s] of M) { const [x, y, z] = k.split(',').map(Number); this.m.set(this.i(x, y, z), s); } this.haus = new Set([...l.zellen.keys()]); this.umriss(); this.ab = new Set(); this.neu(); }
  i(x, y, z) { return (y + 2) * 10000 + (z + 40) * 100 + x + 40; }
  voll(x, y, z) { return y < 0 || this.m.has(this.i(Math.floor(x), Math.floor(y), Math.floor(z))); }
  neu() { this.cs = new Map(); this.cb = new Map(); this.ck = new Map(); }
  weg(c) { this.m.delete(this.i(...c)); this.neu(); }
  /* Grundriss: Saeulen mit Haus darueber, Eingeschlossenes gehoert dazu */
  umriss() { const [X, , Z] = this.l.kasten, s = new Set([...this.haus].map(k => { const [x, , z] = k.split(',').map(Number); return x + ',' + z; })), aus = new Set(), q = []; const rein = (x, z) => { const k = x + ',' + z; if (x < X[0] - 1 || x > X[1] + 1 || z < Z[0] - 1 || z > Z[1] + 1 || s.has(k) || aus.has(k)) return; aus.add(k); q.push([x, z]); }; rein(X[0] - 1, Z[0] - 1); while (q.length) { const [x, z] = q.pop(); rein(x + 1, z); rein(x - 1, z); rein(x, z + 1); rein(x, z - 1); }
    this.drin = (x, z, y = 0) => { if (y > 0) return true; const a = Math.floor(x), b = Math.floor(z); return a >= X[0] && a <= X[1] && b >= Z[0] && b <= Z[1] && !aus.has(a + ',' + b); }; }
  key(a, b, y) { return (y * 200 + b) * W + a; }      // a, b in halben Bloecken ab G.x0, G.z0
  ort(k) { const a = k % W, r = (k - a) / W, b = r % 200; return [G.x0 + a / 2, (r - b) / 200, G.z0 + b / 2]; }
  stoesst(x, z, y) { const k = this.key((x - G.x0) * 2, (z - G.z0) * 2, y); let r = this.cs.get(k); if (r === undefined) { r = KOPF.some(h => R8.some(([a, b]) => this.voll(x + a, y + h, z + b))); this.cs.set(k, r); } return r; }
  boden(x, z, y) { const k = this.key((x - G.x0) * 2, (z - G.z0) * 2, y); let r = this.cb.get(k); if (r === undefined) { r = 0; for (const [a, b] of P5) for (let q = y; q >= 0 && q + 1 > r; q--) if (this.voll(x + a, q + .5, z + b)) { r = q + 1; break; } this.cb.set(k, r); } return r; }
  schritte(k) { let o = this.ck.get(k); if (o) return o; o = []; const [x, y, z] = this.ort(k); const geht = (u, v) => { if (u < G.x0 || u > G.x1 || v < G.z0 || v > G.z1 || this.stoesst(u, v, y)) return -1; const g = this.boden(u, v, y); return y - g > 4 || this.stoesst(u, v, g) ? -1 : g; };
    const r = {}; for (const [a, b] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const g = r[a + ',' + b] = geht(x + a / 2, z + b / 2); if (g >= 0) o.push([this.key((x - G.x0) * 2 + a, (z - G.z0) * 2 + b, g), .5]); }
    for (const [a, b] of [[1, 1], [-1, 1], [1, -1], [-1, -1]]) { if (r[a + ',0'] !== y || r['0,' + b] !== y) continue; const g = geht(x + a / 2, z + b / 2); if (g === y) o.push([this.key((x - G.x0) * 2 + a, (z - G.z0) * 2 + b, g), .7071]); }
    this.ck.set(k, o); return o; }
  start(x, z, y = 0) { return this.key(Math.round((x - G.x0) * 2), Math.round((z - G.z0) * 2), y); }
  /* Alle Wege von k aus: Knoten -> [Strecke, Vorgaenger] */
  von(k, bis) { const d = new Map([[k, [0, -1]]]), F = [[k]], S = 14.142; for (let e = 0; e < F.length; e++) for (const k of F[e] ?? []) { const w = d.get(k)[0]; if (Math.round(w * S) < e) continue; if (k === bis) return d; for (const [n, s] of this.schritte(k)) { const q = w + s, a = d.get(n); if (!a || q < a[0] - 1e-6) { d.set(n, [q, k]); (F[Math.round(q * S)] ??= []).push(n); } } } return d; }
  weg_zu(d, k) { const r = []; for (; k !== -1; k = d.get(k)[1]) r.push(this.ort(k)); return r.reverse(); }
  /* Sieht das Auge in k die Zelle c in Reichweite? wie ziel_suchen: der erste volle Block auf dem Strahl zaehlt */
  trifft(k, c, weit = REICH) { const [x, y, z] = this.ort(k), a = [x, y + AUGE, z];
    for (let f = 0; f < 6; f++) { const n = D6[f], nb = c.map((v, i) => v + n[i]); if (this.voll(nb[0] + .5, nb[1] + .5, nb[2] + .5)) continue; const ax = f < 2 ? 0 : f < 4 ? 2 : 1; if ((a[ax] - (c[ax] + (f & 1))) * n[ax] <= .02) continue;
      for (const [u, v] of [[.5, .5], [.2, .2], [.8, .2], [.2, .8], [.8, .8]]) { const p = [...c]; p[ax] += f & 1; const [i, j] = [0, 1, 2].filter(q => q !== ax); p[i] += u; p[j] += v; const d = p.map((q, i) => q - a[i]), w = Math.hypot(...d); if (w > weit || Math.abs(Math.asin(d[1] / w)) > 1.2) continue;
        let ok = true; const N = Math.ceil(w / .07); for (let q = 1; q < N - 1 && ok; q++) { const t = q / N; if (this.voll(a[0] + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t)) ok = Math.floor(a[0] + d[0] * t) === c[0] && Math.floor(a[1] + d[1] * t) === c[1] && Math.floor(a[2] + d[2] * t) === c[2]; } if (ok) return w; } }
    return 0; }
}
/* Was ist von draussen, was nur von drinnen (oder vom Bauwerk herab) zu treffen? */
export function reichbar(l, geh) {
  const w = new Welt(l), d = w.von(w.start(...geh.start)), S = [...d.keys()].map(k => { const [x, y, z] = w.ort(k); return {k, x, y, z, in: w.drin(x, z, y)}; }), aus = new Set(), ein = new Set();
  for (const q of l.zellen.keys()) { const c = q.split(',').map(Number), n = s => { const a = s.x - c[0] - .5, b = s.y + AUGE - c[1] - .5, e = s.z - c[2] - .5; return a * a + b * b + e * e < 28; }; for (const s of S) { if (aus.has(q) && ein.has(q)) break; if ((s.in ? ein : aus).has(q) || !n(s)) continue; if (w.trifft(s.k, c)) (s.in ? ein : aus).add(q); } }
  return {aus, ein, flaeche: S.filter(s => s.in).length / 4, hoch: Math.max(...S.map(s => s.y))};
}
/* Einen Weg der Liste ablaufen: zu jedem Schritt die naechste Stelle, von der aus man ihn tun kann, zuletzt hinaus in die Deckung.
   zeit: Ticks bis zum Zuenden; plan: Schritte mit WARTE dazwischen, fuer spieler.c; heraus: Sekunden vom letzten Handgriff bis zur Deckung */
export function ablaufen(l, geh, s) {
  const w = new Welt(l), sch = new Map(), plan = [], linien = [], punkte = [], fehlt = []; let k = w.start(...geh.start), zeit = 0, tief = 0, offen = 0, d = w.von(k), heraus = 0, dk = w.start(...geh.deckung);
  for (const a of s) { if (!a.p) { if (a.art === 'Z') { const h = d.get(dk); if (!h) return {fehlt: ['Deckung']}; const r = h[0] / VI * UMWEG / 60; heraus = Math.max(heraus, r); linien.push(w.weg_zu(d, dk)); plan.push({art: 'W', n: Math.round(geh.lunte * 30)}, a); zeit += geh.lunte * 30; k = dk; d = w.von(k); } else plan.push(a); continue; }
    let best; for (const [q, [e]] of d) { if (best && e >= best[1]) continue; const o = w.ort(q); if (Math.abs(o[0] - a.p[0] - .5) > 5 || Math.abs(o[2] - a.p[2] - .5) > 5) continue; if (w.trifft(q, a.p)) best = [q, e]; }
    if (!best) { fehlt.push(a.art + ' ' + a.p.join('/')); continue; }
    linien.push(w.weg_zu(d, best[0])); const ort = w.ort(best[0]); tief = Math.max(tief, best[1]); const v = Math.round((best[1] / VI * UMWEG + TAT[a.art] * (a.art === 'H' ? Math.ceil(a.n / 2) - 1 : 0) + 12) / 2); plan.push({art: 'W', n: v}, a); zeit += v; if (best[0] !== k) { k = best[0]; d = w.von(k); } punkte.push({art: a.art, c: a.p, ort, drin: w.drin(ort[0], ort[2], ort[1])});
    const e = a.art === 'H' ? a.n * 30 : a.art === 'K' ? 180 : 0, q = a.p.join(); sch.set(q, (sch.get(q) ?? 0) + e); if (e && sch.get(q) >= BRUCH[l.zellen.get(q)]) { w.weg(a.p); d = w.von(k); } }
  return {fehlt, plan, zeit: zeit / 30, heraus, linien, punkte, drin: punkte.filter(p => p.drin).length};
}
export const deckung_frei = (l, geh) => { const [x, z] = geh.deckung, [X, , Z] = l.kasten, dx = x < X[0] ? X[0] - x : x > X[1] + 1 ? x - X[1] - 1 : 0, dz = z < Z[0] ? Z[0] - z : z > Z[1] + 1 ? z - Z[1] - 1 : 0; return Math.hypot(dx, dz); };
