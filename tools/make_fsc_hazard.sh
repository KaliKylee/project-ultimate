#!/bin/bash
# Hazard Course follow/wait lines in the female scientist's own recorded voice.
#   fsc_haz_use.wav   "Yes, let's go"            (her yesletsgo, whole)
#   fsc_haz_wait.wav  "Okay... I'll wait right here" (okay from okgetout + illwaithere)
# usage: make_fsc_hazard.sh FSCIENTIST_DIR
F=$1; T=$(mktemp -d)
cut() { ffmpeg -v error -y -i "$F/$1" -af "atrim=$2:$3,asetpts=N/SR/TB,afade=t=in:d=0.012,afade=t=out:st=$(python3 -c "print(max(0,$3-$2-0.03))"):d=0.03,aresample=22050" -ac 1 -c:a pcm_s16le "$T/$4.wav"; }
sil() { ffmpeg -v error -y -f lavfi -i anullsrc=r=22050:cl=mono -t $1 -c:a pcm_s16le "$T/$2.wav"; }
cut okgetout.wav 0.0 0.45 a
sil 0.22 g
cut illwaithere.wav 0.0 0.95 b
printf "file '%s'\n" $T/a.wav $T/g.wav $T/b.wav > $T/l.txt
ffmpeg -v error -y -f concat -safe 0 -i $T/l.txt -af "loudnorm=I=-18:TP=-2:LRA=7,apad=pad_dur=0.1" -ac 1 -ar 22050 -c:a pcm_s16le "$F/fsc_haz_wait.wav"
ffmpeg -v error -y -i "$F/yesletsgo.wav" -ac 1 -ar 22050 -c:a pcm_s16le "$F/fsc_haz_use.wav"
rm -rf $T
