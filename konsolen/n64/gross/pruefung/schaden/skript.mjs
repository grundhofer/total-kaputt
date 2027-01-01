// Pruefskripte des Schadensmodus, wie ../skripte.mjs in zwei Schritten:
//   node skript.mjs pilot KARTE PLAN              der Pilot in der ROM legt die Ladungen des Plans (level/schaden_karten.txt)
//   node skript.mjs tasten KARTE PLAN protokoll   daraus ein Skript nur mit Controllertasten; ANHANG=datei haengt weitere Zeilen an (Bilder ab der Zuendung mit +N).
//                                                 OHNEZ=1: die Zuendung weglassen, sie steht dann im Anhang
import fs from 'node:fs';
const [art, karte, plan, datei] = process.argv.slice(2), n = +karte, aus = [], s = (b, w) => aus.push([b, w]);
const NAMEN = ['A', 'B', 'Z', 'L', 'R', 'START', 'HOCH', 'RUNTER', 'LINKS', 'RECHTS', 'C-HOCH', 'C-RUNTER', 'C-LINKS', 'C-RECHTS'], ENDE = +(process.env.ENDE ?? 5200), AB = +(process.env.AB ?? 640), JE = +(process.env.JE ?? 150);
const LIES = 'lies pruef_zustand pruef_tick pruef_sh_geld pruef_sh_kette pruef_sh_marken pruef_sh_knalle pruef_sh_ende pruef_sh_wichtig pruef_sh_gesehen pruef_sh_sofort pruef_sh_geldbild pruef_sh_abdruck:hex pruef_speicher';
s(1, 'setze pruef_schreiben 1');
if (art === 'pilot') { s(2, `setze pruef_pilot ${plan.charCodeAt(0)}`); s(60, 'tippe START'); for (const b of [302, 314, 326, 338]) s(b, 'tippe HOCH'); s(350, 'tippe A'); if (n > 1) s(400, 'tippe RECHTS'); s(560, 'tippe A'); for (let b = AB; b < ENDE; b += JE) s(b, `bild k${n}${plan}`); s(ENDE - 1, LIES); s(ENDE, 'ende'); }
else {
	const P = {0: 0, 30: 35, 46: 50, 85: 100}, proz = v => P[Math.abs(v)] * Math.sign(v); let letzte = 0, sx = 0, sy = 0, z0 = 0;
	for (const z of fs.readFileSync(datei, 'utf8').split('\n')) {
		const m = /^PAD (\d+) (\d+) (-?\d+) (-?\d+)/.exec(z); if (!m) continue; const [b, h, x, y] = m.slice(1).map(Number), wann = b - 2, k = NAMEN.filter((_, i) => h >> i & 1); if (h & 4 && process.env.OHNEZ) { z0 = wann; break; }
		if (h !== letzte) s(wann, `halte ${k.length ? k.join('+') : 'nichts'}`); letzte = h; if (h & 4 && !z0) z0 = wann; if (x !== sx || y !== sy) s(wann, `stick ${proz(x)} ${proz(y)}`); sx = x; sy = y;
	}
	const anhang = process.env.ANHANG ? fs.readFileSync(process.env.ANHANG, 'utf8').trim().split('\n').filter(q => q && q[0] !== '#') : []; let max = 0;
	for (const q of anhang) { const m = /^(\+?)(-?\d+) (.*)$/.exec(q), b = +m[2] + (m[1] ? z0 : 0); s(b, m[3].replace('LIES', LIES)); max = Math.max(max, b); } s(max + 1, 'ende');
}
aus.sort((a, b) => a[0] - b[0]); console.log(aus.map(a => a.join(' ')).join('\n'));
