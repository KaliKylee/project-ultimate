#!/usr/bin/env python3
"""Turn Half-Life male scientist lines into the female scientist's voice.

  fsc_voiceconv.py MALE_SCIENTIST_DIR FEMALE_SCIENTIST_DIR OUT_DIR in.wav [in.wav ...]

No neural network. The two voice packs say the same lines (same file names),
a parallel corpus:
 1. WORLD analysis (pyworld): pitch, spectral envelope, aperiodicity;
    envelopes as 40th-order mel-cepstra (pysptk).
 2. Male and female frames of every shared line lined up with DTW (twice:
    the second pass aligns the first conversion, which lines up better).
 3. A joint 32-mixture GMM maps male -> female spectra (MMSE).
 4. Frame selection (like kNN-VC): every converted frame is replaced by the
    average of the 4 closest frames she really recorded, envelope and
    breathiness both - her real voice texture instead of a smoothed guess.
 5. Pitch moved into her range (log-F0 mean/std), her loudness, WORLD resynthesis.
Model cache: $VC_CACHE (default OUT_DIR/.vc_model.npz).
"""
import os, sys, glob, subprocess, numpy as np, pyworld, pysptk, numba
from sklearn.mixture import GaussianMixture
from sklearn.neighbors import NearestNeighbors
FS, ORDER, ALPHA, FP, K = 22050, 40, 0.455, 5.0, 4
M, F, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(OUT, exist_ok=True)
HOLD = set(os.environ.get('VC_HOLDOUT', '').split(',')) - {''}

def load(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', path, '-ac', '1', '-ar', str(FS), '-f', 'f64le', '-'], capture_output=True).stdout
    return np.frombuffer(raw, np.float64).copy()
def analyse(x):
    f0, t = pyworld.harvest(x, FS, frame_period=FP, f0_floor=60, f0_ceil=650)
    sp = pyworld.cheaptrick(x, f0, t, FS); ap = pyworld.d4c(x, f0, t, FS)
    return f0, sp, ap, pysptk.sp2mc(sp, ORDER, ALPHA), pyworld.code_aperiodicity(ap, FS)
def speech(mc): return mc[:, 0] > mc[:, 0].max() - 7
@numba.njit(cache=True)
def _dtw(d):
    n, m = d.shape
    D = np.full((n + 1, m + 1), np.inf); D[0, 0] = 0.0
    for i in range(1, n + 1):
        for j in range(1, m + 1):
            D[i, j] = d[i - 1, j - 1] + min(D[i - 1, j], D[i, j - 1], D[i - 1, j - 1])
    i, j = n, m; pi = []; pj = []
    while i > 0 and j > 0:
        pi.append(i - 1); pj.append(j - 1)
        a, b, c = D[i - 1, j - 1], D[i - 1, j], D[i, j - 1]
        if a <= b and a <= c: i -= 1; j -= 1
        elif b <= c: i -= 1
        else: j -= 1
    return np.array(pi[::-1]), np.array(pj[::-1])
def dtw(a, b):
    return _dtw(((a[:, None, :] - b[None, :, :]) ** 2).sum(-1))

class GMMMap:
    def __init__(s, w, mu, cov):
        s.w, s.mu, s.cov = w, mu, cov; D = ORDER
        s.A = np.array([cov[k, D:, :D] @ np.linalg.inv(cov[k, :D, :D]) for k in range(len(w))])
        s.ix = np.array([np.linalg.inv(cov[k, :D, :D]) for k in range(len(w))])
        s.ld = np.array([np.linalg.slogdet(cov[k, :D, :D])[1] for k in range(len(w))])
    def __call__(s, x):
        D = ORDER; lp = []
        for k in range(len(s.w)):
            d = x - s.mu[k, :D]
            lp.append(np.log(s.w[k]) - 0.5 * (s.ld[k] + np.einsum('ij,jk,ik->i', d, s.ix[k], d)))
        lp = np.array(lp).T; lp -= lp.max(1, keepdims=True); p = np.exp(lp); p /= p.sum(1, keepdims=True)
        y = np.zeros_like(x)
        for k in range(len(s.w)):
            y += p[:, k:k + 1] * (s.mu[k, D:] + (x - s.mu[k, :D]) @ s.A[k].T)
        return y

cache = os.environ.get('VC_CACHE', os.path.join(OUT, '.vc_model.npz'))
if os.path.exists(cache) and not HOLD:
    z = np.load(cache); globals().update({k: z[k] for k in z.files})
else:
    names = sorted(set(os.path.basename(p).lower() for p in glob.glob(M + '/*.wav')) & set(os.path.basename(p).lower() for p in glob.glob(F + '/*.wav')))
    data = []; mf0 = []; ff0 = []; pool_mc = []; pool_ap = []
    for nm in names:
        if nm in HOLD: continue
        try: xm, xf = load(os.path.join(M, nm)), load(os.path.join(F, nm))
        except Exception: continue
        if min(len(xm), len(xf)) < FS * 0.5 or max(len(xm), len(xf)) > FS * 9: continue
        f0m, _, _, mcm, _ = analyse(xm); f0f, _, _, mcf, apf = analyse(xf)
        mf0 += list(np.log(f0m[f0m > 0])); ff0 += list(np.log(f0f[f0f > 0]))
        sm, sf = speech(mcm), speech(mcf)
        if sm.sum() < 20 or sf.sum() < 20: continue
        pool_mc.append(mcf[sf]); pool_ap.append(apf[sf])
        data.append((mcm[sm, 1:], mcf[sf, 1:]))
    print('pairs', len(data), file=sys.stderr)
    def joint(conv=None):
        J = []
        for a, b in data:
            q = conv(a) if conv else a
            i, j = dtw(q, b); J.append(np.hstack([a[i], b[j]]))
        J = np.concatenate(J); rng = np.random.RandomState(0)
        return J[rng.choice(len(J), min(len(J), 80000), replace=False)]
    g = GaussianMixture(32, covariance_type='full', max_iter=100, random_state=0, reg_covar=1e-3).fit(joint())
    g2 = GaussianMixture(32, covariance_type='full', max_iter=100, random_state=0, reg_covar=1e-3).fit(joint(GMMMap(g.weights_, g.means_, g.covariances_)))
    w, mu, cov = g2.weights_, g2.means_, g2.covariances_
    lfm, lfs, lmm, lms = np.mean(ff0), np.std(ff0), np.mean(mf0), np.std(mf0)
    pmc, pap = np.concatenate(pool_mc), np.concatenate(pool_ap)
    if not HOLD:
        np.savez(cache, w=w, mu=mu, cov=cov, lfm=lfm, lfs=lfs, lmm=lmm, lms=lms, pmc=pmc, pap=pap)
gmm = GMMMap(w, mu, cov)
nn = NearestNeighbors(n_neighbors=K).fit(pmc[:, 1:])

def convert(x, select=True):
    f0, sp, ap, mc, cap = analyse(x)
    y = gmm(mc[:, 1:])
    if select:
        _, idx = nn.kneighbors(y)
        y = pmc[idx, 1:].mean(1)
        cap2 = pap[idx].mean(1)
        sil = ~speech(mc)                      # keep the source's own breath/noise in silences
        cap2[sil] = cap[sil]
        # light smoothing over 3 frames (no flutter between picked frames)
        y = np.vstack([y[:1], (y[:-2] + 2 * y[1:-1] + y[2:]) / 4, y[-1:]])
        ap = pyworld.decode_aperiodicity(np.ascontiguousarray(cap2), FS, (sp.shape[1] - 1) * 2)
    out_mc = np.hstack([mc[:, :1], y])
    nf0 = np.where(f0 > 0, np.exp((np.log(np.maximum(f0, 1)) - lmm) / lms * lfs + lfm), 0)
    nf0 = np.where(nf0 > 0, np.clip(nf0, 140, 420), 0)
    sp2 = pysptk.mc2sp(np.ascontiguousarray(out_mc), ALPHA, (sp.shape[1] - 1) * 2)
    wav = pyworld.synthesize(nf0, sp2, np.ascontiguousarray(ap), FS, FP)
    return wav / (np.abs(wav).max() + 1e-9) * 0.9, out_mc

def save(wav, dst):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f64le', '-ar', str(FS), '-ac', '1', '-i', '-', '-af', 'highpass=f=90,loudnorm=I=-18:TP=-2:LRA=9', '-ar', str(FS), '-ac', '1', '-c:a', 'pcm_s16le', dst], input=wav.astype(np.float64).tobytes())

if os.environ.get('VC_EVAL'):
    def mcd(a, b):
        i, j = dtw(a, b); return np.mean((10 / np.log(10)) * np.sqrt(2 * ((a[i] - b[j]) ** 2).sum(1)))
    for nm in sorted(HOLD):
        xf = load(os.path.join(F, nm)); _, _, _, mcf, _ = analyse(xf); tgt = mcf[speech(mcf), 1:]
        xm = load(os.path.join(M, nm)); _, _, _, mcm, _ = analyse(xm)
        r = [mcd(gmm(mcm[speech(mcm), 1:]), tgt)]
        for sel in (True,):
            wav, _ = convert(xm, sel); _, _, _, mcc, _ = analyse(wav); r.append(mcd(mcc[speech(mcc), 1:], tgt))
            save(wav, os.path.join(OUT, 'eval_' + nm))
        print(nm, 'gmm %.2f  selected+resynth %.2f' % tuple(r))
    sys.exit()
for path in sys.argv[4:]:
    wav, _ = convert(load(path))
    dst = os.path.join(OUT, os.path.basename(path).lower()); save(wav, dst)
    print('converted', dst)
