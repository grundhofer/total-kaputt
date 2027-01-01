#!/usr/bin/env node
// Pruefstand: node kern/test/pruefe.mjs <kernordner> [--extra=-DX] [--ohne-mips] [--json]
// Baut den Ordner nativ, mit UBSan, als wasm und fuer MIPS I, spielt alle Szenen und prueft. Ende 0 = alles bestanden.
import fs from 'node:fs'; import path from 'node:path'; import os from 'node:os';
import { baue, haeuser, hausdaten, lies, parallel, sh, szenenFuer, zaehlmodell, quellen, WURZEL } from './bau.mjs';
import { PRUEFUNGEN, werte, kennzahlen, RAM, RAM_ZIEL_GB, TAKTE_TICK, TAKTE_ALLES } from './erwartungen.mjs';
const arg = process.argv.slice(2), ordner = arg.find(a => !a.startsWith('--')), extra = arg.filter(a => a.startsWith('--extra=')).map(a => a.slice(8)), ohneMips = arg.includes('--ohne-mips');
if (!ordner || !fs.existsSync(ordner)) { console.error('Aufruf: node kern/test/pruefe.mjs <kernordner> [--extra=-DX] [--ohne-mips]'); process.exit(2); }
const erg = [], N = +(process.env.KERNE ?? 4); const p = (id, text, ok, info) => erg.push({ id, text, ok, info });   // ok: true, false, null = nicht geprueft
await haeuser();
const b = await baue(ordner, { arten: ['nativ', 'ubsan', 'wasm', 'mips'], extra });
if (!b.nativ) { console.error('Nativer Bau gescheitert:\n' + b.nativ_fehler); process.exit(1); }
p('warnungen', 'Uebersetzt ohne Warnung (-Wall -Wextra -Wpedantic)', !b.warnungen.trim(), b.warnungen.trim().split('\n').filter(z => /warning|error/.test(z)).slice(0, 4).join(' | ') || 'keine');
const quell = quellen(ordner).concat(fs.readdirSync(ordner).filter(f => f.endsWith('.h')).map(f => path.join(ordner, f))).map(f => fs.readFileSync(f, 'utf8').replace(/\/\*[\s\S]*?\*\/|\/\/.*|"[^"\n]*"/g, ' ')).join('\n');
const verboten = [...new Set(quell.match(/\b(float|double|malloc|calloc|free|int64_t|uint64_t|long\s+long|__int128|__asm__|asm)\b/g) ?? [])];
p('regeln', 'Keine Kommazahlen, kein malloc, kein 64 Bit, keine fremden Funktionen', !verboten.length && b.fehlend && b.fehlend.every(s => /^mem(cpy|set)$/.test(s)), [verboten.length ? 'Quelltext: ' + verboten.join(' ') : '', b.fehlend?.length ? 'braucht ' + b.fehlend.join(' ') : '', b.fehlend ? '' : 'MIPS-Bau: ' + (b.mips_fehler ?? '').slice(0, 300)].filter(Boolean).join('; ') || 'eingehalten');

const L = szenenFuer('PS1'), hs = hausdaten(), S = {}, abst = [];
fs.mkdirSync(path.join(b.ordner, 'lauf'), { recursive: true });
await parallel(L, N, async (s, i) => { const r = await sh(b.nativ, [String(i), s.a.length ? '2' : '20'], { timeout: 300000 }); if (!r.ok) { abst.push(`${s.id}: ${r.err.slice(0, 200)}`); return; } fs.writeFileSync(path.join(b.ordner, 'lauf', s.id + '.jsonl'), r.aus); S[s.id] = werte(s, lies(r.aus), hs[s.haus]); });
p('laeuft', 'Alle Szenen laufen ohne Absturz durch', !abst.length, abst.join('; ') || `${L.length} Szenen`);
const O = Object.fromEntries(L.filter(s => S[s.id]).map(s => [s.id, S[s.id]]));
for (const [id, text, f] of PRUEFUNGEN) { let r; try { r = f(O); } catch (e) { r = { ok: false, text: abst.length ? 'Szene fehlt' : 'Pruefung brach ab: ' + e.message }; } p(id, text, r.ok, r.text); }

/* gleiche Pruefsumme ueberall */
if (b.ubsan) { const f = []; await parallel(L, N, async (s, i) => { const r = await sh(b.ubsan, ['hash', String(i)], { timeout: 600000 }); if (!r.ok) f.push(`${s.id}: ${r.err.split('\n').find(z => /runtime error/.test(z)) ?? r.err.slice(0, 160)}`); else if (r.aus.trim() !== O[s.id]?.ende.hash) f.push(`${s.id}: andere Pruefsumme`); }); p('ubsan', 'Kein undefiniertes Verhalten, zweiter Lauf gleich', !f.length, f.slice(0, 4).join('; ') || 'sauber'); } else p('ubsan', 'Kein undefiniertes Verhalten', false, b.ubsan_fehler.slice(0, 300));
if (b.wasm) { const f = []; const mod = await WebAssembly.compile(fs.readFileSync(b.wasm)); for (const [i, s] of L.entries()) { try { const w = (await WebAssembly.instantiate(mod, {})).exports; w.sz_start(i); while (w.sz_schritt()) {} const h = (w.sz_hash() >>> 0).toString(16).padStart(8, '0'); if (h !== O[s.id]?.ende.hash) f.push(`${s.id}: ${h} statt ${O[s.id]?.ende.hash}`); } catch (e) { f.push(`${s.id}: ${e.message}`); } } p('wasm', 'wasm und nativ: gleiche Pruefsumme in jeder Szene', !f.length, f.slice(0, 4).join('; ') || `${L.length} Szenen gleich, ${fs.statSync(b.wasm).size} Byte`); } else p('wasm', 'wasm und nativ gleich', false, b.wasm_fehler.slice(0, 300));
{ const f = []; await parallel(['seite_links', 'kerbe_xp', 'kragarme_last'], N, async id => { const r = await sh(b.nativ, ['sichern', String(L.findIndex(s => s.id === id))]); if (r.aus.trim() !== '1') f.push(id); }); p('sichern', 'Zustand sichern und zuruecklegen ergibt denselben Fortgang', !f.length, f.join(' ') || 'gleich'); }

/* Zaehlmodell R3000 */
let mips = null, formel = null;
if (ohneMips) p('mips', 'Takte im Zaehlmodell R3000', null, 'uebersprungen (--ohne-mips)');
else if (!b.mips) p('mips', 'Takte im Zaehlmodell R3000', false, (b.mips_fehler ?? '').slice(0, 300));
else { const z = zaehlmodell(); mips = {}; const f = []; await parallel(L, N, async (s, i) => { const r = await sh(z, [b.mips, String(i)], { timeout: 900000 }); if (!r.ok) f.push(`${s.id}: ${r.err.slice(0, 160)}`); else { mips[s.id] = JSON.parse(r.aus); if (mips[s.id].hash !== O[s.id]?.ende.hash) f.push(`${s.id}: andere Pruefsumme`); } });
  p('mips_gleich', 'MIPS I und nativ: gleiche Pruefsumme', !f.length, f.slice(0, 4).join('; ') || 'gleich');
  const v = Object.entries(mips), t = v.map(([id, m]) => [m.f.st_tick?.max ?? 0, id, m.f.st_tick?.bei]).sort((a, b) => b[0] - a[0])[0] ?? [0], g = v.map(([id, m]) => [m.alles_max, id, m.alles_max_tick]).sort((a, b) => b[0] - a[0])[0] ?? [0];
  p('mips_tick', `Zaehlmodell R3000: st_tick hoechstens ${TAKTE_TICK} Takte (+10 %)`, v.length === L.length && t[0] <= TAKTE_TICK * 1.1, `hoechstens ${t[0]} (${t[1]}, Tick ${t[2] + 1})`);
  const q = v.filter(([id]) => O[id]?.ende.k_max && mips[id].f.st_tick.max).map(([id]) => O[id].ende.k_max / mips[id].f.st_tick.max).sort((a, b) => a - b); formel = q.length ? q[q.length >> 1] : null;
  p('mips_alles', `Zaehlmodell R3000: Kern samt Eingriffen, Ereignissen, Uebergabe hoechstens ${TAKTE_ALLES} Takte je Tick`, v.length === L.length && g[0] <= TAKTE_ALLES, `hoechstens ${g[0]} (${g[1]}, Tick ${g[2]})`); }

/* andere Profile */
const prof = {};
await Promise.all(['GB', 'SNES', 'N64'].map(async P => { const q = await baue(ordner, { profil: P, arten: ['nativ', 'mips'], extra }), LP = szenenFuer(P), e = { ram: q.groesse ? q.groesse.daten + q.groesse.bss : null, code: q.groesse?.code ?? null, fehler: q.nativ ? '' : q.nativ_fehler.slice(0, 300) };
  if (q.nativ) for (const [i, s] of LP.entries()) { const r = await sh(q.nativ, [String(i), '50'], { timeout: 300000 }); if (r.ok) { const a = lies(r.aus); e[s.id] = { rest: a.ende.rest, start: a.ende.start, laden: a.kopf.laden, k_max: a.ende.k_max }; } else e.fehler += s.id + ': ' + r.err.slice(0, 120); } prof[P] = e; }));
prof.PS1 = { ram: b.groesse ? b.groesse.daten + b.groesse.bss : null, code: b.groesse?.code ?? null };
for (const P of ['GB', 'SNES', 'PS1', 'N64']) { const e = prof[P]; p('ram_' + P, `Profil ${P} uebersetzt, RAM hoechstens ${RAM[P]} Byte${P === 'GB' ? ` (Ziel ${RAM_ZIEL_GB})` : ''}`, !e.fehler && e.ram !== null && e.ram <= RAM[P], e.fehler || `RAM ${e.ram ?? 'unbekannt'} Byte, Code samt Tabellen ${e.code} Byte (MIPS-Uebersetzung)`); }
for (const P of ['GB', 'SNES', 'N64']) { const h = prof[P].heil_klein, k = prof[P].klein_seite; p('klein_' + P, `Profil ${P}: kleines Haus steht heil und faellt ohne linke Seite (mindestens 60 %)`, !!h && !!k && h.rest === h.start && (k.start - 24 - k.rest) >= 0.6 * (k.start - 24), h && k ? `heil ${h.rest}/${h.start}, nach Eingriff ${k.rest} uebrig` : 'nicht gelaufen'); }
/* Echter GB-Uebersetzer, nur wenn GBDK=<Ordner> gesetzt ist; reine Auskunft */
if (process.env.GBDK) { const t = path.join(b.ordner, '..', 'GB'); let code = 0, ram = 0, f = ''; for (const q of quellen(ordner)) { const o = path.join(t, path.basename(q) + '.o'); const r = await sh(path.join(process.env.GBDK, 'bin/lcc'), ['-c', '-Wf--std-c99', '-DST_PROFIL=0', ...extra, '-I' + path.join(WURZEL, 'kern/include'), '-I' + path.resolve(ordner), '-o', o, q]); if (!r.ok) { f += (r.err + r.aus).split('\n').filter(z => /error/.test(z)).slice(0, 3).join(' | '); continue; } for (const z of fs.readFileSync(o, 'latin1').split('\n')) { const m = z.match(/^A (\S+) size ([0-9A-F]+)/i); if (m) { const g = parseInt(m[2], 16); if (/_(BSS|DATA|INITIALIZED|HRAM)$/.test(m[1])) ram += g; else if (/_(CODE|HOME|GSINIT|INITIALIZER|LIT)$/.test(m[1])) code += g; } } } prof.GB.sdcc = f ? { fehler: f } : { ram, code }; }
{ const st = O.heil_klein?.kopf.zustand, r = prof.PS1.ram; p('zustand', 'st_zustand deckt den ganzen veraenderlichen Speicher ab (hoechstens 1/8 daneben)', r !== null && st >= r * 0.875, `Zustand ${st} (64 Bit), statisch ${r} (MIPS)`); }

const n = erg.filter(e => e.ok === true).length, x = erg.filter(e => e.ok === false).length, u = erg.length - n - x;
const bericht = { kern: b.name, wann: new Date().toISOString(), bestanden: n, durchgefallen: x, ungeprueft: u, pruefungen: erg, kennzahlen: kennzahlen(O), laden: Object.fromEntries(L.filter(s => !s.a.length && O[s.id]).map(s => [s.haus, O[s.id].kopf.laden])), zaehler: Object.fromEntries(Object.entries(O).map(([k, o]) => [k, { k_max: o.ende.k_max, k_mittel: o.ende.k_mittel, zmax: o.ende.zmax }])), mips, formel_zu_mips: formel, profile: prof };
fs.writeFileSync(path.join(b.ordner, 'bericht.json'), JSON.stringify(bericht, null, 1));
if (arg.includes('--json')) console.log(JSON.stringify(bericht)); else {
  console.log(`Kern: ${b.name}\n`); for (const e of erg) console.log(`${e.ok === true ? 'ok    ' : e.ok === false ? 'FEHLER' : '-     '} ${e.id.padEnd(15)} ${e.text}\n${' '.repeat(23)}-> ${e.info}`);
  console.log('\nSzene              gefallen Stuecke groesstes einzeln  Haupt nach  Vorwarnung  Brueche'); for (const [k, v] of Object.entries(bericht.kennzahlen)) console.log(k.padEnd(18), ...[v.gefallen, v.stuecke, v.groesstes, v.einzeln, v.haupt_nach ?? '-', v.vorwarnung ?? '-', v.brueche].map((q, i) => String(q).padStart([8, 7, 9, 7, 11, 11, 8][i])));
  if (mips) { console.log(`\nKostenformel / Zaehlmodell: ${formel?.toFixed(2)} (Mitte ueber alle Szenen; weit unter 1 heisst: der Kern zaehlt zu wenig)`); console.log('\nTakte im Zaehlmodell   st_tick max   Mittel   alles max'); for (const s of L) if (mips[s.id]) console.log(s.id.padEnd(20), String(mips[s.id].f.st_tick.max).padStart(13), String(mips[s.id].f.st_tick.mittel).padStart(8), String(mips[s.id].alles_max).padStart(11)); }
  if (prof.GB.sdcc) console.log('\nGB mit SDCC:', prof.GB.sdcc.fehler ? 'uebersetzt nicht: ' + prof.GB.sdcc.fehler : `RAM ${prof.GB.sdcc.ram} Byte, Code ${prof.GB.sdcc.code} Byte`); else console.log('\nGB mit SDCC: nicht geprueft (GBDK=<Ordner> setzen)');
  console.log(`\n${n} bestanden, ${x} durchgefallen, ${u} nicht geprueft. Bericht: ${path.relative(WURZEL, path.join(b.ordner, 'bericht.json'))}`);
}
process.exit(x || u ? 1 : 0);
