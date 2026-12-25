#!/bin/bash
# Builds models/v_p2_flip.mdl (Paradise Lost's flip-the-bird arms in the HEV suit: orange sleeve,
# dark rubber glove) from the UE Viewer export of the user's Paradise Lost files (FUArms.ukx,
# MP_FParms.utx), and models/v_bhl_kick.mdl from Brutal Half-Life's v_crowbar.mdl.
#   O   : UE Viewer export folder (FUArms/..., MP_FParms/...)
#   BHL : Brutal Half-Life's models/v_crowbar.mdl
#   S   : studiomdl.exe (run under Wine)
# The HEV sleeve (data/postal/src/hev_sleeve.png) is delta_suit_sleeve of our models/v_crowbar.mdl.
# (tools/p2/bhl_fist.py makes the Brutal Half-Life chrome-fist version instead - not used.)
set -e
T=$(dirname "$0"); OUTD=${OUTD:-/home/claude/ultimate/data/postal}
mkdir -p /tmp/p2fu
python3 $T/hev_flip_tex.py $O/MP_FParms/Texture/LS_hands_dude.tga $OUTD/src/hev_sleeve.png /tmp/hev_flip.tga
python3 $T/psk2smd.py $O/FUArms/SkeletalMesh/pl_fuckyou_arms.psk $O/FUArms/MeshAnimation/anim_PL_fuckyou.psa /tmp/hev_flip.tga /tmp/p2fu v_p2_flip Idle:idle pl_fuckyou:flip1 pl_fuckyoutwice:flip2 --offset 0 0 -3 >/dev/null
python3 $T/flip_cuff.py /tmp/p2fu/v_p2_flip_ref.smd	# taper + cap the sleeve end, two-sided cuff
cp $OUTD/src/v_p2_flip.qc /tmp/p2fu/
(cd /tmp/p2fu && timeout 120 env -i PATH=/usr/bin:/bin HOME=/root WINEDEBUG=-all wine $S v_p2_flip.qc 2>&1 | grep -i error || true)
cp /tmp/p2fu/v_p2_flip.mdl $OUTD/models/
python3 $T/bhl_kick_model.py $BHL $OUTD/models/v_bhl_kick.mdl
