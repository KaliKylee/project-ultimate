/*
rb_util.cpp - ArrangeMode: REBIRTH glue: client messages, cvars, per-player
state and REBIRTH's util additions (from REBIRTH's player.cpp, game.cpp, util.cpp).
*/
#include "rb_compat.h"
#include "player.h"
#include "shake.h"

int gmsgParticles = 0;
int gmsgGrassParticles = 0;
int gmsgBumpLight = 0;
int gmsgSetSkin = 0;
int gmsgAddRope = 0;
int gmsgMoney = 0;
int gmsgSetSky = 0;
int gmsgHudRadar = 0;
int gmsgRicardo = 0;
int gmsgNVGActivate = 0;
int gmsgCine = 0;
int gmsgAddShine = 0;
int gmsgClcommand = 0;
int gmsgRainData = 0;
int gmsgTbutton = 0;
int gmsgRBPlayMP3 = 0;
int gmsgRBSetBody = 0;
int gmsgRBLogo = 0;
int gmsgSecAmmoVal = 0;
int gmsgSecAmmoIcon = 0;
int gmsgHudSprite = 0;
int gmsgSlowMoBar = 0;

void RB_LinkUserMessages()
{
	if( gmsgParticles )
		return;
	gmsgParticles = REG_USER_MSG( "Particles", -1 );
	gmsgGrassParticles = REG_USER_MSG( "Grass", -1 );
	gmsgBumpLight = REG_USER_MSG( "BumpLight", -1 );
	gmsgSetSkin = REG_USER_MSG( "SetSkin", 1 );
	gmsgAddRope = REG_USER_MSG( "AddRope", -1 );
	gmsgMoney = REG_USER_MSG( "Money", -1 );
	gmsgSetSky = REG_USER_MSG( "SetSky", 7 );
	gmsgHudRadar = REG_USER_MSG( "HudRadar", -1 );
	gmsgRicardo = REG_USER_MSG( "RicardoBars", 1 );
	gmsgNVGActivate = REG_USER_MSG( "NVGActivate", 1 );
	gmsgCine = REG_USER_MSG( "CineBars", 1 );
	gmsgAddShine = REG_USER_MSG( "AddShine", -1 );
	gmsgClcommand = REG_USER_MSG( "Clcommand", -1 );
	gmsgRainData = REG_USER_MSG( "RainData", 16 );
	gmsgTbutton = REG_USER_MSG( "Tbutton", 2 );
	gmsgRBPlayMP3 = REG_USER_MSG( "RBPlayMP3", -1 );
	gmsgRBSetBody = REG_USER_MSG( "RBSetBody", 1 );
	gmsgRBLogo = REG_USER_MSG( "RBLogo", 1 );
	gmsgSecAmmoVal = REG_USER_MSG( "SecAmmoVal", 2 );
	gmsgSecAmmoIcon = REG_USER_MSG( "SecAmmoIcon", -1 );
	gmsgHudSprite = REG_USER_MSG( "HudSprite", -1 );
	gmsgSlowMoBar = REG_USER_MSG( "FlashBar", 2 );
}

// REBIRTH's own cvars (REBIRTH game.cpp), with REBIRTH's variable names (namespace rb).
// r_particles is a client cvar in REBIRTH; the server asks for it, so it keeps a copy.
namespace rb {
cvar_t mp_am_lenguage = { "mp_am_lenguage", "0", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_mapmusic = { "mp_am_mapmusic", "default.mp3", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_brief = { "mp_am_brief", "maps/default.txt", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_brief_name = { "mp_am_brief_name", "Informes", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_warning_sound = { "mp_am_warning_sound", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t oldmodels = { "mp_am_oldmodels", "0", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t value_x = { "value_x", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t value_y = { "value_y", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t value_z = { "value_z", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t devlight = { "dev_light", "0" };
cvar_t detalle = { "detail_game", "0" };
cvar_t mp3player = { "mp3player", "1", FCVAR_SERVER };
cvar_t selection = { "selection", "0", FCVAR_SERVER };
cvar_t totaldialogpoints = { "totaldialogpoints", "0", FCVAR_SERVER };
cvar_t mp_am_noblastgibs = { "mp_am_noblastgibs", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_gore = { "mp_am_gore", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_truquitos = { "mp_am_truquitos", "0", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t mp_am_weaponweight = { "mp_am_weaponweight", "1", FCVAR_SERVER };
cvar_t mp_am_default_weapons = { "mp_am_default_weapons", "1", FCVAR_SERVER };
cvar_t phys_enable = { "phys_enable", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_objects = { "phys_objects", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_velocity = { "phys_velocity", "0.9", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_avelocity = { "phys_avelocity", "0.9", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_gravity = { "phys_gravity", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_friction = { "phys_friction", "0.8", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_flyattack = { "phys_flyattack", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_movecorpses = { "phys_movecorpses", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_movehit = { "phys_movehit", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_normalize_angles = { "phys_normalize_angles", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t phys_simulateragdoll = { "phys_simulateragdoll", "1", FCVAR_SERVER | FCVAR_ARCHIVE };
cvar_t r_particles_sv = { "r_particles", "1", FCVAR_SERVER };
// REBIRTH showed static noise on the HUD while the HEV suit had no armour; off here
// (Half-Life players are often at 0 armour), 1 = REBIRTH's behaviour
cvar_t rb_hevnoise = { "rb_hevnoise", "0", FCVAR_SERVER | FCVAR_ARCHIVE };
}

void RB_RegisterCvars()
{
	static bool done = false;
	if( done )
		return;
	done = true;
	if( !CVAR_GET_POINTER( rb::mp_am_lenguage.name )) CVAR_REGISTER( &rb::mp_am_lenguage );
	if( !CVAR_GET_POINTER( rb::mp_am_mapmusic.name )) CVAR_REGISTER( &rb::mp_am_mapmusic );
	if( !CVAR_GET_POINTER( rb::mp_am_brief.name )) CVAR_REGISTER( &rb::mp_am_brief );
	if( !CVAR_GET_POINTER( rb::mp_am_brief_name.name )) CVAR_REGISTER( &rb::mp_am_brief_name );
	if( !CVAR_GET_POINTER( rb::mp_am_warning_sound.name )) CVAR_REGISTER( &rb::mp_am_warning_sound );
	if( !CVAR_GET_POINTER( rb::oldmodels.name )) CVAR_REGISTER( &rb::oldmodels );
	if( !CVAR_GET_POINTER( rb::value_x.name )) CVAR_REGISTER( &rb::value_x );
	if( !CVAR_GET_POINTER( rb::value_y.name )) CVAR_REGISTER( &rb::value_y );
	if( !CVAR_GET_POINTER( rb::value_z.name )) CVAR_REGISTER( &rb::value_z );
	if( !CVAR_GET_POINTER( rb::devlight.name )) CVAR_REGISTER( &rb::devlight );
	if( !CVAR_GET_POINTER( rb::detalle.name )) CVAR_REGISTER( &rb::detalle );
	if( !CVAR_GET_POINTER( rb::mp3player.name )) CVAR_REGISTER( &rb::mp3player );
	if( !CVAR_GET_POINTER( rb::selection.name )) CVAR_REGISTER( &rb::selection );
	if( !CVAR_GET_POINTER( rb::totaldialogpoints.name )) CVAR_REGISTER( &rb::totaldialogpoints );
	if( !CVAR_GET_POINTER( rb::mp_am_noblastgibs.name )) CVAR_REGISTER( &rb::mp_am_noblastgibs );
	if( !CVAR_GET_POINTER( rb::mp_am_gore.name )) CVAR_REGISTER( &rb::mp_am_gore );
	if( !CVAR_GET_POINTER( rb::mp_am_truquitos.name )) CVAR_REGISTER( &rb::mp_am_truquitos );
	if( !CVAR_GET_POINTER( rb::mp_am_weaponweight.name )) CVAR_REGISTER( &rb::mp_am_weaponweight );
	if( !CVAR_GET_POINTER( rb::mp_am_default_weapons.name )) CVAR_REGISTER( &rb::mp_am_default_weapons );
	if( !CVAR_GET_POINTER( rb::phys_enable.name )) CVAR_REGISTER( &rb::phys_enable );
	if( !CVAR_GET_POINTER( rb::phys_objects.name )) CVAR_REGISTER( &rb::phys_objects );
	if( !CVAR_GET_POINTER( rb::phys_velocity.name )) CVAR_REGISTER( &rb::phys_velocity );
	if( !CVAR_GET_POINTER( rb::phys_avelocity.name )) CVAR_REGISTER( &rb::phys_avelocity );
	if( !CVAR_GET_POINTER( rb::phys_gravity.name )) CVAR_REGISTER( &rb::phys_gravity );
	if( !CVAR_GET_POINTER( rb::phys_friction.name )) CVAR_REGISTER( &rb::phys_friction );
	if( !CVAR_GET_POINTER( rb::phys_flyattack.name )) CVAR_REGISTER( &rb::phys_flyattack );
	if( !CVAR_GET_POINTER( rb::phys_movecorpses.name )) CVAR_REGISTER( &rb::phys_movecorpses );
	if( !CVAR_GET_POINTER( rb::phys_movehit.name )) CVAR_REGISTER( &rb::phys_movehit );
	if( !CVAR_GET_POINTER( rb::phys_normalize_angles.name )) CVAR_REGISTER( &rb::phys_normalize_angles );
	if( !CVAR_GET_POINTER( rb::phys_simulateragdoll.name )) CVAR_REGISTER( &rb::phys_simulateragdoll );
	if( !CVAR_GET_POINTER( rb::r_particles_sv.name )) CVAR_REGISTER( &rb::r_particles_sv );
	if( !CVAR_GET_POINTER( rb::rb_hevnoise.name )) CVAR_REGISTER( &rb::rb_hevnoise );
}

static unsigned int s_particleID = 0;
unsigned int RB_NextParticleID()
{
	return ++s_particleID;
}

static RBPlayerData s_playerData[MAX_CLIENTS + 1];
RBPlayerData &RB_PlayerData( CBaseEntity *pPlayer )
{
	int i = pPlayer ? pPlayer->entindex() : 0;
	if( i < 0 || i > MAX_CLIENTS )
		i = 0;
	return s_playerData[i];
}

BOOL UTIL_IsFacing( entvars_t *pevTest, const Vector &reference )
{
	Vector vecDir = ( reference - pevTest->origin );
	vecDir.z = 0;
	vecDir = vecDir.Normalize();
	Vector forward, angle;
	angle = pevTest->v_angle;
	angle.x = 0;
	UTIL_MakeVectorsPrivate( angle, forward, NULL, NULL );
	return DotProduct( forward, vecDir ) > 0.96f; // +/- 15 degrees or so
}

static unsigned short RB_FixedUnsigned16( float value, float scale )
{
	int output = (int)( value * scale );
	if( output < 0 ) output = 0;
	if( output > 0xFFFF ) output = 0xFFFF;
	return (unsigned short)output;
}

void UTIL_ScreenShakeOne( CBaseEntity *pPlayer, float amplitude, float frequency, float duration )
{
	extern int gmsgShake;
	if( !pPlayer || !pPlayer->IsNetClient() || !amplitude )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgShake, NULL, pPlayer->edict() );
		WRITE_SHORT( RB_FixedUnsigned16( amplitude, 1 << 12 ));
		WRITE_SHORT( RB_FixedUnsigned16( duration, 1 << 12 ));
		WRITE_SHORT( RB_FixedUnsigned16( frequency, 1 << 8 ));
	MESSAGE_END();
}

void UTIL_WhiteSparks( const Vector &origin, const Vector &direction, int color, int count, int speed, int velocityRange )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, origin );
		WRITE_BYTE( TE_STREAK_SPLASH );
		WRITE_COORD( origin.x );
		WRITE_COORD( origin.y );
		WRITE_COORD( origin.z );
		WRITE_COORD( direction.x );
		WRITE_COORD( direction.y );
		WRITE_COORD( direction.z );
		WRITE_BYTE( color );
		WRITE_SHORT( count );
		WRITE_SHORT( speed );
		WRITE_SHORT( velocityRange );
	MESSAGE_END();
}

float RB_BulletDamage( int type )
{
	switch( type )
	{
	case BULLET_PLAYER_9MM: return rbSkill.plrDmg9MM;
	case BULLET_PLAYER_MP5: return rbSkill.plrDmgMP5;
	case BULLET_PLAYER_357: return rbSkill.plrDmg357;
	case BULLET_PLAYER_BUCKSHOT: return rbSkill.plrDmgBuckshot;
	case BULLET_PLAYER_M16: return rbSkill.plrDmgM16;
	case BULLET_PLAYER_AK74: return rbSkill.plrDmgAK74;
	case BULLET_PLAYER_DEAGLE: return rbSkill.plrDmgDeagle;
	case BULLET_PLAYER_SNIPER: return rbSkill.plrDmgSniper;
	case BULLET_PLAYER_SCOUT: return rbSkill.plrDmgScout;
	case BULLET_PLAYER_FAMAS: return rbSkill.plrDmgFamas;
	case BULLET_PLAYER_M249: return rbSkill.plrDmgM249;
	case BULLET_PLAYER_UZI: return rbSkill.plrDmgUZI;
	case BULLET_PLAYER_BER92F: return rbSkill.plrDmgBer92F;
	case BULLET_PLAYER_GLOCK18: return rbSkill.plrDmgGlock18;
	case BULLET_PLAYER_USAS: return rbSkill.plrDmgUsas;
	case BULLET_PLAYER_P90: return rbSkill.plrDmgP90;
	case BULLET_PLAYER_M82: return rbSkill.plrDmgM82;
	case BULLET_PLAYER_IRGUN: return rbSkill.plrDmgIRGUN;
	case BULLET_MONSTER_9MM: return rbSkill.monDmg9MM;
	case BULLET_MONSTER_MP5: return rbSkill.monDmgMP5;
	case BULLET_MONSTER_12MM: return rbSkill.monDmg12MM;
	}
	return 0;
}

#include "combat.h"
void RB_DecalGunshot( TraceResult *pTrace, int iBulletType )
{
	if( !pTrace || pTrace->flFraction == 1.0f )
		return;
	const Vector dir = gpGlobals->v_forward;
	const char tex = TEXTURETYPE_Trace( *pTrace, pTrace->vecEndPos - dir * 8, pTrace->vecEndPos + dir * 8 );
	DecalGunshot( *pTrace, dir, tex );
}

float RB_TexturePlaySound( TraceResult *ptr, Vector vecSrc, Vector vecEnd, int iBulletType )
{
	return ptr ? TEXTURETYPE_PlaySound( *ptr, vecSrc, vecEnd ) : 0.0f;
}

#include "rb_weapon.h"
namespace rb {
const char *RB_AmmoName( const char *a )
{
	if( !a || !*a || !strcmp( a, "Nothing" ))
		return NULL;
	static const struct { const char *rb, *ours; } map[] = {
		{ "ammo_sniper", "762" }, { "ammo_AK47", "762" }, { "ammo_m82", "762" },
		{ "ammo_deagle", "357" }, { "P90", "57mm" }, { "Pulse", "cells" },
		{ "IRgrenades", "ARgrenades" }, { "c4", "charges" },
	};
	for( size_t i = 0; i < sizeof( map ) / sizeof( map[0] ); i++ )
		if( !strcmp( a, map[i].rb ))
			return map[i].ours;
	return a; // 9mm, buckshot, 556, ARgrenades, Hand Grenade: same names here
}
bool RB_FileExists( const char *path )
{
	if( !path || !*path )
		return false;
	int len = 0;
	byte *f = LOAD_FILE_FOR_ME( (char *)path, &len );
	if( !f )
		return false;
	FREE_FILE( f );
	return true;
}
}
