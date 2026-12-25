/*
rb_compat.h - ArrangeMode: REBIRTH / Arrangement code ported into Project: Ultimate.

REBIRTH was written against a heavily modified Half-Life SDK (VC++ 6, 2004-2007,
AR Software / SysOp, with Spirit of Half-Life and Battle Grounds parts). This
header gives the ported files what they expected from REBIRTH's own SDK headers,
on top of this SDK (Featureful). Nothing here changes existing entities.
*/
#pragma once
#ifndef RB_COMPAT_H
#define RB_COMPAT_H

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "rb_skill.h"
#include "monsters.h"
#include "schedule.h"
#include "basemonster.h"

#ifndef RB_BOOL_DEFINED
#define RB_BOOL_DEFINED
typedef int BOOL;
#endif

#ifndef EXPORT
#define EXPORT
#endif

// Spirit of Half-Life entity states (REBIRTH entities report them)
typedef enum
{
	STATE_OFF = 0,
	STATE_TURN_ON,
	STATE_ON,
	STATE_TURN_OFF,
	STATE_IN_USE
} RB_STATE;
#define STATE RB_STATE

// Battle Grounds particle system definitions (presets, limits)
#include "rb_particle_defs.h"

// REBIRTH client messages (registered in rb_messages.cpp, REBIRTH's names)
extern int gmsgParticles;       // "Particles": env_particleemitter and effect systems
extern int gmsgGrassParticles;  // "Grass": func_grass
extern int gmsgBumpLight;       // "BumpLight"
extern int gmsgSetSkin;         // "SetSkin": view model skin
extern int gmsgAddRope;         // "AddRope"
extern int gmsgMoney;           // "Money": xp points / coins
extern int gmsgSetSky;          // "SetSky": env_sky
extern int gmsgHudRadar;        // "HudRadar"
extern int gmsgRicardo;         // "RicardoBars"
extern int gmsgNVGActivate;     // "NVGActivate"
extern int gmsgCine;            // "CineBars"
extern int gmsgAddShine;        // "AddShine": func_shine
extern int gmsgClcommand;       // "Clcommand": run a client command
extern int gmsgRainData;        // "RainData": rain_settings / rain_modify
extern int gmsgTbutton;         // "Tbutton": func_tbutton
extern int gmsgRBPlayMP3;       // "RBPlayMP3": ambient_fmodstream (REBIRTH "PlayMP3")
extern int gmsgRBSetBody;       // "RBSetBody": view model body (REBIRTH "SetBody")
extern int gmsgRBLogo;          // "RBLogo" (REBIRTH "Logo")
extern int gmsgSecAmmoVal;      // "SecAmmoVal"
extern int gmsgSecAmmoIcon;     // "SecAmmoIcon"
extern int gmsgHudSprite;       // "HudSprite": hud_sprite
extern int gmsgSlowMoBar;       // "FlashBar": slow-motion meter

namespace rb { extern cvar_t mp_am_lenguage, mp_am_mapmusic, mp_am_brief, mp_am_brief_name, mp_am_warning_sound, oldmodels, value_x, value_y, value_z, devlight, detalle, mp3player, selection, totaldialogpoints, mp_am_noblastgibs, mp_am_gore, mp_am_truquitos, mp_am_weaponweight, mp_am_default_weapons, phys_enable, phys_objects, phys_velocity, phys_avelocity, phys_gravity, phys_friction, phys_flyattack, phys_movecorpses, phys_movehit, phys_normalize_angles, phys_simulateragdoll, r_particles_sv; }

void RB_LinkUserMessages();
void RB_RegisterCvars();
// re-sends persistent REBIRTH client effects (particle emitters, grass, rain, music) to a
// client that just connected or loaded a save - REBIRTH lost them on load
void RB_ClientInit( edict_t *pClient );

// particle ids shared by every emitter (REBIRTH: static iParticleIDCount)
unsigned int RB_NextParticleID();

// REBIRTH's util additions
BOOL UTIL_IsFacing( entvars_t *pevTest, const Vector &reference );
void UTIL_ScreenShakeOne( CBaseEntity *pPlayer, float amplitude, float frequency, float duration );
void UTIL_WhiteSparks( const Vector &origin, const Vector &direction, int color, int count, int speed, int velocityRange );

// ---- Spirit of Half-Life helpers REBIRTH used on CBaseEntity ----
inline DamageInfo RB_DI( const DamageInfo &src, float damage, int type )
{
	DamageInfo d = src; d.damage = damage; d.type = type; return d;
}
inline void RB_DontThink( CBaseEntity *e ) { e->pev->nextthink = 0; }
inline bool RB_ShouldToggle( USE_TYPE useType, int state )
{
	const bool on = ( state == STATE_ON || state == STATE_TURN_ON );
	if( useType == USE_ON ) return !on;
	if( useType == USE_OFF ) return on;
	return true;
}
// REBIRTH classes that report a state: STATE GetState() plus this
#define RB_STATE_REPORT int RB_State() override { return (int)GetState(); }



// ---- more REBIRTH SDK bits ----
#include "effects.h"
inline void RB_Nextthink( CBaseEntity *e, float value )
{
	if( value >= 0 )
		e->pev->nextthink = ( e->pev->movetype == MOVETYPE_PUSH ? e->pev->ltime : gpGlobals->time ) + value;
}
// Spirit's SetNextThink: brush movers (MOVETYPE_PUSH) think on their own clock (ltime)
inline void RB_SetNextThink( CBaseEntity *e, float delay )
{
	e->pev->nextthink = ( e->pev->movetype == MOVETYPE_PUSH ? e->pev->ltime : gpGlobals->time ) + delay;
}
// HLSDK CSprite::SpriteCreate( name, origin, animate )
inline CSprite *RB_SpriteCreate( const char *name, const Vector &origin, int animate )
{
	CSprite *s = CSprite::SpriteCreate( name, origin );
	if( s && animate )
		s->TurnOn();
	return s;
}
#ifndef PLAYER_SEARCH_RADIUS
#define PLAYER_SEARCH_RADIUS	(float)64
#endif
#ifndef WEAPON_SUIT
#define WEAPON_SUIT				31
#endif
// REBIRTH spawnflags (util.h)
#define SF_BREAK_BYSEMTEX		1024	// breakable only by semtex
#define SF_TAKEDAMAGE_NO		1
#define SF_DONT_PICKUPFLOOR		2
#define SF_MOVETYPE_PUSHSTEP	128
#define SF_SOLID_BSP			256
#define SF_MONSTER_NO_WPN_DROP	1024	// never drop your weapon
#define SF_MONSTER_DONT_REACT	2048	// don't get frustrated

extern bool gEvilImpulse101;
extern int gmsgStatusIcon;
extern int gmsgShake;
extern int gmsgFade;
extern int gmsgTextMsg;
extern int gmsgHudText;
extern int gmsgSetFOV;
extern int gmsgShowMenu;

#ifndef ALIEN_GIB_COUNT
#define ALIEN_GIB_COUNT 4
#endif
#ifndef HUMAN_GIB_COUNT
#define HUMAN_GIB_COUNT 6
#endif

// REBIRTH squad slots (squadmonster.h)
#define bits_SLOT_ROBOT_ENGAGE1		( 1 << 0 )
#define bits_SLOT_ROBOT_ENGAGE2		( 1 << 1 )
#define bits_SLOTS_ROBOT_ENGAGE		( bits_SLOT_ROBOT_ENGAGE1 | bits_SLOT_ROBOT_ENGAGE2 )
#define bits_SLOT_ROBOT_GRENADE1	( 1 << 2 )
#define bits_SLOT_ROBOT_GRENADE2	( 1 << 3 )
#define bits_SLOTS_ROBOT_GRENADE	( bits_SLOT_ROBOT_GRENADE1 | bits_SLOT_ROBOT_GRENADE2 )
#define bits_SLOT_TERRORIST_ENGAGE1	( 1 << 0 )
#define bits_SLOT_TERRORIST_ENGAGE2	( 1 << 1 )
#define bits_SLOTS_TERRORIST_ENGAGE	( bits_SLOT_TERRORIST_ENGAGE1 | bits_SLOT_TERRORIST_ENGAGE2 )
#define bits_SLOT_TERRORIST_GRENADE1	( 1 << 2 )
#define bits_SLOT_TERRORIST_GRENADE2	( 1 << 3 )
#define bits_SLOTS_TERRORIST_GRENADE	( bits_SLOT_TERRORIST_GRENADE1 | bits_SLOT_TERRORIST_GRENADE2 )
#define bits_SLOT_COMBINE_ENGAGE1	( 1 << 0 )
#define bits_SLOT_COMBINE_ENGAGE2	( 1 << 1 )
#define bits_SLOTS_COMBINE_ENGAGE	( bits_SLOT_COMBINE_ENGAGE1 | bits_SLOT_COMBINE_ENGAGE2 )
#define bits_SLOT_COMBINE_GRENADE1	( 1 << 2 )
#define bits_SLOT_COMBINE_GRENADE2	( 1 << 3 )
#define bits_SLOTS_COMBINE_GRENADE	( bits_SLOT_COMBINE_GRENADE1 | bits_SLOT_COMBINE_GRENADE2 )

// REBIRTH bullet types (weapons.h). This SDK's FireBullets takes a damage value;
// RB_BulletDamage gives the damage REBIRTH's FireBullets used for each type.
enum
{
	BULLET_NONE = 0,
	BULLET_PLAYER_9MM, BULLET_PLAYER_MP5, BULLET_PLAYER_357, BULLET_PLAYER_BUCKSHOT, BULLET_PLAYER_CROWBAR,
	BULLET_PLAYER_M16, BULLET_PLAYER_AK74, BULLET_PLAYER_DEAGLE, BULLET_PLAYER_SNIPER, BULLET_PLAYER_SCOUT,
	BULLET_PLAYER_FAMAS, BULLET_PLAYER_M249, BULLET_PLAYER_UZI, BULLET_PLAYER_BER92F, BULLET_PLAYER_GLOCK18,
	BULLET_PLAYER_USAS, BULLET_PLAYER_P90, BULLET_PLAYER_M82,
	BULLET_MONSTER_9MM, BULLET_MONSTER_MP5, BULLET_MONSTER_12MM,
	BULLET_PLAYER_IRGUN
};
float RB_BulletDamage( int bulletType );

#define DMG_SPECIALBURN		(1 << 26)	// REBIRTH: burn it, no matter why
// Spirit "faction" classes REBIRTH used; this SDK has no factions, they're neutral here
#define CLASS_FACTION_A		CLASS_NONE
#define CLASS_FACTION_B		CLASS_NONE
#define CLASS_FACTION_C		CLASS_NONE

#include <algorithm>
namespace rb { using std::min; using std::max; }
#define BLOOD_COLOR_GREEN	BLOOD_COLOR_YELLOW
#define DMG_SHOTGUN			(1 << 25)	// REBIRTH: shotgun blast
#define VECTOR_CONE_PERFECT	Vector( 0.00001, 0.00001, 0.00001 )
#define bits_SLOT_HGRUNT_AK_ENGAGE1		( 1 << 0 )
#define bits_SLOT_HGRUNT_AK_ENGAGE2		( 1 << 1 )
#define bits_SLOTS_HGRUNT_AK_ENGAGE		( bits_SLOT_HGRUNT_AK_ENGAGE1 | bits_SLOT_HGRUNT_AK_ENGAGE2 )
#define bits_SLOT_HGRUNT_AK_GRENADE1	( 1 << 2 )
#define bits_SLOT_HGRUNT_AK_GRENADE2	( 1 << 3 )
#define bits_SLOTS_HGRUNT_AK_GRENADE	( bits_SLOT_HGRUNT_AK_GRENADE1 | bits_SLOT_HGRUNT_AK_GRENADE2 )
#ifndef ARRAYSIZE
#define ARRAYSIZE( p )		( sizeof( p ) / sizeof( p[0] ))
#endif
#define PRECACHE_SOUND_ARRAY( a ) { for( int i = 0; i < (int)ARRAYSIZE( a ); i++ ) g_engfuncs.pfnPrecacheSound( (char *)a[i] ); }
#define RANDOM_SOUND_ARRAY( array ) ( array )[RANDOM_LONG( 0, ARRAYSIZE( ( array )) - 1 )]
#define EMIT_SOUND_ARRAY_DYN( chan, array ) EMIT_SOUND_DYN( ENT( pev ), chan, RANDOM_SOUND_ARRAY( array ), 1.0, ATTN_NORM, 0, RANDOM_LONG( 95, 105 ))
// default AI schedules REBIRTH monsters fall back to (defaultai.cpp)
extern Schedule_t slIdleStand[];
extern Schedule_t slIdleTrigger[];
extern Schedule_t slFail[];
extern Schedule_t slAlertFace[];

// REBIRTH's extra shooting functions (rb_combat.cpp), on helper classes so the ported
// bodies stay as REBIRTH wrote them
namespace rb {
class CRBShooter : public CBaseEntity
{
public:
	Vector FireBulletsThroughWalls( unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq = 4, int iDamage = 0, entvars_t *pevAttacker = NULL, int shared_rand = 0 );
	void FireIRGUNBullets( unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq = 4, int iDamage = 0, entvars_t *pevAttacker = NULL );
};
class CRBMonsterShooter : public CBaseMonster
{
public:
	CBaseEntity *CheckTraceHullAttack( float flDist, int iDamage, int iDmgType );
};
inline CRBShooter *RB_Shooter( CBaseEntity *e ) { return static_cast<CRBShooter *>( e ); }
inline CRBMonsterShooter *RB_MonsterShooter( CBaseMonster *e ) { return static_cast<CRBMonsterShooter *>( e ); }
}

// REBIRTH material types (pm_materials.h) for its coloured surfaces
#define CHAR_TEX_BLUE		'B'
#define CHAR_TEX_YELLOW		'X'
#define CHAR_TEX_BLACK		'Z'
#define CHAR_TEX_RED		'R'
#define CHAR_TEX_SLIME		'U'
// old SDK gib bits (this SDK uses DamageInfo::gibPolicy; the bits are carried but ignored)
#ifndef DMG_NEVERGIB
#define DMG_NEVERGIB		(1 << 12)
#endif
#ifndef DMG_ALWAYSGIB
#define DMG_ALWAYSGIB		(1 << 13)
#endif
// REBIRTH decals (from its own decals.wad) mapped to this mod's closest decals
#include "decals.h"
#define DECAL_CRACK1		DECAL_GLASSBREAK1
#define DECAL_CRACK2		DECAL_GLASSBREAK2
#define DECAL_KNIFE1		DECAL_GUNSHOT1
#define DECAL_ST1			DECAL_SMALLSCORCH1
#define DECAL_ST2			DECAL_SMALLSCORCH2
#define DECAL_ST3			DECAL_SMALLSCORCH3
#define DECAL_ST4			DECAL_SMALLSCORCH1
#define DECAL_SHOTPULSE		DECAL_SMALLSCORCH2
#define DECAL_BLOODDRIP1	DECAL_BLOOD1
#define DECAL_BLOODDRIP2	DECAL_BLOOD2
#define DECAL_BLOODDRIP3	DECAL_BLOOD3
#define DECAL_BLOODDRIP4	DECAL_BLOOD4
#define DECAL_BLOODDRIP5	DECAL_BLOOD5
#define DECAL_BLOODDRIP6	DECAL_BLOOD6
#define DECAL_HOLE_CONC1	DECAL_GUNSHOT1
#define DECAL_HOLE_CONC2	DECAL_GUNSHOT2
#define DECAL_HOLE_CONC3	DECAL_GUNSHOT3
#define DECAL_HOLE_METAL1	DECAL_GUNSHOT4
#define DECAL_HOLE_METAL2	DECAL_GUNSHOT5
#define DECAL_HOLE_METAL3	DECAL_GUNSHOT1
#define DECAL_HOLE_WOOD1	DECAL_GUNSHOT2
#define DECAL_HOLE_WOOD2	DECAL_GUNSHOT3
#define DECAL_HOLE_WOOD3	DECAL_GUNSHOT4
#define DECAL_TIRE			DECAL_SMALLSCORCH3
// old SDK DecalGunshot( TraceResult*, bulletType ) and TEXTURETYPE_PlaySound( TraceResult*, src, end, bulletType )
void RB_DecalGunshot( TraceResult *pTrace, int iBulletType );
float RB_TexturePlaySound( TraceResult *ptr, Vector vecSrc, Vector vecEnd, int iBulletType );

// REBIRTH talkers keep their sentence groups in m_szGrp[] (old SDK); this SDK asks
// DefaultSentenceGroup(), so REBIRTH classes deriving from CTalkMonster get both
#include "talkmonster.h"
#define TLK_PAIN			( TLK_CGROUPS )
#define RB_TALKGROUPS \
	const char *m_szGrp[TLK_CGROUPS + 4]; \
	const char *DefaultSentenceGroup( int group ) override { return ( group >= 0 && group < TLK_CGROUPS + 4 ) ? m_szGrp[group] : nullptr; }

// ---- REBIRTH player state (REBIRTH added these to CBasePlayer; kept per player here) ----
struct RBPlayerData
{
	bool inSemtexZone;      // touching func_semtex_zone this frame
	bool semtexInWorld;     // a semtex/C4 charge of this player is placed
	bool slowMotion;        // slow-motion on
	float slowMotionCharge; // 0..100 slow-motion meter
	bool nightVision;       // night vision on
	int money;              // xp points / coins
	bool parachute;         // has item_parachute
	bool parachuteOpen;
	bool silencer[8];       // silencer attachments picked up (index = RB_SIL_*)
	// rain (REBIRTH CBasePlayer Rain_* fields, sent with "RainData")
	int Rain_dripsPerSecond;
	float Rain_windX, Rain_windY;
	float Rain_randX, Rain_randY;
	int Rain_ideal_dripsPerSecond;
	float Rain_ideal_windX, Rain_ideal_windY;
	float Rain_ideal_randX, Rain_ideal_randY;
	float Rain_endFade;
	float Rain_nextFadeUpdate;
	int Rain_needsUpdate;
	// car driving (REBIRTH CBasePlayer "HL: Town" fields)
	EHANDLE car;
	float flCarUseTime, fl_CarViewOffset, flCarFixUseTime, flCarHornTime, flCarDuckTime;
	int iCarFixAngle, saved_flags;
	// HUD toggles
	bool m_fCineOn, m_fRicardoOn, bRadarIsOn, m_fStealth, m_bHEVPlayVoice;
	int m_fFireMode, m_nmenudisp;
	int m_fCrosshairOff;
	// silencer attachments (REBIRTH CBasePlayer)
	int m_bSilAdd, m_bM16SilAdd, m_bMp5SilAdd, m_bUziSilAdd, m_bAllSilAdd, m_bBerSilAdd;
};
enum { RB_SIL_ALL = 0, RB_SIL_BER92F, RB_SIL_M4A1, RB_SIL_MP5, RB_SIL_UZI };
RBPlayerData &RB_PlayerData( CBaseEntity *pPlayer );
#endif // RB_COMPAT_H
