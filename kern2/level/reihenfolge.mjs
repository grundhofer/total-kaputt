// node reihenfolge.mjs [--level 14,15,17] [--mengen 40] [--ordnungen 6] [--k 4]: Zaehlt beim Schneiden die Reihenfolge?
// Zufaellige Mengen von k Staeben, jede in mehreren Reihenfolgen, dazu als Vergleich dieselbe Reihenfolge mit anderer Zeit und anderem Rechenbudget (Streuung ohne Zutun des Spielers).
import fs from 'node:fs'; import path from 'node:path'; import {lies, ENTWURF, schritte} from './plan.mjs'; import {baue, spiele, alsZahlen} from './spiele.mjs';
const o = {}; for (let i = 2; i < process.argv.length; i += 2) o[process.argv[i].slice(2)] = process.argv[i + 1];
const M = +(o.mengen ?? 40), O = +(o.ordnungen ?? 6), KK = (o.k ?? '2,3,4').split(',').map(Number); let z = 12345; const zuf = n => { z = (z * 1103515245 + 12345) % 2147483648; return Math.floor(z / 65536) % n; };
const misch = a => { a = [...a]; for (let i = a.length - 1; i > 0; i--) { const j = zuf(i + 1); [a[i], a[j]] = [a[j], a[i]]; } return a; };
const art = e => { if (e.gef < 10) return 'steht'; const x = e.wegx, y = e.wegz, w = Math.hypot(x, y); return (e.gef < 50 ? 'teils ' : 'faellt ') + (w < 2 ? 'senkrecht' : Math.abs(x) > Math.abs(y) ? (x < 0 ? 'x-' : 'x+') : y < 0 ? 'z-' : 'z+'); };
const L = lies(fs.readFileSync(ENTWURF, 'utf8')).filter(l => l.p === 'PS1' && (o.level ?? '14,15,17').split(',').includes(String(l.nr))), b = baue('PS1', {});
for (const l of L) for (const k of KK) { const R = [], n = l.stab.length; if (k > n) continue;
  const S = i => { const s = l.stab[i]; return `SCHNEIDE ${s.slice(1, 4).join('/')}-${s.slice(4, 7).join('/')}`; }, lauf = (ord, saat, budget, streu) => R.push({level: l.nr, weg: alsZahlen(l, schritte([...ord.map(S), 'RUHE'].join(', '))), budget, streu, saat, ende: 5400});
  for (let m = 0; m < M; m++) { const menge = misch([...Array(n).keys()]).slice(0, k), alle = new Map(); for (let t = 0; t < 60 && alle.size < O; t++) { const w = misch(menge); alle.set(w.join(), w); } const F = [...alle.values()]; for (let j = 0; j < O; j++) lauf(F[j % F.length], 1, 3000, 0); for (let j = 0; j < O; j++) lauf(F[0], 50 + j, [3000, 2000, 4000, 6000][j % 4], 30); }
  const E = await spiele(b.exe, 'PS1', R); let um = 0, umR = 0, st = 0, stR = 0, faellt = 0, fr = 0; const steht = e => e.gef < 10;
  for (let m = 0; m < M; m++) { const A = E.slice(m * 2 * O, m * 2 * O + O), B = E.slice(m * 2 * O + O, (m + 1) * 2 * O), v = X => new Set(X.map(steht)).size > 1, r = X => new Set(X.map(art)).size > 1; um += v(A); umR += r(A); st += v(B); stR += r(B); faellt += A.some(e => !steht(e)); const zt = A.filter(e => e.erst > 0).map(e => e.erst); if (zt.length > 1 && Math.max(...zt) - Math.min(...zt) > 45) fr++; }
  console.log(`Level ${l.nr}, ${k} von ${n} Staeben: ${M} Mengen zu je ${O} Laeufen. Etwas faellt bei ${faellt}. Reihenfolge aendert steht/faellt bei ${um} (Streuung allein ${st}), Ausgang mit Richtung bei ${umR} (Streuung ${stR}), Zeitpunkt des ersten Bruchs um mehr als 1,5 s bei ${fr}`); }
b.weg();
