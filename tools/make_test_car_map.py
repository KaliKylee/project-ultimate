#!/usr/bin/env python3
"""make_test_car_map.py OUT.map WADPATH - writes test_car.map, a test map for REBIRTH's
drivable car (func_car, src/dlls/rebirth/rb_func_car.cpp).

An outdoor arena (dirt ground, a road, a jump ramp, walls, sky), the car, some loose crates
to crash into (they are this mod's physics props) and a game_text with the controls.
Compile: tools/build_test_car_map.sh"""
import sys

out, wad = sys.argv[1], sys.argv[2]
L = []

def face(p1, p2, p3, tex, u, v):
    f = lambda p: '( %g %g %g )' % p
    return '%s %s %s %s [ %g %g %g 0 ] [ %g %g %g 0 ] 0 1 1' % (f(p1), f(p2), f(p3), tex, *u, *v)

def box(x1, y1, z1, x2, y2, z2, tex, top=None, bottom=None):
    t, b = top or tex, bottom or tex
    return '\n'.join(['{',
        face((x1, y1, z2), (x1, y1, z1), (x1, y2, z2), tex, (0, 1, 0), (0, 0, -1)),
        face((x2, y2, z2), (x2, y2, z1), (x2, y1, z2), tex, (0, 1, 0), (0, 0, -1)),
        face((x1, y2, z2), (x1, y2, z1), (x2, y2, z2), tex, (1, 0, 0), (0, 0, -1)),
        face((x2, y1, z2), (x2, y1, z1), (x1, y1, z2), tex, (1, 0, 0), (0, 0, -1)),
        face((x2, y1, z2), (x1, y1, z2), (x2, y2, z2), t, (1, 0, 0), (0, -1, 0)),
        face((x1, y2, z1), (x1, y1, z1), (x2, y2, z1), b, (-1, 0, 0), (0, -1, 0)),
        '}'])

def wedge(x1, y1, z1, x2, y2, z2, tex, up=True):
    """ramp over x1..x2: rises along +x (up=True) or falls along +x (up=False)"""
    if up:
        slope = face((x2, y1, z2), (x1, y1, z1), (x2, y2, z2), tex, (1, 0, 0), (0, -1, 0))
        end = face((x2, y2, z2), (x2, y2, z1), (x2, y1, z2), tex, (0, 1, 0), (0, 0, -1))
    else:
        slope = face((x2, y1, z1), (x1, y1, z2), (x2, y2, z1), tex, (1, 0, 0), (0, -1, 0))
        end = face((x1, y1, z2), (x1, y1, z1), (x1, y2, z2), tex, (0, 1, 0), (0, 0, -1))
    return '\n'.join(['{', end,
        face((x1, y2, z2), (x1, y2, z1), (x2, y2, z2), tex, (1, 0, 0), (0, 0, -1)),
        face((x2, y1, z2), (x2, y1, z1), (x1, y1, z2), tex, (1, 0, 0), (0, 0, -1)),
        slope,
        face((x1, y2, z1), (x1, y1, z1), (x2, y2, z1), tex, (-1, 0, 0), (0, -1, 0)),
        '}'])

def ent(kv, brushes=()):
    s = '{\n' + ''.join('"%s" "%s"\n' % (k, v) for k, v in kv.items())
    s += ''.join(b + '\n' for b in brushes)
    return s + '}'

S = 2048          # half size of the arena
H = 1024          # sky height
world = []
# ground: road along x, dirt either side
world.append(box(-S, -192, -32, S, 192, 0, 'OUT_DIRT1', top='GENERIC015'))
world.append(box(-S, 192, -32, S, S, 0, 'OUT_DIRT1'))
world.append(box(-S, -S, -32, S, -192, 0, 'OUT_DIRT1'))
# walls (concrete low, sky above), sky ceiling
for (x1, y1, x2, y2) in [(-S - 32, -S - 32, -S, S + 32), (S, -S - 32, S + 32, S + 32),
                         (-S, -S - 32, S, -S), (-S, S, S, S + 32)]:
    world.append(box(x1, y1, 0, x2, y2, 192, 'OUT_BOXA'))
    world.append(box(x1, y1, 192, x2, y2, H, 'SKY'))
world.append(box(-S - 32, -S - 32, H, S + 32, S + 32, H + 32, 'SKY'))
# jump: ramp up, deck, ramp down (on the road)
world.append(wedge(400, -160, 0, 800, 160, 96, 'OUT_BOX2'))
world.append(box(800, -160, 0, 1088, 160, 96, 'OUT_BOX2', top='GENERIC015'))
world.append(wedge(1088, -160, 0, 1488, 160, 96, 'OUT_BOX2', up=False))
# a few concrete blocks to drive around
for (x, y) in [(-400, 700), (0, 900), (400, 650), (-200, -800), (600, -900)]:
    world.append(box(x - 48, y - 48, 0, x + 48, y + 48, 128, 'OUT_BOXB'))

ents = [ent({'classname': 'worldspawn', 'mapversion': '220', 'wad': wad, 'skyname': 'desert',
             'MaxRange': '8192', 'sounds': '1', 'message': 'REBIRTH car test'}, world)]

ents.append(ent({'classname': 'light_environment', 'origin': '0 0 512', 'pitch': '-55',
                 'angles': '0 135 0', '_light': '255 244 224 260', '_diffuse_light': '170 190 220 90'}))
ents.append(ent({'classname': 'info_player_start', 'origin': '-1500 200 36', 'angles': '0 -33 0'}))

# the car: body + cabin around an origin brush (func_car turns about it); front is +x
cx, cy, cz = -1200, 0, 16   # the car code keeps the origin 16 units above the ground
car = [box(cx - 72, cy - 38, cz - 8, cx + 72, cy + 38, cz + 18, 'C1A3YELLOW', top='OUT_BOX2'),     # body
       box(cx - 28, cy - 32, cz + 18, cx + 34, cy + 32, cz + 44, 'OUT_BOX2'),                       # cabin
       box(cx - 8, cy - 8, cz - 8, cx + 8, cy + 8, cz + 8, 'ORIGIN')]
for wx in (cx - 46, cx + 46):                                                                     # wheels
    for (y1, y2) in ((cy - 44, cy - 38), (cy + 38, cy + 44)):
        car.append(box(wx - 14, y1, cz - 14, wx + 14, y2, cz + 6, 'OUT_BOXD'))
ents.append(ent({'classname': 'func_car', '_minlight': '0.4'}, car))

# loose wooden crates (physics props in this mod) to crash into
for i, (x, y) in enumerate([(-200, 420), (-200, 468), (-200, 372), (-160, 444), (-160, 396), (-120, 420),
                            (1800, 40), (1800, -40), (1848, 0)]):
    ents.append(ent({'classname': 'func_breakable', 'material': '0', 'health': '30'},
                    [box(x - 20, y - 20, 0, x + 20, y + 20, 40, 'CRATE01')]))

# controls on screen at the start
for i, line in enumerate(['Look at the yellow car and press USE to get in.',
                          'W / S: drive   A / D: steer   JUMP: brake   RELOAD: horn   DUCK: camera view',
                          'FIRE / ALT FIRE: camera closer / further   USE: get out']):
    ents.append(ent({'classname': 'game_text', 'targetname': 'car_help', 'spawnflags': '1',
                     'message': line, 'x': '-1', 'y': '%.2f' % (0.70 + 0.04 * i), 'effect': '0',
                     'color': '255 220 120', 'color2': '255 255 255', 'fadein': '0.5', 'fadeout': '1',
                     'holdtime': '12', 'channel': str(2 + i)}))
ents.append(ent({'classname': 'trigger_auto', 'target': 'car_help', 'delay': '1', 'spawnflags': '1'}))

open(out, 'w').write('\n'.join(ents) + '\n')
print('wrote', out)
