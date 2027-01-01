// Rechnet den Laufplan fuer den Piloten aus einem Loesungsweg der Hausliste: Start, zu jedem Schritt die naechste Stelle, von der aus man ihn sieht und erreicht,
// hinaus in die Deckung. Netz und Regeln: erweiterung/inhalt/level/laufen.mjs. Haus 1 bis 6 wie im Spiel, Weg wie in level/zufuss_level.c.   node zufuss_wege.mjs 2 A  zeigt ihn
import fs from 'node:fs'; import path from 'node:path'; import {fileURLToPath} from 'node:url'; import {Welt} from '../../../../erweiterung/inhalt/level/laufen.mjs';
const G = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), Q = fs.readFileSync(path.join(G, 'level/zufuss_level.c'), 'utf8').replace(/\/\*[^]*?\*\//g, '');
export const REGEL = [...Q.slice(Q.indexOf('ZF_REGEL[ZF_ANZAHL]')).matchAll(/\{(\d+), (-?\d+), (-?\d+), (-?\d+), (-?\d+), (\d+)\}/g)].map(m => m.slice(1).map(Number)), NR = REGEL.map(r => r[0] || 1);
const kaesten = (n, m = new Map()) => { const t = new RegExp(`static const LvKasten ${n}\\[\\] = \\{([^]*?)\\};`).exec(Q); if (t) for (const k of t[1].matchAll(/\{([^{}]*)\}/g)) { const [s, x0, x1, y0, y1, z0, z1] = k[1].split(',').map(q => +q.replace('LV_WAND | ', '').replace('LV_WAND', '0')), w = k[1].includes('LV_WAND');
  for (let x = x0; x <= x1; x++) for (let y = y0; y <= y1; y++) for (let z = z0; z <= z1; z++) { if (w && x > x0 && x < x1 && z > z0 && z < z1) continue; const q = `${x},${y},${z}`; if (s) m.set(q, s); else m.delete(q); } } return m; };
export function schritte(nr, w) { const t = new RegExp(`w${NR[nr - 1]}${w}\\[\\] = \\{([^]*?)\\};`).exec(Q); if (!t) throw Error(`Weg ${w} fehlt`); return [...t[1].matchAll(/L\((\d+), (\d+), (\d+), (\d+)\)|H\((\d+), (\d+), (\d+)\)|\{LV_(LADUNG|HAMMER), (\d+), (\d+), (\d+), \d+, (\d+)\}/g)].map(m => m[1] ? {art: 'L', c: [+m[1], +m[2], +m[3]], n: +m[4]} : m[5] ? {art: 'H', c: [+m[5], +m[6], +m[7]], n: 2} : {art: m[8][0], c: [+m[9], +m[10], +m[11]], n: +m[12]}); }
export function welt(nr) {
  const zellen = kaesten('haus' + NR[nr - 1]), nbZellen = kaesten('nachbar' + NR[nr - 1]), K = [0, 1, 2].map(i => { const v = [...zellen.keys()].map(q => +q.split(',')[i]); return [Math.min(...v), Math.max(...v)]; }), r = REGEL[nr - 1].map(v => v / 4), w = new Welt({zellen, nbZellen, kasten: K});
  // dieselben Saecke wie figur_start
  const [x, z] = [r[3], r[4]], mx = (K[0][0] + K[0][1] + 1) / 2, mz = (K[2][0] + K[2][1] + 1) / 2, dx = mx - x, dz = mz - z, s = dx > 0 ? 1 : -1, t = dz > 0 ? 1 : -1, D = .9, W = 1.45, L = 2.75, k = (a, b, c, d) => [Math.min(a, b), Math.max(a, b), Math.min(c, d), Math.max(c, d)];
  const S = Math.abs(dz) >= Math.abs(dx) ? [k(x - L, x + L, z + t * W, z + t * (W + D)), k(x - s * L, x - s * (L + D), z + t * (W + D), z + t * (W - 3))] : [k(x + s * W, x + s * (W + D), z - L, z + L), k(x + s * (W + D), x + s * (W - 3), z - t * L, z - t * (L + D))];
  const alt = w.voll.bind(w); w.voll = (a, b, c) => alt(a, b, c) || (b < 2.3 && S.some(q => a > q[0] - .1 && a < q[1] + .1 && c > q[2] - .1 && c < q[3] + .1)); const enge = w.stoesst.bind(w); w.stoesst = (x, z, y) => enge(x, z, y) || (!y && !w.drin(x, z)) && [[-.52, 0], [.52, 0], [0, -.52], [0, .52]].some(([a, b]) => [1.12, 1.9, 2.7, 3.5].some(h => w.voll(x + a, y + h, z + b)));      // draussen etwas Luft, sonst schrammt der Pilot durch Spalten
  return {w, start: [r[1], r[2]], deckung: [x, z], mitte: [mx, mz]};
}
const sieht = (w, k, c) => { const [x, y, z] = w.ort(k), a = [x, y + 3.2, z], d = c.map((v, i) => v + .5 - a[i]), l = Math.hypot(...d); if (l > 4.6 || l < 1.4) return 0; for (let t = .1; t < l; t += .05) { const p = a.map((v, i) => v + d[i] * t / l); if (p.every((v, i) => Math.floor(v) === c[i])) return t < 4.2 ? t : 0; if (w.voll(...p)) return 0; } return l; };
/* Wegpunkte: so weit geradeaus wie moeglich, auf Stufen und an Kanten jeder Punkt */
function glatt(w, P) {
  const frei = (a, b) => { const l = Math.hypot(b[0] - a[0], b[2] - a[2]); if (a[1] !== b[1]) return false; for (let t = 0; t <= l; t += .2) { const x = a[0] + (b[0] - a[0]) * t / l, z = a[2] + (b[2] - a[2]) * t / l; for (const [u, v] of [[-.6, 0], [.6, 0], [0, -.6], [0, .6], [-.45, -.45], [.45, -.45], [-.45, .45], [.45, .45]]) for (const h of [1.2, 2, 2.8, 3.5]) if (w.voll(x + u, a[1] + h, z + v)) return false; if (a[1] && !w.voll(x, a[1] - .5, z)) return false; } return true; };
  const gerade = (i, j) => { const [a, b] = [P[i], P[j]]; for (let k = i + 1; k < j; k++) if (Math.abs((P[k][0] - a[0]) * (b[2] - a[2]) - (P[k][2] - a[2]) * (b[0] - a[0])) > 1e-6) return false; return true; };
  const r = []; let i = 0; while (i < P.length - 1) { let j = i + 1; for (let k = P.length - 1; k > i; k--) if (gerade(i, k) || frei(P[i], P[k])) { j = k; break; } r.push(P[j]); i = j; } return r;
}
export function plan(nr, weg, o = {}) {
  const {w, start, deckung, mitte} = welt(nr), r = []; let k = w.start(...start), hammer = null, erst = true; const geh = b => { const d = w.von(k); if (!d.has(b)) throw Error(`Haus ${nr}: kein Weg nach ${w.ort(b)}`); for (const p of glatt(w, w.weg_zu(d, b))) r.push(['gehe', p[0], p[2]]); k = b; };
  if (o.vorher) r.push(...o.vorher); const S = schritte(nr, weg), beides = o.beides ?? true; let werkzeug = 'L', stufe = 1;
  for (const a of S) {
    const d = w.von(k); let best; for (const [q, [e]] of d) { const p = w.ort(q); if (Math.abs(p[0] - a.c[0] - .5) > 5 || Math.abs(p[2] - a.c[2] - .5) > 5) continue; const t = sieht(w, q, a.c), v = e + (t > 3.6 ? 2 : 0); if (t && (!best || v < best[1])) best = [q, v]; }
    if (!best) throw Error(`Haus ${nr}: ${a.art} ${a.c} nicht erreichbar`); geh(best[0]); if (erst && o.last !== false) r.push(['ziele', ...a.c], ['halte', 'R', 70]); erst = false;
    if (a.art !== werkzeug) { r.push(['halte', 'B']); werkzeug = a.art; } r.push(['ziele', ...a.c]);
    if (a.art === 'L') { while (stufe !== a.n) { r.push(['halte', 'HOCH']); stufe = stufe % 4 + 1; } r.push(['halte', 'A']); } else for (let i = 0; i < Math.ceil(a.n / 2); i++) r.push(['halte', 'A', 24], ['warte', 24]);
  }
  if (o.lunte) r.push(['halte', 'Z', 40]); if (o.nach) { geh(w.start(...o.nach)); return [...r, ...(o.bleibt ?? [])]; } geh(w.start(...deckung)); const g = Math.round(-Math.atan2(mitte[0] - deckung[0], mitte[1] - deckung[1]) * 57.29578); r.push(['schau', g, o.hoch ?? 6]); if (!o.lunte) r.push(['sicher'], ['halte', 'Z', 40]); r.push(...(o.nachher ?? [['fall']])); return r;
}
if (process.argv[1] === fileURLToPath(import.meta.url)) console.log(plan(+process.argv[2], process.argv[3] ?? 'A').map(a => a.join(' ')).join('\n'));
