// Uebersetzt spieler.c fuer eine Konsole und spielt Laeufe. Wird von pruefe.mjs, bild.mjs und suche.mjs benutzt.
import fs from 'node:fs'; import os from 'node:os'; import path from 'node:path'; import {spawn, execFileSync} from 'node:child_process';
import {HIER, PROJEKT, PROFIL, ENTWURF, lies, stabNr} from './plan.mjs';
const CC = process.env.CC ?? 'clang';
/* Bruchhaerte der Koerper beim Aufprall. Mit den Vorgaben aus koerper/ (5, 4) setzen sich Haeuser nach 4 Bloecken Fall unversehrt ab */
export const KOE_DEF = ['-include', path.join(HIER, 'haerte.h')];
/* o: kern (Ordner mit .c-Dateien, darf eigene statik.h und stoffe.h haben), koerper (Ordner), tabellen (Ordner), def (weitere -D), film */
/* Tabellen immer frisch aus der Liste, sonst prueft man das Haus von gestern */
const frisch = aus => { try { execFileSync('node', [path.join(HIER, 'erzeuge.mjs'), aus], {stdio: ['ignore', 'ignore', 'ignore']}); } catch { /* Meldungen gibt erzeuge.mjs selbst */ } return aus; };
export function baue(p, o = {}) {
  const P = PROFIL[p], kern = path.resolve(o.kern ?? path.join(PROJEKT, 'kern/src')), koe = path.resolve(o.koerper ?? path.join(PROJEKT, 'koerper'));
  const aus = fs.mkdtempSync(path.join(o.tmp ?? os.tmpdir(), 'level-')), tab = o.tabellen ? path.resolve(o.tabellen) : frisch(aus), exe = path.join(aus, 'spieler_' + p), quellen = fs.readdirSync(kern).filter(f => f.endsWith('.c') && !f.startsWith('koerper')).map(f => path.join(kern, f));
  let film = []; if (o.film) { let t = fs.readFileSync(typeof o.film === 'string' ? o.film : path.join(HIER, 'film.c'), 'utf8').replace('B = 1280', 'B = 960'); fs.writeFileSync(path.join(aus, 'film.c'), t); film = [path.join(aus, 'film.c')]; }
  execFileSync(CC, ['-std=gnu99', o.streng ? '-O1' : '-O2', '-w', ...(o.streng ? ['-g', '-fsanitize=undefined,address', '-fno-sanitize-recover=all'] : []), `-DST_PROFIL=${P.nr}`, ...(p === 'PS1' ? [`-DST_NX=${P.kern[0]}`] : []), `-DLV_ANZAHL=${lies(fs.readFileSync(ENTWURF, 'utf8')).filter(l => l.p === p).length}`, `-DKOE_NX=${P.szene[0]}`, `-DKOE_NY=${P.szene[1]}`, `-DKOE_NZ=${P.szene[2]}`, ...(o.film ? ['-DLV_FILM'] : []), ...KOE_DEF, ...(o.def ?? []),
    '-I' + tab, '-I' + HIER, '-I' + koe, '-I' + kern, '-I' + path.join(kern, 'include'), '-I' + path.join(PROJEKT, 'kern/include'),
    path.join(HIER, 'spieler.c'), path.join(HIER, 'level.c'), path.join(HIER, 'uebergabe.c'), path.join(HIER, '../schaden/schaden.c'), path.join(tab, `level_${p.toLowerCase()}.c`), path.join(koe, 'koerper.c'), ...quellen, ...film, '-lm', '-o', exe]);
  return {exe, weg: () => fs.rmSync(aus, {recursive: true, force: true})};
}
/* Laeufe auf mehrere Prozesse verteilen; jeder Lauf: {level, weg, budget, streu, saat, modell, lupe, druck, ende} */
export const zeile = (r, p) => [r.level, typeof r.weg === 'string' ? r.weg : '=' + r.weg.map(a => a.join(',') + ';').join(''), r.budget ?? PROFIL[p].budget[1], r.streu ?? 0, r.saat ?? 1, r.modell ?? 'k', r.lupe ?? 0, r.druck ?? 0, r.ende ?? 5400].join(' ');
export async function spiele(exe, p, laeufe, n = 4) {
  if (p === 'SNES') { const L = lies(fs.readFileSync(ENTWURF, 'utf8')); laeufe = laeufe.map(r => { if (typeof r.weg !== 'string') return r; const l = L.find(l => l.p === p && l.nr === +r.level), w = l.wege.find(w => w.name === r.weg); return {...r, weg: w ? alsZahlen(l, w.s) : []}; }); }
  const erg = Array(laeufe.length), teile = Array.from({length: Math.min(n, laeufe.length)}, () => []); laeufe.forEach((r, i) => teile[i % teile.length].push(i));
  await Promise.all(teile.map(t => new Promise((gut, schlecht) => {
    const k = spawn(exe, p === 'SNES' ? [path.dirname(exe)] : []); let o = '', f = ''; k.stdout.on('data', d => o += d); k.stderr.on('data', d => f += d); k.stdin.on('error', () => {});
    k.on('close', c => { const z = o.trim().split('\n'); if (c || z.length !== t.length) return schlecht(Error(`Spieler brach ab (${c}) ${f.slice(0, 400)}`)); t.forEach((i, j) => { erg[i] = JSON.parse(z[j]); if (erg[i]._) erg[i] = {...erg[i]._, ...erg[i], _: undefined}; if (erg[i].fehler) schlecht(Error('Lauf abgelehnt: ' + zeile(laeufe[i], p) + f)); }); gut(); });
    k.stdin.end(t.map(i => zeile(laeufe[i], p)).join('\n') + '\n'); })));
  return erg;
}
/* Schritte aus plan.mjs in Spielerform, Szenenzellen */
const NR = {H: 0, K: 1, L: 2, Z: 3, R: 4, B: 5, S: 6, W: 7, U: 8, F: 9};
export const alsZahlen = (l, s) => s.map(a => a.p ? [NR[a.art], a.p[0] + (l.p === 'SNES' ? 0 : l.kx), a.p[1], a.p[2] + (l.p === 'SNES' ? 0 : l.kz), stabNr(l, a), a.n] : [NR[a.art], 0, 0, 0, 0, 0]);
