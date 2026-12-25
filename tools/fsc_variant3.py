#!/usr/bin/env python3
"""fsc_variant3.py fscientist.mdl SHEET.png PROFILE [preview_dir] - adds the next skin to the
female scientist from one of the user's own texture sheets (1024x1024): the "Ptheresa" head
(body 1) with the sheet's face fitted onto the model's face texture (eyes, nose and mouth
placed where the model has them), the model's own hair strands in the sheet's hair colours,
no glasses; the sheet's shirt, ID badge, trousers and shoes. PROFILE says where things are on
that sheet:
  dark   - data/fsc_dark_sheet.png: dark brown wavy hair, brown eyes, magenta shirt with the
           striped tie (skin 1's front), charcoal trousers, black shoes        -> skin 2
  blonde - data/fsc_blonde_sheet.png: blonde hair, green eyes, pearl earrings, dark red
           blouse, charcoal trousers, brown shoes                              -> skin 3
In place; run dark first, then blonde (skin numbers). scientist.cpp picks them."""
import struct, sys, os
import numpy as np
from PIL import Image, ImageFilter

PROFILES = {
    'dark': dict(eyes=(153, 220, 129), mouth=203, mid=188, cheek=(160, 176, 138, 154),
                 hair=((30, 19, 13), (150, 104, 72)), base=1, shirt=None, pearls=False, green=False,
                 cloth=(570, 840, 470, 640), shoes=None, badge=(930, 1005, 8, 75), cloth_mul=0.85),
    'blonde': dict(eyes=(124, 197, 127), mouth=195, mid=160, cheek=(175, 190, 105, 125),
                   hair=((104, 66, 30), (238, 198, 124)), base=0, shirt=(132, 40, 40), pearls=True, green=True,
                   cloth=(660, 860, 120, 300), shoes=(44, 34, 27), badge=(265, 347, 10, 128), cloth_mul=0.72),
}
path, sheet_path, prof = sys.argv[1], sys.argv[2], sys.argv[3]
P_ = PROFILES[prof]
preview = sys.argv[4] if len(sys.argv) > 4 else None
d = bytearray(open(path, 'rb').read())
numtex, texindex, texdataindex, numskinref, numfam, skinindex = struct.unpack_from('<6i', d, 180)
if numfam < 2:
    sys.exit('expected skin 1 (run fsc_variant.py first), found %d families' % numfam)
S = np.asarray(Image.open(sheet_path).convert('RGB').resize((1024, 1024), Image.LANCZOS), np.float32)

texs = []
for i in range(numtex):
    o = texindex + i * 80
    nm = bytes(d[o:o + 64]); fl, w, h, ix = struct.unpack_from('<iiii', d, o + 64)
    texs.append([nm, fl, w, h, bytes(d[ix:ix + w * h + 768])])
names = [t[0].split(b'\0')[0].decode('latin1').lower() for t in texs]
fams = [list(struct.unpack_from('<%dh' % numskinref, d, skinindex + f * numskinref * 2)) for f in range(numfam)]
fam3 = list(fams[P_['base']])	# skin 0 (plain shirt) or skin 1 (magenta shirt and tie) as the start
SUF = '_' + prof


def get(i):
    nm, fl, w, h, data = texs[i]
    idx = np.frombuffer(data, np.uint8, w * h).reshape(h, w)
    pal = np.frombuffer(data, np.uint8, 768, w * h).reshape(256, 3)
    return pal[idx].astype(np.float32)


def hsv(rgb):
    r, g, b = [rgb[..., k] / 255.0 for k in range(3)]
    mx = np.maximum(np.maximum(r, g), b); mn = np.minimum(np.minimum(r, g), b); df = mx - mn + 1e-6
    hh = np.where(mx == r, ((g - b) / df) % 6, np.where(mx == g, (b - r) / df + 2, (r - g) / df + 4)) * 60
    return hh, np.where(mx > 0, (mx - mn) / (mx + 1e-6), 0), mx


def lum(rgb):
    return rgb[..., 0] * 0.299 + rgb[..., 1] * 0.587 + rgb[..., 2] * 0.114


KEEP = []	# (mask, colour): small details that must keep their own palette entry (the pearls)


def put(i, rgb, suffix=None, flags=None):
    suffix = suffix or SUF
    nm, fl, w, h, _ = texs[i]
    img = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).quantize(256 - len(KEEP), method=Image.MEDIANCUT, dither=Image.NONE)
    pal = (img.getpalette() + [0] * 768)[:768]
    if KEEP:
        a = np.asarray(img, np.uint8).copy()
        for k, (m, col) in enumerate(KEEP):
            e = 255 - k
            pal[e * 3:e * 3 + 3] = [int(c) for c in col]
            a[m] = e
        img = Image.fromarray(a, 'P'); img.putpalette(pal)
        KEEP.clear()
    base = names[i].replace('.bmp', '')[:48]
    texs.append([(base + suffix + '.bmp').encode().ljust(64, b'\0'), fl if flags is None else flags, w, h,
                 np.asarray(img, np.uint8).tobytes() + bytes(pal)])
    if preview:
        img.convert('RGB').resize((w * 3, h * 3), Image.NEAREST).save(os.path.join(preview, base + suffix + '.png'))
    return len(texs) - 1


def swap(name, fn):
    i = names.index(name)
    j = put(i, fn(get(i)))
    fam3[:] = [j if r == i else r for r in fam3]


def blob(h, w, cx, cy, rx, ry, soft=1.0):
    y, x = np.mgrid[0:h, 0:w]
    r = np.sqrt(((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2)
    return np.clip((1.0 - r) / soft, 0, 1)


def mix(rgb, col, m):
    return rgb * (1 - m[..., None]) + np.asarray(col, np.float32) * m[..., None]


def sample(X, Y):
    """bilinear sample of the sheet at float coordinates"""
    X = np.clip(X, 0, 1022.999); Y = np.clip(Y, 0, 1022.999)
    x0 = X.astype(int); y0 = Y.astype(int); fx = (X - x0)[..., None]; fy = (Y - y0)[..., None]
    return (S[y0, x0] * (1 - fx) * (1 - fy) + S[y0, x0 + 1] * fx * (1 - fy) + S[y0 + 1, x0] * (1 - fx) * fy + S[y0 + 1, x0 + 1] * fx * fy)


# the sheet's hair colours: dark roots .. light blonde
HAIR_DARK = np.array(P_['hair'][0], np.float32); HAIR_LIGHT = np.array(P_['hair'][1], np.float32)


def is_red_hair(rgb):
    hh, s, v = hsv(rgb)
    return ((hh < 40) | (hh > 345)) & (s > 0.38) & (v > 0.12)


def blonde(rgb, sel):
    l = np.clip((lum(rgb) / 255.0 - 0.12) / 0.72, 0, 1) ** 0.9
    out = HAIR_DARK + (HAIR_LIGHT - HAIR_DARK) * l[..., None]
    return np.where(sel[..., None], out, rgb)


def hair(rgb):
    # a hair texture is all hair: every strand, the darkest too (they stayed dark red), but
    # not the olive background of the unused corners
    hh, s, v = hsv(rgb)
    olive = (hh > 50) & (hh < 100) & (s > 0.15) & (s < 0.6)
    return blonde(rgb, ~olive)


# the sheet's face: eyes at x 124 / 197, y 127; mouth y 195; middle x 160.
# the model's face texture (228x225): eyes at x 38 / 86, y 107; mouth y 155; middle x 62.
def face(rgb):
    h, w = rgb.shape[:2]
    sx, sy = w / 228.0, h / 225.0
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    tx, ty = x / sx, y / sy	# in 228x225 units
    ex0, ex1, ey = P_['eyes']
    # the sheet's mouth line: the darkest row between the lips, near the measured mouth
    mid = P_['mid']
    band = S[P_['mouth'] - 14:P_['mouth'] + 14, int(mid) - 8:int(mid) + 8]
    mline = P_['mouth'] - 14 + int(np.argmin(lum(band).mean(1)))
    # the model's mouth opens at y 154.5 (its lip triangles: upper 147-154.5, lower
    # 154.5-162), so the line between the lips goes exactly there, or the jaw splits a lip
    kx = (ex1 - ex0) / (86 - 38.0); ky = (mline - ey) / (154.5 - 107.0)
    X = mid + (tx - 62) * kx; Y = ey + (ty - 107) * ky
    pasted = sample(X, Y)
    # the face oval of the sheet (skin, brows, eyes, nose, mouth, chin), soft edged
    oval = blob(h, w, 62 * sx, 122 * sy, 58 * sx, 76 * sy, 0.22)
    oval = np.minimum(oval, np.clip((128 - tx) / 6.0, 0, 1))	# not over the side of the head
    # the sheet's hair around its face stays off the model's cheeks and forehead edge
    cy0, cy1, cx0, cx1 = P_['cheek']
    cheek_l = lum(S[cy0:cy1, cx0:cx1].reshape(-1, 3)).mean()
    hairlike = (lum(pasted) < 0.55 * cheek_l) & ((np.abs(tx - 62) > 47) | (ty < 66))	# only at the outer edge
    soft = np.asarray(Image.fromarray((hairlike * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1.5)), np.float32) / 255.0
    oval = oval * (1 - np.clip(soft * 1.5, 0, 1))
    # the rest: the model's own texture, its red hair blonde, its skin in the sheet's skin tone
    redhair = is_red_hair(rgb) & (oval < 0.97) & ((ty < 102) | (tx > 118))	# the hair above the face and at its side, not the cheeks
    out = blonde(rgb, redhair)
    cy0, cy1, cx0, cx1 = P_['cheek']
    cheek = S[cy0:cy1, cx0:cx1].reshape(-1, 3).mean(0)	# the sheet's cheek
    own = rgb[int(170 * sy):int(185 * sy), int(30 * sx):int(45 * sx)].reshape(-1, 3).mean(0)
    # the skin around the face: the sheet's skin colour, with the model's own light and shade
    # (not its pink blush patches)
    # the face's own skin colour: the middle of the pasted face, its brighter (skin) pixels
    core = (oval > 0.9) & (np.abs(tx - 62) < 40)
    pl = lum(pasted)
    core = core & (pl > np.percentile(pl[core], 45)) & (pl < np.percentile(pl[core], 90))
    cheek = np.median(pasted[core], axis=0)
    outside = ~redhair & (oval < 0.05)
    own_l = np.median(lum(rgb)[outside]) if outside.any() else 180.0
    ratio = np.clip(lum(rgb) / max(own_l, 1), 0.3, 1.12)
    skin = cheek[None, None, :] * ratio[..., None]
    out = np.where(redhair[..., None], out, skin)
    out = out * (1 - oval[..., None]) + pasted * oval[..., None]
    # a pearl earring on the ear lobe (the side of the head)
    # the green eyes keep their own colours (256 colours would turn them grey-brown)
    hh, sat, val = hsv(out)
    for ex in ((38, 86) if P_['green'] else ()):
        eye = (blob(h, w, ex * sx, 107 * sy, 5.0 * sx, 3.2 * sy, 0.3) > 0) & (hh > 65) & (hh < 175) & (sat > 0.10)
        KEEP.append((eye & (val > 0.42), (118, 158, 104)))
        KEEP.append((eye & (val <= 0.42), (66, 98, 62)))
    for cx, cy in (((141, 126),) if P_['pearls'] else ()):
        KEEP.append((blob(h, w, cx * sx, cy * sy, 2.8 * sx, 2.8 * sy, 0.3) > 0.15, (214, 212, 206)))
        KEEP.append((blob(h, w, (cx - 0.8) * sx, (cy - 0.8) * sy, 1.1 * sx, 1.1 * sy, 0.3) > 0.2, (255, 255, 250)))
    return out


RED = np.array(P_['shirt'] or (0, 0, 0), np.float32)


def shirt_red(rgb):
    hh, s, v = hsv(rgb)
    sel = (hh > 185) & (hh < 250) & (s > 0.12)	# the blue shirt
    l = np.clip(lum(rgb) / 150.0, 0.35, 1.35)
    return np.where(sel[..., None], RED * l[..., None], rgb)


def legs(rgb):
    # bare legs -> the sheet's charcoal trousers: its cloth, shaded by the legs' own light
    l = lum(rgb) / 255.0
    sel = l > 0.08
    hgt, wid = rgb.shape[:2]
    y0, y1, x0, x1 = P_['cloth']
    cloth = np.asarray(Image.fromarray(S[y0:y1, x0:x1].astype(np.uint8)).resize((wid, hgt), Image.LANCZOS), np.float32)
    shade = np.clip(0.55 + 0.7 * (l - l[sel].mean() if sel.any() else 0) + 0.45, 0.6, 1.3) * P_['cloth_mul']	# darker: the game's light makes it grey
    return np.where(sel[..., None], cloth * shade[..., None], rgb)


def shoes(rgb):
    # black patent shoes -> dark brown leather like the sheet's boots
    l = lum(rgb) / 255.0
    sel = l > 0.02
    leather = np.array(P_['shoes'], np.float32) + np.array([120, 100, 84], np.float32) * np.clip(l * 1.3, 0, 1)[..., None]
    return np.where(sel[..., None], leather, rgb)


def badge(rgb):
    out = rgb.copy()
    h, w = rgb.shape[:2]
    by0, by1, bx0, bx1 = P_['badge']
    card = Image.fromarray(S[by0:by1, bx0:bx1].astype(np.uint8)).resize((int(30 * w / 32), int(20 * h / 32)), Image.LANCZOS)
    c = np.asarray(card, np.float32)
    y0, x0 = int(11 * h / 32), int(1 * w / 32)
    out[y0:y0 + c.shape[0], x0:x0 + c.shape[1]] = c
    return out


swap('ptheresa_hair.bmp', hair)
swap('ptheresa_hair2.bmp', hair)
swap('ptheresa_face.bmp', face)
if P_['shirt']:
    swap('w_full_front.bmp', shirt_red)
    swap('w_sci_collar1.bmp', shirt_red)
swap('w_legs.bmp', legs)
if P_['shoes']:
    swap('w_boots.bmp', shoes)
swap('id_ptheresa.bmp', badge)

# no glasses: the masked, fully transparent texture skin 2 already has (or a new one)
gi = names.index('ptheresa_glasses.bmp')
if 'ptheresa_noglasses.bmp' in names:
    ng = names.index('ptheresa_noglasses.bmp')
else:
    nm, fl, w, h, _ = texs[gi]
    pal = bytearray(768); pal[765:768] = b'\x00\x00\xff'
    texs.append([b'ptheresa_noglasses.bmp'.ljust(64, b'\0'), 0x40, w, h, bytes([255]) * (w * h) + bytes(pal)])
    ng = len(texs) - 1
fam3 = [ng if r == gi else r for r in fam3]

# write: texture headers, skin table, then the pixels last
while len(d) % 4: d.append(0)
hdr_at = len(d); d.extend(b'\0' * (80 * len(texs)))
skin_at = len(d)
for row in fams + [fam3]:
    d.extend(struct.pack('<%dh' % numskinref, *row))
while len(d) % 4: d.append(0)
data_at = len(d)
for i, (nm, fl, w, h, data) in enumerate(texs):
    at = len(d); d.extend(data)
    struct.pack_into('<64siiii', d, hdr_at + i * 80, nm, fl, w, h, at)
struct.pack_into('<6i', d, 180, len(texs), hdr_at, data_at, numskinref, numfam + 1, skin_at)
struct.pack_into('<i', d, 72, len(d))
open(path, 'wb').write(d)
print('%s: skin %d added (%s, %d textures)' % (path, numfam, prof, len(texs)))
