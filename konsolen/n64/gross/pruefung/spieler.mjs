// Gespielte Anfaenger und Stoerenfriede als Tastenskript: node spieler.mjs ART SPIELART PLATZ SAAT DAUER BILDABSTAND > x.skript
// ART anf = schaut kaum hin, drueckt meist A, zielt ein wenig, haelt manchmal Z. ART wild = alles zur falschen Zeit, auch START und zwei Pads
// SPIELART 0 Auftraege, 1 zu Fuss, 2 Schaden, 3 zu zweit, 4 frei. PLATZ ab 0. Gleiche Saat = gleiches Skript
const [art, mo, pl, saat, dauer, bab] = process.argv.slice(2).map((x, i) => i ? +x : x); let z = saat * 7919 + 13;
const r = n => { z = (z * 1103515245 + 12345) % 2147483648; return Math.floor(z / 65536) % n; }, w = [], sag = (t, s) => w.push([t, s]);
sag(1, 'setze pruef_schreiben 1'); sag(60, 'tippe START'); let t = 320; for (let i = 0; i < mo; i++) { sag(t, 'tippe RUNTER'); t += 14; } sag(t + 6, 'tippe A'); t += 90; for (let i = 0; i < pl; i++) { sag(t, 'tippe RECHTS'); t += 24; } t += 50; sag(t, 'tippe A'); t += 150;
const ab = t, ende = ab + dauer;
if (art === 'anf') { t += 60; while (t < ende) { const q = r(100);
  if (q < 48) { sag(t, 'tippe A 6'); t += 26 + r(20); } else if (q < 62) { sag(t, 'tippe A 30'); t += 60; }
  else if (q < 80) { sag(t, `stick ${r(121) - 60} ${r(101) - 50}`); t += 8 + r(24); sag(t, 'stick 0 0'); t += 6; }
  else if (q < 84) { sag(t, 'tippe B'); t += 30; } else if (q < 90) { sag(t, 'tippe Z 40'); t += 60; } else if (q < 94) { sag(t, `tippe C-${r(2) ? 'LINKS' : 'RECHTS'} ${10 + r(30)}`); t += 50; }
  else { t += 120; } } }
else { const T = ['A', 'B', 'Z', 'L', 'R', 'START', 'HOCH', 'RUNTER', 'LINKS', 'RECHTS', 'C-HOCH', 'C-RUNTER', 'C-LINKS', 'C-RECHTS']; while (t < ende) { const q = r(100), p2 = mo === 3 && r(2) ? '2' : '';
  const k = T[r(100) < 45 ? r(3) : r(14)]; if (q < 20) { sag(t, `stick${p2} ${r(201) - 100} ${r(201) - 100}`); t += 4 + r(40); if (r(2)) sag(t, `stick${p2} 0 0`); } else if (q < 70) { const d = 3 + r(6); sag(t, `tippe${p2} ${k} ${d}`); t += d + 1 + r(12); } else if (q < 92) { const d = 15 + r(50); sag(t, `tippe${p2} ${k}+${T[r(14)]} ${d}`); t += d + 2; } else t += 30 + r(200); } }
for (let b = ab; b < ende; b += bab) { sag(b, 'bild f'); sag(b, 'lies pruef_zustand pruef_haus pruef_liegt pruef_kosten pruef_nachbar pruef_sterne pruef_urteil pruef_speicher'); }
sag(Math.max(ende, ...w.map(x => x[0])) + 5, 'ende'); w.sort((a, b) => a[0] - b[0]); console.log(`# ${process.argv.slice(2).join(' ')}`); for (const [a, b] of w) console.log(a, b);
