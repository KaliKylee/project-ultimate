/*
mmod_fx.cpp - explosion effects in the style of Half-Life: MMod.

MMod ships compiled code only, so the layered explosion is re-created here
with MMod's sprites: a big animated fireball, a second smaller fireball,
sparks, rising smoke and Trinity debris particles. Underwater explosions
throw a water column at the surface instead.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "trinity.h"
#include "mmod_fx.h"

static int g_iMModFireballs[6];
static int g_iMModSparks[2];
static int g_iMModSmoke = 0;
static int g_iMModWaterExplosion = 0;
int gmsgWaterSplash = 0;

void MMod_Precache()
{
	g_iMModFireballs[0] = PRECACHE_MODEL( "sprites/explosion_fireball.spr" );
	g_iMModFireballs[1] = PRECACHE_MODEL( "sprites/explosion_fireball_2.spr" );
	g_iMModFireballs[2] = PRECACHE_MODEL( "sprites/explosion_fireball_3.spr" );
	g_iMModFireballs[3] = PRECACHE_MODEL( "sprites/explosion_fireball_4.spr" );
	g_iMModFireballs[4] = PRECACHE_MODEL( "sprites/explosion_fireball_5.spr" );
	g_iMModFireballs[5] = PRECACHE_MODEL( "sprites/explosion_fireball_6.spr" );
	g_iMModSparks[0] = PRECACHE_MODEL( "sprites/explosion_sparkies.spr" );
	g_iMModSparks[1] = PRECACHE_MODEL( "sprites/explosion_sparkies_2.spr" );
	g_iMModSmoke = PRECACHE_MODEL( "sprites/explosion_smoke.spr" );
	g_iMModWaterExplosion = PRECACHE_MODEL( "sprites/WXplo1.spr" );
	// client-side water splashes (cl_dll/ultimate_fx.cpp)
	PRECACHE_MODEL( "sprites/water_splash_upright.spr" );
	PRECACHE_MODEL( "sprites/water_splash_ring.spr" );
	for( int i = 1; i <= 6; i++ )
	{
		char sz[64];
		snprintf( sz, sizeof( sz ), "weapons/impactfx/impact_water%d.wav", i );
		PRECACHE_SOUND( sz );
	}
	PRECACHE_SOUND( "weapons/explode_water1.wav" );
	PRECACHE_SOUND( "weapons/explode_water2.wav" );
}

void MMod_LinkUserMessages()
{
	if( !gmsgWaterSplash )
		gmsgWaterSplash = REG_USER_MSG( "WaterSplash", 7 );
}

int MMod_MainFireball()
{
	return g_iMModFireballs[RANDOM_LONG( 1, 5 )];
}

int MMod_SmokeSprite()
{
	return g_iMModSmoke;
}

void MMod_WaterSplash( const Vector &vecPos, float flScale )
{
	if( !gmsgWaterSplash )
		return;

	MESSAGE_BEGIN( MSG_PVS, gmsgWaterSplash, vecPos );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_BYTE( (int)( Q_min( flScale, 25.0f ) * 10.0f ) );
	MESSAGE_END();
}

// Find the water surface above a submerged point
static bool FindWaterSurface( const Vector &vecStart, Vector &vecSurface )
{
	Vector a = vecStart;
	Vector b = vecStart + Vector( 0, 0, 512 );
	if( UTIL_PointContents( b ) == CONTENTS_WATER )
		return false;

	for( int i = 0; i < 12; i++ )
	{
		Vector mid = ( a + b ) * 0.5f;
		if( UTIL_PointContents( mid ) == CONTENTS_WATER )
			a = mid;
		else
			b = mid;
	}
	vecSurface = b;
	return true;
}

void MMod_Explosion( const Vector &vecOrigin, const Vector &vecNormal, float flDamage, bool bInWater )
{
	const int iScale = (int)Q_max( 10.0f, Q_min( 60.0f, ( flDamage - 50.0f ) * 0.6f ) ); // scale * 10

	if( bInWater )
	{
		Vector vecSurface;
		if( FindWaterSurface( vecOrigin, vecSurface ) )
			MMod_WaterSplash( vecSurface, iScale * 0.15f );
		return;
	}

	// secondary fireball (no sound / light: the main TE_EXPLOSION provides those)
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_VECTOR( vecOrigin + vecNormal * 12 + Vector( RANDOM_FLOAT( -8, 8 ), RANDOM_FLOAT( -8, 8 ), RANDOM_FLOAT( 0, 12 ) ) );
		WRITE_SHORT( g_iMModFireballs[0] );
		WRITE_BYTE( iScale * 2 / 3 );
		WRITE_BYTE( 40 );
		WRITE_BYTE( TE_EXPLFLAG_NOSOUND | TE_EXPLFLAG_NODLIGHTS | TE_EXPLFLAG_NOPARTICLES );
	MESSAGE_END();

	// sparks
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
		WRITE_BYTE( TE_SPRITE );
		WRITE_VECTOR( vecOrigin + vecNormal * 8 );
		WRITE_SHORT( g_iMModSparks[RANDOM_LONG( 0, 1 )] );
		WRITE_BYTE( iScale / 2 );
		WRITE_BYTE( 200 );
	MESSAGE_END();

	// Trinity debris / dust clouds
	UTIL_Particle( "explosion_cluster.txt", vecOrigin, vecNormal, 1 );
}


static bool MModIsLiquid( int c ) { return c == CONTENTS_WATER || c == CONTENTS_SLIME || c == CONTENTS_LAVA; }

// splash where a trace (bullet) enters water
void MMod_SplashAlongTrace( const Vector &vecStart, const Vector &vecEnd, float flScale )
{
	if( MModIsLiquid( UTIL_PointContents( vecStart ) ) || !MModIsLiquid( UTIL_PointContents( vecEnd ) ) )
		return;
	Vector a = vecStart, b = vecEnd;
	for( int i = 0; i < 14; i++ )
	{
		Vector mid = ( a + b ) * 0.5f;
		if( MModIsLiquid( UTIL_PointContents( mid ) ) ) b = mid; else a = mid;
	}
	MMod_WaterSplash( b, flScale );
}

// Anything that falls into water makes a splash: monsters, corpses, gibs,
// grenades, dropped items... (the player is handled in player.cpp)
void MMod_WaterEntryFrame()
{
	static unsigned char s_prevLevel[2048];
	static float s_prevZVel[2048];
	if( gpGlobals->time < 1.0f )
		return;
	const int maxEnts = Q_min( gpGlobals->maxEntities, 2048 );
	for( int i = gpGlobals->maxClients + 1; i < maxEnts; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if( !pEdict || pEdict->free || !pEdict->pvPrivateData )
		{
			s_prevLevel[i] = 0;
			continue;
		}
		entvars_t *pev = &pEdict->v;
		const int mt = pev->movetype;
		if( mt != MOVETYPE_TOSS && mt != MOVETYPE_BOUNCE && mt != MOVETYPE_STEP && mt != MOVETYPE_FLY && mt != MOVETYPE_BOUNCEMISSILE )
		{
			s_prevLevel[i] = (unsigned char)pev->waterlevel;
			s_prevZVel[i] = pev->velocity.z;
			continue;
		}
		const int level = pev->waterlevel;
		static float s_nextSplash[2048];
		if( s_prevLevel[i] == 0 && level > 0 && !( pev->effects & EF_NODRAW ) && gpGlobals->time >= s_nextSplash[i] )
		{
			const float zvel = Q_min( s_prevZVel[i], pev->velocity.z );
			// only real falls: no splashes for things bobbing on the surface,
			// swimming monsters or monsters wading along the edge
			if( zvel < -150.0f )
			{
				s_nextSplash[i] = gpGlobals->time + 2.0f;
				const Vector org = pev->origin;
				const float top = UTIL_WaterLevel( org, org.z - 128.0f, org.z + 128.0f );
				const float size = Q_max( pev->size.x, pev->size.z );
				float scale = size >= 48.0f ? 1.8f : ( size >= 16.0f ? 1.2f : 0.7f );
				if( zvel < -400.0f ) scale += 0.5f;
				MMod_WaterSplash( Vector( org.x, org.y, top ), scale );
			}
		}
		s_prevLevel[i] = (unsigned char)level;
		s_prevZVel[i] = pev->velocity.z;
	}
}
