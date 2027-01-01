// Pruefskripte fuer die 17 Level. Zwei Schritte:
//   node skripte.mjs pilot 3 A > x.skript        Menue von Hand, dann drueckt der Pilot in der ROM die Tasten. Sie stehen im Protokoll
//   node skripte.mjs tasten 3 A protokoll.txt    daraus ein Skript nur mit Controllertasten. Einziges setze: das Protokoll einschalten
import fs from 'node:fs';
const [art, nr, weg = 'A', datei] = process.argv.slice(2), n = +nr, aus = []; const s = (b, w) => aus.push([b, w]);
const NAMEN = ['A', 'B', 'Z', 'L', 'R', 'START', 'HOCH', 'RUNTER', 'LINKS', 'RECHTS', 'C-HOCH', 'C-RUNTER', 'C-LINKS', 'C-RECHTS'];
// Ende: aus dem Protokoll (Zeile ENDE, 240 Bilder danach steht das Ergebnis ruhig), sonst aus der Umgebung
const fertig = datei && /^ENDE (\d+)/m.exec(fs.readFileSync(datei, 'utf8')), ENDE = fertig ? Math.max(+fertig[1] + 240, +(process.env.MINDESTENS ?? 0)) : +(process.env.ENDE ?? 4200);
if (art === 'pilot') {
	s(1, 'setze pruef_schreiben 1'); s(2, `setze pruef_pilot ${weg.charCodeAt(0)}`); s(60, 'tippe START'); s(320, 'tippe A'); const v = n, m = Math.max(0, v - 8) * 12; for (let i = 1; i < v; i++) s(400 + i * 12, 'tippe RECHTS'); s(560 + m, 'tippe A'); s(640 + m, 'tippe A');
	for (let b = 900; b < ENDE; b += +(process.env.BILDABSTAND ?? 300)) s(b, `bild p${n}`); s(ENDE - 1, 'lies pruef_zustand pruef_liegt pruef_nachbar pruef_kosten pruef_sterne pruef_urteil pruef_tick pruef_abdruck:hex pruef_pilot_schritt pruef_pilot_irr pruef_stille pruef_band'); s(ENDE, 'ende');
} else {
	const LAT = +(process.env.LAT ?? 2); let letzte = 0, sx = 0, sy = 0, zuletzt = 0;
	for (const z of fs.readFileSync(datei, 'utf8').split('\n')) {
		const m = /^PAD (\d+) (\d+) (-?\d+) (-?\d+)/.exec(z); if (!m) continue; const [b, h, x, y] = m.slice(1).map(Number), wann = b - LAT;
		const k = NAMEN.filter((_, i) => h >> i & 1); if (h !== letzte) s(wann, `halte ${k.length ? k.join('+') : 'nichts'}`); letzte = h; if (h & 5) zuletzt = b;
		if (x !== sx || y !== sy) s(wann, `stick ${proz(x)} ${proz(y)}`); sx = x; sy = y;
	}
	// nach der letzten Zuendung oder dem letzten Schlag: Bilder vom Einsturz, am Ende muss das Ergebnis mit drei Sternen stehen
	s(1, 'setze pruef_schreiben 1'); for (const d of [-10, 100, 200, 260, 320, 400, 480, 600]) if (zuletzt + d < ENDE - 1) s(zuletzt + d, `bild l${n}${weg}_${d < 0 ? 'vorher' : d}`); s(ENDE - 1, 'erwarte pruef_haus == ' + (n - 1)); s(ENDE - 1, 'erwarte pruef_zustand == 7'); s(ENDE - 1, 'erwarte pruef_urteil == 1'); s(ENDE - 1, 'erwarte pruef_sterne == 7');
	s(ENDE - 1, 'lies pruef_zustand pruef_liegt pruef_nachbar pruef_kosten pruef_sterne pruef_urteil pruef_tick pruef_abdruck:hex pruef_speicher pruef_stille pruef_band'); s(ENDE - 1, `bild l${n}${weg}_ergebnis`); s(ENDE, 'ende'); aus.sort((a, b) => a[0] - b[0]);
}
// gemessen: 35 % im Skript = 30 roh, 50 = 46, 100 = 85
function proz(v) { const p = {0: 0, 30: 35, 46: 50, 85: 100}[Math.abs(v)]; if (p === undefined) throw Error('Stick ' + v); return p * Math.sign(v); }
console.log(aus.map(a => a.join(' ')).join('\n'));
