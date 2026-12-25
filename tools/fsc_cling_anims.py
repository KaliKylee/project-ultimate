#!/usr/bin/env python3
"""fsc_cling_anims.py fscientist.mdl [preview_dir] - the kneeling, clinging scientist from the
1997 Half-Life technology demo, as new sequences of the female scientist (made from her own
'cower01' kneeling pose with IK):
  cling_idle   (loop)  kneeling upright, both arms wrapped round the legs of someone standing
                       in front of her (his legs ~9 units ahead), head pressed to his thigh, sobbing
  cling_turnL / cling_turnR (loop) the same while he turns: she shuffles round on her knees
  cling_react  (once)  he dies: she lets go, sits back on her heels, hands to her face
  cling_crawl  (loop)  walking on her knees towards someone, arms reaching out (moves 6 u/s)
  cling_crawl_to (once) the last steps: reaches him and wraps her arms round his legs
In place."""
import sys, os, math, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl_anim as A

path = sys.argv[1]
m = A.Model(path)
I = m.idx
base = m.frames('cower01')[0].copy()
W0 = m.world(base)
P = lambda pose, n: m.world(pose)[I[n]][:3, 3]

KNEE = {s: W0[I['Bip01 %s Calf' % s]][:3, 3].copy() for s in 'LR'}
FOOT = {s: W0[I['Bip01 %s Foot' % s]][:3, 3].copy() for s in 'LR'}
FOOTR = {s: W0[I['Bip01 %s Foot' % s]][:3, :3].copy() for s in 'LR'}
thigh = np.linalg.norm(W0[I['Bip01 L Calf']][:3, 3] - W0[I['Bip01 L Thigh']][:3, 3])
kneex = (KNEE['L'][0] + KNEE['R'][0]) / 2

def legs(pose, knees=None, feet=None):
    knees = knees or KNEE; feet = feet or FOOT
    for s in 'LR':
        m.ik2(pose, I['Bip01 %s Thigh' % s], I['Bip01 %s Calf' % s], I['Bip01 %s Foot' % s], knees[s] + np.array([0, 0, 0.0]) + (feet[s] - knees[s]) * 0 , None or [kneex + 30, (1 if s == 'L' else -1) * 2, 20])
        # thigh -> knee exactly, calf -> foot
        m.aim(pose, I['Bip01 %s Thigh' % s], I['Bip01 %s Calf' % s], knees[s])
        m.aim(pose, I['Bip01 %s Calf' % s], I['Bip01 %s Foot' % s], feet[s])
        m.keep_world(pose, I['Bip01 %s Foot' % s], FOOTR[s])

def upright(lean=0.0, height=0.97, fwd=0.0, side=0.0):
    """kneeling up straight: hips above the knees"""
    pose = base.copy()
    W = m.world(pose)
    pel = W[I['Bip01 Pelvis']][:3, 3]
    target = np.array([kneex - 1.0 + fwd, side, KNEE['L'][2] + thigh * height])
    pose[I['Bip01']][:3] += target - pel                 # Bip01 has no parent: its position is world
    legs(pose)
    # torso: straight up over the hips, then the lean (forward = +x)
    Wp = m.world(pose)
    sp = I['Bip01 Spine']; nk = I['Bip01 Neck']
    cur = Wp[nk][:3, 3] - Wp[sp][:3, 3]
    want = np.array([math.sin(lean), 0, math.cos(lean)])
    m.rotate_world(pose, sp, A.rot_between(cur, want))
    return pose

def arms(pose, lt, rt, lpole, rpole):
    m.ik2(pose, I['Bip01 L UpperArm'], I['Bip01 L Forearm'], I['Bip01 L Hand'], lt, lpole)
    m.ik2(pose, I['Bip01 R UpperArm'], I['Bip01 R Forearm'], I['Bip01 R Hand'], rt, rpole)

def head(pose, yaw=0.0, pitch=0.0, roll=0.0):
    W = m.world(pose); h = I['Bip01 Head']
    Q = A.axis_angle([0, 0, 1], yaw) @ A.axis_angle([0, 1, 0], pitch) @ A.axis_angle([1, 0, 0], roll)
    m.set_world_rot(pose, h, Q @ W[h][:3, :3])

def hands_grip(pose):
    # fingers curled round his legs
    for s in 'LR':
        for f in ('Finger01', 'Finger21', 'Finger2'):
            b = I['Bip01 %s %s' % (s, f)]
            pose[b][5] += 0.5 if s == 'L' else 0.5

# his legs: just in front of her chest when she kneels up (front of her chest + his leg radius)
_u = upright(lean=math.radians(10), height=0.95, fwd=1.0)
LEGX = m.world(_u)[I['Bip01 Spine3']][0, 3] + 6.0 + 3.0
print('his legs at x %.1f (her knees at %.1f)' % (LEGX, kneex))

def cling_pose(t=0.0, turn=0.0):
    """t: 0..1 phase of the sobbing loop; turn: -1..1 shuffle round (his turning)"""
    s1 = math.sin(2 * math.pi * t); s2 = math.sin(4 * math.pi * t + 0.7)
    pose = upright(lean=math.radians(10 + 2.0 * s1), height=0.95 + 0.01 * s2, fwd=1.0)
    W = m.world(pose)
    sh = (P(pose, 'Bip01 L UpperArm') + P(pose, 'Bip01 R UpperArm')) / 2
    z = sh[2] - 6.0 + 0.4 * s2                     # round his thighs, a little under her shoulders
    # hands meet behind his legs; elbows out to the sides
    lt = np.array([LEGX + 4.2, -0.8 + 0.3 * s1, z - 0.5])        # her left hand round the back of his legs
    rt = np.array([LEGX + 3.4, 1.2 + 0.3 * s1, z + 0.7])          # her right hand over it
    arms(pose, lt, rt, [LEGX - 2, 18, z + 3], [LEGX - 2, -18, z + 3])
    hands_grip(pose)
    # head: turned to her right, cheek on his left thigh, a small sob
    head(pose, yaw=math.radians(-55 + 4 * s1), pitch=math.radians(18 + 3 * s2), roll=math.radians(-8))
    if turn:
        # shuffling round: her whole body turns a little and steps
        pose[I['Bip01']][5] += math.radians(10) * turn * s1
    return pose

def blend(a, b, t):
    """pose a -> b: positions lerp, rotations slerp (in each bone's parent space)"""
    out = a.copy()
    for i in range(m.nb):
        out[i][:3] = a[i][:3] * (1 - t) + b[i][:3] * t
        Ra = A.euler_to_R(*a[i][3:6]); Rb = A.euler_to_R(*b[i][3:6])
        out[i][3:6] = A.R_to_euler(A.slerpR(Ra, Rb, t), near=a[i][3:6])
    return out

ease = lambda t: 0.5 - 0.5 * math.cos(math.pi * min(max(t, 0), 1))

# ---- cling_idle: 40 frames @ 10 fps (4 s loop)
N = 40
idle = [cling_pose(i / N) for i in range(N)]
m.add_sequence('cling_idle', idle, fps=10, loop=True)

# ---- cling_turnL/R: her knees shuffle a step to the side while she keeps holding on
def turn_frames(sign):
    out = []
    for i in range(20):
        t = i / 20
        pose = cling_pose(t)
        lift = max(0, math.sin(2 * math.pi * t)) * 1.2
        knees = {s: KNEE[s] + np.array([0, sign * 1.5 * math.sin(2 * math.pi * t), (lift if (s == 'L') == (sign > 0) else 0)]) for s in 'LR'}
        legs(pose, knees)
        pose[I['Bip01']][5] += sign * math.radians(6) * math.sin(2 * math.pi * t)
        out.append(pose)
    return out
m.add_sequence('cling_turnL', turn_frames(1), fps=10, loop=True)
m.add_sequence('cling_turnR', turn_frames(-1), fps=10, loop=True)

# ---- cling_react: 0-1.2 s let go and sit back, then her cowering frames (hands to her face)
cower = m.frames('cower01')
react = []
for i in range(12):
    react.append(blend(idle[0], cower[0], ease(i / 11)))
for i in range(len(cower)):
    react.append(cower[i].copy())
m.add_sequence('cling_react', react, fps=10, loop=False)

# ---- cling_crawl: walking on her knees, arms reaching ahead; in place, 6 units a step
STEP = 6.0; NC = 16                 # one step per 8 frames: 2 steps (L, R) per loop of 1.6 s
def crawl_pose(t, reach=1.0):
    s1 = math.sin(2 * math.pi * t)
    pose = upright(lean=math.radians(16), height=0.93 + 0.03 * abs(math.sin(2 * math.pi * t)), fwd=0.0, side=0.6 * s1)
    knees = {}
    for k, s in enumerate('LR'):
        ph = (t + 0.5 * k) % 1.0
        if ph < 0.5:     # planted: slides back under her (she moves forward over it)
            dx = STEP * (0.5 - 2 * ph) * 0.5 * 2 / 2
            lift = 0.0
        else:            # swinging forward, a little off the floor
            u = (ph - 0.5) * 2
            dx = -STEP / 2 + STEP * u
            dx = dx * 0.5 * 2 / 2
            lift = math.sin(math.pi * u) * 1.6
        knees[s] = KNEE[s] + np.array([dx, 0, lift])
    feet = {s: FOOT[s] + np.array([knees[s][0] - KNEE[s][0], 0, knees[s][2] * 0.4]) for s in 'LR'}
    legs(pose, knees, feet)
    # arms reaching out ahead, swaying with the steps
    sh = (P(pose, 'Bip01 L UpperArm') + P(pose, 'Bip01 R UpperArm')) / 2
    lt = sh + np.array([15 * reach + 1.5 * s1, 5.0, -1.0 + 1.0 * s1])
    rt = sh + np.array([15 * reach - 1.5 * s1, -5.0, -1.0 - 1.0 * s1])
    arms(pose, lt, rt, sh + [0, 14, -10], sh + [0, -14, -10])
    head(pose, pitch=math.radians(-12))       # looking up at him
    return pose
crawl = [crawl_pose(i / NC) for i in range(NC)]
m.add_sequence('cling_crawl', crawl, fps=10, loop=True, linear=2 * STEP / 2)

# ---- cling_crawl_to: from the crawl into cling_idle (1.2 s)
to = []
for i in range(12):
    to.append(blend(crawl[i % NC], idle[0], ease(i / 11)))
m.add_sequence('cling_crawl_to', to, fps=10, loop=False)

wider, redone = m.save(path)
print('%s: 6 cling sequences added (%d channels widened, %d sequences re-encoded)' % (path, wider, redone))
