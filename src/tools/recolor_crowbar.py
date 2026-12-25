"""DP crowbar, recoloured to Black Mesa colours: black top stays, yellow -> red."""
import sys, os, colorsys
sys.path.insert(0, os.path.dirname(__file__))
from mdl import load, textures, texpixels
def run(path):
    d = load(path); n = 0
    for t in textures(d):
        if 'crowbar' not in t['name'].lower(): continue
        o = t['index'] + t['w']*t['h']; pal = bytearray(d[o:o+768])
        for i in range(256):
            r, g, b = pal[i*3:i*3+3]
            h, s, v = colorsys.rgb_to_hsv(r/255, g/255, b/255)
            if 0.07 < h < 0.20 and s > 0.30 and v > 0.15:   # yellow / orange paint
                k = v / 0.85
                pal[i*3:i*3+3] = bytes([min(255, int(178*k)), min(255, int(28*k)), min(255, int(22*k))])
        d[o:o+768] = pal; n += 1
    open(path, 'wb').write(d); print(path, n, 'textures')
for p in sys.argv[1:]: run(p)
