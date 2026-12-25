#!/bin/bash
# Assemble the "ultimate" game folder: previous playable package as the asset
# base + freshly built DLLs + retextured DP NPCs + MMod/DP sounds + config.
set -e
OUT=${1:-/home/claude/game/ultimate}
IN=/home/claude/in
SRC=/home/claude/ultimate/src
T=/home/claude/ultimate/tools
HL=$IN/xash/xash3d-fwgs-win32-i386/valve/models
DP=$IN/dp/delta_particles
MM=$IN/mmod/HL1MMod
rm -rf "$OUT"; mkdir -p "$(dirname $OUT)"
cp -r $IN/fixed/ultimate "$OUT"
rm -rf "$OUT/optional_spirinity_renderer"
cp $SRC/build-srv/dlls/hl.dll "$OUT/dlls/hl.dll"
cp $SRC/build-cl/cl_dll/client.dll "$OUT/cl_dlls/client.dll"

# DP NPC meshes (with their headless/gore body parts) wearing original HL textures
for m in scientist barney zombie islave agrunt houndeye bullsquid controller headcrab barnacle islave_gibs1 hgrunt hassassin; do
  python3 $T/retexture.py $DP/models/$m.mdl $HL/$m.mdl "$OUT/models/$m.mdl"
done
# Half-Life's own crossbow and gluon gun (DP has no real crossbow model and
# its gluon gun has purple arms)
rm -f "$OUT"/models/v_crossbow.mdl "$OUT"/models/p_crossbow.mdl "$OUT"/models/w_crossbow.mdl "$OUT"/models/v_egon.mdl
# sitting scientists use Half-Life's scientist (DP's sitting animations float above the chairs)
cp $HL/scientist.mdl "$OUT/models/scientist_sit.mdl"
cp $HL/scientistt.mdl "$OUT/models/scientist_sitT.mdl"
cp /home/claude/ultimate/data/ultimate_substitutions.cfg "$OUT/features/ultimate_substitutions.cfg"
python3 $T/snack_machines.py $IN/xash/xash3d-fwgs-win32-i386/valve "$OUT/features/snack_machines.cfg" >/dev/null
# DP crowbar: black top, red bottom
python3 $T/recolor_crowbar.py "$OUT/models/v_crowbar.mdl" "$OUT/models/p_crowbar.mdl" "$OUT/models/w_crowbar.mdl"

# DP light gun + gore assets
mkdir -p "$OUT/sprites" "$OUT/sound/common" "$OUT/sound/weapons/impactfx"
cp $DP/sprites/lightbeam.spr "$OUT/sprites/"
cp $DP/sound/common/bodysplat.wav "$OUT/sound/common/"
# HL: MMod water splash sounds
cp $MM/sound/weapons/impactfx/impact_water*.wav "$OUT/sound/weapons/impactfx/"
cp $MM/sound/weapons/explode_water*.wav "$OUT/sound/weapons/"

python3 $T/dedupe_json.py "$OUT/templates"
python3 $T/make_data.py "$OUT"
cp /home/claude/ultimate/data/README_ULTIMATE.txt "$OUT/README_ULTIMATE.txt"
rm -f "$OUT"/t_*.cfg
echo "assembled $OUT"
