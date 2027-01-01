"""Wertet Aufnahmen aus den Emulatoren aus.
aufnahme.py klaenge|verlauf EIN.(raw|wav) BILD.png [rate] [Startsekunde] [Bilder je Sekunde]"""
import sys, wave
import numpy as np
from scipy import signal
from pruefen import lautheit
from satz import SATZ


def lade(p, rate=None):
    if p.endswith('.wav'):
        with wave.open(p) as w: x = np.frombuffer(w.readframes(w.getnframes()), '<i2'); rate, k = w.getframerate(), w.getnchannels()
    else: x = np.fromfile(p, '<i2'); k = 2
    return x.reshape(-1, k) / 32768, int(rate)


def bild(x, sr, ziel, titel):
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    m = x.sum(1) / 2 ** .5; f, t, q = signal.spectrogram(m, sr, nperseg=2048, noverlap=1024, mode='magnitude'); k = f < 12000; q = 20 * np.log10(q[k] + 1e-7)
    fig, (a, b) = plt.subplots(2, 1, figsize=(18, 7), sharex=True, gridspec_kw={'height_ratios': [1, 2.5]})
    s = max(1, len(m) // 20000); n = len(m) // s * s; y = m[:n].reshape(-1, s); a.fill_between(np.arange(len(y)) * s / sr, y.min(1), y.max(1), color='#134', lw=0); a.set_ylim(-1.1, 1.1); a.set_title(titel)
    b.pcolormesh(t, f[k], q, vmin=q.max() - 75, vmax=q.max(), cmap='magma', rasterized=True); b.set_yscale('symlog', linthresh=400); b.set_ylim(30, 12000); b.set_yticks([60, 150, 400, 1000, 3000, 10000]); b.set_yticklabels(['60', '150', '400', '1k', '3k', '10k'])
    fig.tight_layout(); fig.savefig(ziel, dpi=75)


def main():
    art, ein, ziel = sys.argv[1:4]; x, sr = lade(ein, float(sys.argv[4]) if len(sys.argv) > 4 else None)
    hz = float(sys.argv[6]) if len(sys.argv) > 6 else 60.0988
    m = x.sum(1) / 2 ** .5; laut = np.flatnonzero(np.abs(m) > .003); an = float(sys.argv[5]) if len(sys.argv) > 5 else laut[0] / sr
    print(f'{len(x) / sr:.1f} s, erster Ton bei {laut[0] / sr:.2f} s, Spitze {np.abs(x).max():.3f}, am Anschlag {int((np.abs(x) > .9995).sum())} Werte')
    if art == 'klaenge':
        for i, s in enumerate(SATZ):
            a = int((an + i * 160 / hz) * sr); y = m[max(0, a - 200):a + int(155 / hz * sr)]
            if len(y) < sr // 4: break
            e = np.flatnonzero(np.abs(y) > .003); d = (e[-1] - e[0]) / sr if len(e) else 0
            sp = np.abs(np.diff(y)); print(f'{s[0]:16} laut {lautheit(y, sr):6.1f} Ziel {s[3]:4}  Abstand {lautheit(y, sr) - s[3]:+5.1f}  Spitze {np.abs(y).max():.2f}  Dauer {d:5.2f} s')
    else:
        w = sr; from pruefen import k_filter
        y = k_filter(m, sr) ** 2; n = len(y) // w; print('LUFS je Sekunde:', *[f'{-.691 + 10 * np.log10(y[i * w:(i + 1) * w].mean() + 1e-12):.0f}' for i in range(n)])
        print(f'gesamt {-.691 + 10 * np.log10(y.mean() + 1e-12):.1f} LUFS')
    if ziel != '-': bild(x, sr, ziel, ein.split('/')[-1])


main()
