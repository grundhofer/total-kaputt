// level/neu_n64.txt -> level/level_neu_n64.h (Level 9 bis 12). Liest und prueft mit demselben Werkzeug, mit dem die Haeuser entworfen wurden.
// Aufruf: node werkzeuge/level_neu.mjs      danach node werkzeuge/kleider.mjs 9 10 11 12
import fs from 'node:fs'; import path from 'node:path'; import {fileURLToPath} from 'node:url';
const H = path.join(path.dirname(fileURLToPath(import.meta.url)), '../level'), {lies, pruefe} = await import(path.join(H, '../../../../erweiterung/gebaeude/level/plan.mjs'));
const ART = {H: 'LV_HAMMER', K: 'LV_KANONE', L: 'LV_LADUNG', Z: 'LV_ZUENDEN', R: 'LV_RUHE'}, zeile = a => a.join(', ').replace(/(.{100,160}?[}],) /g, '$1\n  '), kast = q => `{${q.w ? 'LV_WAND | ' : ''}${q.s}, ${q.k.join(', ')}}`;
let o = '/* Erzeugt von werkzeuge/level_neu.mjs aus level/neu_n64.txt. Nicht von Hand aendern. Eingebunden in level_n64.c, die Zeilen LV_NEU stehen dort am Ende von LV[] */\n', w = '', t = '#define LV_NEU \\\n', schlecht = 0;
for (const l of lies(fs.readFileSync(path.join(H, 'neu_n64.txt'), 'utf8')).sort((a, b) => a.nr - b.nr)) {
	for (const f of pruefe(l)) { console.error(`Level ${l.nr}: ${f}`); schlecht = 1; } const n = l.nr, T = l.T;
	o += `/* ---- Level ${n}: ${l.name} ---- */\nstatic const LvKasten haus${n}[] = {\n  ${zeile(l.haus.map(kast))}};\nstatic const LvKasten nachbar${n}[] = {\n  ${zeile(l.nbBau.map(kast))}};\nstatic const LvSand sand${n}[] = {${l.sand.map(s => `{${s.join(', ')}}`).join(', ')}};\n`;
	for (const a of l.wege) w += `static const LvSchritt w${n}${a.name}[] = {${zeile(a.s.map(s => s.p ? `{${ART[s.art]}, ${s.p.join(', ')}, ${s.r}, ${s.n}}` : `{${ART[s.art]}, 0, 0, 0, 0, 0}`))}};\n`;
	w += `static const LvWeg weg${n}[] = {${l.wege.map(a => `{'${a.name}', ${a.s.length}, w${n}${a.name}}`).join(', ')}};\n`;
	t += `  {${l.haus.length}, ${l.nbBau.length}, ${l.sand.length}, WEGE(${n}, ${l.wege.length}), haus${n}, nachbar${n}, sand${n}, WEG(${n}), 0, 0, ${T.hammer}, ${T.kanone}, ${T.ladung}, ${T.zuendungen ?? 0}, ${l.radius}, ${l.feuer}, ${T.ziel}, ${T.sparsam}, ${l.start.join(', ')}, ${l.winkel}, ${l.neigung}, ${l.abstand}, ${[l.blick[0] * 2, l.blick[1] * 2, l.blick[2] * 2].map(Math.round).join(', ')}, 0, ${l.zellen.size}, ${l.masse}, ${l.nbZellen.size}}, \\\n`;
	console.log(n, l.name, l.zellen.size, 'Bloecke', l.wege.map(a => a.name + a.kosten).join(' '));
}
fs.writeFileSync(path.join(H, 'level_neu_n64.h'), o + '#ifndef LV_OHNE_WEGE\n' + w + '#endif\n' + t + '\n'); process.exit(schlecht);
