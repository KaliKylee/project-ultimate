#!/usr/bin/env python3
"""gman_death_anims.py gman.mdl HALFPAYNE_gman.mdl - the G-Man's two death animations from
Half-Payne (suXinjke): "gutshot" (ACT_DIE_GUTSHOT) and "headshot" (ACT_DIE_HEADSHOT), added
to our G-Man model. Their skeleton is ours without three bones (Dummy23, Bone07, cell: those
keep our idle pose); the frames are copied bone by bone, by name, as absolute values. In place."""
import sys, os, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl_anim as A
ours, theirs = A.Model(sys.argv[1]), A.Model(sys.argv[2])
if 'headshot' in ours.seqnames:
    sys.exit('%s: already has the death animations' % sys.argv[1])
rest = ours.frames('idle01')[0]
for name, act in (('gutshot', 68), ('headshot', 66)):
    F = theirs.frames(name)
    out = np.repeat(rest[None], len(F), 0)
    for b, n in enumerate(ours.names):
        if n in theirs.idx:
            out[:, b] = F[:, theirs.idx[n]]
    fps = float(np.frombuffer(bytes(theirs.d[theirs.si + theirs.seq(name) * 176 + 32:][:4]), np.float32)[0])
    ours.add_sequence(name, out, fps=fps, loop=False, like='idle01', activity=act)
    print('%s: %d frames at %.0f fps' % (name, len(F), fps))
ours.save(sys.argv[1])
