// Plaene fuer den Piloten "Zu Fuss" (quelle/zf_pilot.c). Orte in Bloecken. ziele x y z: ansehen, bis das Zielkreuz auf dem Block liegt. Wege: zufuss_wege.mjs
import {plan} from './zufuss_wege.mjs';
const sieg = {zf_urteil: 1, zf_neu_sterne: 7, zf_tot: 0, zf_plan_irr: 0};
export const plaene = {
  // je Haus der Loesungsweg A: hinein, Ladungen von Hand, hinaus hinter die Saecke, zuenden: drei Sterne, die Figur lebt
  // Drinnen zuenden und stehenbleiben. Der staerkste Augenblick des Spiels, darum dicht bebildert. Wohnhaus: hinterer Raum, Mauer dazwischen. Lagerhaus: hinter der mittleren Stuetze. Kirche: im Schiff
  innen2: {haus: 2, ende: 5400, von: 2700, abstand: 50, messen: [['stehen', 1500, 2700], ['sturz', 2780, 4900]], plan: plan(2, 'A', {nach: [11, 17.5], bleibt: [['schau', -145, 5], ['halte', 'Z', 40], ['warte', 3000]]}), soll: {zf_tot: 1, zf_neu_sterne: 0}, bilder: [1200, 2650, 2760, 2850, 3000, 3100, 3200, 3350, 3500, 3700, 3900, 3940, 3980, 4060, 4140, 4400]},
  innen1: {haus: 1, ende: 3300, messen: [['stehen', 900, 1900], ['sturz', 2500, 3060]], von: 1950, abstand: 40, plan: plan(1, 'A', {nach: [12, 16.5], bleibt: [['schau', 180, 5], ['halte', 'Z', 40], ['warte', 3000]]}), soll: {zf_urteil: 1, zf_tot: 0}, bilder: [700, 1000, 2100, 2480, 2540, 2620, 2700, 2780, 2860, 2940, 3020]},
  innen5: {haus: 5, ende: 3900, messen: [['stehen', 1500, 2700], ['sturz', 2940, 3860]], von: 2300, abstand: 40, plan: plan(5, 'A', {nach: [10, 18.5], bleibt: [['schau', 172, 8], ['halte', 'Z', 40], ['warte', 3000]]}), soll: {zf_tot: 1, zf_neu_sterne: 0}, bilder: [1200, 2000, 2800, 2960, 3040, 3120, 3200, 3240, 3280, 3320, 3360, 3400, 3440, 3480, 3520, 3600, 3700]},
  innen4: {haus: 4, ende: 3900, messen: [['sturz', 2300, 3860]], von: 2000, abstand: 40, plan: plan(4, 'A', {nach: [4, 7], bleibt: [['schau', -60, 5], ['halte', 'Z', 40], ['warte', 3000]]}), soll: {zf_tot: 0}, bilder: [1100, 1500, 2200, 2280, 2320, 2400, 2560, 2640, 2760, 2840, 2960, 3080, 3200, 3320, 3440, 3560, 3680, 3800]},
  // Nur mit dem Hammer, von innen: ein Block nach dem anderen aus den Pfeilern. Es knarrt immer lauter; wer bleibt, wird verschuettet
  hammer2: {haus: 2, ende: 6000, von: 1000, abstand: 100, plan: plan(2, 'Y', {nach: [11, 14], bleibt: [['schau', 180, 5], ['warte', 3000]]}), soll: {zf_tot: 1, zf_neu_sterne: 0}, bilder: [900, 1150, 1400, 1800, 2400, 3000, 3600, 4000, 4400, 4700, 4800, 4850, 4900, 4950, 5000, 5100, 5300, 5600]},
  // Nur die zwei Pfeiler gesprengt, drinnen geblieben: es knarrt, rieselt, reisst. Kann man lesen, woher die Gefahr kommt?
  warn2: {haus: 2, ende: 4200, von: 1900, abstand: 60, plan: plan(2, 'P', {nach: [11, 17.5], bleibt: [['schau', -145, 5], ['halte', 'Z', 40], ['warte', 1300], ['schau', 0, 0], ['warte', 3000]]}), soll: {zf_tot: 0}, bilder: [1100, 2240, 2300, 2400, 2600, 2900, 3100, 3300, 3600, 4000]},
  // Lunte drinnen anstecken, dann rennen
  flucht2: {haus: 2, ende: 5200, von: 1500, abstand: 90, plan: plan(2, 'A', {lunte: true}), soll: {zf_urteil: 1, zf_neu_sterne: 7, zf_tot: 0}, bilder: [1300, 1700, 2100, 2500, 2700, 2900, 3000, 3200, 3400, 3600, 3900, 4200, 4600]},
  // Nach der Zuendung auf die Regie umschalten
  regie2: {haus: 2, ende: 4500, von: 1900, abstand: 60, plan: plan(2, 'A', {nachher: [['warte', 90], ['halte', 'RECHTS'], ['warte', 3000]]}), soll: {zf_urteil: 1, zf_neu_sterne: 7, zf_tot: 0}, bilder: [1700, 2000, 2200, 2300, 2500, 2700, 2900, 3100, 3300, 3600, 4000]},
  // Gewonnen, noch einmal hinein, die Truemmer ansehen
  besuch4: {haus: 4, ende: 5400, von: 2900, abstand: 60, plan: plan(4, 'A', {nachher: [['ergebnis'], ['warte', 200], ['halte', 'RECHTS'], ['warte', 30], ['gehe', 7.5, -5], ['gehe', 7.5, -3], ['gehe', 0, 4.5], ['gehe', .5, 11.5], ['gehe', 5, 13], ['schau', -90, 4], ['warte', 100], ['schau', -60, -18], ['warte', 100]]}), soll: {zf_urteil: 1, zf_neu_sterne: 7}, bilder: [3500, 4000, 4300, 4500, 4650, 4800, 4900, 5000, 5150, 5300]},
  ...Object.fromEntries([1, 2, 3, 4, 5, 6].map(n => ['h' + n, {haus: n, ende: 5400, plan: plan(n, 'A'), soll: {zf_haus: n - 1, ...sieg}, bilder: [400, 600, 800, 1000, 1200, 1400, 1700, 2000, 2200, 2400, 2600, 2800, 3000, 3200, 3600, 4200]}])),
};
