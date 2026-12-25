#!/usr/bin/env python3
"""npc_puke_anims.py model.mdl [model.mdl ...] - Postal 2 reactions as new sequences of our
friendly people (made with IK from each model's own 'idle1' stance, so they fit any skeleton:
Bip01/Bip02, Thigh/Calf or Leg/Leg1, UpperArm/Forearm or Arm1/Arm2):

  p2_puke   (activity 190, 4 s, once)  pissed on: bends over, hands on the knees, heaves three
                                       times (the game pours the vomit from the head), stands up
  p2_groin  (activity 191, 2.8 s, once) kicked in the balls: knees together, folds over with both
                                       hands on the groin, rocks, slowly straightens up

The models are changed in place (models with external sequence groups too: mdl_anim moves the
sequences it has to re-encode into the main file). A model that has them already is skipped."""
import sys, os, math, numpy as np
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import mdl_anim as A

ACT_PUKE, ACT_GROIN = 190, 191
ease = lambda t: 0.5 - 0.5 * math.cos(math.pi * min(max(t, 0.0), 1.0))

def roles(m):
    root = [n for n in m.names if m.parent[m.idx[n]] < 0][0]
    pre = root + ' '
    def pick(*cands):
        for c in cands:
            if pre + c in m.idx: return m.idx[pre + c]
        raise KeyError('%s: none of %s' % (root, cands))
    r = dict(root=m.idx[root], pelvis=pick('Pelvis'), head=pick('Head'), neck=pick('Neck'),
             spine=[m.idx[pre + s] for s in ('Spine', 'Spine1', 'Spine2', 'Spine3') if pre + s in m.idx])
    for s in 'LR':
        r[s + 'up'] = pick(s + ' UpperArm', s + ' Arm1'); r[s + 'fo'] = pick(s + ' Forearm', s + ' Arm2'); r[s + 'ha'] = pick(s + ' Hand')
        r[s + 'th'] = pick(s + ' Thigh', s + ' Leg'); r[s + 'ca'] = pick(s + ' Calf', s + ' Leg1'); r[s + 'ft'] = pick(s + ' Foot')
    return r

def make(path):
    m = A.Model(path)
    if 'p2_puke' in m.seqnames:
        print('%s: already has them' % path); return
    R = roles(m)
    base = m.frames('idle1')[0].copy()
    W0 = m.world(base)
    pos = lambda W, b: W[b][:3, 3]
    feet = {s: pos(W0, R[s + 'ft']).copy() for s in 'LR'}
    footR = {s: W0[R[s + 'ft']][:3, :3].copy() for s in 'LR'}
    hip0 = pos(W0, R['pelvis']).copy()
    height = pos(W0, R['head'])[2]
    k = height / 61.0                                  # sizes relative to a 61-unit-tall scientist

    def legs(pose, knee_in=0.0):
        W = m.world(pose)
        for s in 'LR':
            side = 1 if s == 'L' else -1
            knee_pole = pos(W, R[s + 'th']) + np.array([30, side * (6 - knee_in), -10]) * k
            m.ik2(pose, R[s + 'th'], R[s + 'ca'], R[s + 'ft'], feet[s], knee_pole)
            m.keep_world(pose, R[s + 'ft'], footR[s])

    def body(bend, drop, back, knee_in=0.0, twist=0.0):
        """hips lowered/pushed back, the spine bent forward by 'bend' radians (spread over the spine bones)"""
        pose = base.copy()
        pose[R['root']][:3] += np.array([-back, 0, -drop]) * k
        legs(pose, knee_in)
        n = len(R['spine'])
        for i, b in enumerate(R['spine']):
            m.rotate_world(pose, b, A.axis_angle([0, 1, 0], bend / n) @ A.axis_angle([0, 0, 1], twist / n))
        return pose

    def head(pose, pitch, roll=0.0):
        W = m.world(pose)
        m.rotate_world(pose, R['head'], A.axis_angle([0, 1, 0], pitch) @ A.axis_angle([1, 0, 0], roll))

    def arms(pose, lt, rt, lpole, rpole):
        m.ik2(pose, R['Lup'], R['Lfo'], R['Lha'], lt, lpole)
        m.ik2(pose, R['Rup'], R['Rfo'], R['Rha'], rt, rpole)

    # ---- p2_puke: 40 frames at 10 fps
    def puke_pose(fold, heave=0.0):
        pose = body(bend=math.radians(62) * fold + math.radians(8) * heave, drop=4.0 * fold, back=4.0 * fold)
        head(pose, math.radians(18) * fold + math.radians(14) * heave)
        W = m.world(pose)
        if fold > 0.05:
            for s in 'LR':
                pass
            kn = {s: pos(W, R[s + 'ca']) for s in 'LR'}
            sh = (pos(W, R['Lup']) + pos(W, R['Rup'])) / 2
            lt = kn['L'] + np.array([2.5, 0.5, 5.0]) * k; rt = kn['R'] + np.array([2.5, -0.5, 5.0]) * k
            # blend from the idle hands to the knees while bending
            lt = pos(W0, R['Lha']) * (1 - fold) + lt * fold; rt = pos(W0, R['Rha']) * (1 - fold) + rt * fold
            arms(pose, lt, rt, sh + np.array([-4, 14, 0]) * k, sh + np.array([-4, -14, 0]) * k)
        return pose
    frames = []
    for i in range(40):
        t = i / 10.0
        if t < 0.7: fold, heave = ease(t / 0.7), 0.0
        elif t < 3.3:
            fold = 1.0
            u = (t - 0.7) / 2.6 * 3.0                # three heaves
            heave = max(0.0, math.sin(math.pi * (u % 1.0))) ** 2
        else: fold, heave = 1.0 - ease((t - 3.3) / 0.7), 0.0
        frames.append(puke_pose(fold, heave))
    m.add_sequence('p2_puke', frames, fps=10, loop=False, like='idle1', activity=ACT_PUKE)

    # ---- p2_groin: 28 frames at 10 fps
    def groin_pose(fold, rock=0.0):
        pose = body(bend=math.radians(42) * fold + math.radians(6) * rock, drop=7.0 * fold, back=2.5 * fold, knee_in=7.0 * fold)
        head(pose, math.radians(22) * fold + math.radians(6) * rock)
        W = m.world(pose)
        hip = pos(W, R['pelvis'])
        lt = hip + np.array([6.0, 1.6, -5.0]) * k; rt = hip + np.array([6.5, -1.4, -4.0]) * k
        lt = pos(W0, R['Lha']) * (1 - fold) + lt * fold; rt = pos(W0, R['Rha']) * (1 - fold) + rt * fold
        sh = (pos(W, R['Lup']) + pos(W, R['Rup'])) / 2
        arms(pose, lt, rt, sh + np.array([2, 16, -6]) * k, sh + np.array([2, -16, -6]) * k)
        return pose
    frames = []
    for i in range(28):
        t = i / 10.0
        if t < 0.3: fold, rock = ease(t / 0.3), 0.0
        elif t < 2.1: fold, rock = 1.0, math.sin(2 * math.pi * (t - 0.3) / 0.6)
        else: fold, rock = 1.0 - ease((t - 2.1) / 0.7), 0.0
        frames.append(groin_pose(fold, rock))
    m.add_sequence('p2_groin', frames, fps=10, loop=False, like='idle1', activity=ACT_GROIN)

    wider, redone = m.save(path)
    print('%s: p2_puke + p2_groin added (%d channels widened, %d sequences re-encoded)' % (os.path.basename(path), wider, redone))

for p in sys.argv[1:]:
    make(p)
