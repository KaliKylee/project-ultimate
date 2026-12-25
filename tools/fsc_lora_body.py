"""fsc_lora_body.py - Lora's upper body for her female scientist look (skin family 4): the user's
drawing (data/lora/lora_upper_body.jpg: a sleeveless open lab coat over a bra and her bare
belly) laid onto the female scientist's front texture (w_full_front.bmp, 200x200: the coat, with
the shirt between its panels and the skirt below the belt), her skin in Lora's skin colour and
the green top as drawn. The coat sleeves (her arms) stay the female scientist's."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

# the drawing (1024x1024): coat x 180..419, shoulders y 255, bottom of her belly y 485, coat
# hem y 607, centre x 300. The texture: coat x 3..108 (centre 55.5), neck y 2, belt y 97, hem 195
SRC_CX, TEX_CX, SCALE_X = 300.0, 55.5, 105.0 / 240.0
SRC_Y = (255.0, 485.0, 607.0); TEX_Y = (2.0, 97.0, 195.0)

def drawing(path, skin_rgb):
    a = np.asarray(Image.open(path).convert('RGB')).astype(np.float32)
    bg = np.abs(a - a[5, 5]).sum(2) < 30
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    skin = (r > g + 25) & (r > 110) & ~bg
    yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    out = a.copy()
    # her skin: the drawing's skin tones scaled to hers
    out[skin] = np.clip(a[skin] * (skin_rgb / a[skin].mean(0)), 0, 255)
    # the drawing's own neck and collarbones (y < 335) would sit on her chest under her real
    # neck as a darker V: smooth skin there, fading back into the drawing by y 350
    from PIL import ImageFilter as _F
    sk3 = skin[..., None].astype(np.float32)
    blur = lambda im: np.asarray(Image.fromarray(np.clip(im, 0, 255).astype(np.uint8)).filter(_F.GaussianBlur(14))).astype(np.float32)
    num = blur(out * sk3); den = blur(np.repeat(sk3 * 255, 3, 2)) / 255.0
    smooth = num / np.maximum(den, 1e-3)
    wv = np.clip((350.0 - yy) / 25.0, 0, 1)[..., None] * sk3
    out = out * (1 - wv) + smooth * wv
    # the drawing's badge on the lapel: coat from beside it (her badge is a model of its own)
    box = out[345:392, 340:388]
    ring = out[335:402, 330:398].reshape(-1, 3); ring = ring[ring.sum(1) > 560]
    box[...] = np.median(ring, 0) * (0.97 + 0.03 * np.linspace(0, 1, box.shape[0])[:, None, None])
    # between the coat's panels nothing is background (the drawing's dark shadows there are hers)
    bg = bg & ~((xx > 258) & (xx < 342) & (yy > 255) & (yy < 490))
    return out, bg, skin

def bake_sampler(bake_path, skin_rgb):
    """Lora's own skin seen from the front (lora_src/bake_front.py: 576 px, x -12..12, z 65..41),
    toned to her skin colour: f(x, z) -> rgb or None"""
    b = np.asarray(Image.open(bake_path).convert('RGBA')).astype(np.float32)
    # tone: her neck and upper chest (x -4..4, z 54..58) to her skin colour
    r0, r1 = int(288 - (58 - 53) * 24), int(288 - (54 - 53) * 24); c0, c1 = int(288 - 4 * 24), int(288 + 4 * 24)
    reg = b[r0:r1, c0:c1]; reg = reg[reg[..., 3] > 0][:, :3]
    gain = skin_rgb / reg.mean(0)
    def f(x, z):
        c, r = 288 + x * 24, 288 - (z - 53) * 24
        if not (1 <= c < 574 and 1 <= r < 574): return None
        ci, ri = int(c), int(r)
        w = b[ri - 1:ri + 2, ci - 1:ci + 2]; w = w[w[..., 3] > 0]
        if not len(w): return None
        return np.clip(w[:, :3].mean(0) * gain, 0, 255)
    return f

def front(orig, path, skin_rgb, sleeve_polys=(), posmap=None, bake=None):
    """orig: the female scientist's w_full_front (200x200x3); sleeve_polys: uv polygons of the
    coat sleeves (kept as they are: the arms are not touched); posmap: the body's point (bind
    pose) for each texel and bake: lora_front_skin.png - her skin there is her own skin"""
    src, bg, skin = drawing(path, skin_rgb)
    sk_f = bake_sampler(bake, skin_rgb) if bake and posmap is not None else None
    nrep = [0, 0]
    out = orig.astype(np.float32).copy()
    H, W = out.shape[:2]
    for y in range(H):
        sy = np.interp(y + 0.5, TEX_Y, SRC_Y)
        for x in range(0, 112):
            if 36 <= x <= 72 and y >= 95: continue                  # the skirt and belt: the scientist's
            sx = SRC_CX + (x + 0.5 - TEX_CX) / SCALE_X
            ix, iy = int(sx), int(sy)
            if not (0 <= iy < src.shape[0] and 0 <= ix < src.shape[1]) or bg[iy, ix]: continue
            # a little box filter (the drawing is ~2.3 px per texel)
            win = src[max(iy - 1, 0):iy + 2, max(ix - 1, 0):ix + 2]; wb = ~bg[max(iy - 1, 0):iy + 2, max(ix - 1, 0):ix + 2]
            out[y, x] = win[wb].mean(0)
            px_ = win[wb].mean(0)
            coat_ = px_.min() > 150 and px_.max() - px_.min() < 40          # the white coat
            top_ = px_[0] - px_[1] < 22                                      # the green top (skin is clearly redder)
            dark_ = px_.mean() < 40                                          # shadows between coat and body
            if sk_f is not None and not (coat_ or top_ or dark_) and not np.isnan(posmap[y, x, 0]):
                # her skin: her own (shading of the drawing kept a little)
                c = sk_f(posmap[y, x, 0], posmap[y, x, 2])
                nrep[1] += 1
                if c is not None:
                    nrep[0] += 1
                    lum = win[wb].mean(0).mean(); f_ = np.clip(lum / max(np.mean(skin_rgb), 1), 0.85, 1.1)
                    out[y, x] = c * f_
    print('her own skin on %d of %d skin texels' % tuple(nrep))
    if sleeve_polys:
        m = Image.new('L', (W, H), 0); dr = ImageDraw.Draw(m)
        for p in sleeve_polys: dr.polygon([tuple(q) for q in p], fill=255, outline=255)
        mk = np.asarray(m.filter(ImageFilter.MaxFilter(3))) > 0       # a texel more round them
        out[mk] = orig[mk]
    return np.clip(out, 0, 255).astype(np.uint8)
