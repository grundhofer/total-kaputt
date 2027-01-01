// node bild.mjs <level> <SNES|PS1|N64> <weg> [ziel.jpg] [--von=T] [--bis=T] [--bilder=8] [--budget=] [--winkel=] [--abstand=] [--streu=] [--saat=]
// Bilderbogen eines Laufs aus der Startkamera des Levels. Zeichnet mit film.c aus koerper/, nur Mac. Zeigt NICHT das Bild der Konsole.
import fs from 'node:fs'; import path from 'node:path'; import {execFileSync} from 'node:child_process'; import {lies, ENTWURF, PROFIL} from './plan.mjs'; import {baue, zeile, spiele, alsZahlen} from './spiele.mjs';
const arg = process.argv.slice(2).filter(a => !a.startsWith('--')), opt = Object.fromEntries(process.argv.filter(a => a.startsWith('--')).map(a => a.slice(2).split('=')));
const [nr, p, weg, ziel = `level${nr}_${p}_${weg}.jpg`] = arg, l = lies(fs.readFileSync(ENTWURF, 'utf8')).find(l => l.nr === +nr && l.p === p), w = l.wege.find(w => w.name === weg);
const r = {level: +nr, weg: alsZahlen(l, w.s), budget: +(opt.budget ?? PROFIL[p].budget[1]), streu: +(opt.streu ?? 0), saat: +(opt.saat ?? 1), ende: 5400}, o = {kern: opt.kern};
const b0 = baue(p, o), e = (await spiele(b0.exe, p, [r]))[0]; b0.weg(); const b = baue(p, {...o, film: 1});
const von = +(opt.von ?? Math.max(0, e.erst - 20)), bis = +(opt.bis ?? Math.min(e.ende, Math.max(e.gross_t, 0) + 150)), n = +(opt.bilder ?? 8), sch = Math.max(1, Math.floor((bis - von) / (n - 1)));
const a = +(opt.winkel ?? l.winkel) * Math.PI / 2048, h = +(opt.neigung ?? l.neigung) * Math.PI / 2048, d = +(opt.abstand ?? l.abstand), m = [l.blick[0] + l.kx, l.blick[1], l.blick[2] + l.kz], auge = [m[0] + Math.sin(a) * Math.cos(h) * d, m[1] + Math.sin(h) * d, m[2] - Math.cos(a) * Math.cos(h) * d];
const ord = path.join(path.dirname(b.exe), 'b'); fs.mkdirSync(ord);
execFileSync(b.exe, ['0', ord, von, bis, sch].map(String), {env: {...process.env, LV_LAUF: zeile(r, p), KOE_BLICK: [...auge, ...m, 1.333].join(',')}});
execFileSync('ffmpeg', ['-v', 'error', '-y', '-pattern_type', 'glob', '-i', path.join(ord, '*.ppm'), '-vf', `scale=${opt.breite ?? 400}:-1,tile=${opt.spalten ?? 4}x${Math.ceil(fs.readdirSync(ord).length / (opt.spalten ?? 4))}:padding=4`, '-frames:v', '1', '-q:v', '5', ziel]); b.weg();
console.log(ziel, `Bild ${von} bis ${bis} alle ${sch} Ticks`, JSON.stringify(e));
