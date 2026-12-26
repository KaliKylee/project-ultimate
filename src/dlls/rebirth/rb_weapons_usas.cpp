// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_weapons_usas.cpp - weapon_usas (CUsas), ported from arr109/Arrangement_v1.0.9_Source/SDK/dlls/wep_usas.cpp.
*/
#include "rb_compat.h"
#include "player.h"
#include "weapons.h"
#include "soundent.h"
#include "gamerules.h"
#include "monsters.h"
#include "effects.h"
#include "customentity.h"
#include "decals.h"
#include "rb_weapon.h"
#include "rb_grenade.h"
#include "combat.h"
#include "ammunition.h"
#include "items.h"
#ifndef ITEM_HEALTHKIT
#define ITEM_HEALTHKIT		1
#endif
#ifndef ITEM_ANTIDOTE
#define ITEM_ANTIDOTE		2
#endif
#ifndef ITEM_SECURITY
#define ITEM_SECURITY		3
#endif
#ifndef ITEM_BATTERY
#define ITEM_BATTERY		4
#endif
#ifndef WEAPON_CROWBAR
#define WEAPON_CROWBAR			1
#endif
#ifndef WEAPON_GLOCK
#define WEAPON_GLOCK			2
#endif
#ifndef WEAPON_PYTHON
#define WEAPON_PYTHON			3
#endif
#ifndef WEAPON_MP5
#define WEAPON_MP5				4
#endif
#ifndef WEAPON_CHAINGUN
#define WEAPON_CHAINGUN			5
#endif
#ifndef WEAPON_CROSSBOW
#define WEAPON_CROSSBOW			6
#endif
#ifndef WEAPON_SHOTGUN
#define WEAPON_SHOTGUN			7
#endif
#ifndef WEAPON_RPG
#define WEAPON_RPG				8
#endif
#ifndef WEAPON_GAUSS
#define WEAPON_GAUSS			9
#endif
#ifndef WEAPON_EGON
#define WEAPON_EGON				10
#endif
#ifndef WEAPON_HORNETGUN
#define WEAPON_HORNETGUN		11
#endif
#ifndef WEAPON_HANDGRENADE
#define WEAPON_HANDGRENADE		12
#endif
#ifndef WEAPON_TRIPMINE
#define WEAPON_TRIPMINE			13
#endif
#ifndef WEAPON_SATCHEL
#define WEAPON_SATCHEL			14
#endif
#ifndef WEAPON_SNARK
#define WEAPON_SNARK			15
#endif
#ifndef MAX_NORMAL_BATTERY
#define MAX_NORMAL_BATTERY	100
#endif
#ifndef CROWBAR_WEIGHT
#define CROWBAR_WEIGHT		0
#endif
#ifndef GLOCK_WEIGHT
#define GLOCK_WEIGHT		10
#endif
#ifndef PYTHON_WEIGHT
#define PYTHON_WEIGHT		15
#endif
#ifndef MP5_WEIGHT
#define MP5_WEIGHT			15
#endif
#ifndef SHOTGUN_WEIGHT
#define SHOTGUN_WEIGHT		15
#endif
#ifndef CROSSBOW_WEIGHT
#define CROSSBOW_WEIGHT		10
#endif
#ifndef RPG_WEIGHT
#define RPG_WEIGHT			20
#endif
#ifndef GAUSS_WEIGHT
#define GAUSS_WEIGHT		20
#endif
#ifndef EGON_WEIGHT
#define EGON_WEIGHT			20
#endif
#ifndef HORNETGUN_WEIGHT
#define HORNETGUN_WEIGHT	15
#endif
#ifndef HANDGRENADE_WEIGHT
#define HANDGRENADE_WEIGHT	5
#endif
#ifndef SNARK_WEIGHT
#define SNARK_WEIGHT		5
#endif
#ifndef SATCHEL_WEIGHT
#define SATCHEL_WEIGHT		-10
#endif
#ifndef TRIPMINE_WEIGHT
#define TRIPMINE_WEIGHT		-10
#endif
#ifndef URANIUM_MAX_CARRY
#define URANIUM_MAX_CARRY		100
#endif
#ifndef _9MM_MAX_CARRY
#define _9MM_MAX_CARRY			250
#endif
#ifndef _357_MAX_CARRY
#define _357_MAX_CARRY			36
#endif
#ifndef BUCKSHOT_MAX_CARRY
#define BUCKSHOT_MAX_CARRY		125
#endif
#ifndef BOLT_MAX_CARRY
#define BOLT_MAX_CARRY			50
#endif
#ifndef ROCKET_MAX_CARRY
#define ROCKET_MAX_CARRY		5
#endif
#ifndef HANDGRENADE_MAX_CARRY
#define HANDGRENADE_MAX_CARRY	10
#endif
#ifndef SATCHEL_MAX_CARRY
#define SATCHEL_MAX_CARRY		5
#endif
#ifndef TRIPMINE_MAX_CARRY
#define TRIPMINE_MAX_CARRY		5
#endif
#ifndef SNARK_MAX_CARRY
#define SNARK_MAX_CARRY			15
#endif
#ifndef HORNET_MAX_CARRY
#define HORNET_MAX_CARRY		8
#endif
#ifndef M203_GRENADE_MAX_CARRY
#define M203_GRENADE_MAX_CARRY	10
#endif
#ifndef WEAPON_NOCLIP
#define WEAPON_NOCLIP			-1
#endif
#ifndef GLOCK_MAX_CLIP
#define GLOCK_MAX_CLIP			17
#endif
#ifndef PYTHON_MAX_CLIP
#define PYTHON_MAX_CLIP			6
#endif
#ifndef MP5_MAX_CLIP
#define MP5_MAX_CLIP			50
#endif
#ifndef MP5_DEFAULT_AMMO
#define MP5_DEFAULT_AMMO		25
#endif
#ifndef SHOTGUN_MAX_CLIP
#define SHOTGUN_MAX_CLIP		8
#endif
#ifndef CROSSBOW_MAX_CLIP
#define CROSSBOW_MAX_CLIP		5
#endif
#ifndef RPG_MAX_CLIP
#define RPG_MAX_CLIP			1
#endif
#ifndef GAUSS_MAX_CLIP
#define GAUSS_MAX_CLIP			WEAPON_NOCLIP
#endif
#ifndef EGON_MAX_CLIP
#define EGON_MAX_CLIP			WEAPON_NOCLIP
#endif
#ifndef HORNETGUN_MAX_CLIP
#define HORNETGUN_MAX_CLIP		WEAPON_NOCLIP
#endif
#ifndef HANDGRENADE_MAX_CLIP
#define HANDGRENADE_MAX_CLIP	WEAPON_NOCLIP
#endif
#ifndef SATCHEL_MAX_CLIP
#define SATCHEL_MAX_CLIP		WEAPON_NOCLIP
#endif
#ifndef TRIPMINE_MAX_CLIP
#define TRIPMINE_MAX_CLIP		WEAPON_NOCLIP
#endif
#ifndef SNARK_MAX_CLIP
#define SNARK_MAX_CLIP			WEAPON_NOCLIP
#endif
#ifndef GLOCK_DEFAULT_GIVE
#define GLOCK_DEFAULT_GIVE			17
#endif
#ifndef PYTHON_DEFAULT_GIVE
#define PYTHON_DEFAULT_GIVE			6
#endif
#ifndef MP5_DEFAULT_GIVE
#define MP5_DEFAULT_GIVE			25
#endif
#ifndef MP5_M203_DEFAULT_GIVE
#define MP5_M203_DEFAULT_GIVE		0
#endif
#ifndef SHOTGUN_DEFAULT_GIVE
#define SHOTGUN_DEFAULT_GIVE		12
#endif
#ifndef CROSSBOW_DEFAULT_GIVE
#define CROSSBOW_DEFAULT_GIVE		5
#endif
#ifndef RPG_DEFAULT_GIVE
#define RPG_DEFAULT_GIVE			1
#endif
#ifndef GAUSS_DEFAULT_GIVE
#define GAUSS_DEFAULT_GIVE			20
#endif
#ifndef EGON_DEFAULT_GIVE
#define EGON_DEFAULT_GIVE			20
#endif
#ifndef HANDGRENADE_DEFAULT_GIVE
#define HANDGRENADE_DEFAULT_GIVE	5
#endif
#ifndef SATCHEL_DEFAULT_GIVE
#define SATCHEL_DEFAULT_GIVE		1
#endif
#ifndef TRIPMINE_DEFAULT_GIVE
#define TRIPMINE_DEFAULT_GIVE		1
#endif
#ifndef SNARK_DEFAULT_GIVE
#define SNARK_DEFAULT_GIVE			5
#endif
#ifndef HIVEHAND_DEFAULT_GIVE
#define HIVEHAND_DEFAULT_GIVE		8
#endif
#ifndef AMMO_URANIUMBOX_GIVE
#define AMMO_URANIUMBOX_GIVE	20
#endif
#ifndef AMMO_GLOCKCLIP_GIVE
#define AMMO_GLOCKCLIP_GIVE		GLOCK_MAX_CLIP
#endif
#ifndef AMMO_357BOX_GIVE
#define AMMO_357BOX_GIVE		PYTHON_MAX_CLIP
#endif
#ifndef AMMO_MP5CLIP_GIVE
#define AMMO_MP5CLIP_GIVE		MP5_MAX_CLIP
#endif
#ifndef AMMO_CHAINBOX_GIVE
#define AMMO_CHAINBOX_GIVE		200
#endif
#ifndef AMMO_M203BOX_GIVE
#define AMMO_M203BOX_GIVE		2
#endif
#ifndef AMMO_BUCKSHOTBOX_GIVE
#define AMMO_BUCKSHOTBOX_GIVE	12
#endif
#ifndef AMMO_CROSSBOWCLIP_GIVE
#define AMMO_CROSSBOWCLIP_GIVE	CROSSBOW_MAX_CLIP
#endif
#ifndef AMMO_RPGCLIP_GIVE
#define AMMO_RPGCLIP_GIVE		RPG_MAX_CLIP
#endif
#ifndef AMMO_SNARKBOX_GIVE
#define AMMO_SNARKBOX_GIVE		5
#endif
#ifndef ITEM_FLAG_SELECTONEMPTY
#define ITEM_FLAG_SELECTONEMPTY		1
#endif
#ifndef ITEM_FLAG_NOAUTORELOAD
#define ITEM_FLAG_NOAUTORELOAD		2
#endif
#ifndef ITEM_FLAG_NOAUTOSWITCHEMPTY
#define ITEM_FLAG_NOAUTOSWITCHEMPTY	4
#endif
#ifndef ITEM_FLAG_LIMITINWORLD
#define ITEM_FLAG_LIMITINWORLD		8
#endif
#ifndef ITEM_FLAG_EXHAUSTIBLE
#define ITEM_FLAG_EXHAUSTIBLE		16
#endif
#ifndef ITEM_FLAG_NOAUTOSWITCHTO
#define ITEM_FLAG_NOAUTOSWITCHTO	32
#endif
#ifndef WEAPON_IS_ONTARGET
#define WEAPON_IS_ONTARGET 0x40
#endif
#ifndef LOUD_GUN_VOLUME
#define LOUD_GUN_VOLUME			1000
#endif
#ifndef NORMAL_GUN_VOLUME
#define NORMAL_GUN_VOLUME		600
#endif
#ifndef QUIET_GUN_VOLUME
#define QUIET_GUN_VOLUME		200
#endif
#ifndef BRIGHT_GUN_FLASH
#define BRIGHT_GUN_FLASH		512
#endif
#ifndef NORMAL_GUN_FLASH
#define NORMAL_GUN_FLASH		256
#endif
#ifndef DIM_GUN_FLASH
#define DIM_GUN_FLASH			128
#endif
#ifndef BIG_EXPLOSION_VOLUME
#define BIG_EXPLOSION_VOLUME	2048
#endif
#ifndef NORMAL_EXPLOSION_VOLUME
#define NORMAL_EXPLOSION_VOLUME	1024
#endif
#ifndef SMALL_EXPLOSION_VOLUME
#define SMALL_EXPLOSION_VOLUME	512
#endif
#ifndef WEAPON_ACTIVITY_VOLUME
#define WEAPON_ACTIVITY_VOLUME	64
#endif
#ifndef VECTOR_CONE_1DEGREES
#define VECTOR_CONE_1DEGREES	Vector( 0.00873, 0.00873, 0.00873 )
#endif
#ifndef VECTOR_CONE_2DEGREES
#define VECTOR_CONE_2DEGREES	Vector( 0.01745, 0.01745, 0.01745 )
#endif
#ifndef VECTOR_CONE_3DEGREES
#define VECTOR_CONE_3DEGREES	Vector( 0.02618, 0.02618, 0.02618 )
#endif
#ifndef VECTOR_CONE_4DEGREES
#define VECTOR_CONE_4DEGREES	Vector( 0.03490, 0.03490, 0.03490 )
#endif
#ifndef VECTOR_CONE_5DEGREES
#define VECTOR_CONE_5DEGREES	Vector( 0.04362, 0.04362, 0.04362 )
#endif
#ifndef VECTOR_CONE_6DEGREES
#define VECTOR_CONE_6DEGREES	Vector( 0.05234, 0.05234, 0.05234 )
#endif
#ifndef VECTOR_CONE_7DEGREES
#define VECTOR_CONE_7DEGREES	Vector( 0.06105, 0.06105, 0.06105 )
#endif
#ifndef VECTOR_CONE_8DEGREES
#define VECTOR_CONE_8DEGREES	Vector( 0.06976, 0.06976, 0.06976 )
#endif
#ifndef VECTOR_CONE_9DEGREES
#define VECTOR_CONE_9DEGREES	Vector( 0.07846, 0.07846, 0.07846 )
#endif
#ifndef VECTOR_CONE_10DEGREES
#define VECTOR_CONE_10DEGREES	Vector( 0.08716, 0.08716, 0.08716 )
#endif
#ifndef VECTOR_CONE_15DEGREES
#define VECTOR_CONE_15DEGREES	Vector( 0.13053, 0.13053, 0.13053 )
#endif
#ifndef VECTOR_CONE_20DEGREES
#define VECTOR_CONE_20DEGREES	Vector( 0.17365, 0.17365, 0.17365 )
#endif
#ifndef WEAPON_FLASHLIGHT
#define WEAPON_FLASHLIGHT		8
#endif
#ifndef WEAPON_C4
#define WEAPON_C4				9
#endif
#ifndef WEAPON_FINAL
#define WEAPON_FINAL			10
#endif
#ifndef WEAPON_M16
#define WEAPON_M16				12
#endif
#ifndef WEAPON_AK74
#define WEAPON_AK74				13
#endif
#ifndef WEAPON_DEAGLE
#define WEAPON_DEAGLE			14
#endif
#ifndef WEAPON_SNIPER
#define WEAPON_SNIPER			15
#endif
#ifndef WEAPON_FAMAS
#define WEAPON_FAMAS			16
#endif
#ifndef WEAPON_USAS
#define WEAPON_USAS				17
#endif
#ifndef WEAPON_M249
#define WEAPON_M249				18
#endif
#ifndef WEAPON_UZI
#define WEAPON_UZI				19
#endif
#ifndef WEAPON_BER92F
#define WEAPON_BER92F			20
#endif
#ifndef WEAPON_GLOCK18
#define WEAPON_GLOCK18			21
#endif
#ifndef WEAPON_M4A2
#define WEAPON_M4A2				22
#endif
#ifndef WEAPON_OICW
#define WEAPON_OICW				23
#endif
#ifndef WEAPON_HL2_HANDGRENADE
#define WEAPON_HL2_HANDGRENADE	11
#endif
#ifndef WEAPON_HL2_CROWBAR
#define WEAPON_HL2_CROWBAR		24
#endif
#ifndef WEAPON_HL2_USP
#define WEAPON_HL2_USP			25
#endif
#ifndef WEAPON_HL2_357
#define WEAPON_HL2_357			26
#endif
#ifndef WEAPON_HL2_MP7
#define WEAPON_HL2_MP7			27
#endif
#ifndef WEAPON_HL2_IRGUN
#define WEAPON_HL2_IRGUN		28
#endif
#ifndef WEAPON_HL2_SHOTGUN
#define WEAPON_HL2_SHOTGUN		29
#endif
#ifndef WEAPON_HEAL
#define WEAPON_HEAL				30
#endif
#ifndef IRGUN_WEIGHT
#define IRGUN_WEIGHT    30
#endif
#ifndef IRGUN_MAX_CARRY
#define IRGUN_MAX_CARRY 150
#endif
#ifndef IRGUN_MAX_CLIP
#define IRGUN_MAX_CLIP  30
#endif
#ifndef IRGUN_MAX_DEFAULT_GIVE
#define IRGUN_MAX_DEFAULT_GIVE 30
#endif
#ifndef IRGUN_MAX_DEFAULT_AMMO
#define IRGUN_MAX_DEFAULT_AMMO 30
#endif
#ifndef AMMO_IRGUNCLIP_GIVE
#define AMMO_IRGUNCLIP_GIVE		IRGUN_MAX_CLIP
#endif
#ifndef SVD_WEIGHT
#define SVD_WEIGHT			18
#endif
#ifndef CLUSTERGRENADE_WEIGHT
#define CLUSTERGRENADE_WEIGHT 8
#endif
#ifndef M16_WEIGHT
#define M16_WEIGHT	        18
#endif
#ifndef AK74_WEIGHT
#define AK74_WEIGHT	        19
#endif
#ifndef DEAGLE_WEIGHT
#define DEAGLE_WEIGHT	    15
#endif
#ifndef SNIPER_WEIGHT
#define SNIPER_WEIGHT	    20
#endif
#ifndef FAMAS_WEIGHT
#define FAMAS_WEIGHT	    17
#endif
#ifndef M249_WEIGHT
#define M249_WEIGHT	        25
#endif
#ifndef UZI_WEIGHT
#define UZI_WEIGHT	        16
#endif
#ifndef BER92F_WEIGHT
#define BER92F_WEIGHT	    11
#endif
#ifndef GLOCK18_WEIGHT
#define GLOCK18_WEIGHT	    10
#endif
#ifndef USAS_WEIGHT
#define USAS_WEIGHT		    25
#endif
#ifndef P90_WEIGHT
#define P90_WEIGHT	        16
#endif
#ifndef LX_WEIGHT
#define LX_WEIGHT	        20
#endif
#ifndef M4A2_WEIGHT
#define M4A2_WEIGHT			20
#endif
#ifndef LX_DEFAULT_GIVE
#define LX_DEFAULT_GIVE		25
#endif
#ifndef LX_MAX_AMMO
#define LX_MAX_AMMO			25
#endif
#ifndef CLUSTERGRENADE_MAX_CARRY
#define CLUSTERGRENADE_MAX_CARRY 5
#endif
#ifndef CLUSTERGRENADE_MAX_CLIP
#define CLUSTERGRENADE_MAX_CLIP WEAPON_NOCLIP
#endif
#ifndef CLUSTERGRENADE_DEFAULT_GIVE
#define CLUSTERGRENADE_DEFAULT_GIVE 1
#endif
#ifndef M16_DEFAULT_AMMO
#define M16_DEFAULT_AMMO		30
#endif
#ifndef M16_MODEL_1STPERSON
#define M16_MODEL_1STPERSON "models/weapons/m4a1/v_m4a1.mdl"
#endif
#ifndef M16_MODEL_3RDPERSON
#define M16_MODEL_3RDPERSON "models/weapons/m4a1/p_m4a1.mdl"
#endif
#ifndef M16_MODEL_WORLD
#define M16_MODEL_WORLD     "models/weapons/m4a1/w_m4a1.mdl"
#endif
#ifndef M16_SOUND_FIRE1
#define M16_SOUND_FIRE1     "weapons/m4a1/m4a1_fire-1.wav"
#endif
#ifndef M16_SOUND_FIRE2
#define M16_SOUND_FIRE2     "weapons/m4a1/m4a1_fire-2.wav"
#endif
#ifndef M16_SOUND_VOLUME
#define M16_SOUND_VOLUME    0.85
#endif
#ifndef M16_FIRE_DELAY
#define M16_FIRE_DELAY      0.10
#endif
#ifndef M16_RELOAD_TIME
#define M16_RELOAD_TIME     2.8
#endif
#ifndef DEAGLE_MAX_CARRY
#define DEAGLE_MAX_CARRY		35
#endif
#ifndef DEAGLE_MAX_CLIP
#define DEAGLE_MAX_CLIP			7
#endif
#ifndef DEAGLE_DEFAULT_GIVE
#define DEAGLE_DEFAULT_GIVE		7
#endif
#ifndef ENERGY_MAX_CARRY
#define ENERGY_MAX_CARRY		50
#endif
#ifndef ENERGY_DEFAULT_GIVE
#define ENERGY_DEFAULT_GIVE		50
#endif
#ifndef ENERGY_WEIGHT
#define ENERGY_WEIGHT			20
#endif
#ifndef BER92F_MAX_CLIP
#define BER92F_MAX_CLIP			15
#endif
#ifndef BER92F_DEFAULT_GIVE
#define BER92F_DEFAULT_GIVE		15
#endif
#ifndef GLOCK18_MAX_CLIP
#define GLOCK18_MAX_CLIP			20
#endif
#ifndef GLOCK18_DEFAULT_GIVE
#define GLOCK18_DEFAULT_GIVE		20
#endif
#ifndef USAS_MAX_CLIP
#define USAS_MAX_CLIP			20
#endif
#ifndef USAS_DEFAULT_GIVE
#define USAS_DEFAULT_GIVE		20
#endif
#ifndef USP_DEFAULT_ANIM
#define USP_DEFAULT_ANIM    0
#endif
#ifndef USP_DEFAULT_GIVE
#define USP_DEFAULT_GIVE    12
#endif
#ifndef AMMO_USP_GIVE
#define AMMO_USP_GIVE        USP_MAX_CLIP
#endif
#ifndef USP_MAX_CLIP
#define USP_MAX_CLIP		12
#endif
#ifndef USP_MAX_CARRY
#define USP_MAX_CARRY		90
#endif
#ifndef ELITE_WEIGHT
#define ELITE_WEIGHT 10
#endif
#ifndef P90_MAX_CLIP
#define P90_MAX_CLIP		50
#endif
#ifndef P90_DEFAULT_GIVE
#define P90_DEFAULT_GIVE	50
#endif
#ifndef P90_MAX_CARRY
#define P90_MAX_CARRY		150
#endif
#ifndef OICW_MAX_CLIP
#define OICW_MAX_CLIP		30
#endif
#ifndef OICW_DEFAULT_GIVE
#define OICW_DEFAULT_GIVE	30
#endif
#ifndef OICW_MAX_CARRY
#define OICW_MAX_CARRY		90
#endif
#ifndef SNIPER_MODEL_1STPERSON
#define SNIPER_MODEL_1STPERSON "models/weapons/sniper/v_sniper.mdl"
#endif
#ifndef SNIPER_MODEL_3RDPERSON
#define SNIPER_MODEL_3RDPERSON "models/weapons/sniper/p_sniper.mdl"
#endif
#ifndef SNIPER_MODEL_WORLD
#define SNIPER_MODEL_WORLD     "models/weapons/sniper/w_sniper.mdl"
#endif
#ifndef SNIPER_SOUND_FIRE1
#define SNIPER_SOUND_FIRE1     "weapons/sniper/sniper_fire-1.wav"
#endif
#ifndef SNIPER_SOUND_FIRE2
#define SNIPER_SOUND_FIRE2     "weapons/sniper/sniper_fire-2.wav"
#endif
#ifndef SNIPER_SOUND_VOLUME
#define SNIPER_SOUND_VOLUME    0.80
#endif
#ifndef SNIPER_DEFAULT_AMMO
#define SNIPER_DEFAULT_AMMO    10
#endif
#ifndef SNIPER_MAX_AMMO
#define SNIPER_MAX_AMMO        10
#endif
#ifndef SNIPER_SLOT
#define SNIPER_SLOT            3
#endif
#ifndef SNIPER_POSITION
#define SNIPER_POSITION        0
#endif
#ifndef FAMAS_MODEL_1STPERSON
#define FAMAS_MODEL_1STPERSON "models/weapons/famas/v_famas.mdl"
#endif
#ifndef FAMAS_MODEL_3RDPERSON
#define FAMAS_MODEL_3RDPERSON "models/weapons/famas/p_famas.mdl"
#endif
#ifndef FAMAS_MODEL_WORLD
#define FAMAS_MODEL_WORLD     "models/weapons/famas/w_famas.mdl"
#endif
#ifndef FAMAS_SOUND_FIRE1
#define FAMAS_SOUND_FIRE1     "weapons/famas/famas_fire-1.wav"
#endif
#ifndef FAMAS_SOUND_FIRE2
#define FAMAS_SOUND_FIRE2     "weapons/famas/famas_fire-2.wav"
#endif
#ifndef FAMAS_SOUND_VOLUME
#define FAMAS_SOUND_VOLUME    0.95
#endif
#ifndef FAMAS_FIRE_DELAY
#define FAMAS_FIRE_DELAY      0.05
#endif
#ifndef FAMAS_RELOAD_TIME
#define FAMAS_RELOAD_TIME     3.2
#endif
#ifndef FAMAS_DEFAULT_AMMO
#define FAMAS_DEFAULT_AMMO    25
#endif
#ifndef M249_MODEL_1STPERSON
#define M249_MODEL_1STPERSON "models/weapons/M249/v_M249.mdl"
#endif
#ifndef M249_MODEL_3RDPERSON
#define M249_MODEL_3RDPERSON "models/weapons/M249/p_M249.mdl"
#endif
#ifndef M249_MODEL_WORLD
#define M249_MODEL_WORLD     "models/weapons/M249/w_M249.mdl"
#endif
#ifndef M249_SOUND_FIRE1
#define M249_SOUND_FIRE1     "weapons/M249/M249_fire-1.wav"
#endif
#ifndef M249_SOUND_FIRE2
#define M249_SOUND_FIRE2     "weapons/M249/M249_fire-2.wav"
#endif
#ifndef M249_SOUND_VOLUME
#define M249_SOUND_VOLUME    0.95
#endif
#ifndef M249_FIRE_DELAY
#define M249_FIRE_DELAY      0.2
#endif
#ifndef M249_RELOAD_TIME
#define M249_RELOAD_TIME     4.8
#endif
#ifndef M249_DEFAULT_AMMO
#define M249_DEFAULT_AMMO    100
#endif
#ifndef M249_MAX_AMMO
#define M249_MAX_AMMO        200
#endif
#ifndef AK74_MODEL_1STPERSON
#define AK74_MODEL_1STPERSON "models/weapons/ak-47/v_AK47.mdl"
#endif
#ifndef AK74_MODEL_3RDPERSON
#define AK74_MODEL_3RDPERSON "models/weapons/ak-47/p_AK47.mdl"
#endif
#ifndef AK74_MODEL_WORLD
#define AK74_MODEL_WORLD     "models/weapons/ak-47/w_AK47.mdl"
#endif
#ifndef AK74_SOUND_VOLUME
#define AK74_SOUND_VOLUME    0.95
#endif
#ifndef AK74_FIRE_DELAY
#define AK74_FIRE_DELAY      0.1
#endif
#ifndef AK74_DEFAULT_AMMO
#define AK74_DEFAULT_AMMO    30
#endif
#ifndef AK74_MAX_AMMO
#define AK74_MAX_AMMO        90
#endif
#ifndef _556_MAX_AMMO
#define _556_MAX_AMMO			120
#endif
#ifndef MP5_DEFAULT_ANIM
#define MP5_DEFAULT_ANIM    0
#endif
#ifndef WEAPON_MP7
#define WEAPON_MP7    1
#endif
#ifndef MP7_WEIGHT
#define MP7_WEIGHT    40
#endif
#ifndef MP7_MAX_CARRY
#define MP7_MAX_CARRY 250
#endif
#ifndef MP7_MAX_CLIP
#define MP7_MAX_CLIP  30
#endif
#ifndef MP7_MAX_DEFAULT_GIVE
#define MP7_MAX_DEFAULT_GIVE 250
#endif
#ifndef MP7_MAX__DEFAULT_AMMO
#define MP7_MAX__DEFAULT_AMMO 250
#endif
#ifndef AMMO_MP7CLIP_GIVE
#define AMMO_MP7CLIP_GIVE		MP7_MAX_CLIP
#endif
#ifndef UNDETECTABLE_GUN_FLASH
#define UNDETECTABLE_GUN_FLASH    0
#endif
#ifndef VECTOR_CONE_PERFECT
#define VECTOR_CONE_PERFECT		Vector( 0.00001, 0.00001, 0.00001 )
#endif
#ifndef VECTOR_CONE_BAD
#define VECTOR_CONE_BAD			Vector( 0.27365, 0.27365, 0.27365 )
#endif
#ifndef VECTOR_CONE_TOOBAD
#define VECTOR_CONE_TOOBAD		Vector( 0.47365, 0.47365, 0.47365 )
#endif
#ifndef WEAPON_HL_CROSSBOW
#define WEAPON_HL_CROSSBOW	1
#endif
#ifndef WEAPON_HL_DEAGLE
#define WEAPON_HL_DEAGLE	2
#endif
#ifndef WEAPON_HL_EGON
#define WEAPON_HL_EGON		3
#endif
#ifndef WEAPON_HL_GAUSS
#define WEAPON_HL_GAUSS		4
#endif
#ifndef WEAPON_HL_HORNETGUN
#define WEAPON_HL_HORNETGUN	5
#endif
#ifndef WEAPON_HL_M16
#define WEAPON_HL_M16		6
#endif
#ifndef WEAPON_HL_SNIPER
#define WEAPON_HL_SNIPER	7
#endif
#ifndef WEAPON_HL_MP5
#define WEAPON_HL_MP5		8
#endif
#ifndef WEAPON_HL_PYTHON
#define WEAPON_HL_PYTHON	9
#endif
#ifndef WEAPON_HL_RPG
#define WEAPON_HL_RPG		10
#endif
#ifndef WEAPON_HL_SATCHEL
#define WEAPON_HL_SATCHEL	11
#endif
#ifndef WEAPON_HL_SAW
#define WEAPON_HL_SAW		12
#endif
#ifndef WEAPON_HL_SNARK
#define WEAPON_HL_SNARK		13
#endif
#ifndef WEAPON_HL_TRIPMINE
#define WEAPON_HL_TRIPMINE	14
#endif
#ifndef WEAPON_HL_MEDKIT
#define WEAPON_HL_MEDKIT	15
#endif
#ifndef WEAPON_HL_HANDGRENADE
#define WEAPON_HL_HANDGRENADE	16
#endif
#ifndef WEAPON_HL_CROWBAR
#define WEAPON_HL_CROWBAR		17
#endif
#ifndef WEAPON_HL_GLOCK
#define WEAPON_HL_GLOCK			18
#endif
#ifndef WEAPON_HL_357
#define WEAPON_HL_357			19
#endif
#ifndef WEAPON_HL_SHOTGUN
#define WEAPON_HL_SHOTGUN		21
#endif
#ifndef DESERT_MAX_CLIP
#define DESERT_MAX_CLIP			7
#endif
#ifndef DESERT_WEIGHT
#define DESERT_WEIGHT			15
#endif
#ifndef DESERT_DEFAULT_GIVE
#define DESERT_DEFAULT_GIVE			7
#endif
#ifndef DESERT_RANDOM_GIVE
#define DESERT_RANDOM_GIVE			RANDOM_LONG( 4, 7 )
#endif
#ifndef DESERT_MAX_CARRY
#define DESERT_MAX_CARRY			21
#endif
#ifndef DESERT_LASER_FOCUS
#define DESERT_LASER_FOCUS			850
#endif
#ifndef SAW_WEIGHT
#define SAW_WEIGHT				25
#endif
#ifndef SAW_MAX_CARRY
#define SAW_MAX_CARRY			200
#endif
#ifndef SAW_MAX_CLIP
#define SAW_MAX_CLIP			100
#endif
#ifndef SAW_DEFAULT_GIVE
#define SAW_DEFAULT_GIVE			100
#endif
#ifndef SAW_RANDOM_GIVE
#define SAW_RANDOM_GIVE			RANDOM_LONG( 20, 100 )
#endif
#ifndef M40A1_WEIGHT
#define M40A1_WEIGHT			25
#endif
#ifndef M40A1_MAX_CARRY
#define M40A1_MAX_CARRY			10
#endif
#ifndef M40A1_MAX_CLIP
#define M40A1_MAX_CLIP			5
#endif
#ifndef M40A1_DEFAULT_GIVE
#define M40A1_DEFAULT_GIVE			5
#endif
#ifndef M40A1_RANDOM_GIVE
#define M40A1_RANDOM_GIVE			RANDOM_LONG( 1, 5 )
#endif
#ifndef MAX_ZOOM
#define MAX_ZOOM				15
#endif
#ifndef M16_DEFAULT_GIVE
#define M16_DEFAULT_GIVE	30
#endif
#ifndef AMMO_M16CLIP_GIVE
#define AMMO_M16CLIP_GIVE	30
#endif
#ifndef PLAYER_FATAL_FALL_SPEED
#define PLAYER_FATAL_FALL_SPEED		1024
#endif
#ifndef PLAYER_MAX_SAFE_FALL_SPEED
#define PLAYER_MAX_SAFE_FALL_SPEED	580
#endif
#ifndef DAMAGE_FOR_FALL_SPEED
#define DAMAGE_FOR_FALL_SPEED		(float) 100 / ( PLAYER_FATAL_FALL_SPEED - PLAYER_MAX_SAFE_FALL_SPEED )
#endif
#ifndef PLAYER_MIN_BOUNCE_SPEED
#define PLAYER_MIN_BOUNCE_SPEED		200
#endif
#ifndef PLAYER_FALL_PUNCH_THRESHHOLD
#define PLAYER_FALL_PUNCH_THRESHHOLD (float)350
#endif
#ifndef PLAYER_SEARCH_RADIUS
#define PLAYER_SEARCH_RADIUS		(float)64
#endif
#ifndef PFLAG_ONLADDER
#define PFLAG_ONLADDER		( 1<<0 )
#endif
#ifndef PFLAG_ONSWING
#define PFLAG_ONSWING		( 1<<0 )
#endif
#ifndef PFLAG_ONTRAIN
#define PFLAG_ONTRAIN		( 1<<1 )
#endif
#ifndef PFLAG_ONBARNACLE
#define PFLAG_ONBARNACLE	( 1<<2 )
#endif
#ifndef PFLAG_DUCKING
#define PFLAG_DUCKING		( 1<<3 )
#endif
#ifndef PFLAG_USING
#define PFLAG_USING			( 1<<4 )
#endif
#ifndef PFLAG_OBSERVER
#define PFLAG_OBSERVER		( 1<<5 )
#endif
#ifndef CSUITPLAYLIST
#define CSUITPLAYLIST	4
#endif
#ifndef SUIT_GROUP
#define SUIT_GROUP			TRUE
#endif
#ifndef SUIT_SENTENCE
#define SUIT_SENTENCE		FALSE
#endif
#ifndef SUIT_REPEAT_OK
#define SUIT_REPEAT_OK		0
#endif
#ifndef SUIT_NEXT_IN_3SEC
#define SUIT_NEXT_IN_3SEC	3
#endif
#ifndef SUIT_NEXT_IN_5SEC
#define SUIT_NEXT_IN_5SEC	5
#endif
#ifndef SUIT_NEXT_IN_30SEC
#define SUIT_NEXT_IN_30SEC	30
#endif
#ifndef SUIT_NEXT_IN_1MIN
#define SUIT_NEXT_IN_1MIN	60
#endif
#ifndef SUIT_NEXT_IN_5MIN
#define SUIT_NEXT_IN_5MIN	300
#endif
#ifndef SUIT_NEXT_IN_10MIN
#define SUIT_NEXT_IN_10MIN	600
#endif
#ifndef SUIT_NEXT_IN_30MIN
#define SUIT_NEXT_IN_30MIN	1800
#endif
#ifndef SUIT_NEXT_IN_1HOUR
#define SUIT_NEXT_IN_1HOUR	3600
#endif
#ifndef CSUITNOREPEAT
#define CSUITNOREPEAT		32
#endif
#ifndef SOUND_FLASHLIGHT_ON
#define SOUND_FLASHLIGHT_ON		"items/flashlight1.wav"
#endif
#ifndef SOUND_FLASHLIGHT_OFF
#define SOUND_FLASHLIGHT_OFF	"items/flashlight1.wav"
#endif
#ifndef TEAM_NAME_LENGTH
#define TEAM_NAME_LENGTH	16
#endif
#ifndef MAX_ID_RANGE
#define MAX_ID_RANGE 2048
#endif
#ifndef SBAR_STRING_SIZE
#define SBAR_STRING_SIZE 128
#endif
#ifndef CHAT_INTERVAL
#define CHAT_INTERVAL 1.0f
#endif
#ifndef AUTOAIM_2DEGREES
#define AUTOAIM_2DEGREES  0.0348994967025
#endif
#ifndef AUTOAIM_5DEGREES
#define AUTOAIM_5DEGREES  0.08715574274766
#endif
#ifndef AUTOAIM_8DEGREES
#define AUTOAIM_8DEGREES  0.1391731009601
#endif
#ifndef AUTOAIM_10DEGREES
#define AUTOAIM_10DEGREES 0.1736481776669
#endif

namespace rb { namespace arr_usas {

#define CLaserSpotTEST CRBLaserSpotTEST
class CRBLaserSpotTEST;
class CUsas : public CRBWeapon
{
public:
	int WeaponId() const override { return WEAPON_RB_USAS; }
	const char *RBRequiredModel() const override;

public:
	#ifndef CLIENT_DLL
    int    Save( CSave &save );
    int    Restore( CRestore &restore );
    static    TYPEDESCRIPTION m_SaveData[];
    #endif

	void Spawn();
	void Precache();
	int iItemSlot() { return 4; }
	int RBGetItemInfo( RBItemInfo *p );
	bool AddToPlayer( CBasePlayer *pPlayer );

	//bool			FlashlightIsOn();
//	void			FlashlightTurnOn();
//	void			FlashlightTurnOff();

	void PrimaryAttack();
	void SecondaryAttack();
	bool Deploy();
	void Reload();
	void WeaponIdle();
	int m_iShell;

	void Holster();
	CLaserSpotTEST *m_pSpot;
	int m_fSpotActive;

	void UpdateSpot ();
//NEW
	//MP5 LASER SPOT - shadow
	void MakeLaserSight();
	void KillLaserSight();
	float m_flBeamLength;
	CBeam *m_pBeam;

	virtual bool UseDecrement()
	{ 
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}

private:
	unsigned short m_usFireUsas;
	unsigned short m_usSpriteTracer;
};

class CLaserSpotTEST : public CBaseEntity
{
void Spawn();
void Precache();

int ObjectCaps() { return FCAP_DONT_SAVE; }

public:
void Suspend( float flSuspendTime );
void EXPORT Revive();

static CLaserSpotTEST *CreateSpotTEST();
};


/***
*
*		   Â°Â°
*			 Â°    Â°Â°Â°Â°Â°Â°Â°
*			Â° Â°   Â°  Â°  Â°
*		   Â°   Â°  Â°  Â°  Â°
*		  Â°     Â° Â°  Â°  Â°
*	   HALF-LIFE: ARRANGEMENT
*
*	AR Software (c) 2004-2007. ArrangeMent, S2P Physics, Spirit Of Half-Life and their
*	logos are the property of their respective owners.
*
*	You should have received a copy of the Developers Readme File
*   along with Arrange Mode's Source Code for Half-Life. If you
*	are going to copy, modify, translate or distribute this file
*	you should agree whit the terms of Developers Readme File.
*
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*
*	This product includes information related to Half-Life 2 licensed from Valve 
*	(c) 2004. 
*
*	All Rights Reserved.
*
*	Modifications by SysOp (sysop_axis@hotmail).
*
***/

//===================
// NEW WEAPON FILE
//===================











// special deathmatch shotgun spreads
#define VECTOR_CONE_DM_SHOTGUN	Vector( 0.08716, 0.04362, 0.00  )// 10 degrees by 5 degrees
#define VECTOR_CONE_DM_DOUBLESHOTGUN Vector( 0.17365, 0.04362, 0.00 ) // 20 degrees by 5 degrees

#ifndef CLIENT_DLL

// === This is the laser-pointer-code:

CLaserSpotTEST *CLaserSpotTEST::CreateSpotTEST()
{
CLaserSpotTEST *pSpot = GetClassPtr( (CLaserSpotTEST *)NULL );
pSpot->Spawn();

pSpot->pev->classname = MAKE_STRING("laser_spot_TEST");

return pSpot;
}
//=========================================================
//=========================================================
void CLaserSpotTEST::Spawn()
{
TraceResult tr;

Precache( );
pev->movetype = MOVETYPE_NONE;
pev->solid = SOLID_NOT;

pev->rendermode = kRenderGlow;
pev->renderfx = kRenderFxNoDissipation;
pev->renderamt = 255;

SET_MODEL(ENT(pev), "sprites/laser_small.spr");
UTIL_SetOrigin( pev, pev->origin );
};
LINK_ENTITY_TO_CLASS( laser_spot_TEST, CLaserSpotTEST );

//=========================================================
// Suspend- make the laser sight invisible.
//=========================================================
void CLaserSpotTEST::Suspend( float flSuspendTime )
{
pev->effects |= EF_NODRAW;

SetThink( &CLaserSpotTEST::Revive );
pev->nextthink = gpGlobals->time + flSuspendTime;
}

//=========================================================
// Revive - bring a suspended laser sight back.
//=========================================================
void CLaserSpotTEST::Revive()
{
pev->effects &= ~EF_NODRAW;

SetThink( NULL );
}

void CLaserSpotTEST::Precache()
{
PRECACHE_MODEL("sprites/laser_small.spr");
};

#endif

enum usas_e 
{
	USAS_IDLE1 = 0,
	USAS_RELOAD,
	USAS_DEPLOY,
	USAS_FIRE1,
};


//LINK_ENTITY_TO_CLASS( weapon_m3, CUsas );
void CUsas::Spawn( )
{
	Precache( );

	SET_MODEL(ENT(pev), "models/weapons/usas/w_usas.mdl");

	m_iDefaultAmmo = USAS_DEFAULT_GIVE;

	m_fSpotActive = 1;

	FallInit();// get ready to fall
}


void CUsas::Precache()
{
	//test
//	m_usSpriteTracer = PRECACHE_EVENT( 1, "events/sprite_tracer.sc" );

//	PRECACHE_MODEL("sprites/laserbeam.spr");

	PRECACHE_MODEL("models/weapons/USAS/v_USAS.mdl");
	PRECACHE_MODEL("models/weapons/USAS/w_USAS.mdl");
	PRECACHE_MODEL("models/weapons/USAS/p_USAS.mdl");

	m_iShell = PRECACHE_MODEL ("models/weapons/shell_buckshot.mdl");// USAS shell

	PRECACHE_SOUND("items/9mmclip1.wav");              

	PRECACHE_SOUND ("weapons/USAS/USAS_fire-1.wav");//USAS
	PRECACHE_SOUND ("weapons/USAS/USAS_fire-2.wav");//USAS

//	PRECACHE_SOUND ("weapons/USAS/USAS_reload-1.wav");	// USAS reload
//	PRECACHE_SOUND ("weapons/USAS/USAS_reload-2.wav");	// USAS reload

//	PRECACHE_SOUND ("weapons/sshell1.wav");	// USAS reload - played on client
//	PRECACHE_SOUND ("weapons/sshell3.wav");	// USAS reload - played on client
	
	PRECACHE_SOUND ("weapons/357_cock1.wav"); // gun empty sound

	PRECACHE_SOUND ("weapons/USAS/scock1.wav");	// cock gun

	m_usFireUsas = PRECACHE_EVENT( 1, "scripts/events/usas.sc" );
//	m_usDoubleFire = PRECACHE_EVENT( 1, "events/USAS2.sc" );
}

bool CUsas::AddToPlayer( CBasePlayer *pPlayer )
{
	if ( CBasePlayerWeapon::AddToPlayer( pPlayer ) )
	{
						ClientPrint(m_pPlayer->pev, HUD_PRINTCENTER, "#Pickup_Usas"); //digamos al cliente

		MESSAGE_BEGIN( MSG_ONE, gmsgWeapPickup, NULL, pPlayer->pev );
			WRITE_BYTE( WeaponId() );
		MESSAGE_END();
		return TRUE;
	}
	return FALSE;
}


int CUsas::RBGetItemInfo( RBItemInfo *p )
{
	p->pszName = ( pev ? STRING( pev->classname ) : "" );
	p->pszAmmo1 = "buckshot";
	p->iMaxAmmo1 = BUCKSHOT_MAX_CARRY;
	p->pszAmmo2 = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip = USAS_MAX_CLIP;
	p->iSlot = 4; //2
	p->iPosition = 1; // KELLY: esta en la posicion del gauss. Esto causa errores en MP 
    p->iFlags    = ITEM_FLAG_SELECTONEMPTY;
	p->iId = WeaponId();
	p->iWeight = USAS_WEIGHT;
	p->weaponName = "USAS-12";

	return 1;
}



bool CUsas::Deploy( )
{
#ifdef CLIENT_DLL
	if ( bIsMultiplayer() )
#else
	if ( g_pGameRules->IsMultiplayer() )
#endif
	{
		// enable laser sight geometry.
		pev->body = 3;
	}
	else
	{
		pev->body = 0;
	}

	EMIT_SOUND_DYN(ENT(m_pPlayer->pev), CHAN_ITEM, "weapons/weapon_deploy.wav", RANDOM_FLOAT(0.95, 1.0), ATTN_NORM, 0, 93 + RANDOM_LONG(0,0xF));
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 1.1;
	return DefaultDeploy( "models/weapons/USAS/v_USAS.mdl", "models/weapons/USAS/p_USAS.mdl", USAS_DEPLOY, "xm4", UseDecrement(), pev->body );
}

void CUsas::Holster() // we need this, because the laser-dot must be killed, else he
{ // is in the map until we use it again
m_fInReload = FALSE;// cancel any reload in progress.
#ifndef CLIENT_DLL
	if (m_pSpot)
	{
		m_pSpot->Killed( NULL, NULL, GIB_NEVER  );
		m_pSpot = NULL;
	}
#endif
}

void CUsas::PrimaryAttack()
{
	// don't fire underwater
	if (m_pPlayer->pev->waterlevel == 3)
	{
		PlayEmptySound( false );
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.15;
		return;
	}

	if (m_iClip <= 0)
	{
		Reload( );
		if (m_iClip == 0)
			PlayEmptySound( false );
		return;
	}

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;

	m_iClip--;

	int flags;
#if defined( CLIENT_WEAPONS )
	flags = 0;
#else
	flags = 0;
#endif


	m_pPlayer->pev->effects = (int)(m_pPlayer->pev->effects) | EF_MUZZLEFLASH;

	// player "shoot" animation
    m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	Vector vecSrc	 = m_pPlayer->GetGunPosition( );
	Vector vecAiming = m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	Vector vecDir;

#ifdef CLIENT_DLL
	if ( bIsMultiplayer() )
#else
	if ( g_pGameRules->IsMultiplayer() )
#endif
	{
		vecDir = RB_FireBulletsPlayer( m_pPlayer,  4, vecSrc, vecAiming, VECTOR_CONE_DM_SHOTGUN, 2048, BULLET_PLAYER_USAS, 0, 0, m_pPlayer->pev, m_pPlayer->random_seed );
	}
	else
	{
		// regular old, untouched spread. 
		vecDir = RB_FireBulletsPlayer( m_pPlayer,  6, vecSrc, vecAiming, VECTOR_CONE_10DEGREES, 2048, BULLET_PLAYER_USAS, 0, 0, m_pPlayer->pev, m_pPlayer->random_seed );
	}

	PLAYBACK_EVENT_FULL( flags, m_pPlayer->edict(), m_usFireUsas, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, vecDir.x, vecDir.y, 0, 0, 0, 0 );


	if (!m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0)
		// HEV suit - indicate out of ammo condition
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", 0 );

	if (m_iClip != 0)
		m_flPumpTime = gpGlobals->time + 0.5;

	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.25; //() + 0.75;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.25;
	if (m_iClip != 0)
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0;
	else
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.75;
	m_fInSpecialReload = 0;
	UpdateSpot( );
}

void CUsas::SecondaryAttack()
{
	m_fSpotActive = ! m_fSpotActive;

#ifndef CLIENT_DLL
	if (!m_fSpotActive && m_pSpot)
	{
		m_pSpot->Killed( NULL, NULL, GIB_NORMAL  );
		m_pSpot = NULL;
		KillLaserSight();
	}
#endif

	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.2;
}

void CUsas::Reload()
{
	int iResult;

	if (m_iClip == 0)
		iResult = DefaultReload( 20, USAS_RELOAD, 3.10 );
	else
		iResult = DefaultReload( 20, USAS_RELOAD, 3.10 );

	if (iResult)
	{
#ifndef CLIENT_DLL
	if ( m_pSpot && m_fSpotActive )
	{
		m_pSpot->Suspend( 2.1 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 2.1;
	}
#endif
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
		m_pPlayer->SetAnimation( PLAYER_RELOAD ); 
	}
}

void CUsas::WeaponIdle()
{
	UpdateSpot( );
	MakeLaserSight();

	ResetEmptySound( );

//	m_iFiring = FALSE;

//test
	
/*
	int flags;
#if defined( CLIENT_WEAPONS )
	flags = 0;
#else
	flags = 0;
#endif

	PLAYBACK_EVENT( flags, m_pPlayer->edict(), m_usSpriteTracer );
	ALERT (at_console, "calling spr\n");
*/
	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:	
		iAnim = USAS_IDLE1;	
		break;
	
	default:
	case 1:
		iAnim = USAS_IDLE1;
		break;
	}

	SendWeaponAnim( iAnim );

	m_flTimeWeaponIdle = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 ); // how long till we do this again.
}

void CUsas::UpdateSpot()
{

#ifndef CLIENT_DLL
	if (m_fSpotActive)
	{
		if (!m_pSpot)
		{
			m_pSpot = CLaserSpotTEST::CreateSpotTEST();
		}

		UTIL_MakeVectors( m_pPlayer->pev->v_angle );
		Vector vecSrc = m_pPlayer->GetGunPosition( );;
		Vector vecAiming = gpGlobals->v_forward;

		TraceResult tr;
		UTIL_TraceLine ( vecSrc, vecSrc + vecAiming * 8192, dont_ignore_monsters, ENT(m_pPlayer->pev), &tr );
		
		UTIL_SetOrigin( m_pSpot->pev, tr.vecEndPos );
	}
#endif
}

void CUsas::MakeLaserSight()
{
#ifndef CLIENT_DLL
	if (m_fSpotActive)
	{
		if (!m_pSpot)
		{
			KillLaserSight();

			TraceResult tr;

			UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );

			Vector m_vecSrc = m_pPlayer->GetGunPosition( );
			Vector m_vecDir = gpGlobals->v_forward;
			Vector m_vecEnd = pev->origin + m_vecDir * 2048;
			Vector m_vecOri = pev->origin;



		//	UTIL_TraceLine( m_vecSrc, m_vecEnd, dont_ignore_monsters, ENT(pev), &tr );
		
			UTIL_TraceLine( m_vecSrc, m_vecSrc + m_vecDir * 8192, dont_ignore_monsters, ENT(m_pPlayer->pev), &tr );

//			m_flBeamLength = tr.flFraction;

			Vector vecTmpEnd = (pev->origin + Vector( 0, 0, 27 ) ) + m_vecDir * 2048 * m_flBeamLength;
			Vector m_vecFinalEnd = vecTmpEnd + Vector( 0, 0, 25); 

			m_pBeam = CBeam::BeamCreate( g_pModelNameLaser, 1 );
	
			 m_pBeam->PointEntInit( vecTmpEnd, entindex() ); 
			 m_pBeam->PointsInit(vecTmpEnd, (m_vecOri + Vector( 0, 0, 21)) );
			m_pBeam->PointsInit( vecTmpEnd, m_vecSrc );

			m_pBeam->SetColor( 255, 0, 0 );
			m_pBeam->SetScrollRate( 255 );
			m_pBeam->SetBrightness( 64 );
			m_pBeam->SetWidth( 25 );
		}
	}
#endif
}

void CUsas::KillLaserSight()
{
if ( m_pBeam )
{
UTIL_Remove( m_pBeam );
m_pBeam = NULL;
}
}

class CUsasAmmo : public CRBAmmo
{
	void Spawn()
	{ 
		Precache( );
		SET_MODEL(ENT(pev), "models/weapons/USAS/w_shotbox.mdl");
		CBasePlayerAmmo::Spawn( );
	}
	void Precache()
	{
		PRECACHE_MODEL ("models/weapons/USAS/w_shotbox.mdl");
		PRECACHE_SOUND("items/9mmclip1.wav");
	}
	bool AddAmmo( CBaseEntity *pOther ) 
	{ 
		if (pOther->GiveAmmo( AMMO_BUCKSHOTBOX_GIVE, RB_AmmoName( "buckshot" )) != -1)
		{
			EMIT_SOUND(ENT(pev), CHAN_ITEM, "items/9mmclip1.wav", 1, ATTN_NORM);
			return TRUE;
		}
		return FALSE;
	}
};
LINK_ENTITY_TO_CLASS( ammo_usasclip, CUsasAmmo );




// save table from REBIRTH weapons.cpp
TYPEDESCRIPTION CUsas::m_SaveData[] =
{
DEFINE_FIELD( CUsas, m_fSpotActive, FIELD_INTEGER ),
DEFINE_FIELD( CUsas, m_pBeam, FIELD_CLASSPTR ),
};
IMPLEMENT_SAVERESTORE( CUsas, CRBWeapon )


LINK_WEAPON_TO_CLASS( weapon_usas, CUsas )
LINK_ENTITY_TO_CLASS( weapon_m3, CUsas )

const char *CUsas::RBRequiredModel() const { return "models/weapons/USAS/v_USAS.mdl"; }

} }
