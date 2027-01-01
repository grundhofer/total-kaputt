#!/usr/bin/env node
// Empfindlichkeit: derselbe Schaden um 1 bis 13 Ticks verschoben oder mit einem zusaetzlich fehlenden Stein im Obergeschoss.
//   node kern/test/empfindlich.mjs <kernordner> [--extra=-DX]      Ende 0 = Streuung ueberall hoechstens 10 % des Hauses
import { baue, haeuser, hausdaten, lies, parallel, sh, szenenFuer } from './bau.mjs';
const arg = process.argv.slice(2), ordner = arg.find(a => !a.startsWith('--')), extra = arg.filter(a => a.startsWith('--extra=')).map(a => a.slice(8)); await haeuser(); const hs = hausdaten(), L = szenenFuer('PS1');
const FALL = ['mitte', 'zwei_waende', 'ordnung_a', 'ordnung_b', 'ordnung_zugleich', 'l_fluegel', 'halbe_wand', 'schief_nah', 'seite_links', 'ecke_weg', 'ecke_gross'], SCHUB = [0, 1, 3, 7, 13], STEIN = [[14, 8, 10], [1, 8, 1], [8, 7, 3], [13, 6, 1]];
const liste = FALL.flatMap(g => { const s = L.find(q => q.id === g); return [...SCHUB.map(d => ({ ...s, id: g, a: s.a.map((q, i) => [q[0] + d * (i + 1), ...q.slice(1)]) })), ...STEIN.map(([x, y, z]) => ({ ...s, id: g, a: [[5, 'ENTFERNE', [x, x, y, y, z, z], 0, 0], ...s.a] }))]; });
const b = await baue(ordner, { szenen: liste, extra, zusatz: '_empf' }); if (!b.nativ) throw new Error(b.nativ_fehler);
const g = await parallel(liste, 10, async (s, i) => lies((await sh(b.nativ, [String(i), '5000'], { timeout: 600000 })).aus).ende.stuecke); let schlecht = 0;
console.log('Szene              verschoben um 0, 1, 3, 7, 13 Ticks | ein Stein weniger | Streuung in % des Hauses');
for (const [k, f] of FALL.entries()) { const w = g.slice(k * 9, k * 9 + 9), sp = 100 * (Math.max(...w) - Math.min(...w)) / hs[L.find(q => q.id === f).haus].bloecke; if (sp > 10) schlecht++; console.log(f.padEnd(18), w.slice(0, 5).map(v => String(v).padStart(4)).join(''), ' |', w.slice(5).map(v => String(v).padStart(4)).join(''), ' |', sp.toFixed(0).padStart(3), sp > 10 ? 'zu viel' : ''); }
console.log(`${FALL.length - schlecht} von ${FALL.length} hoechstens 10 %`); process.exit(schlecht ? 1 : 0);
