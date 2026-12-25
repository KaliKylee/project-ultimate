#!/usr/bin/env python3
"""Female scientists that live next to the male ones (Project: Ultimate).

  make_fscientist.py IN_DIR GAME_DIR [MALE_SCIENTIST_SOUND_DIR]

IN_DIR holds female_scientist.mdl (f_scientist_low_for_hl1 v2 by Eye oh the
Aist) and voice/hq + voice/lq (HL:VR female scientists voice pack, which
replaces sound/scientist/*.wav). Everything is renamed so nothing replaces
Half-Life's own scientist:

  models/fscientist.mdl        the model, internal name and voice events renamed
  sound/fscientist/*.wav       her voice (hq downmixed to 22 kHz mono, lq fallback)
  sound/sentences.txt          + FSC_* copies of every SC_* scientist line
  sound/captions.txt           + FSC_* captions (profile "fs")
  sound/captions_profiles.txt  + fs colour
"""
import os, re, struct, subprocess, sys

IN, GAME = sys.argv[1], sys.argv[2]
MALE = sys.argv[3] if len(sys.argv) > 3 else None
T = os.path.dirname(os.path.abspath(__file__))

def loudness(path):
    """mean and peak volume in dB"""
    r = subprocess.run(['ffmpeg', '-hide_banner', '-nostats', '-i', path, '-af', 'volumedetect', '-f', 'null', '-'],
                       capture_output=True, text=True).stderr
    mean = re.search(r'mean_volume: (-?[0-9.]+) dB', r)
    peak = re.search(r'max_volume: (-?[0-9.]+) dB', r)
    return (float(mean.group(1)) if mean else None, float(peak.group(1)) if peak else None)
SND = os.path.join(GAME, 'sound')
FDIR = os.path.join(SND, 'fscientist')
os.makedirs(FDIR, exist_ok=True)

# ---- voice -------------------------------------------------------------
have = {}
for q in ('lq', 'hq'):  # hq wins
    d = os.path.join(IN, 'voice', q)
    for f in os.listdir(d):
        if f.lower().endswith('.wav'):
            have[f.lower()] = (q, os.path.join(d, f))
# The pack is mixed 10-13 dB quieter than Half-Life's voices: every line is
# brought up to the loudness of the male scientist's same line (-18 dB mean
# when there is none), with a limiter so nothing clips.
VERSION = 'loud2'
for name, (q, src) in sorted(have.items()):
    dst = os.path.join(FDIR, name)
    os.makedirs(os.path.join(IN, '.built'), exist_ok=True)
    stamp = os.path.join(IN, '.built', name + '.' + VERSION)
    if os.path.exists(dst) and os.path.exists(stamp) and os.path.getmtime(dst) >= os.path.getmtime(src):
        continue
    target = -18.0
    if MALE:
        mp = os.path.join(MALE, name)
        if not os.path.exists(mp):
            cand = [f for f in os.listdir(MALE) if f.lower() == name]
            mp = os.path.join(MALE, cand[0]) if cand else None
        if mp:
            m, _ = loudness(mp)
            if m is not None:
                target = max(m, -24.0)
    mean, peak = loudness(src)
    gain = 0.0 if mean is None else max(0.0, min(target - mean, 20.0))
    af = 'volume=%.1fdB,alimiter=limit=0.95:level=disabled' % gain
    args = ['ffmpeg', '-v', 'error', '-y', '-i', src, '-af', af, '-ac', '1', '-c:a', 'pcm_s16le', '-map_metadata', '-1', '-fflags', '+bitexact']
    if q == 'hq':
        args += ['-ar', '22050']
    subprocess.run(args + [dst], check=True)
    open(stamp, 'w').close()
voice = {n[:-4] for n in have}
print('voice files', len(voice))

# ---- model ------------------------------------------------------------
d = bytearray(open(os.path.join(IN, 'female_scientist.mdl'), 'rb').read())
assert d[:4] == b'IDST'
name = b'fscientist.mdl'
d[8:72] = name + b'\0' * (64 - len(name))
numseq, seqindex = struct.unpack_from('<ii', d, 164)
patched = kept = 0
for i in range(numseq):
    b = seqindex + i * 176
    numev, evi = struct.unpack_from('<ii', d, b + 32 + 16)
    for e in range(numev):
        o = evi + e * 76 + 12
        opt = bytes(d[o:o + 64]).split(b'\0')[0].decode('latin1')
        m = re.match(r'^(\*?)scientist/(.+?)(\.wav)?$', opt, re.I)
        if not m:
            continue
        stem = m.group(2).lower()
        if stem in voice:
            new = ('%sfscientist/%s.wav' % (m.group(1), stem)).encode()
            assert len(new) < 64
            d[o:o + 64] = new + b'\0' * (64 - len(new))
            patched += 1
        else:
            kept += 1
mdl = os.path.join(GAME, 'models', 'fscientist.mdl')
open(mdl, 'wb').write(d)
print('model events renamed', patched, 'kept male', kept)
# a blank head (neck stump) option in the heads body part, so her head can
# come off like the male scientists' (ultimate_gore looks for "headless")
# the neck gets the male scientist's bloody stump texture (Delta Particles headless.bmp)
male_mdl = os.path.join(GAME, 'models', 'scientist.mdl')
subprocess.run([sys.executable, os.path.join(T, 'make_headless.py'), mdl, mdl, 'Bip01 Head', '1', male_mdl, 'headless.bmp'], check=True)

# ---- sentences --------------------------------------------------------
sp = os.path.join(SND, 'sentences.txt')
lines = open(sp, encoding='latin1').read().splitlines()
lines = [l for l in lines if not l.startswith('FSC_') and l != '// Project: Ultimate - female scientists']
out = []
made = set()
for l in lines:
    m = re.match(r'^(SC_\S+)\s+(scientist/.*)$', l)
    if not m or len(m.group(1)) + 1 >= 16:
        continue
    words = m.group(2).split()
    ok = True
    for w in words:
        stem = re.sub(r'\(.*?\)', '', w).split('/')[-1].rstrip(',.').lower()
        if stem and stem not in voice:
            ok = False
    if not ok:
        continue
    out.append('F%s f%s' % (m.group(1), m.group(2)))
    made.add('F' + m.group(1))
with open(sp, 'w', encoding='latin1', newline='\r\n') as f:
    f.write('\n'.join(lines + ['// Project: Ultimate - female scientists'] + out) + '\n')
print('female sentences', len(out))

# ---- captions ---------------------------------------------------------
cp = os.path.join(SND, 'captions.txt')
if os.path.exists(cp):
    lines = open(cp, encoding='utf-8', errors='replace').read().splitlines()
    lines = [l for l in lines if not l.startswith('FSC_')]
    out = []
    for l in lines:
        m = re.match(r'^(SC_\S+)(\s.*?)\bsc\b(\s.*)$', l)
        if m and 'F' + m.group(1) in made:
            out.append('F%s%sfs%s' % (m.group(1), m.group(2), m.group(3)))
    open(cp, 'w', encoding='utf-8').write('\n'.join(lines + [''] + out) + '\n')
    pp = os.path.join(SND, 'captions_profiles.txt')
    prof = open(pp, encoding='utf-8').read()
    if not re.search(r'^fs ', prof, re.M):
        prof = prof.rstrip('\n') + '\n\n// Female scientist\nfs 255 205 225\n'
        open(pp, 'w', encoding='utf-8').write(prof)
    print('female captions', len(out))
