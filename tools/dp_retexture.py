#!/usr/bin/env python3
"""dp_retexture.py TARGETS.pkl DP.pkl OUTDIR [KEEP.txt] - Half-Life's maps in Delta Particles' textures.

Every world texture of the game's maps is sorted into a kind of surface by its name
(floor, wall, ceiling, door, crate, metal, vent, rock, ground, wood, xen...). Delta
Particles' own surface textures (mod.wad, hum-vee.wad) are sorted into the same kinds by
hand (DP_KINDS below). Each Half-Life texture gets the Delta Particles texture of its kind
that is closest in brightness, colour, contrast and pattern AND close in size, so the
pattern keeps about its real size on the wall (a 256 px brick wall isn't squeezed into a
64 px texture). The picked texture is tiled a whole number of times (it still tiles
seamlessly), fitted to the Half-Life texture's shape, and its brightness matched to the
original (the level stays lit the way it was), its colour shifted part way.

Kept as they are (they wouldn't make sense swapped): signs, posters, labels, computers and
panels, buttons and switches, lights, animated and toggling textures ('+' '-'), cut-out
textures ('{' ladders, grates, fences), water, sky, tool textures, windows, glass, and
any texture of a kind Delta Particles has nothing for, or whose best match is poor.
KEEP.txt: more names to keep (one per line; from checking the levels in the game).

Written as OUTDIR/textures/<name>.dds; PrimeXT draws textures/<name> instead of the map's
texture of that name at the same size on the wall, so the maps stay as they are."""
import os, re, sys, pickle, json
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dds_write

# Delta Particles' surfaces by kind (picked by looking at them)
DP_KINDS = {
    'floor_tile': 'army_tile1 army_tile2 army_tile4 crete_floor02 crete_floor03 crete_floor4 tile_floor1 tile_floor2 out_tile02 out_tile03 out_tile04',
    'floor_plain': 'crete_floor crete2_flr02 out_gray wet_grv1 crete_floor02 tile_floor2',
    'floor_metal': 'babtech_flr02 xf_generic08 xf_generic03 xf_generic04 dl_big_door',
    'wall': 'crete02 db_labwall01 db_labwall02 tnnl_dlt_1 tnnl_dlt_2 tnnl_wall_delta wall_fact02 wall_fact03 wall_fact04 out_wall02 out_wall05 '
            'base_wall06 ba_crete02 wall_tnnl_d1 wall_tnnl_d2 army_wall02 arm_wall03 base_wall01 base_wall07 sub_corwall sub_corwall01 '
            'db_metwall3 db_metwall4 out_wall_crete tnnl_dlt3 wall_fact01',
    'brick': 'out_brick06 out_brick07 out_brick08 basement_wall01 out_wall out_wall08 prk_wall01 prk_wall02',
    'ceiling': 'army_ceiling1 army_ceiling2 tile_ceiling1 db_metwall3',
    'door': 'air_door air_door2 air_door3 door_basement door_basement1 door_basement2 xf_door_black xf_door_green sstorage_door1 sstorage_door2 delta_elevator',
    'bigdoor': 'dl_big_door delta_elevator sstorage_door1',
    'crate': 'xf_crate04 xf_crate05 xf_crate06 xf_crate07 xf_crate08 ise_crate00 ise_crate01 ise_crate03 ise_crate04 army_crate army_crate1 army_crate2 army_crate3',
    'container': 'container_01 container_02 container_03 container_04 container_05 art_locker1 art_locker2',
    'metal': 'xf_generic12 xf_generic03 db_metalwall1 db_metwall2 army_wall02 base_wall07 sub_corwall01 trim_asph',
    'vent': 'gia_vent vent_aircon2 vent_aircon3 vent_aircon5 delta_vent1',
    'pipe': 'wires_cable1 wires_cable2 cable_pwr xf_generic12',
    'rock': 'out_cliff04 xf_generic06 tnnl_wall_xeno',
    'ground': 'shit out_grv1 out_grv_mx1 out_grv_mx3 wet_grv_mx3 ba_trk_bed straw01 xf_generic06',
    'wood': 'oak wood fifties_flred1',
    'xen': 'xeno_delta1 xeno_delta2 xeno_delta3 xeno_yell_fun1 tnnl_wall_xeno',
    'trim': 'trim_asph trim_asph1 xf_gen06rail dl_big_doorw base_wall06',
}

# Half-Life textures that stay: they show something specific
KEEP_RE = (r'sign|poster|picture|paper|calendar|logo|exit\d|label|levelmap|^info|names|^name|'
           r'comp|cmp|pan\d|panel|pnl|swch|swtch|switch|button|screen|crt|status|monitor|console|gauge|ctrl|'
           r'keypad|key|chart|map\d|_map|gad\d|ldr|ladder|desk|book|bks|window|glass|wndw|mirror|clock|arrow|warn|danger|caution|haz|'
           r'light|lght|lgt|lite|lamp|~|elev|lift|recharge|charger|med|health|hev|suit|ray|beam|laser|'
           r'tv|vid|fan|pump|gen\d|engine|ngin|launch|rocket|reac|core|tram|train|trk_|truck|'
           r'osprey|apache|heli|tank|jeep|wheel|tire|text|num|letter|pod|machine|vend|snack|brdly|bradley|hatch|valve|wheel|gear|vat|turbine|'
           r'water|wtr|wter|slime|lava|fire|blood|bld|skull|bone|gib|face|eye')

# Half-Life name -> kind (first match wins); anything else is kept
HL_KINDS = [
    ('xen', r'^xeno|^xen|xen_|organ|tentacle|swamp|c4a\d.*(flr|w|rock)|alien'),
    ('rock', r'rock|cliff|stone|cave|rcky|out_rk|boulder|canyon|crk'),
    ('ground', r'dirt|sand|snd|grass|grnd|ground|mud|gravel|out_dmp|out_crt|soil|ash'),
    ('wood', r'wood|plank|oak|pine'),
    ('crate', r'crate|xcrate|bcrate|box(?!er)'),
    ('container', r'locker|cabinet|container|freezer'),
    ('bigdoor', r'(silo|hangar|blast|bay|garage|big).*(dr|door)|(dr|door).*(big|bay)'),
    ('door', r'door|dr\d|_dr|dr_|gate|hatch'),
    ('vent', r'vent|duct|grill|grate'),
    ('pipe', r'pipe|tube|cable|wire'),
    ('ceiling', r'ceil|clng|_c\d|roof'),
    ('floor_metal', r'(metal|mtl|plt|plate|tech|drkmtl).*(flr|floor)|(flr|floor).*(metal|mtl|plt)|metflr'),
    ('floor_tile', r'tile|tl\d'),
    ('floor_plain', r'flr|floor|stp|stair|step|walk'),
    ('brick', r'brick|brk'),
    ('trim', r'trim|bord|edge|strip|band|ledge|stch'),
    ('metal', r'metal|mtl|steel|plate|plt|iron|rust|drkmtl|generic|gen_|sup\d|support|beam|girder|pillar|post|column'),
    ('wall', r'wall|w\d|_w|wl|crete|concrete|block|tnnl|tunnel|lab\d|c\d.*a\d|out_|fifties|babtech|biotech|stain|silo2|lab'),
]

# What is replaced (the rest stays Half-Life's): boxes/crates, and the rocks and cliffs,
# which all get Delta Particles' cliff (out_cliff04) in its own colours
ONLY_KINDS = {'rock'}	# crates: Half-Life's again (2026-12-11)
ROCK = 'out_cliff04'
# (not out_crt*: those are Half-Life's grey plank crates and pallets, they stay)
ROCK_RE = r'^out_rk\d|^out_rk\dz|rock|cliff'
# the canyon ground next to the rocks (pink gravel and cracked mud): Delta Particles' gravel / dirt
GROUND = [(r'^out_grvl', 'out_grv1'), (r'^out_mud|^out_dirt', 'shit')]

TOOL = {'aaatrigger', 'clip', 'origin', 'null', 'hint', 'skip', 'bevel', 'solidhint', 'noclip', 'black_hidden', 'sky', 'clipbevel', 'translucent'}


def base_name(n):
    n = re.sub(r'^[+-][0-9a-j]', '', n)
    return n.lstrip('{~!*')


def hl_kind(n):
    """None = keep the Half-Life texture"""
    l = n.lower()
    for pat, dpn in GROUND:
        if re.search(pat, re.sub(r'^[+-][0-9a-j]', '', l)) and not l.startswith(('{', '!', '+')):
            return 'ground:' + dpn
    if re.search(ROCK_RE, re.sub(r'^[+-][0-9a-j]', '', l)) and not l.startswith(('{', '!', '+')) and 'rocket' not in l:
        return 'rock'	# also the random-tiling variants (-0out_rk3 ... -4out_rk3)
    if (l[0] in '!*{+-' or l.startswith('sky') or l in TOOL or l.startswith('__rad') or
            'scroll' in l or l.startswith('water') or 'aaatrigger' in l):
        return None
    b = base_name(l)
    if re.search(KEEP_RE, b) and not re.search(r'^xeno|^xen', b):
        return None
    for k, pat in HL_KINDS:
        if re.search(pat, b):
            return k
    return None


def lab(rgb):
    c = rgb.astype(np.float32) / 255.0
    c = np.where(c > 0.04045, ((c + 0.055) / 1.055) ** 2.4, c / 12.92)
    M = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]], np.float32)
    xyz = c @ M.T / np.array([0.9505, 1.0, 1.089], np.float32)
    f = np.where(xyz > 0.008856, np.cbrt(np.maximum(xyz, 0)), 7.787 * xyz + 16 / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


def unlab(L):
    fy = (L[..., 0] + 16) / 116; fx = fy + L[..., 1] / 500; fz = fy - L[..., 2] / 200
    f = np.stack([fx, fy, fz], -1)
    xyz = np.where(f > 0.2069, f ** 3, (f - 16 / 116) / 7.787) * np.array([0.9505, 1.0, 1.089], np.float32)
    Mi = np.array([[3.2406, -1.5372, -0.4986], [-0.9689, 1.8758, 0.0415], [0.0557, -0.2040, 1.0570]], np.float32)
    c = np.clip(xyz @ Mi.T, 0, 1)
    c = np.where(c > 0.0031308, 1.055 * c ** (1 / 2.4) - 0.055, 12.92 * c)
    return np.clip(c * 255 + 0.5, 0, 255).astype(np.uint8)


def features(rgb):
    """colour (Lab mean/spread) and structure: edge strength, edge directions, how the
    detail is spread (plain surface vs. panels/machinery), and the coarse layout"""
    small = np.asarray(Image.fromarray(rgb).resize((32, 32), Image.BOX))
    L = lab(small)
    mu, sd = L.reshape(-1, 3).mean(0), L.reshape(-1, 3).std(0)
    g = L[..., 0]
    dx = np.diff(g, axis=1)[:-1, :]; dy = np.diff(g, axis=0)[:, :-1]
    mag = np.hypot(dx, dy); ang = (np.arctan2(dy, dx) % np.pi)
    hist = np.bincount((ang / np.pi * 6).astype(int).clip(0, 5).ravel(), weights=mag.ravel(), minlength=6)
    hist = hist / (hist.sum() + 1e-3)
    strong = (mag > 6).mean()	# share of strong edges: plain concrete ~0, panels/machines high
    blocks = mag.reshape(31 // 1, 31)[:30, :30].reshape(5, 6, 5, 6).mean((1, 3))
    busy = blocks.std() / (blocks.mean() + 1e-3)	# detail in some places only (objects on a plain wall)
    lay = np.asarray(Image.fromarray(g.astype(np.float32)).resize((4, 4), Image.BOX)).ravel()
    lay = (lay - lay.mean()) / 4.0
    return np.concatenate([[mu[0] * 0.7, mu[1] * 0.8, mu[2] * 0.8, sd[0], mag.mean() * 1.5, strong * 60, busy * 25],
                           hist * 40, lay * 0.6]).astype(np.float32)


def surface_like(rgb):
    """True for a surface (concrete, tiles, panels, metal plates...) - the same kind of
    detail all over; False for a picture of a thing (a computer, a hatch, a vehicle part,
    a wall with a machine in it), which stays Half-Life's"""
    g = lab(np.asarray(Image.fromarray(rgb).resize((64, 64), Image.BOX)))[..., 0]
    mag = np.hypot(np.diff(g, axis=1)[:-1], np.diff(g, axis=0)[:, :-1])	# 63x63
    cells = g[:64, :64].reshape(4, 16, 4, 16)
    cm = cells.mean((1, 3)); cs = cells.std((1, 3))
    em = mag[:60, :60].reshape(4, 15, 4, 15).mean((1, 3))
    lum_var = cm.std() / (g.std() + 4.0)	# big bright/dark areas in some places only
    edge_var = em.std() / (em.mean() + 1.0)	# detail in some places only
    sat = np.abs(lab(rgb)[..., 1:]).mean()	# strongly coloured things (screens, warning paint)
    return lum_var < 0.75 and edge_var < 0.55 and sat < 30


def repeats(w, h, dw, dh):
    """whole repeats of the DP texture across the HL texture, and how much that scales the pattern"""
    nx = max(1, round(w / dw)); ny = max(1, round(h / dh))
    sx = w / (nx * dw); sy = h / (ny * dh)
    return nx, ny, sx, sy


def size_cost(w, h, dw, dh):
    nx, ny, sx, sy = repeats(w, h, dw, dh)
    return abs(np.log2(sx)) + abs(np.log2(sy)) + 2.0 * abs(np.log2(sx / sy))	# shrink/stretch, distortion


def build(dp_rgb, w, h):
    dh, dw = dp_rgb.shape[:2]
    nx, ny, sx, sy = repeats(w, h, dw, dh)
    tiled = np.tile(dp_rgb, (ny, nx, 1))
    # resolution: at least the Half-Life size, more when the DP texture has more pixels
    s = int(np.clip(round(1 / min(sx, sy)), 1, 4))
    return np.asarray(Image.fromarray(tiled).resize((w * s, h * s), Image.LANCZOS))


def recolor(img, tgt_rgb):
    """brightness of the original (the map's lighting was made for it), colour part way"""
    L = lab(img); T = lab(tgt_rgb).reshape(-1, 3); S = L.reshape(-1, 3)
    mu_s, sd_s = S.mean(0), S.std(0) + 1e-3
    mu_t, sd_t = T.mean(0), T.std(0) + 1e-3
    mu = mu_s + (mu_t - mu_s) * np.array([0.9, 0.55, 0.55], np.float32)
    sd = sd_s + (sd_t - sd_s) * np.array([0.35, 0.3, 0.3], np.float32)
    return unlab((L - mu_s) / sd_s * sd + mu)


def main():
    targets = pickle.load(open(sys.argv[1], 'rb'))
    dp = pickle.load(open(sys.argv[2], 'rb'))
    outdir = sys.argv[3]
    # Half-Life textures that only look like crates by name, or crates whose
    # warning sign matters (explosive boxes must keep their fire / EXPLOSIVES sign)
    keep = {'out_box2', 'out_boxa', 'out_boxb', 'out_boxc', 'out_boxd',
            'xcrate1b', 'xcrate1c', 'xcrate1d', 'xcrate4a', 'xcrate4b', 'xcrate9a',
            'xcrate6c', 'xcrate8c', 'crate09', 'crate09c',
            'bcrate09a', 'bcrate09b', 'bcrate09c',
            'xcrate11a', 'xcrate11b', 'xcrate11c', 'xcrate11d', 'xcrate11e'}
    if len(sys.argv) > 4 and os.path.exists(sys.argv[4]):
        keep |= {l.strip().lower() for l in open(sys.argv[4]) if l.strip() and not l.startswith('#')}
    os.makedirs(os.path.join(outdir, 'textures'), exist_ok=True)

    pool = {}
    for kind, names in DP_KINDS.items():
        for n in names.split():
            if n in dp:
                pool.setdefault(kind, []).append(dict(name=n, rgb=dp[n][0], feat=features(dp[n][0])))

    mapping, reasons, uses = {}, {}, {}
    for n in sorted(targets):
        kind = hl_kind(n)
        if kind is None or n in keep or ( kind not in ONLY_KINDS and not kind.startswith('ground:')):
            reasons[n] = 'kept'
            continue
        rgb = targets[n][0]
        h, w = rgb.shape[:2]
        if kind == 'rock':
            mapping[n] = ROCK; reasons[n] = 'rock 0'
            continue
        if kind.startswith('ground:'):
            mapping[n] = kind.split(':')[1]; reasons[n] = 'ground 0'
            continue
        if kind not in ('crate', 'door', 'bigdoor', 'container', 'xen') and not surface_like(rgb):
            reasons[n] = 'kept: a picture of a thing, not a surface'
            continue
        f = features(rgb)
        best, bestd = None, 1e18
        for p in pool.get(kind, []):
            dh, dw = p['rgb'].shape[:2]
            d = float(((p['feat'] - f) ** 2).sum()) ** 0.5 + 25.0 * size_cost(w, h, dw, dh) + 7.0 * uses.get(p['name'], 0) ** 0.5
            if d < bestd:
                best, bestd = p, d
        if best is None:
            reasons[n] = 'kept: no %s in Delta Particles' % kind
            continue
        dh, dw = best['rgb'].shape[:2]
        if size_cost(w, h, dw, dh) > 2.2 or bestd > 66:
            reasons[n] = 'kept: no good match (%s, %.0f)' % (best['name'], bestd)
            continue
        uses[best['name']] = uses.get(best['name'], 0) + 1
        mapping[n] = best['name']
        reasons[n] = '%s %.1f' % (kind, bestd)

    for n, dpn in sorted(mapping.items()):
        rgb = targets[n][0]
        h, w = rgb.shape[:2]
        img = build(dp[dpn][0], w, h)
        if dpn == ROCK or dpn in dict((v, 1) for _, v in GROUND):
            # the Delta Particles cliff in its own colours; only its brightness goes part way
            # to the original, the level was lit for it
            L = lab(img); T = lab(rgb)
            L[..., 0] += (T[..., 0].mean() - L[..., 0].mean()) * 0.6
            img = unlab(L)
        else:
            img = recolor(img, rgb)
        dds_write.write_dxt1(os.path.join(outdir, 'textures', n.lower() + '.dds'), img)
    json.dump(mapping, open(os.path.join(outdir, 'textures', 'dp_mapping.json'), 'w'), indent=0, sort_keys=True)
    json.dump(reasons, open(os.path.join(outdir, 'dp_reasons.json'), 'w'), indent=0, sort_keys=True)
    from collections import Counter
    print('replaced', len(mapping), 'of', len(targets), 'from', len(set(mapping.values())), 'Delta Particles textures')
    print(Counter(v.split()[0] if not v.startswith('kept') else v.split(':')[0] for v in reasons.values()).most_common())


if __name__ == '__main__':
    main()
