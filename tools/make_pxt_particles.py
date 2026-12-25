#!/usr/bin/env python3
"""Particle textures and impact effects for the merged PrimeXT renderer.

PrimeXT's effects.txt refers to textures (gfx/particles/spark.dds...) that are
not in its source data; this writes simple procedural ones as TGA, points the
effects at them, and adds the bullet-impact effects Project: Ultimate used to
get from Trinity's particle clusters (concrete/dirt/wood/glass/snow/water).
usage: make_pxt_particles.py <primext effects.txt> <out game dir>
"""
import struct, sys, os, re
import numpy as np

def tga(path, rgba):
    h, w = rgba.shape[:2]
    hdr = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 8 | 0x20)
    open(path, 'wb').write(hdr + rgba[:, :, [2, 1, 0, 3]].astype(np.uint8).tobytes())

def blob(n, power, color, noise=0.0, seed=1):
    y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    r = np.sqrt(x * x + y * y)
    a = np.clip(1 - r, 0, 1) ** power
    if noise:
        rng = np.random.default_rng(seed)
        nz = rng.random((n // 8, n // 8))
        nz = np.kron(nz, np.ones((8, 8)))[:n, :n]
        a *= (1 - noise) + noise * nz
    img = np.zeros((n, n, 4))
    img[..., :3] = color
    img[..., 3] = a * 255
    return img

def mist(n, seed):
    """soft cloudy puff: smooth multi-octave noise under a round falloff"""
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    r = np.sqrt(x * x + y * y)
    acc = np.zeros((n, n))
    for o, w in ((4, 0.5), (8, 0.3), (16, 0.2)):
        g = rng.random((o + 1, o + 1))
        idx = np.linspace(0, o, n)
        i0 = np.floor(idx).astype(int).clip(0, o - 1); f = idx - i0
        f = f * f * (3 - 2 * f)
        row = g[i0] * (1 - f)[:, None] + g[i0 + 1] * f[:, None]
        acc += w * (row[:, i0] * (1 - f)[None, :] + row[:, i0 + 1] * f[None, :])
    a = np.clip(1 - r, 0, 1) ** 1.3 * (0.35 + 0.65 * acc)
    img = np.zeros((n, n, 4))
    img[..., :3] = 255
    img[..., 3] = np.clip(a * 1.4, 0, 1) * 255
    return img

def chip(n, color, seed):
    rng = np.random.default_rng(seed)
    img = np.zeros((n, n, 4))
    pts = rng.random((7, 2)) * 0.6 + 0.2
    y, x = np.mgrid[0:n, 0:n] / n
    from math import atan2
    c = pts.mean(0)
    ang = np.arctan2(pts[:, 1] - c[1], pts[:, 0] - c[0])
    pts = pts[np.argsort(ang)]
    inside = np.ones((n, n), bool)
    for i in range(len(pts)):
        a, b = pts[i], pts[(i + 1) % len(pts)]
        inside &= ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) >= 0
    shade = 0.75 + 0.25 * rng.random((n, n))
    img[..., :3] = np.array(color)[None, None, :] * shade[..., None]
    img[..., 3] = inside * 255
    return img

EFFECTS = '''
// ---- Project: Ultimate bullet impacts (were Trinity particle clusters) ----
"concrete_impact"
{
	"count"		"4..7"
	"texture"		"gfx/particles/smoke.tga"
	"offset"		"-2..2" "-2..2" "-2..2"
	"velocity"	"10..40" "10..40" "10..40"
	"accel"		"0" "0" "-1..-2"
	"color"		"0.55" "0.53" "0.5"
	"alpha"		"0.6"
	"alphaVelocity"	"-0.5..-0.8"
	"radius"		"2..4"
	"radiusVelocity"	"6..10"
	"length"		"1"
	"rotation"	"0..360"
	"flags"		"Light"
	"useNormal"	"ofs+dir"
}
"concrete_chips"
{
	"count"		"3..6"
	"texture"		"gfx/particles/fleck_cement.tga"
	"offset"		"1" "1" "1"
	"velocity"	"60..140" "60..140" "60..140"
	"accel"		"0" "0" "-37"
	"color"		"1" "1" "1"
	"alpha"		"1"
	"alphaVelocity"	"-0.6..-0.9"
	"radius"		"0.4..0.9"
	"length"		"1"
	"rotation"	"0..360"
	"bounceFactor"	"0.3"
	"flags"		"Light|Bounce"
	"useNormal"	"ofs+dir"
}
"dirt_impact"
{
	"count"		"5..8"
	"texture"		"gfx/particles/smoke.tga"
	"offset"		"-2..2" "-2..2" "-2..2"
	"velocity"	"10..50" "10..50" "30..70"
	"accel"		"0" "0" "-4.5"
	"color"		"0.42" "0.33" "0.22"
	"alpha"		"0.7"
	"alphaVelocity"	"-0.6..-0.9"
	"radius"		"2..4"
	"radiusVelocity"	"5..9"
	"length"		"1"
	"rotation"	"0..360"
	"flags"		"Light"
	"useNormal"	"ofs+dir"
}
"wood_impact"
{
	"count"		"4..8"
	"texture"		"gfx/particles/fleck_wood1.tga"
	"offset"		"1" "1" "1"
	"velocity"	"50..120" "50..120" "50..120"
	"accel"		"0" "0" "-34"
	"color"		"1" "1" "1"
	"alpha"		"1"
	"alphaVelocity"	"-0.5..-0.8"
	"radius"		"0.6..1.4"
	"length"		"1"
	"rotation"	"0..360"
	"bounceFactor"	"0.3"
	"flags"		"Light|Bounce"
	"useNormal"	"ofs+dir"
}
"glass_impact"
{
	"count"		"5..9"
	"texture"		"gfx/particles/glass_gib.tga"
	"offset"		"1" "1" "1"
	"velocity"	"60..150" "60..150" "60..150"
	"accel"		"0" "0" "-37"
	"color"		"0.9" "0.95" "1"
	"alpha"		"0.9"
	"alphaVelocity"	"-0.6..-1.0"
	"radius"		"0.4..1.0"
	"length"		"1"
	"rotation"	"0..360"
	"bounceFactor"	"0.4"
	"flags"		"Bounce|Additive"
	"useNormal"	"ofs+dir"
}
"snow_impact"
{
	"count"		"6..10"
	"texture"		"gfx/particles/smoke.tga"
	"offset"		"-2..2" "-2..2" "-2..2"
	"velocity"	"10..50" "10..50" "30..80"
	"accel"		"0" "0" "-6"
	"color"		"0.95" "0.97" "1"
	"alpha"		"0.8"
	"alphaVelocity"	"-0.7..-1.0"
	"radius"		"1.5..3"
	"radiusVelocity"	"4..8"
	"length"		"1"
	"rotation"	"0..360"
	"flags"		"Light"
	"useNormal"	"ofs+dir"
}
"water_impact"
{
	"count"		"26..36"
	"texture"		"gfx/particles/droplet.tga"
	"offset"		"-3..3" "-3..3" "0..2"
	"velocity"	"-55..55" "-55..55" "150..330"
	"accel"		"0" "0" "-30"
	"color"		"0.9" "0.95" "1"
	"alpha"		"0.9"
	"alphaVelocity"	"-0.6..-0.9"
	"radius"		"0.8..1.5"
	"length"		"5..9"
	"lengthVelocity"	"0"
	"flags"		"Stretch|Light|NotInWater"
	"useNormal"	"ignore"
}
"water_splash_crown"
{
	"count"		"18..24"
	"texture"		"gfx/particles/droplet.tga"
	"offset"		"-2..2" "-2..2" "0..1"
	"velocity"	"-110..110" "-110..110" "70..150"
	"accel"		"0" "0" "-26"
	"color"		"0.9" "0.95" "1"
	"alpha"		"0.85"
	"alphaVelocity"	"-0.8..-1.1"
	"radius"		"0.6..1.1"
	"length"		"3..6"
	"flags"		"Stretch|Light|NotInWater"
	"useNormal"	"ignore"
}
"water_splash_mist"
{
	"count"		"10..12"
	"texture"		"gfx/particles/mist.tga"
	"offset"		"-4..4" "-4..4" "2..6"
	"velocity"	"-45..45" "-45..45" "4..14"
	"accel"		"0" "0" "-0.2"
	"color"		"0.86" "0.88" "0.9"
	"alpha"		"0.8"
	"alphaVelocity"	"-1.6..-2.0"
	"radius"		"9..13"
	"radiusVelocity"	"40..55"
	"length"		"1"
	"rotation"	"0..360"
	"useNormal"	"ignore"
}
"water_splash_foam"
{
	"count"		"14..18"
	"texture"		"gfx/particles/droplet.tga"
	"offset"		"-4..4" "-4..4" "1..3"
	"velocity"	"-110..110" "-110..110" "20..60"
	"accel"		"0" "0" "-18"
	"color"		"0.75" "0.85" "1"
	"alpha"		"0.9"
	"alphaVelocity"	"-1.8..-2.4"
	"radius"		"0.6..1.0"
	"length"		"1"
	"flags"		"Additive|NotInWater"
	"useNormal"	"ignore"
}
"water_splash_plume"
{
	"count"		"3..4"
	"texture"		"gfx/particles/mist.tga"
	"offset"		"-2..2" "-2..2" "10..20"
	"velocity"	"-6..6" "-6..6" "90..140"
	"accel"		"0" "0" "-1"
	"color"		"0.92" "0.94" "0.96"
	"alpha"		"0.5"
	"alphaVelocity"	"-0.7..-0.9"
	"radius"		"5..7"
	"radiusVelocity"	"8..12"
	"length"		"1"
	"rotation"	"0..360"
	"useNormal"	"ignore"
}
'''

def water_normals(d, frames=64, n=256):
    """seamless (in space and time) animated water normal maps:
    a height field of travelling waves on the torus, then its gradient"""
    os.makedirs(d, exist_ok=True)
    rng = np.random.default_rng(11)
    y, x = np.mgrid[0:n, 0:n] / n * 2 * np.pi
    waves = []
    for i in range(14):
        kx, ky = rng.integers(-6, 7, 2)
        if kx == 0 and ky == 0:
            kx = 1
        amp = 1.0 / np.hypot(kx, ky) ** 1.2
        speed = rng.integers(1, 3) * rng.choice([-1, 1])	# whole cycles per loop
        waves.append((kx, ky, amp, speed, rng.random() * 2 * np.pi))
    # one normalisation for all frames (per-frame normalisation made the
    # wave strength pump from frame to frame, so the water looked jerky)
    fields = []
    for f in range(frames):
        t = f / frames * 2 * np.pi
        dx = np.zeros((n, n)); dy = np.zeros((n, n))
        for kx, ky, amp, speed, ph in waves:
            arg = kx * x + ky * y + speed * t + ph
            c = np.cos(arg) * amp
            dx += kx * c; dy += ky * c
        fields.append((dx, dy))
    mx = max(max(np.abs(dx).max(), np.abs(dy).max()) for dx, dy in fields)
    for f, (dx, dy) in enumerate(fields):
        dx = dx / (mx * 2.5); dy = dy / (mx * 2.5)
        nz = np.ones((n, n))
        l = np.sqrt(dx * dx + dy * dy + nz * nz)
        img = np.zeros((n, n, 4))
        img[..., 0] = (-dx / l * 0.5 + 0.5) * 255
        img[..., 1] = (-dy / l * 0.5 + 0.5) * 255
        img[..., 2] = (nz / l * 0.5 + 0.5) * 255
        img[..., 3] = 255
        tga(os.path.join(d, 'water_normal_%d.tga' % f), img)

def flashlight(d, n=256):
    # a torch beam: a bright even core, a softer ring around it and a clean edge
    # (no ripples, the old texture's rings showed on walls)
    y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    r = np.sqrt(x * x + y * y)
    core = np.clip(1 - (r / 0.45) ** 2, 0, 1) ** 0.5
    halo = np.clip((0.95 - r) / 0.95, 0, 1) ** 1.3 * 0.55
    edge = np.clip((0.97 - r) / 0.06, 0, 1)
    a = np.clip(np.maximum(core, halo) * edge * 1.0 + 0.0, 0, 1)
    a[r > 1] = 0
    img = np.zeros((n, n, 4))
    img[..., :3] = (a * 255)[..., None]
    img[..., 3] = 255
    tga(os.path.join(d, 'flashlight.tga'), img)

def main():
    base, out = sys.argv[1], sys.argv[2]
    d = os.path.join(out, 'gfx', 'particles')
    os.makedirs(d, exist_ok=True)
    tex = {
        'smoke': blob(64, 1.6, (255, 255, 255), noise=0.5, seed=3),
        'spark': blob(32, 2.5, (255, 230, 170)),
        'spark_static_a': blob(32, 3.0, (255, 220, 150)),
        'splash1': blob(32, 1.2, (220, 235, 255), noise=0.4, seed=5),
        'droplet': blob(32, 1.4, (235, 245, 255)),
        'mist': mist(64, 9),
        'fleck_wood1': chip(16, (150, 105, 60), 1),
        'fleck_dirt': chip(16, (95, 75, 50), 2),
        'fleck_cement': chip(16, (150, 148, 140), 4),
        'glass_gib': chip(16, (210, 225, 235), 6),
        'tile_gib': chip(16, (200, 200, 195), 7),
    }
    for k, v in tex.items():
        tga(os.path.join(d, k + '.tga'), v)
    text = open(base).read()
    text = re.sub(r'(gfx/particles/[A-Za-z0-9_]+)\.dds', r'\1.tga', text)	# our TGAs
    open(os.path.join(d, 'effects.txt'), 'w').write(text.rstrip() + '\n' + EFFECTS)
    print('particles: %d textures, effects written' % len(tex))
    water_normals(os.path.join(out, 'gfx', 'water'))
    flashlight(os.path.join(out, 'gfx'))

main()
