#!/bin/bash
# "Oh, thank God, you made it" in the female scientist's own voice, spliced from
# her recorded lines (HL:VR female scientist pack): oh (sci_fear7), thank God
# (c1a3_sci_thankgod), you + made it (c2a4_sci_sugicaloff).  usage: make_fsc_madeit.sh FSCIENTIST_DIR OUT.wav
F=$1; OUT=$2; T=$(mktemp -d)
cut() { ffmpeg -v error -y -i "$F/$1" -af "atrim=$2:$3,asetpts=N/SR/TB,afade=t=in:d=0.015,afade=t=out:st=$(python3 -c "print(max(0,$3-$2-0.03))"):d=0.03,loudnorm=I=-18:TP=-2:LRA=7,aresample=22050" -ac 1 -c:a pcm_s16le "$T/$4.wav"; }
sil() { ffmpeg -v error -y -f lavfi -i anullsrc=r=22050:cl=mono -t $1 -c:a pcm_s16le "$T/$2.wav"; }
cut sci_fear7.wav 0.02 0.19 a
sil 0.10 g1
cut c1a3_sci_thankgod.wav 0.0 0.64 b
sil 0.07 g2
cut c2a4_sci_sugicaloff.wav 0.02 0.17 c
cut c2a4_sci_sugicaloff.wav 5.05 5.41 d
printf "file '%s'\n" $T/a.wav $T/g1.wav $T/b.wav $T/g2.wav $T/c.wav $T/d.wav > $T/l.txt
ffmpeg -v error -y -f concat -safe 0 -i $T/l.txt -af "apad=pad_dur=0.15" -ac 1 -ar 22050 -c:a pcm_s16le "$OUT"
rm -rf $T
