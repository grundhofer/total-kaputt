#!/usr/bin/env node
// Vergleicht einen Kern mit dem Pruefmass (Gleitkomma) ueber alle Szenen, Zufallsabrisse und kleine Einzelschaeden.
//   node kern/test/vergleich.mjs <kernordner> [--zufall=40] [--einzeln] [--extra=-DX] [--knapp] [--nur=szene,szene]
// Das Pruefmass ist ein lineares Blockmodell, nicht die Wahrheit.
import fs from 'node:fs'; import path from 'node:path'; import crypto from 'node:crypto';
import { baue, haeuser, hausdaten, lies, parallel, sh, szenenFuer, HIER } from './bau.mjs';
const arg = process.argv.slice(2), ordner = arg.find(a => !a.startsWith('--')), o = Object.fromEntries(arg.filter(a => a.startsWith('--')).map(a => { const [k, ...v] = a.slice(2).split('='); return [k, v.join('=') || true]; }));
await haeuser(); const hs = hausdaten(), REF = path.join(HIER, 'referenz');

let r = 12345; const z = n => (r = (Math.imul(r, 1103515245) + 12345) >>> 0, (r >>> 16) % n); let liste = szenenFuer('PS1').filter(s => s.a.length && s.haus !== 'einzelsaeule');
for (let i = 0; i < +(o.zufall ?? 40); i++) { const haus = ['wohnhaus', 'lhaus', 'nachbarn', 'skelett'][i % 4], h = hs[haus], a = [], n = 1 + z(4);
  for (let k = 0; k < n; k++) { let c, y; do { y = z(5) < 4 ? z(3) : z(h.ny); c = z(192) + 192 * y; } while (!h.stoff[c]); const x = c % 16, zz = (c >> 4) % 12;
    if (z(3)) a.push([10 + 90 * k, 'SPRENGE', [x, x, y, y, zz, zz], 300 + 100 * z(4), 4 + z(5)]); else a.push([10 + 90 * k, 'ENTFERNE', [x, Math.min(15, x + z(5)), y, Math.min(11, y + z(3)), zz, Math.min(11, zz + z(5))], 0, 0]); }
  liste.push({ id: 'zufall_' + i, haus, ticks: 1500, a }); }
if (o.einzeln) for (const h of ['skelett', 'wohnhaus', 'lhaus', 'nachbarn', 'schieflast']) for (let zz = 0; zz < 12; zz++) for (let x = 0; x < 16; x++) if (hs[h].stoff[x + 16 * zz]) for (const [dx, dz] of h === 'skelett' ? [[0, 0], [1, 0], [0, 1], [1, 1]] : [[0, 0], [2, 0], [0, 2]])
  if (hs[h].stoff[x + dx + 16 * (zz + dz)]) liste.push({ id: `${h}_x${x}-${x + dx}_z${zz}-${zz + dz}`, haus: h, ticks: 900, klein: 1, a: [[10, 'ENTFERNE', [x, x + dx, 0, 1, zz, zz + dz], 0, 0]] });
if (o.nur) { const n = String(o.nur).split(','); liste = liste.filter(s => n.includes(s.id)); }

async function spiele(kern, extra, zusatz) {
  const b = await baue(kern, { szenen: liste, zusatz, extra }), E = {}; if (!b.nativ) throw new Error(b.nativ_fehler);
  await parallel(liste, 10, async (s, i) => { const q = await sh(b.nativ, [String(i), s.klein ? '900' : o.knapp ? '100' : '1'], { timeout: 900000 }); if (!q.ok) { E[s.id] = { fehler: q.err.slice(0, 200) }; return; }
    const a = lies(q.aus), e = a.ende, feld = Array(2304).fill(0), akt = Math.max(...s.a.map(q => q[0])); let letzt = 0, erst = null, blitz = 0; hs[s.haus].stoff.forEach((v, c) => { const h = hs[s.haus]; feld[c % h.nx + 16 * (Math.floor(c / h.nx) % h.nz + 12 * Math.floor(c / h.nx / h.nz))] = v; });
    const an = {}, br = new Set(), st = [];
    for (const t of a.ticks) { for (const c of t.weg) feld[c] = 0; for (const x of t.st) { x.b.forEach(c => feld[c] = 0); st.push([t.t, x.n]); erst ??= t.t; } if (t.st.length || t.ev.some(v => v[0] === 3)) letzt = t.t; for (const v of t.ev) if (v[0] === 3) br.add(v[2]);
      /* Blitzer: hoechstens 12 Ticks ueber der Bruchgrenze und ohne Bruch zurueck */
      if (t.l && !s.klein && !o.knapp) for (let c = 0; c < 2304; c++) { const v = parseInt(t.l.substr(2 * c, 2), 16) >= 128; if (v) an[c] ??= t.t; else if (an[c] !== undefined) { if (t.t - an[c] <= 12 && !br.has(c)) blitz++; delete an[c]; } } }
    const lz = a.ticks.at(-1), ueber = lz.l ? lz.l.match(/../g).filter(h => parseInt(h, 16) >= 128).length : 0;
    E[s.id] = { basis: e.start - e.zerst_aktion, gef: e.stuecke + e.zerstoert - e.zerst_aktion, dauer: letzt ? letzt - akt : 0, erst, ruht: lz.ruht, einzeln: st.filter(q => q[1] === 1).length, stk: st.length, gross: Math.max(0, ...st.map(q => q[1])), blitz, ueber, schweb: Math.max(e.schweb_v, e.schweb_f), feld: s.klein ? null : feld }; });
  return E;
}
/* Ergebnis des Pruefmasses merken: es haengt nur an Szenen, Haeusern und Pruefmass */
const marke = crypto.createHash('sha1').update(JSON.stringify(liste) + JSON.stringify(hs) + fs.readFileSync(path.join(REF, 'referenz.c')) + fs.readFileSync(path.join(HIER, '../include/stoffe.h')) + fs.readFileSync(path.join(HIER, 'szenen.c'))).digest('hex').slice(0, 12), merk = path.join(HIER, 'bau', `vergleich_${marke}.json`);
let R; if (fs.existsSync(merk)) R = JSON.parse(fs.readFileSync(merk, 'utf8')); else { R = await spiele(REF, [], '_vergleich' + marke); fs.writeFileSync(merk, JSON.stringify(R)); }
const extra = arg.filter(a => a.startsWith('--extra=')).map(a => a.slice(8)), E = await spiele(ordner, extra, '_vergleich');
/* Nachprobe: Endzustand mit heilen Fugen ins Pruefmass laden; was dort noch faellt, haette schon hier fallen muessen */
const bauten = {}, nach = []; for (const s of liste) if (!s.klein && E[s.id].feld?.some(Boolean)) { const id = 'e' + nach.length; bauten[id] = { id, nx: 16, ny: 12, nz: 12, stoff: E[s.id].feld }; nach.push({ id, haus: id, ticks: 2, a: [], s: s.id, n: E[s.id].feld.filter(Boolean).length }); }
if (nach.length) { const b = await baue(REF, { szenen: nach, bauten, zusatz: '_nachprobe' + process.pid }); if (!b.nativ) throw new Error(b.nativ_fehler); await parallel(nach, 10, async (h, i) => { const q = await sh(b.nativ, [String(i), '1'], { timeout: 900000 }); if (!q.ok) throw new Error(q.err); E[h.s].nach = h.n - lies(q.aus).kopf.n; }); fs.rmSync(path.dirname(b.ordner), { recursive: true, force: true }); }
const u = { n: 0, ab: 0, lang: 0, unruh: 0, nach: 0, nachB: 0, steht: 0, faellt: 0, einzeln: 0, blitz: 0, ueber: 0, schweb: 0 }; let kn = 0, kv = 0, kw = 0;
if (!o.knapp) console.log('Szene'.padEnd(20) + 'gefallen  Pruefm.   erstes  Dauer Stk einz gross Blitz ueberl. Nachfall ruht');
for (const s of liste) { const e = E[s.id], q = R[s.id]; if (e.fehler || q.fehler) { console.log(s.id, 'FEHLER', e.fehler ?? q.fehler); continue; }
  if (s.klein) { kn++; const v = e.gef > 60 && q.gef < 15, w = e.gef < 15 && q.gef > 60; if (v) kv++; if (w) kw++; if ((v || w) && (!o.knapp || o.liste)) console.log(s.id.padEnd(24), `${e.gef} ab Tick ${e.erst ?? '-'}, Pruefmass ${q.gef} ab ${q.erst ?? '-'}`); continue; }
  const p = 100 * e.gef / e.basis, pr = 100 * q.gef / q.basis; if (!o.knapp) console.log(s.id.padEnd(20), [`${p.toFixed(0)}%`, `${pr.toFixed(0)}%`, e.erst ?? '-', e.dauer, e.stk, e.einzeln, e.gross, e.blitz, e.ueber, e.nach ?? '-', e.ruht].map((v, i) => String(v).padStart([7, 8, 8, 6, 4, 4, 5, 5, 6, 8, 5][i])).join(' '));
  if (s.id.startsWith('zufall')) { u.n++; u.ab += Math.abs(p - pr); } if (e.dauer > 600) u.lang++; if (!e.ruht) u.unruh++; if (e.nach > 5) { u.nach++; u.nachB += e.nach; } if (pr > 50 && p < 10) u.steht++; if (pr < 10 && p > 50) u.faellt++; u.einzeln += e.einzeln; u.blitz += e.blitz; if (e.ruht && e.ueber) u.ueber++; u.schweb = Math.max(u.schweb, e.schweb); }
console.log(`${extra.join(' ')} Zufall: Abweichung ${(u.ab / Math.max(1, u.n)).toFixed(1)} Punkte | steht, wo Pruefmass >50 %: ${u.steht} | faellt >50 %, wo Pruefmass <10 %: ${u.faellt} | Nachfall >5: ${u.nach} (${u.nachB}) | Dauer >600: ${u.lang} | keine Ruhe: ${u.unruh} | ruht ueberlastet: ${u.ueber} | Einzelsteine ${u.einzeln} | Blitzer ${o.knapp ? '-' : u.blitz} | schwebt ${u.schweb}${kn ? ` | Einzelschaeden ${kn}: zu viel ${kv}, zu wenig ${kw}` : ''}`);
