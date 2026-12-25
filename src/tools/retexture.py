"""Put original Half-Life textures on Delta Particles NPC meshes.
DP's NPCs are the HL meshes plus gore bodygroups (headless / gibbed), so most
textures share name and size with the originals. Those are copied verbatim;
same-name textures of another size are resampled; DP-only textures get
HL-style repaints (Black Mesa ID cards, blue security uniform)."""
import sys, os, struct
sys.path.insert(0, os.path.dirname(__file__))
from mdl import load, textures, texpixels
from PIL import Image, ImageDraw, ImageFilter

def find_tex_file(path):
    d = load(path)
    if textures(d): return path
    b = path[:-4]
    for c in (b+'t.mdl', b+'T.mdl'):
        if os.path.exists(c): return c
    return None

def img_of(d, t):
    px, pal = texpixels(d, t)
    im = Image.frombytes('P', (t['w'], t['h']), px); im.putpalette(pal)
    return im.convert('RGB')

def put(d, t, rgb):
    """quantize an RGB image to the texture's size and write pixels+palette"""
    rgb = rgb.resize((t['w'], t['h']), Image.LANCZOS) if rgb.size != (t['w'], t['h']) else rgb
    q = rgb.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = (q.getpalette() + [0]*768)[:768]
    n = t['w']*t['h']; o = t['index']
    d[o:o+n] = q.tobytes(); d[o+n:o+n+768] = bytes(pal)

def black_mesa_card(im):
    im = im.copy(); w, h = im.size
    # find header band height: rows dominated by the purple Delta Base colour
    band = 0
    for y in range(h//3):
        r, g, b = [sum(c)/w for c in zip(*[im.getpixel((x, y)) for x in range(w)])]
        if b > r + 15 and b > g + 25: band = y + 1
    band = max(band, h//5)
    dr = ImageDraw.Draw(im)
    dr.rectangle([0, 0, w-1, band-1], fill=(214, 112, 20))   # Black Mesa orange
    try:
        from PIL import ImageFont
        f = ImageFont.load_default()
        tw = dr.textlength('BLACK MESA', font=f)
        dr.text(((w-tw)/2, (band-11)/2), 'BLACK MESA', fill=(20, 20, 20), font=f)
    except Exception:
        pass
    return im

def blue_uniform(im, ref):
    """repaint DP's camo uniform cloth as HL's blue security uniform"""
    rs = [p for p in ref.getdata()]
    mr = sum(p[0] for p in rs)/len(rs); mg = sum(p[1] for p in rs)/len(rs); mb = sum(p[2] for p in rs)/len(rs)
    lum = im.convert('L').filter(ImageFilter.GaussianBlur(3))
    px = list(lum.getdata()); m = sum(px)/len(px)
    out = Image.new('RGB', im.size)
    def px_of(v):
        k = 1.0 + 0.6*(v - m)/128.0
        return tuple(max(0, min(255, int(c*k))) for c in (mr, mg, mb))
    out.putdata([px_of(v) for v in px])
    return out

def tint_to(im, ref, contrast=1.0, blur=0):
    """keep the shading of im, take the colour of ref"""
    rs = list(ref.getdata())
    mr = sum(p[0] for p in rs)/len(rs); mg = sum(p[1] for p in rs)/len(rs); mb = sum(p[2] for p in rs)/len(rs)
    lum = im.convert('L')
    if blur: lum = lum.filter(ImageFilter.GaussianBlur(blur))
    px = list(lum.getdata()); m = max(1.0, sum(px)/len(px))
    out = Image.new('RGB', im.size)
    out.putdata([tuple(max(0, min(255, int(c*(1.0 + contrast*(v-m)/m)))) for c in (mr, mg, mb)) for v in px])
    return out

def pattern_onto(im, pattern, tiles=(3, 2)):
    """tile pattern over the texture and keep im's large-scale shading"""
    w, h = im.size
    tile = pattern.resize((max(1, w//tiles[0]), max(1, h//tiles[1])), Image.LANCZOS)
    pat = Image.new('RGB', (w, h))
    for x in range(0, w, tile.width):
        for y in range(0, h, tile.height):
            pat.paste(tile, (x, y))
    lum = im.convert('L').filter(ImageFilter.GaussianBlur(4))
    px = list(lum.getdata()); m = max(1.0, sum(px)/len(px))
    pp = list(pat.getdata())
    out = Image.new('RGB', (w, h))
    out.putdata([tuple(max(0, min(255, int(c*(0.55 + 0.45*v/m)))) for c in p) for p, v in zip(pp, px)])
    return out

# per-model rules for meshes that differ from the originals (name -> function(dp_img, hl_textures))
SPECIAL = {
    'hgrunt': {
        'hecu_pants.bmp': lambda im, H: pattern_onto(im, H['pantfront.bmp'].crop((4, 10, 60, 100)), (4, 4)),
        'armor1.bmp':     lambda im, H: tint_to(im, H['bodyarmorfnt.bmp'], 0.9),
        'alice_pack.bmp': lambda im, H: tint_to(im, Image.new('RGB', (2, 2), (78, 84, 48)), 0.9),
        'hatfront.bmp':   lambda im, H: pattern_onto(im, H['helmet.bmp'], (2, 1)),
        'hatleft.bmp':    lambda im, H: pattern_onto(im, H['helmet.bmp'], (2, 1)),
        'hatright.bmp':   lambda im, H: pattern_onto(im, H['helmet.bmp'], (2, 1)),
        'hattop.bmp':     lambda im, H: tint_to(im, H['helmet.bmp']),
        'hgrunt_goggles.bmp': lambda im, H: tint_to(im, Image.new('RGB', (2, 2), (60, 170, 60)), 0.8),
    },
    'hassassin': {
        'lens.bmp':  lambda im, H: H['lens_chrome.bmp'].resize(im.size),
        'skin.bmp':  lambda im, H: tint_to(im, Image.new('RGB', (2, 2), (38, 38, 42)), 0.6),
        'skin2.bmp': lambda im, H: tint_to(im, Image.new('RGB', (2, 2), (38, 38, 42)), 0.6),
        'body_up.bmp': lambda im, H: tint_to(im, H['chestfront.bmp'], 1.0),
    },
}
# textures never copied by name for these models (same name, different meaning)
NO_COPY = {
    'hgrunt': {'face.bmp', 'face_alt.bmp', 'hatfront.bmp', 'hatleft.bmp', 'hatright.bmp', 'hattop.bmp', 'shotgunheadside.bmp', 'shotgunheadgoggletrim.bmp', 'goggle_chrome.bmp', 'cigar.bmp'},
}

def retexture(dp_model, hl_model, out_model, log=print):
    src_dp = find_tex_file(dp_model); src_hl = find_tex_file(hl_model)
    d = load(src_dp); h = load(src_hl)
    ht = {t['name'].lower(): t for t in textures(h)}
    key = os.path.basename(dp_model)[:-4].lower()
    rules = SPECIAL.get(key, {}); nocopy = NO_COPY.get(key, set())
    H = {n: img_of(h, t) for n, t in ht.items()}
    copied = resized = special = kept = 0
    for t in textures(d):
        n = t['name'].lower(); hlt = ht.get(n)
        if n in rules:
            put(d, t, rules[n](img_of(d, t), H)); special += 1
        elif n in nocopy:
            kept += 1
        elif hlt and (hlt['w'], hlt['h']) == (t['w'], t['h']):
            px, pal = texpixels(h, hlt); o = t['index']; k = t['w']*t['h']
            d[o:o+k] = px; d[o+k:o+k+768] = pal; copied += 1
        elif hlt:
            put(d, t, img_of(h, hlt)); resized += 1
        elif n.startswith('npc_infocard'):
            put(d, t, black_mesa_card(img_of(d, t))); special += 1
        elif n == 'barney_pants.bmp' and 'bx_front_mid1.bmp' in ht:
            put(d, t, blue_uniform(img_of(d, t), img_of(h, ht['bx_front_mid1.bmp']))); special += 1
        else:
            kept += 1
    # output: if textures live in a T.mdl, write that one next to the output
    if src_dp != dp_model:
        import shutil
        shutil.copy(dp_model, out_model)
        tout = out_model[:-4] + 't.mdl'
        open(tout, 'wb').write(d)
    else:
        open(out_model, 'wb').write(d)
    log(f'{os.path.basename(dp_model)}: {copied} copied, {resized} resampled, {special} repainted, {kept} DP-only kept')

if __name__ == '__main__':
    retexture(*sys.argv[1:4])
