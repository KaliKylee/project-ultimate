HALF-LIFE: ULTIMATE  (Xash3D FWGS build)
========================================
Plays the original Half-Life campaign (maps come from your valve folder),
with Half-Life: Uplinked's chapter built into "We've Got Hostiles", and
Delta Particles weapons and gore, Spirinity (Trinity) water, Half-Life: MMod
effects and The Big Boned and The Curious snacks.

INSTALL
-------
1. Extract the zip into your Xash3D folder, next to xash3d.exe and valve
   (replace any older "ultimate" folder).
2. Run "Play Half-Life Ultimate.bat" (starts at c0a0) or
   "Play Ultimate Menu.bat" (main menu).
   Command line: xash3d.exe -game ultimate -console
3. The developer console opens with the ~ key (the launchers start the game
   with -console; userconfig.cfg binds ~ to it).

WHAT'S IN IT
------------
Renderer ..... PrimeXT's renderer is built into the mod's client: per-pixel
               lighting and dynamic shadows, HDR, realistic water
               on every water surface (clear refraction that tints with depth,
               live mirror reflections, animated ripples), beautiful underwater view (rippling surface overhead, light rays,
               caustics, blue-green tint - everything stays visible), realistic splashes when water is shot (spray
               of droplets, mist, foam),
               projected flashlight, PrimeXT decals and particles. Lighting
               is tuned to match the original Half-Life brightness.
               Settings (console):
                 gl_renderer 0/1            original engine / PrimeXT renderer
                 gl_goldsrc_lightgamma 1.1  map brightness (higher = brighter)
                 gl_water_reflections 0/1   mirror reflections on water (on)
                 gl_water_reflection_scale  reflection resolution (0.5; 1 = full, slower)
                 gl_underwater_fx 0..2      underwater effect strength (1)
                 gl_water_fog 0/1           fog when diving (off)
                 gl_waterblur 0/1           blur when diving (off)
                 gl_water_vis 0/1/2         see through water (2 = everything)
                 r_tonemap 0/1              tone mapping + eye adaptation
               (It replaces the Trinity/Spirinity renderer the mod used before.)
Weapons ...... Delta Particles weapons with the original HEV arms.
               Light gun (gauss) works like in Delta Particles: one charge in
               the gun, a single 200-damage ray that goes through enemies,
               automatic recharge after each shot, no alternate fire.
               Crowbar: DP model, black top / red bottom.
NPCs ......... Delta Particles NPC models (scientists, soldiers, assassins,
               zombies, aliens) repainted to the original Half-Life look, so
               they keep DP's gore body parts. Security guards (Barney) use
               Half-Life's own model with a headless body added for gore.
               Sitting scientists use Half-Life's own model so they sit on
               their chairs.
Gore ......... Delta Particles style: a killing hit to the head with ANY
               weapon takes the head off every enemy that has one -
               scientists, guards, soldiers, assassins, zombies,
               vortigaunts, alien grunts, controllers, houndeyes and
               bullsquids - skull/chunks fly, blood bursts, the neck keeps
               spurting. Guns never burst a whole body, explosions do.
               Headcrabs and baby crabs burst from a solid kill; a barnacle
               is torn open (DP's gibbed barnacle body) and still hangs;
               Xen trees can be cut down (100 health): the trunk breaks into a
               torn stump and chunks fly off, like in Delta Particles;
               the gargantua, big momma, tentacles and Nihilanth keep their
               own deaths. Gibs bleed while flying and can stick to walls.
Ragdolls ..... Every NPC plays its death animation first; when it ends the
               body goes limp and becomes a real physics ragdoll (Bullet
               physics): it slides down stairs and slopes, falls off ledges,
               flops when you shoot it (the limb you hit moves), is thrown
               by explosions, sinks slowly in water and rests on doors,
               lifts and trains (moving with them). Gore stays: a headshot
               takes the head off before the fall and the headless body is
               what goes limp; explosions still gib; you can keep shooting
               and gibbing the body where it lies. A body stays visible
               wherever it came to rest, from any distance and angle.
               Works for humans,
               zombies, aliens, houndeyes...; bosses, barnacles, flying and
               mounted things keep their own deaths. Bodies that are far
               over the limit (rag_max) freeze in place.
Main menu .... A live background: Half-Life's flooded hall from "On A
               Rail" (c2a3b) with the reflective water, the camera slowly looking
               around, and its own music (media/gamestartup.mp3, looping).
Carrying ..... Press USE on a crate or box you can push (func_pushable)
               to pick it up; it floats in front of you and follows your
               view. USE again sets it down, primary fire throws it. Big
               crates (over 100 units) stay too heavy to lift.
Effects ...... HL: MMod explosions, wall puffs, water splashes with MMod's
               splash sounds: your bullets, enemy bullets, explosions, and
               anything that falls into water (you, monsters, bodies, gibs,
               grenades, items).
Under water .. Source-like green water fog instead of GoldSrc's brown one;
               looking up shows the room/sky above through the surface.
Flashlight ... a real torch beam from your suit (F), with a clean round edge.
Snacks ....... Big Boned food: doughnuts, bananas, peppers, meals, coffee and
               candy bars. Walk over food or press USE on it to eat it (works
               at full health too, with Big Boned's eating sounds).
               Snack machines work: look at the white snack machine and press
               USE while its light is green - a candy bar drops out of the
               slot at the bottom onto the floor; walk over it or press USE on
               it to eat it (red light = empty, 5 bars per machine). Dead
               staff/soldiers and wooden crates sometimes drop food. Healing
               only, no money.
Uplinked .... Half-Life: Uplinked (by its author, see CREDITS.txt) is built
               in. In "We've Got Hostiles" the campaign takes Uplinked's
               detour: c3a1a leads into the eleven Uplinked maps
               (c3a1u0-c3a1u10), which bring you back to c3a1 and on to
               "Power Up". Uplinked's own c3a1/c3a1a/c3a1b/c3a2 replace the
               originals. Everything above works there too: water shader,
               gore, DP weapons/NPCs, snacks, splashes, flashlight.
               Jump straight in: "Play Uplinked.bat" (starts at c3a1u0 with
               the HEV suit and the weapons you'd have by then), or in the
               console: map c3a1a
Anti-Climax .. Half-Life: Anti-Climax (Hezus, 2019) is the campaign's new
               ending. In c5a1 (the G-Man's tram), ACCEPT the job by walking
               into the portal and you get Half-Life's ending as before.
               REFUSE by staying in the tram and, instead of dying in the
               alien grunt arena, you're sent to Xen with just the HEV suit
               and long jump module - "a battle you have no chance of
               winning" - and Anti-Climax plays out from there (its own
               intro and tram scene are skipped). Everything from the
               Ultimate mod works there too. The vortigaunts there are your
               allies (they fight the alien grunts and controllers, never
               you), the Koso bar can be eaten, and it ends with Half-Life's
               own end credits. Walkthrough: ANTICLIMAX_README.txt.
               (Anti-Climax's own readme, with the author's credits)
               Jump straight in: "Play Anti-Climax.bat" (console: map anticlimax)
Weapons map .. c1a3d's MP5 is the SMG (uses Glock 9mm ammo). The crossbow and
               gluon gun use Half-Life's own models.

SETTINGS (console or skill.cfg)
-------------------------------
gore_enable 0/1, gore_gib_damage, gore_headshot_damage, gore_gib_stick, gore_gib_count, gore_debug
food_drop_chance, food_crate_chance, vending_snack_chance
te_water 0 ............ turn the water shader off
te_engine_world 1 ..... leave at 1 on Xash3D
carry_enable 0/1, carry_maxsize, carry_throw ... object carrying
rag_enable 0/1 ........ ragdolls (server and client)
rag_max 24 ............ ragdolls simulated at once (older ones freeze)
rag_hitforce, rag_blastforce, rag_joint ... how hard hits/blasts push, joint looseness

IF SOMETHING GOES WRONG
-----------------------
Start with  -dev 2 -log  and send engine.log from the Xash3D folder.

CREDITS
-------
Featureful SDK (FreeSlave) - code base
PrimeXT (SNMetamorph and contributors) - renderer, decals, particles, post-processing
Delta Particles (Yuri 'XF-Alien' Epifantsev) - weapons, NPC models, sounds
Half-Life: MMod - effects, sprites, sounds
The Big Boned and The Curious (Hazard Team) - food models and sounds
Bullet Physics (Erwin Coumans and contributors, zlib licence) - ragdoll physics
HL1RagdollMod / GoldsrcPhysics - the death-animation-then-ragdoll idea
Half-Life FX (Chain Studios) - the inspiration for the severed heads, blood pools and explosions (no HLFX files are used)
Trinity renderer (Andrew Lucas) / Spirinity (FranticDreamer) - the mod's earlier renderer
Half-Life (Valve)

- Hidden brush entities (render mode set, FX amount 0) stay hidden like in original Half-Life, e.g. the c3a1u4 hatch.

FEMALE SCIENTISTS
- Female scientists now live next to the male ones. They don't replace anybody.
- Her model is models/fscientist.mdl. Her voice is in sound/fscientist. Her lines are the FSC_* sentences, and her captions are pink.
- About 35% of the maps' scientists (walking, sitting and dead) are women. Change it in the console: ult_female_scientists 0-100 (0 = none, 100 = all).
- Mappers can place monster_scientist_female, monster_sitting_scientist_female and monster_scientist_dead_female.
- If a map script needs an animation she doesn't have, that scientist stays a man.
- Her head comes off on a killing headshot like the male scientists' head does, leaving a bloody neck stump, and explosions blow her apart.
- Her voice is as loud as the male scientists'.
- Map speakers that play a scientist's voice (the falling elevator's screams, intercom lines) use her voice when the scientist nearest to them is a woman.
- Credits: model "f_scientist_low_for_hl1 v2" by Eye oh the Aist. Voice: HL:VR female scientists voice pack.

- NPC lighting uses Half-Life's own model lighting again (light wraps around the model, gamma brightened), so NPCs are as bright as in the original renderer.

WEATHER
- c2a4g is overcast like Delta Particles: a grey sky with a moving cloud layer (Delta Particles' storm clouds) that fades into haze at the horizon. Only the sky is hazy; the level itself has no fog.
- Outdoor wind sounds in c2a4g's open areas (Delta Particles' wind loops).
- Surface Tension (c2a5 - c2a5x) is a thunderstorm: a dark storm sky with moving clouds, lightning flashing in the clouds every 9-24 seconds with thunder a moment later, and rain everywhere under the open sky (drops, splashes, ripples on water).
- Rain sound: loud outside, a muffled rain-on-the-roof sound indoors, changing smoothly as you walk in and out. Sounds from Delta Particles.
- cl_weather 0 turns the rain off, 1-3 sets how heavy it is.
- Map fog (env_fog) works with the new renderer, for maps that have it.

DYNAMIC SKIES
- Outdoor maps have a living sky drawn by the renderer: a colour gradient, the sun with its glow, or the moon with stars at night, and puffy clouds drifting across.
- Day: c0a0b, c2a4, c2a4e, c2a4f, c3a1a. Evening (the sun slowly sinks): c1a3b, c1a3c, c3a1u1, anticlimax3. Sunrise (the sun slowly rises): c2a3d, c2a3e. Night with moon and twinkling stars: c2a2g, c2a2h, c3a1u7, c3a1u8, c3a1u9.
- c2a4g and Surface Tension keep their rain and storm skies. Xen keeps its own skies.
- Anti-Climax ending: Rosenberg and the scientists at the bar are always men (no female scientists in that scene). (The female versions of their lines, "Oh, thank God, you made it" etc., stay in the game files.)

HAZARD COURSE
- The training (New Game > Hazard Course) is now the Improved Hazard Course (TWHL vault #7031, hazard01-05) with its Gina hologram (model by TCHORGO).
- Its shooting range has the M4 (the mod's assault rifle) with magazines and grenades.
- When the scientists in the course are women, they speak in her voice. "Yes, let's go" and "Okay... I'll wait right here" (follow / wait) are her own recordings; the three longer course lines ("Good work...", "I hardly noticed...", "...the next station") are made in her voice from the male recordings (voice conversion trained on the two scientist voice packs, picking her real voice texture frame by frame). All live in sound/fscientist.

EXTRA WEAPONS IN THE MAPS
- c1a2a: a Desert Eagle next to the shotgun.
- c1a2b: a Desert Eagle and a second shotgun by the desk.
- c1a3: a knife at the feet of the dead scientist sitting in the corner.
- c1a4: a pipe wrench on the table with the crowbar.
- c2a4b: a dead security guard with a knife at his feet.
- c2a4c: a dead scientist with a medkit (the healing tool) in the red-lit room.
- c2a5e: a pipe wrench on the crate in the storage room, a sniper rifle and its ammo on the ammo shelf.
- c3a2d: a sniper rifle and ammo in front of the shelf with the health kits.

SKY LEAKS
- The maps' visibility data hid a few faces that you can actually see (cracks in canyon walls and ceilings), and the sky showed through them. The renderer now draws every part of the map in view; the sky still covers what is behind it, like in Half-Life. ult_fullvis 0 goes back to the old way.
- Sky faces only hide what is behind them when you look at their front, like in Half-Life.

RAGDOLLS (HALF-LIFE 2 STYLE)
- No death animations: a monster goes limp the moment it dies, keeps the speed it had and is pushed by the shot that killed it (a shotgun blast or an explosion throws the body). Gore, heads coming off and gibbing work as before. Bosses and things that hang or fly keep their own deaths.
- More natural joints: stiff spine and neck, knees and elbows that bend the right way and hardly twist, no bouncing.
- rag_deathanim 1 brings the death animations back.

PHYSICS PROPS
- Movable boxes and barrels, and loose wooden/metal crates, are physics objects like in Half-Life 2: they fall, tumble, spin and land on a side; barrels roll. Drop or throw one and it turns in the air.
- Bullets, crowbar hits and explosions push them; walking into them pushes them; wooden crates float in water.
- Pick one up with USE, throw it with ATTACK (it spins).
- Objects the map itself scripts (the sample cart in the test chamber, the explosive cans in c2a5) stay like the original, so the cart rolls straight into the analysis port.
- c2a4f laser room: if the crate ends up in the big laser's path, you don't have to get it out
  of the way. Shoot the lowered laser shield (the "Shieldsafe" screen) and it lifts; the wall
  behind it is weak now - one shot from the gauss (or any gun) blows it open and you walk
  through. Works on a full campaign playthrough and on old saves too.
- Uplinked (c3a1u8): tuning the transmitter to the USNRC works again. The dial moves a hidden
  little box along the frequency scale, and the physics props had taken that box over.
- phys_props 0 turns this off, phys_breakables 0 keeps the crates static (only movable boxes are physics).

PICKING UP GUNS
- A gun you already have is picked up even when your ammo for it is full (ult_pickup_full 0 for the old behaviour).

FROM HALF-PAYNE (suXinjke)
- Detachable tripmines: look at a planted tripmine within arm's reach (as far as in
  Half-Payne) and press USE: it switches off at once, pops off the wall and drops to the
  floor as a tripmine you can pick up. Tripmines a map sets off with a trigger still go off.
- Killable G-Man: one hit kills him. He bleeds, falls with his own death animations
  ("gutshot" or "headshot", taken from Half-Payne's G-Man model) or goes limp as a ragdoll,
  and explosions can blow him apart. Nobody else attacks him: only you can.
  A crowbar blow (to the head or the chest) or a killing head hit takes his head off like the
  scientists' - he no longer bursts from a crowbar blow; only explosions and huge hits blow
  him apart: a severed head with the mouth
  hanging open, blood over the face and the neck stump underneath, and a bloody stump on the
  body. When he dies he drops his briefcase: an object of its own you can push, shoot, pick
  up (USE) and throw.

DOUBLE JUMP
- Press jump again in the air for a second jump (once, until you land). ult_doublejump 0 turns it off.

HALF-LIFE FX STYLE GORE AND EXPLOSIONS
---------------------------------------------------
Inspired by Half-Life FX (Chain Studios). HLFX's code is closed and its files may not be
reused, so all of this is this mod's own work; none of HLFX's files are in it.
- Severed heads: kill someone with the crowbar (a blow to the head or the body) and their
  head comes off whole - the person's own head with their face, and a bloody neck stump
  underneath. It drops next to the body and stays there: look at it and press USE to
  pick it up, ATTACK to throw it. It rolls a little, bleeds where it lands and can be
  kicked around; bullets only push it, an explosion bursts it.
  Guns work as before (Delta Particles): a killing head shot bursts the head (skull, bits,
  blood, the neck spurting).
  gore_heads 2 = gun head shots also leave a whole head, 0 = never (the old skull gib);
  gore_head_burst 1 = shooting a head bursts it; gore_head_max (16 heads at once, the
  oldest goes); gore_head_life (seconds, 0 = until the level ends).
- Severed heads (update): they never get lost in walls or fall out of the world (a head
  that does goes back to where it last lay), you can pick them up from further away
  (aim near them), and shooting or hitting one with the crowbar bursts it into bits
  (gore_head_health 40; gore_head_burst 0 = only explosions burst it).
- Gibs: every gib (bits of heads and bodies) can be picked up (USE) and thrown (ATTACK),
  pushed around by shooting or hitting it, and shot to pieces. gore_gib_props: how many
  can be physics objects at once (48, the oldest goes).
- Blood pools: blood spreads into a pool under a body once it lies still (red, or yellow
  for aliens). gore_bloodpools 0 / cl_bloodpools 0 turn it off.
- Explosions (Half-Life FX style): more fireballs burst out around the first one, a
  shower of sparks, burning debris flies off trailing smoke and keeps burning where it
  lands, thick smoke rolls up for a couple of seconds. Fire always sits on the ground.
- Explosions also throw glowing embers, send up a column of smoke, shake the screen and
  leave fire burning on the floor for a few seconds (it burns what stands in it). Map
  explosions get this too. fx_explosion_embers / _smoke / _shake / _fire 0 turn them off,
  fx_explosion_fire_damage sets the burn damage (0 = none).
- Muzzle flashes: every gun shows its flash at the end of the barrel, every shot (with
  the PrimeXT renderer they showed for no weapon, or late and off to the side).
  cl_muzzleflash_scale sets their size (0 = off).
- Severed heads hang their mouth open and have blood over the face and hair.
- Map entities from HLFX: env_gasexplosion, scripted_behead.

UPDATE
- The HD textures are gone for good: the game uses Half-Life's own textures.
- No bloom and no god rays any more.
- Flashlight: a proper projected torch beam (a cone from your suit with a round edge)
  instead of the light ball that sat where you aimed (it lit a held head or gib up into
  a glowing red blob).
- Severed heads bounce off walls and the floor, tumble and roll to a stop like the other
  gibs (they used to stop dead against a wall and drop).
- Textures: Half-Life's own everywhere (boxes and crates too), except the canyon rocks and
  cliffs (Delta Particles' cliff texture) with the ground on them (the pink gravel and
  cracked mud: Delta Particles' gravel and dirt). Delete the textures folder for
  all-original Half-Life textures.
- Severed heads now move exactly like the other gibs: they tumble through the air, bounce
  back off walls and the floor, slide to a stop instead of rolling like a ball, and then
  lie upright on the neck. Gibs you pick up or shoot settle the same way.
- Severed heads and gibs no longer react to you: you walk over them (they don't get
  kicked about or stand on your feet), like Half-Life's gibs. Shooting, hitting,
  picking up and throwing them works as before.
- Severed heads now act like in Half-Life FX: thrown, a head tumbles, splats blood on the
  wall it hits, bounces off, rolls a little leaving a blood trail and stops smoothly where
  it lies (no snapping, no jitter). In water it slows down and sinks.

- Severed heads now use Brutal Half-Life's own head code: a head is a Half-Life gib
  (bouncing movement, the same touch code as BHL), so it flies off, bounces off walls and
  the floor, leaves blood decals where it lands, slides to a stop and lies flat on the
  ground. Pick it up with USE, carry it, and throw it with ATTACK; once you let go it is a
  gib again. You walk over heads, they never react to your legs.
- Severed heads no longer sink into the floor or fall under the map: a head you hold
  stays above the floor and out of walls, and a head you drop or throw is put back in
  the open.
- Severed heads really lie on top of the floor now (they used to rest half way in it:
  the game moves a gib by one point, which was the middle of the head - it is now the
  bottom of the head).
- Severed heads and all gibs make the flesh sound every time they hit a wall or the
  floor (Half-Life's flesh gibs had no sound at all in this code).
- Gibs behave like before again: once you drop or throw one, it is a normal Half-Life
  gib (it no longer slides across the whole room). Shooting a gib knocks it along.
- Picking up a head or gib only takes that one (other heads near it no longer start
  rolling around on their own).
- Soldiers' severed heads have the bloody neck texture underneath (the bald/ski-mask
  head had an open hole).
- Aliens and zombies no longer drop a severed head; their heads burst like in Delta
  Particles.
- Two new looks for the female scientists, made from your own texture sheets (a quarter
  of them get one of the three other looks): dark brown wavy hair, brown eyes, magenta
  shirt with the striped tie and charcoal trousers (data/fsc_dark_sheet.png); and blonde
  with green eyes, pearl earrings, a dark red blouse, charcoal trousers and brown shoes
  (data/fsc_blonde_sheet.png). Both have your ID badges; their severed heads match.
  Console (developer): ult_fsc_variant_pick 1/2/3 forces one look.
- c2a2h is now the restored ("Vector") version of the level: the scientists lock
  themselves in the globe room and open the door for you once you kill the two
  soldiers outside. In this mod only one of them is there: the blonde female scientist.
  (Maps can now pick a female scientist's look: "ult_look" 1, 2 or 3.)
- c2a2h: once she has opened the door for you, the blonde scientist walks to the
  retinal scanner and opens the globe door for you.
- A new female scientist look: Lora's head (her face, long dark hair, headpiece and
  choker) on the scientist in her lab coat. One of the four extra looks a quarter of the
  female scientists get; her severed head matches. Maps: "ult_look" "4".
- The kneeling, clinging scientist from the 1997 Half-Life technology demo: new female
  scientist animations for maps (scripted_sequence):
    cling_idle      kneeling, arms round the legs of someone standing in front of her
                    (his origin 22.7 units ahead of hers, facing her), sobbing
    cling_turnL/R   the same while he turns, shuffling round on her knees
    cling_react     he dies: she lets go, sits back, hands to her face
    cling_crawl     walking on her knees towards someone, arms reaching out
    cling_crawl_to  reaching him and wrapping her arms round his legs
  Scientists can be kept male in a map with "ult_male" "1".
- Lora, in all three versions of her (the female scientist look "ult_look" "4",
  models/lora.mdl and models/lora_nude.mdl, all with the female scientist's animations):
  her mouth is closed and not smiling at rest; when she talks it opens (lower lip and chin on
  the jaw) onto the female scientist's own teeth and tongue. Her hair and neck are fixed for head turning: the hair
  turns with her head as one piece, the neck and the hair below the nape stay with the coat
  collar, like the female scientist's own heads, so no gap opens at her neck.
  Her look as a female scientist has her own skin (hands and legs in her skin colour) and
  her own ID badge with her photo.
  maps/cling_test.bsp ("map cling_test", your room): just the three versions of her, on the
  open floor by the wardrobe with path nodes, so press E on them and they follow you round
  the bed's end and the wardrobe side (the gap past the desk is too narrow for them).
  A map can give a female scientist one of her models: "model" "models/lora.mdl".
- c2a2h: the scientist you save from the soldiers is now Lora as a female scientist. When
  you save her, her music starts (sound/lora/lora_ambient.wav); once her door is open she says
  her first line (LORA_1), walks to the retina scanner and opens the globe room door, then
  says her second line (LORA_2).
- Lora is a mysterious character: for now she appears only in c2a2h (the scientist you save
  there). No other level gets her look. Every level with female scientists has the other
  modified looks (Scarlet, the dark and the blonde one) once each, and the rest get the usual
  random share of those three.
- Dr. Rosenberg (from Half-Life: Blue Shift) is an exclusive character too: he appears only
  at the very end of Anti-Climax (anticlimax3), with Barney and the scientists at the bar.
  He is a male scientist with Blue Shift's own model, whole (his body, head, glasses and
  animations as in Blue Shift), not a head on our scientist. His head can come off like the
  other scientists' heads.
- Her severed head comes off whole (face, hair, choker), without the spikes it had.
- Lora's female scientist look: her head (face, hair, choker) on the normal female scientist
  body (shirt, collar, lab coat), hands and legs in her skin colour, her own ID badge. Her
  mouth is closed at rest; when she talks it opens onto the inside of a mouth with the female
  scientist's teeth and tongue.
- Dash (Doom Eternal style) on ALT: a fast burst in the direction you move (forward when
  standing still), on the ground or in the air, combined with the double jump. Two charges,
  shown as two bars above your health; each used charge comes back after 1.5 seconds with
  its own sound. Sounds: sound/player/dash1-2.wav, dash_recharge1-2.wav. Rebind it in
  Options > Controls ("Dash", command +dash); "ult_dash 0" turns it off.
- Water physics: wooden boxes float, metal boxes sink (a pushable floats only when it is
  wooden: Uplinked's pool boxes in c3a1u3 stay on the bottom, as the level needs). Dead
  bodies float up to the surface and lie in it; severed heads float too.
- Explosions always show their fireball and smoke: the engine's limit of short-lived effects
  is raised from 500 to 2048 (gameinfo.txt), so a busy fight no longer swallows them.
- Grey plank crates and pallets (out_crt2a / out_crt2b) keep Half-Life's texture; they had
  been given the Delta Particles cliff texture by mistake.
- Physics boxes now set off the triggers they are pushed into. In c3a1u3 (Uplinked's pool)
  each box pushed onto its spot fires that spot, and the water current lines the box up
  square, so all three spots work and the gargantua sequence starts.
- Boxes with a warning sign keep Half-Life's texture, so explosive crates show their fire
  sign or "EXPLOSIVES" again (bcrate09a-c, xcrate11a-e). Electrical cabinets, machine
  panels, grates, reeds and the tarp that only had "crate"/"box" in their name keep
  Half-Life's texture too (for example the green switch cabinet in c3a1u1).
- models/lora_nude.mdl is now the new nympho body with Lora's head (face, hair, headpiece,
  choker, talking mouth with teeth and tongue). The body is recoloured to the skin tone of
  her face. The body is fitted onto the female scientist's own skeleton (nothing in the
  skeleton is changed), so she has the same height, idle and every other animation as the
  other Loras, and her head sits exactly where theirs does. Her neck goes down into the
  shoulders like a real neck (no seam that tears when she moves). See her in "map cling_test".
- c3a1u3: after the third box, the pool's water was invisible from above (it looked
  empty while the hall around it flooded). The hall's water goes round the pool, and the
  renderer took the pool's own water for a duplicate of it and skipped it. It now checks that
  the bigger water really covers the spot, so the pool shows its water again.
- lora_nude: the back of her neck is closed (the gap under her hair between the head and the
  shoulders is filled with skin), her hair no longer has white bits in it (the nude build's
  hair texture had been recoloured like skin; it now uses the dressed Lora's), and hair that
  was inside the new body's back is pushed out over it.
- lora_nude: her body's skin is now matched to her face (colour, darkness and saturation taken
  from the skin of her face texture; the new body's pink blush is flattened, since her face
  has none). "map cling_test" now has only her in the room.
- Severed heads: the male scientists' heads no longer lie upside down (the head tool wrote the
  model's box over its header flags, and the game drew the head flipped by them). The female
  scientists' heads (all of them, Lora's too) now come off with their jaw line, chin and a
  short piece of neck, closed with the bloody stump, instead of being cut through the chin.
- Lora's severed head is now covered in blood like the others (her face/hair texture has
  see-through parts, and the blood painter used to skip such textures), and the underside
  of her head is closed with the bloody stump (it was open: you could see into her head).
- Lora's severed head has no neck: it is cut right under her choker, and the bloody stump
  closes it from below.
- Lora's severed head is now cut like the other female scientists' heads: her jaw and a short,
  round piece of neck under the choker, closed at the bottom by the bloody stump (her own neck
  patch hung down like a box, and the cut right under the choker looked wrong).
- Lora's severed head: the bloody stump is only under her neck now; the cut between her choker and her hair at the back is closed in her hair colour.
- Lora's severed head: no blood on her hair any more (the lower hair was soaked red and showed as a bloody patch under the back of her hair); the blood is only on her face and chin.
- Lora's severed head: the bloody stump under her neck and the closed area behind it now face outwards (they were facing into the head and the game hid them), and her long hair is two-sided, so seen from below or behind none of her hair is missing.
- Lora's severed head: the bloody stump under her neck is now one complete round piece (part of it was missing).
- Dead bodies (ragdolls) now move when you hit them: every SMG / M4 / pistol bullet pushes the
  body forward along the shot, a crowbar blow knocks it a good way, and the shotgun's pellets
  (especially the double blast, mouse2) add up into one big shove. Your shots are traced
  against the ragdoll itself, so a shot that visibly hits the body always moves it (before,
  most shots at a body lying on the floor missed the corpse the server knew about).
  Console: rag_push2 (push per point of damage, 22), rag_push_min (least push per hit, 120).
- c1a4g: the waste barrels float on the slime again, as in Half-Life (they had sunk to the
  bottom of the pit, and seen through the slime they looked stuck on the walls). Pushables
  with buoyancy float unless they are metal or concrete (c3a1u3's metal boxes still sink), and
  a floating prop the level places under the surface rises to it.
- c1a4g: the waste barrels drift with the slime's currents again, all the way round like in
  Half-Life: along the channels, over the waterfall, down under the wall at the bottom pool and
  up the lift shaft back to the top. (Floating props no longer fall asleep in liquid; water and
  slime surfaces no longer act as solid walls for physics props - the waterfall's surface held
  the barrels back; a floating prop follows the currents its middle is in, up and down too.)
- c1a4g: every barrel now joins the current - some had stopped in mid-air above the slime at the start of the level (and one hung on the shaft wall). A physics prop asleep with nothing under it now falls again.
- c1a4g: barrels no longer get shot up the big tank through the air: floating props only follow the slime's currents along the surface and only while they are in it (the level's up/down currents are lifts for the player). Their bobbing is calm now.
- c1a4g: all 15 waste barrels are removed from the level (data/mapfix/c1a4g.json).
- Ragdolls stay down: a body never stands back up in its idle pose any more - not after loading
  a save, coming back to a level, waiting a long time out of sight or after many deaths. (The
  server's corpse was still standing in the first frame of its death; it now lies in the death
  animation's last frame, so whenever the ragdoll is rebuilt it starts lying down. A body out
  of sight is no longer dropped after 30 s, and up to 256 bodies are kept instead of 64.)
  If bodies ever stop being ragdolls entirely, check the console: rag_enable must be 1.
- Ragdolls no longer hang in the air: when there are more than rag_max (24) moving bodies, only bodies that have come to rest are frozen (a body frozen while it was still falling stayed in the air - c2a5, soldiers shot over the water).
- Health and armor upgrades: 5 health upgrades (a first aid kit with a pulsing green glow)
  and 5 armor upgrades (an HEV battery with a pulsing blue glow) are hidden in the campaign.
  Each raises your maximum by 20 (20% of the normal 100), up to 200, and fills it:
    health: Office Complex (c1a2d), Blast Pit (c1a4j), On A Rail (c2a2e),
            Surface Tension (c2a5g), Lambda Core (c3a2a)
    armor:  Unforeseen Consequences (c1a1c), On A Rail (c2a2a), Questionable Ethics (c2a4e),
            Forget About Freeman (c3a1a), Xen (c4a1b)
  They replace one normal kit / battery there. Armor upgrades need the HEV suit. Kits,
  batteries and chargers then fill you up to the new maximum. Console: ult_upgrades.
  Your upgrades stay with you for the whole game, through every level change and saved game,
  and into Anti-Climax too: refusing the G-Man takes you there as a new arrival, and you
  start it with your upgraded maximums, full.
- "map cling_test" is now a test room for the upgrades: an HEV suit and all 5 health and 5 armor
  upgrades on the floor by the wardrobe (no Lora there any more).
- No female scientists in the Hazard Course (hazard01-05, and Valve's t0a0*), in c1a2a, or at the end of Anti-Climax
  (anticlimax3, Barney and the scientists at the bar).
- Achievements: 56 of them, Steam style. Story (each chapter, Uplinked, both endings,
  Anti-Climax, the Hazard Course), the mod's features (upgrades, 500 dashes, severed heads,
  Lora, snacks, killing the G-Man), combat (kills, head shots, beheadings, gibs, crowbar kills,
  a kill with every weapon, three with one explosion, marines, assassins, a Gargantua, an
  ichthyosaur), Anti-Climax's bad ending (Dark Interval: completely doom humanity with no hope of
  survival - let the vortigaunts die in the battle), Postal 2's (Finkle IS Einhorn!: kick a severed head; RAFIBOMB!!!: kick 10
  people in the balls; Well, aren't YOU a badass: kick a door open; R. Kelly's Protege: piss on
  someone until they puke; The Bird Is the Word: flip someone off and get a reaction), and secrets
  and challenges (a chapter without losing health, a chapter with only
  the crowbar, the whole game on Hard, Highly Trained Professional: get past the Hazard Course's
  underwater swim without going under - long jump, double jump and dash over it - and a few
  hidden ones).
  * A pop-up with a chime slides in at the bottom right when you unlock one.
  * Main menu > Achievements lists them all: unlocked ones first with the date, the rest
    dimmed with how far along you are; hidden ones stay hidden until you get them.
    Mouse wheel, arrow keys, Page Up/Down, Home/End scroll.
  * They count for your whole game, not per save: new games and loading saves keep them.
    The challenges only count from the start of a chapter (a new game or the chapter before).
  * Your own pictures: put gfx/achievements/<id>.tga (or .png / .bmp) in the ultimate folder,
    square, 64x64 or bigger; the ids are in achievements.txt. Without one the gold cup
    (gfx/achievements/default.tga) is shown, and hidden.tga for hidden ones.
  * Your own achievements: add a line to achievements.txt (id, goal, hidden, "name",
    "description") and put an ult_achievement entity in your map with "achievement" "<id>"
    (and "amount" "<n>" to add to a counter instead); fire it like any other entity.
  * Console: ult_ach_list (all of them with progress), ult_ach_reset all (start over),
    ult_ach_reset <id>, ult_ach_unlock <id> (sv_cheats 1). What you have is in achievements.dat.
  * The mod now has its own menu (cl_dlls/menu.dll, the Xash3D menu with the Achievements page).
- Bodies stay: soldiers and aliens that warp in (monster makers) used to fade out when they
  died, and their ragdolls vanished with them. With ragdolls on (rag_enable 1) every body stays.
- Dead headcrabs and houndeyes can be picked up: USE on the body lifts its ragdoll (it dangles in
  front of you), fire throws it, USE lets go, a kick punts it. A kick never bursts a body, so
  a kicked headcrab stays whole to play with (shooting one still pops it, as before).
- Anti-Climax's bad ending (the vortigaunts don't survive the battle) has its own credits music:
  Half-Life05 (from your Half-Life's valve/media), and the Dark Interval achievement.
- The female scientist with dark wavy hair in the magenta shirt and striped tie is gone; the
  others (Scarlet, the blonde, Lora in her room) stay.
- Postal 2 / Paradise Lost moves (the Dude's voice and moves, ported from the game files) and
  Brutal Half-Life's kick:
  * T: zip down. Your weapon goes away and your hands stay out of sight. Hold mouse 1 (fire)
    to piss, let go to stop. T again zips up and your weapon comes back.
    The stream is Postal 2's own urine (its texture, from the game files), starting just under
    your view. Where it lands it leaves a puddle - floors, walls, anything. Piss up in the air
    and it comes back down; against a ceiling it rains down onto the floor.
    Anyone you hit stops what they are doing (a scripted scene too, when getting shot would stop
    it), turns to you, bends over with their hands on their knees and throws up on the floor in
    front of them - no words, just the heaving, mouth open (those who can't, in a scene the map
    won't let go of, complain in their own voice instead) (scientists, female scientists, Lora, Barney, Otis, the cleansuit scientists,
    Rosenberg). For a while after they drip and leave drops on the floor.
  * X: Brutal Half-Life's kick - the HEV leg; looking down, a stomp. It hurts people and
    knocks them back, sends every dead body (ragdolls: people, vortigaunts, soldiers, any
    alien) and physics crates flying - with the thud of a boot on a body, boots gibs and severed heads lying at your feet, and
    when you are carrying something (a crate, a gib, a head) the kick punts it away, and doors you
    burst open at four times their speed, always swinging away from you (one-way doors too,
    unless there's a wall that side), both wings of a double door together - every door: swinging doors and sliding ones, even those
    that only a button or a trigger opens (only a door whose lock - its master - isn't open yet
    stays shut; flat sliding "doors" that are lifts or platforms aren't kicked). A kick to a man's groin hurts more: he grabs himself and doubles over in
    pain. Women just take a normal kick.
  * G: flip the bird - Paradise Lost's arm in the HEV suit (orange sleeve, dark rubber
    glove), with one
    of the Dude's "fuck you" lines; now and then the two-handed version. Everyone in front of
    you who can see it turns toward you and answers back in their own voice: Barney and Otis
    threaten you ("step off", "you're talkin' yourself into an ass-whoopin'"...), scientists
    tell you to stop or get away from them. Just words - nobody flinches.
    The arm has its own field of view so it sits low on the right like in Paradise Lost:
    ult_postal_vmfov (70; lower = bigger arm).
  * X and G also work while you are unzipped (you zip up on the way).
  * Keys: T zip, X kick, G flip, R reload (the spray logo, on T before, has no key now; the
    classic-renderer toggle is on J). All of them are in Options > Keyboard.
  * Not while dead, on a mounted gun, or carrying something. Picking a weapon zips you up.
  * Console: ult_zip, +ult_piss / -ult_piss (unzip and piss while held), ult_kick, ult_flip.

* "Get Laid" (hidden): an achievement for the separate "+18 scenes" addon - in its c2a2h, let the
  scene with Lora (lora_test) play to its end ("Spent Time With Your Love, Before Heading To Your
  Journey."). Without the addon it never shows up; it does not count toward the all-achievements one.

* "No time for that": in the Hazard Course, get past the shooting range's exit gate (to the
  drowning hologram) before every target has been hit - "Skip target range training."

* Chapter achievements (story_*, Uplinked, Anti-Climax, Hazard Course) now use a picture of that
  chapter's maps as their icon.

* New achievement pictures for 34 achievements (your images), plus two new achievements:
  "Break Wall With Laser Gun" - blast the wall open with the big laser gun in Questionable Ethics;
  "Bro Thinks His Doom Slayer" - at the dam in Surface Tension, skip the water: climb along the
  cliffs to the big pipe without ever going into the water.

* The unlock-everything achievement is now "Get A Girlfriend" (new picture). "Break Wall With
  Laser Gun" now also pops in c2a4f, where the big laser actually is.

* The "Exterminator" achievement (squash cockroaches) was removed.
