// Regel Absperrband wie lv_baustelle und lv_sauber in level.c; LV_DRAUSSEN=999 schaltet sie ab.
// Sterne aus einem Lauf, wie im Spiel. draussen: Anteil des Schutts in %, der ausserhalb der Baustelle liegt.
export const RAND = +(process.env.LV_RAND ?? 1), DRAUSSEN = +(process.env.LV_DRAUSSEN ?? 40);
export function baustelle(l) { const [hx, , hz] = l.kasten; return [[hx[0] - RAND, hx[1] + RAND, hz[0] - RAND, hz[1] + RAND], ...l.sand]; }
export function draussen(l, e) {
  const B = baustelle(l), dx = l.p === 'SNES' ? 0 : l.kx, dz = l.p === 'SNES' ? 0 : l.kz; let a = 0, g = 0;
  for (const [x, z, m] of e.schutt ?? []) { g += m; if (!B.some(b => x - dx >= b[0] && x - dx <= b[1] && z - dz >= b[2] && z - dz <= b[3])) a += m; }
  return g ? Math.ceil(a * 100 / g) : 0;
}
export const sterne = (l, e) => e.gef < l.T.ziel || e.nb * 10 > l.nbZellen.size || !e.ruht ? 0 : 1 + (e.kosten <= l.T.sparsam ? 1 : 0) + (!e.nb && draussen(l, e) <= DRAUSSEN ? 1 : 0);
