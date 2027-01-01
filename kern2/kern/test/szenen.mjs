// Szenen: Haus, Eingriffe (Tick, Art, Kasten x0,x1,y0,y1,z0,z1, Wert, Zusatz). Die Erwartungen stehen in erwartungen.mjs.
const E = (t, k) => [t, 'ENTFERNE', k, 0, 0], T = (t, x, y, z, r, e) => [t, 'TREFFER', [x, x, y, y, z, z], e, r];
const XM = 0, XP = 1, ZM = 2, ZP = 3, UNTEN = 4, OBEN = 5;
const B = (t, x, y, z, e, r) => [t, 'SPRENGE', [x, x, y, y, z, z], e, r];
const ECKE = { vl: [1, 3, 0, 1, 1, 3], vr: [12, 14, 0, 1, 1, 3], hr: [12, 14, 0, 1, 8, 10], hl: [1, 3, 0, 1, 8, 10] };
export const HAEUSER = ['wohnhaus', 'tisch', 'kragarme', 'sturz', 'schornstein', 'innenwand', 'nachbarn', 'klein'];
export const SZENEN = [
  ...HAEUSER.map(h => ({ id: 'heil_' + h, haus: h, ticks: 600, a: [] })),
  { id: 'stein_fehlt', haus: 'wohnhaus', ticks: 600, a: [E(10, [7, 7, 1, 1, 1, 1]), E(150, [14, 14, 1, 1, 3, 3]), E(300, [2, 2, 7, 7, 10, 10])] },
  { id: 'innenwand_weg', haus: 'innenwand', ticks: 600, a: [E(10, [7, 7, 0, 4, 3, 8])] },
  { id: 'tisch_pfeiler', haus: 'tisch', ticks: 900, a: [E(10, [3, 4, 0, 3, 1, 2])] },
  { id: 'seite_links', haus: 'wohnhaus', ticks: 900, a: [E(10, [1, 8, 0, 1, 1, 10])] },
  { id: 'seite_rechts', haus: 'wohnhaus', ticks: 900, a: [E(10, [7, 14, 0, 1, 1, 10])] },
  { id: 'seite_vorn', haus: 'wohnhaus', ticks: 900, a: [E(10, [1, 14, 0, 1, 1, 6])] },
  { id: 'erdgeschoss_weg', haus: 'wohnhaus', ticks: 300, a: [E(10, [1, 14, 0, 3, 1, 10])] },
  { id: 'kragarme_frei', haus: 'kragarme', ticks: 600, a: [E(10, [5, 10, 0, 3, 0, 11])] },
  { id: 'kragarme_last', haus: 'kragarme', ticks: 900, a: [E(10, [5, 10, 0, 3, 0, 11]), [300, 'AUFLAST', [10, 10, 4, 4, 3, 3], 32, 255], [300, 'AUFLAST', [10, 10, 4, 4, 6, 6], 32, 255]] },
  { id: 'fuge_saegen', haus: 'kragarme', ticks: 600, a: [E(10, [5, 10, 0, 3, 0, 11]), [300, 'TRENNE', [4, 4, 4, 4, 3, 3], 0, XP]] },
  { id: 'sturz_weg', haus: 'sturz', ticks: 900, a: [E(10, [4, 11, 5, 5, 5, 6])] },
  { id: 'kerbe_xp', haus: 'schornstein', ticks: 900, a: [E(10, [7, 9, 1, 2, 4, 7])] },
  { id: 'kerbe_xm', haus: 'schornstein', ticks: 900, a: [E(10, [6, 8, 1, 2, 4, 7])] },
  { id: 'kerbe_zp', haus: 'schornstein', ticks: 900, a: [E(10, [6, 9, 1, 2, 5, 7])] },
  { id: 'kerbe_zm', haus: 'schornstein', ticks: 900, a: [E(10, [6, 9, 1, 2, 4, 6])] },
  { id: 'schornstein_loch', haus: 'schornstein', ticks: 600, a: [E(10, [7, 8, 1, 1, 4, 4])] },
  { id: 'nachbar_bleibt', haus: 'nachbarn', ticks: 900, a: [E(10, [0, 6, 0, 1, 2, 9])] },
  { id: 'treffer', haus: 'sturz', ticks: 300, a: [T(10, 2, 3, 5, ZP, 30), T(60, 2, 3, 5, ZP, 35), T(120, 12, 3, 5, ZP, 10), T(180, 5, 5, 5, ZP, 60)] },
  { id: 'sprengung', haus: 'wohnhaus', ticks: 900, a: [[10, 'SPRENGE', [7, 7, 7, 7, 1, 1], 300, 5]] },
  { id: 'klein_seite', haus: 'klein', ticks: 900, a: [E(10, [0, 4, 0, 1, 1, 6])] },
  /* Weitere Haeuser in kern/test/haeuser */
  ...['lhaus', 'schieflast', 'skelett', 'einzelsaeule'].map(h => ({ id: 'heil_' + h, haus: h, ticks: 600, a: [] })),
  { id: 'mitte', haus: 'wohnhaus', ticks: 1500, a: [B(10, 8, 1, 3, 500, 9)] },
  { id: 'mitte_decke', haus: 'wohnhaus', ticks: 1500, a: [B(10, 5, 5, 5, 400, 7)] },
  { id: 'stein_um_stein', haus: 'wohnhaus', ticks: 2000, a: [...[1, 2, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14].map((x, i) => E(10 + 15 * i, [x, x, 1, 1, 1, 1])), ...[2, 3, 4, 5, 6, 7, 8, 9].map((z, i) => E(190 + 15 * i, [1, 1, 1, 1, z, z]))] },
  { id: 'ordnung_a', haus: 'wohnhaus', ticks: 2000, a: ['vl', 'vr', 'hr', 'hl'].map((k, i) => E(10 + 120 * i, ECKE[k])) },
  { id: 'ordnung_b', haus: 'wohnhaus', ticks: 2000, a: ['hl', 'hr', 'vr', 'vl'].map((k, i) => E(10 + 120 * i, ECKE[k])) },
  { id: 'ordnung_zugleich', haus: 'wohnhaus', ticks: 2000, a: ['vl', 'vr', 'hr', 'hl'].map(k => E(10, ECKE[k])) },
  { id: 'dach_stuetze', haus: 'wohnhaus', ticks: 1500, a: [E(10, [1, 1, 6, 9, 1, 10]), E(10, [2, 7, 6, 9, 1, 1])] },
  { id: 'dach_treffer', haus: 'wohnhaus', ticks: 1500, a: [B(10, 10, 11, 6, 300, 5)] },
  { id: 'l_gelenk', haus: 'lhaus', ticks: 1500, a: [E(10, [6, 8, 0, 2, 5, 6])] },
  { id: 'l_fluegel', haus: 'lhaus', ticks: 1500, a: [E(10, [12, 14, 0, 2, 1, 5])] },
  { id: 'l_kehle_spreng', haus: 'lhaus', ticks: 1500, a: [B(10, 6, 1, 5, 500, 7), B(150, 14, 1, 3, 500, 7)] },
  { id: 'schief_nah', haus: 'schieflast', ticks: 1500, a: [E(10, [2, 2, 0, 1, 2, 9])] },
  { id: 'schief_fern', haus: 'schieflast', ticks: 1500, a: [E(10, [13, 13, 0, 3, 2, 9])] },
  { id: 'schief_auflast', haus: 'schieflast', ticks: 1500, a: [[10, 'AUFLAST', [2, 5, 9, 9, 3, 8], 160, 255]] },
  { id: 'skelett_folge', haus: 'skelett', ticks: 1500, a: [[2, 1], [2, 5], [2, 9], [7, 1]].map(([x, z], i) => E(10 + 200 * i, [x, x + 1, 0, 1, z, z + 1])) },
  { id: 'skelett_mitte', haus: 'skelett', ticks: 1500, a: [E(10, [7, 8, 0, 1, 5, 6])] },
  { id: 'skelett_schaden', haus: 'skelett', ticks: 1500, a: [B(10, 2, 1, 9, 600, 4), B(100, 7, 0, 5, 400, 4), E(190, [12, 12, 0, 2, 9, 11]), B(280, 3, 2, 5, 300, 4)] },
  { id: 'halbe_wand', haus: 'wohnhaus', ticks: 1500, a: [E(10, [1, 1, 0, 3, 1, 10])] },
  { id: 'zwei_waende', haus: 'wohnhaus', ticks: 1500, a: [E(10, [1, 14, 0, 1, 1, 1]), E(10, [1, 14, 0, 1, 10, 10])] },
  { id: 'saeule_dauer', haus: 'einzelsaeule', ticks: 600, a: [[10, 'AUFLAST', [1, 1, 2, 2, 1, 1], 60 * 16, 255]] },
  { id: 'saeule_stoss', haus: 'einzelsaeule', ticks: 300, a: [[10, 'AUFLAST', [1, 1, 2, 2, 1, 1], 45 * 16, 5]] },
  { id: 'ecke_weg', haus: 'wohnhaus', ticks: 1500, a: [E(10, [1, 4, 0, 1, 1, 4])] },
  { id: 'ecke_gross', haus: 'wohnhaus', ticks: 1500, a: [E(10, [1, 7, 0, 2, 1, 6])] },
];
export const R = { XM, XP, ZM, ZP, UNTEN, OBEN };
// Szenen, die auch in den anderen Profilen laufen
export const KLEINE = ['heil_klein', 'klein_seite'];
