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
# the mod's own main menu (FWGS mainui_cpp at the engine build's commit bb47191, plus an
# Achievements page and button: src/mainui/menus/Achievements.cpp, Main.cpp); built with
#   cd src/mainui && mkdir -p build-w && cd build-w && cmake .. -DCMAKE_TOOLCHAIN_FILE=../../tools/mingw32.cmake -DCMAKE_BUILD_TYPE=Release && make
cp $SRC/mainui/build-w/menu.dll "$OUT/cl_dlls/menu.dll"
# achievements: the list, default / hidden icons (yours: gfx/achievements/<id>.tga), the chime
cp /home/claude/ultimate/data/achievements/achievements.txt "$OUT/achievements.txt"
mkdir -p "$OUT/gfx/achievements" "$OUT/sound/ultimate"
cp /home/claude/ultimate/data/achievements/default.tga /home/claude/ultimate/data/achievements/hidden.tga "$OUT/gfx/achievements/"
cp /home/claude/ultimate/data/achievements/icons/*.tga "$OUT/gfx/achievements/"	# the Postal 2 ones
cp /home/claude/ultimate/data/achievements/achievement.wav "$OUT/sound/ultimate/achievement.wav"

# DP NPC meshes (with their headless/gore body parts) wearing original HL textures
for m in scientist zombie islave agrunt houndeye bullsquid controller headcrab barnacle islave_gibs1 hgrunt hassassin; do
  python3 $T/retexture.py $DP/models/$m.mdl $HL/$m.mdl "$OUT/models/$m.mdl"
done
# Barney: Half-Life's own model (DP's looked like a flat blue suit), with a
# headless body option added so his head can come off
cp $HL/barney.mdl $HL/barneyt.mdl $HL/barney01.mdl $HL/barney02.mdl $HL/barney03.mdl "$OUT/models/"
python3 $T/make_headless.py "$OUT/models/barney.mdl" "$OUT/models/barney.mdl"
# Delta Particles Xen tree that can be cut down (stumps + chunks)
cp $DP/models/tree.mdl $DP/models/tree_destroyed.mdl $DP/models/tree_gibs.mdl "$OUT/models/"
# DP scientist sits ~35 units too high for Half-Life seats/stools (bar, offices)
python3 $T/fix_sit_anims.py "$OUT/models/scientist.mdl" >/dev/null
# Dr. Rosenberg: Blue Shift's own scientist model, whole (data/bshift/models, from the user's
# bshift.zip) as models/rosenberg*.mdl, body 3 = his head; only anticlimax3's "rosenberg" uses it.
# A headless option of his head (the DP scientist's bloody headless.bmp stump) so it can come off
python3 $T/make_rosenberg.py /home/claude/ultimate/data/bshift/models "$OUT/models" >/dev/null
HEADLESS_SRC_MODEL=3 python3 $T/make_headless.py "$OUT/models/rosenberg.mdl" "$OUT/models/rosenberg.mdl" "Bip01 Head" 1 "$OUT/models/scientist.mdl" headless.bmp >/dev/null
printf '\n=== Dr. Rosenberg ===\nModel (body, head, animations) from Half-Life: Blue Shift (Gearbox Software / Valve), scientist.mdl\n' >> "$OUT/CREDITS.txt"
# Half-Life's own crossbow and gluon gun (DP has no real crossbow model and
# its gluon gun has purple arms)
rm -f "$OUT"/models/v_crossbow.mdl "$OUT"/models/p_crossbow.mdl "$OUT"/models/w_crossbow.mdl "$OUT"/models/v_egon.mdl
# sitting scientists use Half-Life's scientist (DP's sitting animations float above the chairs)
cp $HL/scientist.mdl "$OUT/models/scientist_sit.mdl"
cp $HL/scientistt.mdl "$OUT/models/scientist_sitT.mdl"
# its animations live in scientist01..07.mdl; the engine looks them up by the model's own name
for g in 01 02 03 04 05 06 07; do cp $HL/scientist$g.mdl "$OUT/models/scientist_sit$g.mdl"; done
cp /home/claude/ultimate/data/ultimate_substitutions.cfg "$OUT/features/ultimate_substitutions.cfg"
# Half-Life: Uplinked (c3a1u0-u10 + its versions of c3a1/c3a1a/c3a1b/c3a2)
UP=$IN/uplinked/uplinked
cp $UP/maps/*.bsp "$OUT/maps/"
# c3a1u3: no Barney in the gargantua room; the gargantua always runs to the gas tank and it always blows
python3 $T/bsp_patch_ents.py "$OUT/maps/c3a1u3.bsp" "$OUT/maps/c3a1u3.bsp" /home/claude/ultimate/data/mapfix/c3a1u3.json >/dev/null
python3 $T/bsp_patch_ents.py "$OUT/maps/c3a1u2.bsp" "$OUT/maps/c3a1u2.bsp" /home/claude/ultimate/data/mapfix/c3a1u2.json >/dev/null
# Uplinked's own node graphs (its scripted scenes were tuned on them); newer than the .bsp so they load
mkdir -p "$OUT/maps/graphs"; cp $UP/maps/graphs/* "$OUT/maps/graphs/"; touch "$OUT"/maps/graphs/*
cp $UP/contain.wad $UP/sample.wad "$OUT/"
mkdir -p "$OUT/sound/misc"; cp $UP/sound/misc/*.wav "$OUT/sound/misc/"
cp $UP/sprites/wsubfog.spr "$OUT/sprites/"
cp $UP/models/garg.mdl $UP/models/gargt.mdl "$OUT/models/"
cp /home/claude/ultimate/data/uplinked_start.cfg "$OUT/"
cp /home/claude/ultimate/data/userconfig.cfg "$OUT/"
# the dash on Alt (pm_shared.cpp PM_Dash): in the controls menu, Alt's default
sed -i 's/^"+use"\t\t\t"#Valve_Use_Items"/"+use"\t\t\t"#Valve_Use_Items"\n"+dash"\t\t\t"Dash"/' "$OUT/gfx/shell/kb_act.lst"
grep -q '"+dash"' "$OUT/gfx/shell/kb_act.lst" || echo '"+dash"			"Dash"' >> "$OUT/gfx/shell/kb_act.lst"
sed -i 's/^"ALT"\t\t\t"+strafe"/"ALT"\t\t\t"+dash"/' "$OUT/gfx/shell/kb_def.lst"
# Postal 2 moves: Options > Keyboard entries and defaults (T zip / mouse 1 piss, X kick, G flip, R reload)
grep -q '"ult_zip"' "$OUT/gfx/shell/kb_act.lst" || sed -i 's/^"+reload"\t\t"#Valve_Reload_Weapon"$/\&\n"ult_zip"\t\t"Zip down \/ up (fire = piss)"\n"ult_kick"\t\t"Kick"\n"ult_flip"\t\t"Flip the bird"/' "$OUT/gfx/shell/kb_act.lst"
sed -i 's/^"t"\t\t\t\t"impulse 201"/"t"\t\t\t\t"ult_zip"/; s/^"r"\t\t\t\t"+reload"/"r"\t\t\t\t"+reload"\n"x"\t\t\t\t"ult_kick"\n"g"\t\t\t\t"ult_flip"/' "$OUT/gfx/shell/kb_def.lst"
# Postal 2 moves: models (built by tools/p2/build) and sounds
mkdir -p "$OUT/models" "$OUT/sound/postal"
cp /home/claude/ultimate/data/postal/models/v_p2_flip.mdl /home/claude/ultimate/data/postal/models/v_bhl_kick.mdl "$OUT/models/"
printf '\n=== Kick ===\nThe HEV leg and kick / stomp animations from Brutal Half-Life (models/v_crowbar.mdl), sound weapons/kick.wav\n' >> "$OUT/CREDITS.txt"
cp /home/claude/ultimate/data/postal/sound/*.wav "$OUT/sound/postal/"
# console and menu / pause menu backgrounds: the photo data/media/menu_photo.webp
python3 $T/make_shell_photo.py /home/claude/ultimate/data/media/menu_photo.webp "$OUT/gfx/shell" >/dev/null
python3 $T/merge_sentences.py "$OUT/sound/sentences.txt" $UP/sound/sentences.txt
python3 $T/detail_for_maps.py "$OUT/maps" $UP/maps/*.bsp >/dev/null
{ echo; echo "=== Half-Life: Uplinked ==="; tr -d '\r' < $UP/credits.txt; } >> "$OUT/CREDITS.txt"
# Half-Life: Anti-Climax (Hezus, 2019) - the campaign continues there when the
# player refuses the G-Man's offer in c5a1 (intro and its own tram scene skipped)
AC=$IN/anticlimax/anticlimax
D=/home/claude/ultimate/data
cp $AC/maps/anticlimax.bsp $AC/maps/anticlimax2.bsp $AC/maps/anticlimax3.bsp "$OUT/maps/"
python3 $T/bsp_patch_ents.py "$OUT/maps/anticlimax.bsp" "$OUT/maps/anticlimax.bsp" $D/mapfix/anticlimax.json >/dev/null
python3 $T/bsp_patch_ents.py "$OUT/maps/anticlimax3.bsp" "$OUT/maps/anticlimax3.bsp" $D/mapfix/anticlimax3.json >/dev/null
# main menu background: c2a3b's flooded hall, live, with the water shader
# (no monsters/items/triggers; the client places the camera)
python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/c2a3b.bsp "$OUT/maps/ult_menu.bsp" $D/mapfix/ult_menu.json >/dev/null
mkdir -p "$OUT/media"; cp $D/media/gamestartup.mp3 "$OUT/media/gamestartup.mp3"
mkdir -p "$OUT/scripts"; printf 'ult_menu\n' > "$OUT/scripts/chapterbackgrounds.txt"
python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/c5a1.bsp "$OUT/maps/c5a1.bsp" $D/mapfix/c5a1.json >/dev/null
# c2a4g: overcast like Delta Particles: hazy sky with a moving cloud layer (its sky_rainy clouds) and outdoor wind
python3 $T/make_rainy_sky.py $IN/dp/delta_particles/models/sky_rainy.mdl "$OUT/gfx/env" >/dev/null
mkdir -p "$OUT/sound/ambience"
for w in wind_outdoor01.wav wind_outdoor02.wav wind_outdoor06; do cp $IN/dp/delta_particles/sound/ambience/$w* "$OUT/sound/ambience/"; done
mv "$OUT/sound/ambience/wind_outdoor06.WAV" "$OUT/sound/ambience/wind_outdoor06.wav" 2>/dev/null
python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/c2a4g.bsp "$OUT/maps/c2a4g.bsp" $D/mapfix/c2a4g.json >/dev/null
# Surface Tension (c2a5*): a thunderstorm - dark storm sky with moving clouds and
# lightning (gl_sky.cpp / cl_dll environment.cpp), env_rain, rain and thunder sounds
python3 $T/make_rainy_sky.py $IN/dp/delta_particles/models/sky_rainy.mdl "$OUT/gfx/env" ult_storm 0.8 >/dev/null
python3 $T/make_rainy_sky.py $IN/dp/delta_particles/models/sky_rainy.mdl "$OUT/gfx/env" ult_stormcliff 0.8 $IN/xash/xash3d-fwgs-win32-i386/valve/gfx/env/cliff >/dev/null
cp $IN/dp/delta_particles/sound/ambience/rain1.wav "$OUT/sound/ambience/ult_rain_out.wav"
cp $IN/dp/delta_particles/sound/ambience/rain_inside.wav "$OUT/sound/ambience/ult_rain_in.wav"
for i in 0 1 2; do cp $IN/dp/delta_particles/sound/ambience/lightning$i.wav "$OUT/sound/ambience/ult_thunder$i.wav"; done
# Time-of-day skies (procedural, skybox_fp.glsl) for the other outdoor maps
python3 $T/make_tod_sky.py "$OUT/gfx/env" >/dev/null
# c1a0d: the photo in Freeman's locker (picture12) is the user's photo, data/media/locker_photo.png
python3 $T/bsp_replace_texture.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/c1a0d.bsp "$OUT/maps/c1a0d.bsp" picture12 $D/media/locker_photo.png --crop 290,0,850,896 --rotate cw --frame 3 >/dev/null
for m in c0a0b c1a3b c1a3c c1a4g c2a2g c2a3d c2a3e c2a4 c2a4e c2a4f; do	# c1a4g: no waste barrels
	python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/$m.bsp "$OUT/maps/$m.bsp" $D/mapfix/$m.json >/dev/null
done
# c2a2h: the restored ("Vector") version - the same level as Half-Life's (identical geometry,
# lighting and VIS), with the scientists who lock themselves in the globe room and open the
# door once you save them. Ours has only one of them: Lora as a female scientist (ult_look 4),
# who thanks you (sound/lora, LORA_1/2) to her music, then opens the retina scanner.
python3 $T/bsp_patch_ents.py $D/maps/c2a2h_vector.bsp "$OUT/maps/c2a2h.bsp" $D/mapfix/c2a2h_vector.json >/dev/null
# c2a2g / c2a2h: fake far-away buildings above the canyon (only Half-Life's VIS
# hid them) hung in the sky as black / beige boxes - turned into sky
python3 $T/bsp_hide_faces.py "$OUT/maps/c2a2g.bsp" "$OUT/maps/c2a2g.bsp" "black:-240,-4040,-16,3924,368,240" "+0~tnnl_lgt1:-240,-4040,-16,3924,368,240" >/dev/null
python3 $T/bsp_hide_faces.py "$OUT/maps/c2a2h.bsp" "$OUT/maps/c2a2h.bsp" "babtech_dr4c:-1248,124,-1480,-792,600,536" "babtech_dr4c:-112,200,-560,212,500,536" >/dev/null
# ...and both silo shafts below them: sealed-off rooms no player can enter (a beige box over the canyon)
python3 $T/bsp_sealed_faces.py "$OUT/maps/c2a2h.bsp" "$OUT/maps/c2a2h.bsp" babtech_dr4c,babtech9d,c2a3_door >/dev/null
for m in c3a1a c3a1u1 c3a1u5 c3a1u7 c3a1u8 c3a1u9; do
	python3 $T/bsp_patch_ents.py "$OUT/maps/$m.bsp" "$OUT/maps/$m.bsp" $D/mapfix/$m.json >/dev/null
done
for m in c2a5 c2a5a c2a5b c2a5c c2a5d c2a5e c2a5f c2a5g c2a5w c2a5x; do
	python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/$m.bsp "$OUT/maps/$m.bsp" $D/mapfix/$m.json >/dev/null
done
# extra weapons placed by hand (Desert Eagle, knife, pipe wrench, medkit, sniper rifle)
for m in c1a2a c1a2b c1a3 c1a4 c2a4b c2a4c c3a2d; do
	python3 $T/bsp_patch_ents.py $IN/xash/xash3d-fwgs-win32-i386/valve/maps/$m.bsp "$OUT/maps/$m.bsp" $D/mapfix/$m.json >/dev/null
done
cp $D/maps/anticlimax*.cfg "$OUT/maps/"
cp $AC/maps/graphs/anticlimax*.nod "$OUT/maps/graphs/"
cp $AC/anti.wad "$OUT/"
cp $AC/Readme.txt "$OUT/ANTICLIMAX_README.txt"
mkdir -p "$OUT/models/anticlimax" "$OUT/sprites" "$OUT/sound/anticlimax"
cp $AC/models/anticlimax/*.mdl "$OUT/models/anticlimax/"
cp $AC/models/fungus*.mdl $AC/models/gman.mdl "$OUT/models/"
# the killable G-Man (Half-Payne by suXinjke): his two death animations from Half-Payne's
# gman.mdl (data/halfpayne) added to ours
python3 $T/gman_death_anims.py "$OUT/models/gman.mdl" /home/claude/ultimate/data/halfpayne/gman.mdl >/dev/null
# his briefcase drops when he dies (models/gman_case.mdl; gman.mdl gets a body without it), and
# his head can come off: a headless body (without the case) with the bloody neck stump
python3 $T/gman_case.py "$OUT/models/gman.mdl" "$OUT/models/gman_case.mdl" >/dev/null
HEADLESS_SRC_MODEL=1 python3 $T/make_headless.py "$OUT/models/gman.mdl" "$OUT/models/gman.mdl" "Bip01 Head" 0 "$OUT/models/scientist.mdl" headless.bmp >/dev/null
python3 $T/gman_hitgroups.py "$OUT/models/gman.mdl" >/dev/null
printf '\n=== Half-Payne (suXinjke) ===\nKillable G-Man (his death animations) and detachable tripmines\n' >> "$OUT/CREDITS.txt"
cp -r $AC/sprites/awards $AC/sprites/lighting "$OUT/sprites/"
cp $AC/sound/anticlimax/*.wav "$OUT/sound/anticlimax/"
python3 $T/merge_sentences.py "$OUT/sound/sentences.txt" $AC/sound/sentences.txt >/dev/null
python3 $T/detail_for_maps.py "$OUT/maps" "$OUT"/maps/anticlimax*.bsp "$OUT/maps/c5a1.bsp" >/dev/null
{ echo; echo "=== Half-Life: Anti-Climax by Hezus (2019) ==="; tr -d '\r' < $AC/Readme.txt | sed -n '/^Credits:/,/^Tools used:/p'; } >> "$OUT/CREDITS.txt"
touch "$OUT"/maps/graphs/*
python3 $T/snack_machines.py $IN/xash/xash3d-fwgs-win32-i386/valve $UP $AC "$OUT/features/snack_machines.cfg" >/dev/null
# DP crowbar: black top, red bottom
python3 $T/recolor_crowbar.py "$OUT/models/v_crowbar.mdl" "$OUT/models/p_crowbar.mdl" "$OUT/models/w_crowbar.mdl"

# DP light gun + gore assets
mkdir -p "$OUT/sprites" "$OUT/sound/common" "$OUT/sound/weapons/impactfx"
cp $DP/sprites/lightbeam.spr "$OUT/sprites/"
cp $DP/sound/common/bodysplat.wav "$OUT/sound/common/"
# HL: MMod water splash sounds
cp $MM/sound/weapons/impactfx/impact_water*.wav "$OUT/sound/weapons/impactfx/"
cp $MM/sound/weapons/explode_water*.wav "$OUT/sound/weapons/"

python3 $T/prune_details.py "$OUT/maps" $IN/xash/xash3d-fwgs-win32-i386/valve/maps >/dev/null
python3 $T/dedupe_json.py "$OUT/templates"
python3 $T/fix_shotgun_alt.py "$OUT/templates/weapons/dp/shotgun.json"
python3 $T/hud_orange.py "$OUT/sprites" >/dev/null
python3 $T/make_data.py "$OUT"

# PrimeXT renderer (merged into client.dll): shaders, materials, effects,
# aurora particle systems, plus decal and particle textures made from HL's own
PX=/home/claude/ultimate/primext/game_dir
cp -r $PX/glsl $PX/particles "$OUT/"
mkdir -p "$OUT/gfx" "$OUT/scripts"
cp -r $PX/gfx/. "$OUT/gfx/"
cp $PX/scripts/materials.def $PX/scripts/default_hl1.mat "$OUT/scripts/"
cp $PX/sprites/decimal.spr $PX/sprites/raindrop.spr $PX/sprites/snowflake.spr $PX/sprites/waterring.spr "$OUT/sprites/"
# MMod's splash column is an index-alpha sprite, which PrimeXT can't draw: make it additive
python3 $T/spr_indexalpha_to_additive.py "$OUT/sprites/water_splash_upright.spr" "$OUT/sprites/water_splash_upright.spr"
# MMod muzzle flashes: their glow fills the whole frame, which showed as a square box (func_tank, grunts); fade the frame edges
python3 $T/spr_fade_edges.py "$OUT"/sprites/muzzleflash.spr "$OUT"/sprites/muzzleflash1.spr "$OUT"/sprites/muzzleflash2.spr "$OUT"/sprites/muzzleflash3.spr >/dev/null
python3 $T/spr_black_level.py "$OUT"/sprites/muzzleflash.spr "$OUT"/sprites/muzzleflash1.spr "$OUT"/sprites/muzzleflash2.spr "$OUT"/sprites/muzzleflash3.spr "$OUT"/sprites/explosion_fireball*.spr "$OUT"/sprites/explosion_sparkies*.spr "$OUT"/sprites/explosion_afterfire_classic*.spr
python3 $T/make_pxt_decals.py $PX/gfx/decals/decalinfo.txt "$OUT" $IN/xash/xash3d-fwgs-win32-i386/valve/decals.wad "$OUT/decals.wad"
# Postal 2's fluids (stream / vomit sprites, urine puddle, drop and vomit decals; from nathans.utx)
python3 $T/p2/make_p2_fx.py /home/claude/ultimate/data/postal/fx "$OUT"
python3 $T/make_pxt_particles.py $PX/gfx/particles/effects.txt "$OUT"
# Female scientists: own model, voice, sentences and entities next to the male ones
python3 $T/make_fscientist.py $IN/fscientist "$OUT" $IN/xash/xash3d-fwgs-win32-i386/valve/sound/scientist
# skin 1: another look for her Scarlet head (magenta shirt, striped tie, brown hair)
python3 $T/fsc_variant.py "$OUT/models/fscientist.mdl"
# two more looks from the user's own texture sheets (Ptheresa head): skin 2 dark brown hair,
# magenta shirt and tie; skin 3 blonde, red blouse
python3 $T/fsc_variant3.py "$OUT/models/fscientist.mdl" $T/../data/fsc_dark_sheet.png dark
python3 $T/fsc_variant3.py "$OUT/models/fscientist.mdl" $T/../data/fsc_blonde_sheet.png blonde
# a fifth look: Lora's head (face, long dark hair, headpiece, choker) as head 6
python3 $T/fsc_lora_head.py "$OUT/models/fscientist.mdl" $T/../data/lora
# the kneeling, clinging scientist from the 1997 tech demo (cling_* sequences)
python3 $T/fsc_cling_anims.py "$OUT/models/fscientist.mdl"
# Lora's own models (built by /home/claude/lora/lora_mdl.py: her mesh on the female scientist's skeleton)
cp $D/lora/lora.mdl $D/lora/lora_nude.mdl "$OUT/models/"
# test map: the user's room with the three versions of her
python3 $T/bsp_patch_ents.py $D/maps/myroom.bsp "$OUT/maps/cling_test.bsp" $D/mapfix/cling_test.json >/dev/null
# Anti-Climax ending lines in the female scientist's voice (her own recordings)
bash $T/make_fsc_madeit.sh "$OUT/sound/fscientist" "$OUT/sound/fscientist/ac_madeit.wav"
ffmpeg -v error -y -i "$OUT/sound/fscientist/c1a1_sci_4scan.wav" -af "atrim=0:3.66,afade=t=out:st=3.58:d=0.08" -ac 1 -ar 22050 -c:a pcm_s16le "$OUT/sound/fscientist/ac_alive1.wav"
# Hazard Course scientist lines in her voice: follow/wait from her own recordings
# (make_fsc_hazard.sh); the three long lines by voice conversion of holo/tr_sci_*
bash $T/make_fsc_hazard.sh "$OUT/sound/fscientist"
VC_CACHE=$IN/fscientist/vc_model.npz python3 $T/fsc_voiceconv.py $IN/xash/xash3d-fwgs-win32-i386/valve/sound/scientist "$OUT/sound/fscientist" "$OUT/sound/fscientist" $IN/xash/xash3d-fwgs-win32-i386/valve/sound/holo/tr_sci_{goodwork,hardlynoticed,nextstation}.wav >/dev/null
python3 - "$OUT/sound/sentences.txt" <<'PY'
import sys
p=sys.argv[1]; L=open(p,encoding='latin1').read().splitlines()
new=['FRO_MADEIT fscientist/ac_madeit','FRO_FEAR fscientist/sci_fear1','FSC_ALIVE1 fscientist/ac_alive1','FSC_ALIVE2 fscientist/freemanalive','FSC_HAZ_OK0 fscientist/fsc_haz_use','FSC_HAZ_WAIT0 fscientist/fsc_haz_wait','FSC_GOODWORK fscientist/tr_sci_goodwork','FSC_HARDLYNOTIC fscientist/tr_sci_hardlynoticed','FSC_NEXTSTATION fscientist/tr_sci_nextstation','LORA_1 lora/lora_1','LORA_2 lora/lora_2']
keys={n.split()[0] for n in new}
L=[l for l in L if l.split(' ')[0] not in keys]+new
open(p,'w',encoding='latin1',newline='\r\n').write('\n'.join(L)+'\n')
PY
{ echo; echo "=== Female scientists ==="; echo "Model: f_scientist_low_for_hl1 v2 by Eye oh the Aist"; tr -d '\r' < $IN/fscientist/credits.txt; echo "Voice: HL:VR female scientists voice pack"; } >> "$OUT/CREDITS.txt"
# Improved Hazard Course (TWHL vault #7031: hazard01-05, Gina hologram by
# TCHORGO) replaces Half-Life's t0a0 training; its shooting range M4 is the
# mod's weapon_9mmAR (kept as the M4 there, see ultimate_substitutions.cfg)
HZ=$IN/hazard
cp $HZ/compiled_bsp/hazard0*.bsp "$OUT/maps/"
cp $HZ/compiled_bsp/graphs/hazard05.nod "$OUT/maps/graphs/"; touch "$OUT/maps/graphs/hazard05.nod"
cp $HZ/models/holo.mdl "$OUT/models/holo.mdl"
sed -i 's/^trainmap .*/trainmap "hazard01"/' "$OUT/liblist.gam"
# room for the mod's effects: with the engine's 500 short-lived effects, blood, sparks and
# debris used them all up in a fight and explosions lost their fireball and smoke
grep -q "max_tempents" "$OUT/liblist.gam" || printf 'max_tempents "2048"\nmax_particles "8192"\nmax_beams "512"\n' >> "$OUT/liblist.gam"
cp /home/claude/ultimate/data/gameinfo.txt "$OUT/gameinfo.txt"
{ echo; echo "=== Improved Hazard Course (TWHL vault #7031) ==="; tr -d '\r' < $HZ/models/CREDITS.txt; } >> "$OUT/CREDITS.txt"
# Lora's voice lines and the music when you save her in c2a2h (the user's own)
mkdir -p "$OUT/sound/lora"; cp /home/claude/ultimate/data/sound/lora/*.wav "$OUT/sound/lora/"
# double jump sound (the user's own)
mkdir -p "$OUT/sound/player"; cp /home/claude/ultimate/data/sound/doublejump.wav "$OUT/sound/player/doublejump.wav"
# the dash (Doom Eternal sounds from the user): dash1/2, dash_recharge1/2
cp /home/claude/ultimate/data/sound/player/dash*.wav "$OUT/sound/player/"
# severed heads you can pick up and throw (ultimate_gore.cpp gore_head): head-only
# copies of the NPC models that can lose their head, plus their external textures
mkdir -p "$OUT/models/heads"
# people only: aliens and zombies keep the Delta Particles head burst
for m in barney fscientist gman hassassin hgrunt scientist; do
	SRC="$OUT/models/$m.mdl"; [ -f "$SRC" ] || SRC="$IN/xash/xash3d-fwgs-win32-i386/valve/models/$m.mdl"
	[ -f "$SRC" ] || continue
	# with a bloody neck stump (the Delta Particles scientist's headless.bmp; yellow for aliens),
	# the mouth hanging open and blood over the face and hair (--bloody);
	# the head model carries its own textures then, no ...T.mdl needed; Lora (fscientist LoraHead)
	# keeps her neck and hair on Spine3: --rebone takes them off with her head
	python3 -I $T/mdl_headonly.py "$SRC" "$OUT/models/heads/$m.mdl" --cap "$OUT/models/scientist.mdl" --bloody --gib --rebone LoraHead --rebone-all 56.8 >/dev/null || continue
done
# Rosenberg's severed head (his own model's head)
python3 -I $T/mdl_headonly.py "$OUT/models/rosenberg.mdl" "$OUT/models/heads/rosenberg.mdl" --cap "$OUT/models/scientist.mdl" --bloody --gib >/dev/null
# No HD textures (removed for good). World textures in Delta Particles' style instead:
# every surface texture of the game's maps redone from Delta Particles' own textures
# (tools/dp_retexture.py; signs, panels, lights, cut-outs etc. keep Half-Life's), written
# as textures/<name>.dds which PrimeXT draws in place of the map's texture.
# tools/dp_keep.txt: textures checked in the levels and kept as Half-Life's.
rm -rf "$OUT/textures"
if [ ! -d $IN/dptex_out/textures ] && [ -f $IN/delta_particles/mod.wad ]; then
	python3 -I $T/dp_gather_textures.py $IN/dptex_targets.pkl "$OUT" $IN/valve
	python3 -I $T/dp_gather_textures.py --wads $IN/dptex_dp.pkl $IN/delta_particles/mod.wad $IN/delta_particles/hum-vee.wad
	python3 -I $T/dp_retexture.py $IN/dptex_targets.pkl $IN/dptex_dp.pkl $IN/dptex_out $T/dp_keep.txt
fi
if [ -d $IN/dptex_out/textures ]; then
	mkdir -p "$OUT/textures"
	cp $IN/dptex_out/textures/*.dds $IN/dptex_out/textures/dp_mapping.json "$OUT/textures/"
fi
# the kept copy of those textures (data/dptex: what the game ships) when the inputs aren't here
if [ ! -d $IN/dptex_out/textures ] && [ -d /home/claude/ultimate/data/dptex ]; then
	mkdir -p "$OUT/textures"
	cp /home/claude/ultimate/data/dptex/* "$OUT/textures/"
fi
# Postal 2 reactions for the friendly people: p2_puke (pissed on) and p2_groin (kicked in the balls)
for m in scientist fscientist lora lora_nude barney otis cleansuit_scientist rosenberg; do
	[ -f "$OUT/models/$m.mdl" ] && python3 $T/p2/npc_puke_anims.py "$OUT/models/$m.mdl"
done
cp /home/claude/ultimate/data/README_ULTIMATE.txt "$OUT/README_ULTIMATE.txt"
rm -f "$OUT"/t_*.cfg
echo "assembled $OUT"
