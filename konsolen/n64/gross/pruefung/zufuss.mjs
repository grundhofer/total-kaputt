// Pruefskripte fuer "Zu Fuss". Plaene stehen in zufuss_plaene.mjs.
//   node zufuss.mjs plan NAME > x.skript              Menue von Hand, dann laeuft der Pilot in der ROM den Plan ab
//   node zufuss.mjs tasten NAME protokoll.txt         daraus ein Skript nur mit Controllertasten (einziges setze: das Protokoll)
import fs from 'node:fs'; import {plaene} from './zufuss_plaene.mjs';
const [art, name, datei] = process.argv.slice(2), P = plaene[name], aus = [], s = (b, w) => aus.push([b, w]); if (!P) throw Error('Plaene: ' + Object.keys(plaene).join(' '));
const NAMEN = ['A', 'B', 'Z', 'L', 'R', 'START', 'HOCH', 'RUNTER', 'LINKS', 'RECHTS', 'C-HOCH', 'C-RUNTER', 'C-LINKS', 'C-RECHTS'], T = Object.fromEntries(NAMEN.map((n, i) => [n, 1 << i]));
const o = v => Math.round((v + 20) * 10), M = 1e7;
const zahl = ([a, ...w]) => ({gehe: () => M + o(w[0]) * 1000 + o(w[1]), renne: () => 9 * M + o(w[0]) * 1000 + o(w[1]), ziele: () => 2 * M + w[0] * 10000 + w[1] * 100 + w[2], halte: () => 4 * M + (w[1] ?? 6) * 20000 + T[w[0]], warte: () => 5 * M + w[0], schau: () => 6 * M + ((w[0] + 360) % 360) * 1000 + 90 + (w[1] ?? 0), fall: () => 7 * M, sicher: () => 8 * M, stick: () => 10 * M + w[0], ergebnis: () => 11 * M})[a]();
const lies = 'lies zf_zustand zf_haus zf_tot zf_urteil zf_neu_sterne zf_x zf_y zf_z zf_schritt zf_plan_irr zf_ladungen zf_last pruef_liegt pruef_tick pruef_kosten pruef_abdruck:hex pruef_speicher';
if (art === 'plan') {
	s(1, 'setze pruef_schreiben 1'); s(2, 'setze pruef_pilot 1'); P.plan.forEach((q, i) => s(3 + (i >> 3), `setze zf_plan+${i * 4} ${zahl(q)}`)); s(3 + (P.plan.length >> 3), `setze zf_plan+${P.plan.length * 4} 0`);
	s(60, 'tippe START'); s(330, 'tippe RUNTER'); s(370, 'tippe A'); for (let i = 1; i < P.haus; i++) s(430 + i * 10, 'tippe RECHTS'); s(560, 'tippe A');
	for (const [n, a, b] of P.messen ?? []) { s(a, `messen ${n} start`); s(b, `messen ${n} end`); }
	for (let b = P.von ?? 900; b < P.ende; b += P.abstand ?? 120) s(b, `bild ${name}_${String(b).padStart(5, '0')}`); s(P.ende - 1, lies); s(P.ende, 'ende'); aus.sort((a, b) => a[0] - b[0]);
} else {
	const LAT = +(process.env.LAT ?? 2); let hh = 0, sx = 0, sy = 0; const p = {0: 0, 30: 35, 46: 50, 80: 94, 85: 100}, proz = v => { const q = p[Math.abs(v)]; if (q === undefined) throw Error(`Stickwert ${v} unbekannt`); return q * Math.sign(v); }, zeilen = fs.readFileSync(datei, 'utf8').split('\n');
	for (const z of zeilen) { const m = /^PAD (\d+) (\d+) (-?\d+) (-?\d+)/.exec(z); if (!m) continue; const [b, h, x, y] = m.slice(1).map(Number), k = NAMEN.filter((_, i) => h >> i & 1); if (h !== hh) s(b - LAT, `halte ${k.length ? k.join('+') : 'nichts'}`); hh = h; if (x !== sx || y !== sy) s(b - LAT, `stick ${proz(x)} ${proz(y)}`); sx = x; sy = y; }
	s(1, 'setze pruef_schreiben 1'); for (const b of P.bilder ?? []) s(b, `bild ${name}_${String(b).padStart(5, '0')}`); for (const [n, a, b] of P.messen ?? []) { s(a, `messen ${n} start`); s(b, `messen ${n} end`); } for (const [v, w] of Object.entries(P.soll)) s(P.ende - 1, `erwarte ${v} == ${w}`); s(P.ende - 1, lies); s(P.ende - 1, `bild ${name}_ende`); s(P.ende, 'ende'); aus.sort((a, b) => a[0] - b[0]);
}
console.log(aus.map(a => a.join(' ')).join('\n'));
