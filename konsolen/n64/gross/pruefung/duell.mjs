// Skripte fuer "Zu zweit". Zwei Schritte wie bei skripte.mjs:
//   node duell.mjs pilot HAUS WEG zwei|ein          der Pilot in der ROM spielt beide Spieler bis zum Partiesieg, seine Tasten stehen im Protokoll
//   node duell.mjs tasten HAUS WEG zwei|ein PROTOKOLL   daraus ein Skript nur mit Controllertasten, je Spieler an seinem Anschluss
import fs from 'node:fs';
const [art, haus, weg, pads, datei] = process.argv.slice(2), zwei = pads === 'zwei', aus = []; const s = (b, w) => aus.push([b, w]);
const NAMEN = ['A', 'B', 'Z', 'L', 'R', 'START', 'HOCH', 'RUNTER', 'LINKS', 'RECHTS', 'C-HOCH', 'C-RUNTER', 'C-LINKS', 'C-RECHTS'], P = {0: 0, 30: 35, 46: 50, 85: 100}, proz = v => P[Math.abs(v)] * Math.sign(v), n = [1, 2, 4].indexOf(+haus) + 1;      // Platz in liste_zweit (modus.c)
if (!n) throw Error('Haus 1, 2 oder 4');
s(1, 'setze pruef_schreiben 1'); if (zwei) s(2, 'stick2 0 0');
if (art === 'pilot') {
	const E = +(process.env.ENDE ?? 12000); s(3, `setze pruef_pilot ${weg.charCodeAt(0)}`); s(60, 'tippe START'); for (const b of [280, 292, 304]) s(b, 'tippe HOCH'); s(316, 'tippe A'); for (let i = 1; i < n; i++) s(400 + i * 12, 'tippe RECHTS'); s(520 + +(process.env.VERSATZ ?? 0), 'tippe A');      /* VERSATZ=n: andere Zeiten, falls die Wiederholung ohne Pilot knapp danebengeht */
	
	for (let b = 900; b < E; b += 600) s(b, 'bild p'); s(E - 1, 'lies pruef_zz_p1 pruef_zz_p2 pruef_zz_phase pruef_zz_zug'); s(E, 'ende');
} else {
	const T = fs.readFileSync(datei, 'utf8').split('\n'); let letzte = ['', 0, 0, 0], ende = 0, partie = null;
	for (const z of T) {
		let m = /^PAD (\d+) (\d+) (-?\d+) (-?\d+) (\d)/.exec(z);
		if (m) { const [b, h, x, y, w] = m.slice(1).map(Number), wann = b - 2, wer = zwei && w === 2 ? '2' : ''; if (wer !== letzte[0]) { if (letzte[1]) s(wann, `halte${letzte[0]} nichts`); if (letzte[2] || letzte[3]) s(wann, `stick${letzte[0]} 0 0`); letzte = [wer, 0, 0, 0]; }
			const k = NAMEN.filter((_, i) => h >> i & 1); if (h !== letzte[1]) s(wann, `halte${wer} ${k.length ? k.join('+') : 'nichts'}`); if (x !== letzte[2] || y !== letzte[3]) s(wann, `stick${wer} ${proz(x)} ${proz(y)}`); letzte = [wer, h, x, y]; }
		// Zeile des Spiels: ZZ was wer zug prozent p1 p2 vi
		m = /^ZZ (\w+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)/.exec(z); if (!m) continue; const w = m[1], [wer, zug, pr, p1, p2, vi] = m.slice(2).map(Number); ende = vi;
		if (w === 'ZUG') { s(vi - 3, `bild ${p1 + p2 + 1}-${zug + 1}-zielt`); s(vi + 60, `bild ${p1 + p2 + 1}-${zug + 1}-wirkt`); s(vi + 3, `erwarte pruef_zz_phase == 1`); }
		if (w === 'WECHSEL') { s(vi + 20, `bild ${p1 + p2 + 1}-${zug + 1}-haelt`); s(vi + 100, `bild ${p1 + p2 + 1}-${zug + 1}-ansage`); s(vi + 10, `erwarte pruef_zz_dran == ${wer}`); }
		if (w === 'ENDE') { for (const d of [30, 60, 100, 150]) s(vi + d, `bild ${p1 + p2}-faellt-${String(d).padStart(3, '0')}`); s(vi + 25, `erwarte pruef_zz_sieger == ${wer}`); s(vi + 25, `erwarte pruef_zz_p1 == ${p1}`); s(vi + 25, `erwarte pruef_zz_p2 == ${p2}`); }
		if (w === 'ERGEBNIS') { s(vi + 100, `bild ${p1 + p2}-ergebnis`); partie = Math.max(p1, p2) > 1; }
	}
	if (!partie) throw Error('keine ganze Partie im Protokoll'); s(ende + 110, 'erwarte pruef_zustand == 7'); s(ende + 110, 'lies pruef_abdruck:hex pruef_zz_p1 pruef_zz_p2 pruef_zz_prozent'); s(ende + 120, 'tippe Z'); s(ende + 180, 'erwarte pruef_zustand == 3'); s(ende + 240, 'bild zurueck'); s(ende + 250, 'ende');
}
console.log(`# Zu zweit, Haus ${haus}, ${zwei ? 'zwei Pads' : 'ein Pad'}: eine Partie bis zum Sieg. Erzeugt von duell.mjs, nicht von Hand aendern\n` + aus.sort((a, b) => a[0] - b[0]).map(z => z.join(' ')).join('\n'));
