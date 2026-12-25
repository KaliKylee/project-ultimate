#!/bin/bash
# build_fsc.sh OUT.mdl - the game's female scientist: fsc_base.mdl (make_fscientist + fsc_variant
# + fsc_variant3, the same as assemble.sh) + Lora's head + the cling sequences
set -e
T=/home/claude/ultimate/tools
M=$(mktemp -d)/fscientist.mdl; cp /home/claude/lora/fsc_base.mdl $M
python3 $T/fsc_lora_head.py $M $T/../data/lora
python3 $T/fsc_cling_anims.py $M | tail -1
cp $M "$1"
