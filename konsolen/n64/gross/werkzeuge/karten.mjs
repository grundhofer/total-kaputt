// level/schaden_karten.txt -> level/schaden_level.c und quelle/schaden_kleid_tab.h (Ort des Schilds). Aufruf: node werkzeuge/karten.mjs
import fs from 'node:fs'; import path from 'node:path'; import {fileURLToPath} from 'node:url';
const G = path.join(path.dirname(fileURLToPath(import.meta.url)), '..'), S = {L: 0, Z: 1, H: 2, B: 3, G: 4}, GEW = [0, 16, 4, 20, 2], K = []; let k;
const von = s => { const [a, b = a] = s.split('-').map(Number); return [a, b]; };
for (const roh of fs.readFileSync(path.join(G, 'level/schaden_karten.txt'), 'utf8').split('\n')) {
	const z = roh.trim(); if (!z || z[0] === '#') continue; let m;
	if (m = z.match(/^@(.+)/)) { K.push(k = {name: m[1], T: {}, bau: [], ding: [], plan: []}); continue; }
	const w = z.split(/\s+/);
	if (w[0] === 'T') { for (const q of w.slice(1)) { const [a, b] = q.split('='); k.T[a] = b; } continue; }
	if (m = z.match(/^([A-Z]): (.*)/)) { k.plan.push([m[1], [...m[2].matchAll(/L (\d+)\/(\d+)\/(\d+)(?:\/(\d))?/g)].map(q => [+q[1], +q[2], +q[3], +(q[4] ?? 1)])]); continue; }
	if (w[0] === 'D') { const st = w.slice(9).find(q => q.length === 1); k.ding.push({art: w[1], k: [...von(w[2]), ...von(w[3]), ...von(w[4])], block: +w[5], ganz: +w[6], nass: +w[7], name: w[8], stoff: st ? S[st] : 0}); continue; }
	if (m = z.match(/^(W?)([LZHBG]) /)) { k.bau.push([(m[1] ? 0x80 : 0) | S[m[2]], ...von(w[1]), ...von(w[2]), ...von(w[3])]); continue; }
	throw Error('Zeile: ' + z);
}
let o = '/* Erzeugt von werkzeuge/karten.mjs aus level/schaden_karten.txt. Nicht von Hand aendern. */\n#include "schaden.h"\n', lv = '', ka = '';
K.forEach((k, i) => {
	const z = new Map(); for (const [s, x0, x1, y0, y1, z0, z1] of k.bau) for (let y = y0; y <= y1; y++) for (let q = z0; q <= z1; q++) for (let x = x0; x <= x1; x++) if (!(s & 128) || x === x0 || x === x1 || q === z0 || q === z1) { if (x > 23 || q > 23 || y > 15) throw Error('ausserhalb'); if (s & 127) z.set(`${x},${y},${q}`, s & 127); else z.delete(`${x},${y},${q}`); }
	const masse = [...z.values()].reduce((a, s) => a + GEW[s], 0), T = k.T, b = T.blick.split(',').map(v => Math.round(v * 2)), st = T.start.split(',');
	o += `\n/* ---- ${k.name}: ${z.size} Bloecke ---- */\nstatic const LvKasten bau${i}[] = {${k.bau.map(q => `{${q}}`).join(', ').replace(/(.{120,150}?\},) /g, '$1\n  ')}};\nstatic const ShDing ding${i}[] = {\n${k.ding.map(d => `  {SH_${d.art}, ${d.stoff}, ${d.k.join(', ')}, ${d.block}, ${d.ganz}, ${d.nass}, SN_${d.name}},`).join('\n')}\n};\n`;
	for (const [n, q] of k.plan) o += `static const LvSchritt p${i}${n}[] = {${q.map(([x, y, zz, s]) => `{LV_LADUNG, ${x}, ${y}, ${zz}, 0, ${s}}`).join(', ')}, {LV_ZUENDEN}};\n`;
	o += `static const LvWeg weg${i}[] = {${k.plan.map(([n, q]) => `{'${n}', ${q.length + 1}, p${i}${n}}`).join(', ')}};\n`;
	lv += `  {${k.bau.length}, 0, 0, ${k.plan.length}, bau${i}, 0, 0, weg${i}, 0, 0, 0, 0, ${T.ladungen}, 1, 5, 1, 200, 99, ${st.join(', ')}, ${T.winkel}, ${T.neigung}, ${T.abstand}, ${b.join(', ')}, 0, ${z.size}, ${masse}, 0},\n`;
	ka += `  {ding${i}, ${k.ding.length}, ${T.ladungen}, {${T.marken}}},\n`; console.log(`${k.name}: ${z.size} Bloecke, ${k.ding.length} Dinge`);
});
o += `\nconst LvLevel SH_LV[SH_KARTEN] = {\n${lv}};\nconst ShKarte SH_KARTE[SH_KARTEN] = {\n${ka}};\n`; fs.writeFileSync(path.join(G, 'level/schaden_level.c'), o);
/* Aussehen: werkzeuge/kleider.txt. Hier nur der Ort der Schrift am Haus */
fs.writeFileSync(path.join(G, 'quelle/schaden_kleid_tab.h'), '/* Erzeugt von werkzeuge/karten.mjs aus level/schaden_karten.txt. Nicht von Hand aendern. */\n#pragma once\n#include "schaden_stoffe_daten.h"\nstatic const float SCHILD[][3] = {' + K.map(k => `{${k.T.schild}}`).join(', ') + '};\n');
