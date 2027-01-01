"""Prueft Klaenge mit Zahlen und zeichnet Spektrogramme.  pruefen.py ORDNER_MIT_WAV BILD.png [bericht.csv]"""
import csv, glob, os, sys, wave
import numpy as np
from scipy import signal


def lies(p):
    with wave.open(p) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float) / 32768
        k = w.getnchannels(); return x.reshape(-1, k).sum(1) / k ** .5, w.getframerate()     # Stereo: Leistungen addieren wie BS.1770


def k_filter(x, sr):
    """Hoerkurve nach ITU-R BS.1770, fuer jede Abtastrate gerechnet."""
    def biquad(f0, g, q, art):
        k = np.tan(np.pi * f0 / sr)
        if art == 'regal':
            vh = 10 ** (g / 20); vb = vh ** .4996667741545416; a0 = 1 + k / q + k * k
            return [(vh + vb * k / q + k * k) / a0, 2 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0]
        a0 = 1 + k / q + k * k; return [1, -2, 1], [1, 2 * (k * k - 1) / a0, (1 - k / q + k * k) / a0]
    if sr >= 8000: x = signal.lfilter(*biquad(min(1681.97, sr * .4), 3.99984385, .7071752, 'regal'), x)
    return signal.lfilter(*biquad(38.13547, 0, .5003270, 'hoch'), x)


def lautheit(x, sr, fenster=.1):
    """Groesste Lautheit in einem Fenster von 100 ms, in LUFS (mono)."""
    y = k_filter(np.r_[np.zeros(sr // 10), x, np.zeros(sr // 10)], sr) ** 2
    n = int(fenster * sr); c = np.cumsum(np.r_[0, y])
    return -.691 + 10 * np.log10(np.max(c[n:] - c[:-n]) / n + 1e-12)


def werte(x, sr, schleife=False):
    e = {'dauer_s': len(x) / sr, 'spitze_db': 20 * np.log10(np.max(np.abs(x)) + 1e-9), 'laut_lufs': lautheit(x, sr)}
    e['gleich'] = np.mean(x)
    voll = np.abs(x) >= .9999; e['anschlag'] = int(np.sum(voll))      # Uebersteuerung: Werte am Anschlag
    e['anfang'] = abs(x[0]); e['ende'] = np.max(np.abs(x[-3:]))
    if schleife:                                                      # Sprung an der Naht gegen uebliche Spruenge
        d = np.abs(np.diff(x)); e['naht'] = abs(x[0] - x[-1]) / (np.percentile(d, 99) + 1e-9)
        r = np.sqrt(np.convolve(x * x, np.ones(sr // 10) / (sr // 10), 'valid')); e['schwank_db'] = 20 * np.log10(r.max() / r.min())
    f = np.fft.rfftfreq(len(x), 1 / sr); p = np.abs(np.fft.rfft(x)) ** 2; s = p.sum()
    for n, a, b in (('bis120', 0, 120), ('120_500', 120, 500), ('500_2k', 500, 2000), ('ab2k', 2000, 1e9)):
        e[n] = 100 * p[(f >= a) & (f < b)].sum() / s
    # kleiner Lautsprecher: unter 200 Hz faellt er steil ab
    hp = signal.butter(4, 200, 'high', fs=sr, output='sos'); e['klein_db'] = lautheit(signal.sosfilt(hp, x), sr) - e['laut_lufs']
    return e


def bogen(dateien, bild, sp=6, bis=11025):
    import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    ze = -(-len(dateien) // sp); fig, ax = plt.subplots(2 * ze, sp, figsize=(3.2 * sp, 3.1 * ze), gridspec_kw={'height_ratios': [1, 2.4] * ze}, squeeze=False)
    for a in ax.flat: a.axis('off')
    for i, p in enumerate(dateien):
        x, sr = lies(p); z, s = 2 * (i // sp), i % sp; a, b = ax[z][s], ax[z + 1][s]
        a.axis('on'); b.axis('on'); t = np.arange(len(x)) / sr
        a.plot(t, x, lw=.4, color='#134'); a.set_ylim(-1, 1); a.set_xlim(0, t[-1]); a.set_xticks([]); a.set_yticks([])
        a.set_title(os.path.basename(p)[:-4], fontsize=9, pad=2)
        w = min(512, len(x) // 4); f, tt, q = signal.spectrogram(np.r_[np.zeros(w // 2), x, np.zeros(w // 2)], sr, nperseg=w, noverlap=w * 3 // 4, nfft=1024, mode='magnitude')
        q = 20 * np.log10(q + 1e-7); b.pcolormesh(tt, f, q, vmin=q.max() - 65, vmax=q.max(), cmap='magma', shading='auto', rasterized=True)
        b.set_yscale('symlog', linthresh=500); b.set_ylim(30, min(bis, sr / 2)); b.set_yticks([100, 300, 1000, 3000, 10000][:4 if sr < 20000 else 5]); b.set_yticklabels(['100', '300', '1k', '3k', '10k'][:4 if sr < 20000 else 5], fontsize=6); b.tick_params(axis='x', labelsize=6)
    fig.tight_layout(pad=.4); fig.savefig(bild, dpi=80); plt.close(fig)


if __name__ == '__main__':
    d = sorted(glob.glob(sys.argv[1] + '/*.wav')); zeilen = []
    for p in d:
        n = os.path.basename(p)[:-4]; e = werte(*lies(p), n.split('__')[0] in ('staub', 'feuer', 'rieseln_kreis'))
        zeilen.append({'klang': n, **{k: round(float(v), 4 if k in ('anfang', 'ende', 'gleich') else 2) for k, v in e.items()}})
    felder = list(dict.fromkeys(k for z in zeilen for k in z))
    if len(sys.argv) > 3:
        with open(sys.argv[3], 'w', newline='') as o:
            w = csv.DictWriter(o, felder); w.writeheader(); w.writerows(zeilen)
    print(f"{'Klang':18}" + ''.join(f'{k[:9]:>10}' for k in felder[1:]))
    for z in zeilen: print(f"{z['klang']:18}" + ''.join(f"{z.get(k, ''):>10}" for k in felder[1:]))
    if sys.argv[2] != '-': bogen(d, sys.argv[2])
