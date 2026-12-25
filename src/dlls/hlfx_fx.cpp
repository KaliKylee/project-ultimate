/*
hlfx_fx.cpp - explosion additions in the spirit of Half-Life FX (Project: Ultimate).

Half-Life FX (Chain Studios) ships no source and its files may not be reused, so this is
our own code with this mod's sprites, after HLFX's documentation and videos. On top of the
MMod layered explosion (mmod_fx.cpp) an explosion now also:
  * throws glowing embers that fall and bounce (sprites/hotglow.spr);
  * sends up a column of smoke (sprites/explosion_smoketails.spr);
  * shakes the screen around it;
  * leaves fire burning on the ground for a while (hlfx_fire: flames, light, crackle,
    burns what stands in it).
Map explosions (env_explosion) get the MMod layer and these too. env_gasexplosion is
HLFX's map entity (explode.cpp: an env_explosion whose last two flags are "no shake", "no particles").

Cvars: fx_explosion_embers, fx_explosion_smoke, fx_explosion_shake, fx_explosion_fire
(0 turns each off), fx_explosion_fire_damage (burn damage per half second, 0 = none).
*/
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "mmod_fx.h"
#include "explode.h"
#include "hlfx_fx.h"

cvar_t fx_explosion_embers = { "fx_explosion_embers", "1", FCVAR_SERVER };
cvar_t fx_explosion_smoke = { "fx_explosion_smoke", "1", FCVAR_SERVER };
cvar_t fx_explosion_shake = { "fx_explosion_shake", "1", FCVAR_SERVER };
cvar_t fx_explosion_fire = { "fx_explosion_fire", "1", FCVAR_SERVER };
cvar_t fx_explosion_fire_damage = { "fx_explosion_fire_damage", "2", FCVAR_SERVER };

static int g_iEmber, g_iFlame, g_iSmokeColumn, g_iFireSmoke, g_iFireball[5], g_iDarkSmoke;

// developer: an env_explosion 160 units in front of you, no damage (fx_test_explosion [magnitude])
static void HLFX_TestExplosionCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl ) return;
	UTIL_MakeVectors( Vector( 0, pl->pev->v_angle.y, 0 ));
	TraceResult tr;
	const Vector eye = pl->pev->origin + pl->pev->view_ofs;
	UTIL_TraceLine( eye, eye + gpGlobals->v_forward * 160, ignore_monsters, pl->edict(), &tr );
	Vector spot = tr.vecEndPos - gpGlobals->v_forward * 16;
	UTIL_TraceLine( spot, spot - Vector( 0, 0, 256 ), ignore_monsters, pl->edict(), &tr );
	spot = tr.vecEndPos + Vector( 0, 0, 16 );
	ExplosionCreate( spot, g_vecZero, NULL, CMD_ARGC() > 1 ? atoi( CMD_ARGV( 1 )) : 120, false );
	ALERT( at_console, "fx_test_explosion at %.0f %.0f %.0f\n", spot.x, spot.y, spot.z );
}

void HLFX_RegisterCvars()
{
	g_engfuncs.pfnAddServerCommand( "fx_test_explosion", HLFX_TestExplosionCmd );
	CVAR_REGISTER( &fx_explosion_embers );
	CVAR_REGISTER( &fx_explosion_smoke );
	CVAR_REGISTER( &fx_explosion_shake );
	CVAR_REGISTER( &fx_explosion_fire );
	CVAR_REGISTER( &fx_explosion_fire_damage );
}

void HLFX_Precache()
{
	// muzzle flashes (drawn by the client: primext gl_studio_draw.cpp AddViewModelFlash, cl_dll entity.cpp)
	PRECACHE_MODEL( "sprites/muzzleflash1.spr" );
	PRECACHE_MODEL( "sprites/muzzleflash2.spr" );
	PRECACHE_MODEL( "sprites/muzzleflash3.spr" );
	g_iEmber = PRECACHE_MODEL( "sprites/hotglow.spr" );
	g_iFlame = PRECACHE_MODEL( "sprites/explosion_afterfire_classic1.spr" );
	g_iSmokeColumn = PRECACHE_MODEL( "sprites/explosion_smoketails.spr" );
	g_iFireSmoke = PRECACHE_MODEL( "sprites/explosion_smoke.spr" );
	g_iFireball[0] = PRECACHE_MODEL( "sprites/explosion_fireball_2.spr" );
	g_iFireball[1] = PRECACHE_MODEL( "sprites/explosion_fireball_3.spr" );
	g_iFireball[2] = PRECACHE_MODEL( "sprites/explosion_fireball_4.spr" );
	g_iFireball[3] = PRECACHE_MODEL( "sprites/explosion_fireball_5.spr" );
	g_iFireball[4] = PRECACHE_MODEL( "sprites/explosion_fireball_6.spr" );
	g_iDarkSmoke = PRECACHE_MODEL( "sprites/steam1.spr" );
	PRECACHE_SOUND( "ambience/burning1.wav" );
	PRECACHE_SOUND( "ambience/burning2.wav" );
	PRECACHE_SOUND( "ambience/burning3.wav" );
}

//=========================================================================
// hlfx_fire: what keeps burning after an explosion
//=========================================================================
class CHLFXFire : public CPointEntity
{
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		pev->effects = EF_NODRAW;
		if( m_flSize <= 0 )
			m_flSize = 40;
		// always on the ground
		TraceResult tr;
		UTIL_TraceLine( pev->origin + Vector( 0, 0, 16 ), pev->origin - Vector( 0, 0, 512 ), ignore_monsters, edict(), &tr );
		if( tr.flFraction < 1.0f && !tr.fStartSolid )
			UTIL_SetOrigin( pev, tr.vecEndPos + Vector( 0, 0, 1 ));
		m_flDie = gpGlobals->time + m_flLife;
		static const char *sounds[] = { "ambience/burning1.wav", "ambience/burning2.wav", "ambience/burning3.wav" };
		m_iSound = RANDOM_LONG( 0, 2 );
		if( !m_bQuiet )
			EMIT_SOUND_DYN( edict(), CHAN_STATIC, sounds[m_iSound], 0.6f, ATTN_STATIC, 0, RANDOM_LONG( 95, 110 ));
		SetThink( &CHLFXFire::BurnThink );
		pev->nextthink = gpGlobals->time + 0.05f;
	}

	void EXPORT BurnThink()
	{
		const float left = m_flDie - gpGlobals->time;
		if( left <= 0 || UTIL_PointContents( pev->origin ) == CONTENTS_WATER )
		{
			static const char *sounds[] = { "ambience/burning1.wav", "ambience/burning2.wav", "ambience/burning3.wav" };
			if( !m_bQuiet )
				STOP_SOUND( edict(), CHAN_STATIC, sounds[m_iSound] );
			UTIL_Remove( this );
			return;
		}
		// dies down over its last third
		const float k = Q_min( 1.0f, left / ( m_flLife / 3.0f ));
		const float r = m_flSize * ( 0.4f + 0.6f * k );

		// flames: a few tongues of fire around the spot, each plays once. The flame sprite's
		// fire fills the top half of its frame: drawn at the floor, it stands on it. Each
		// one finds the floor under it (steps, slopes); none in the air or in a wall.
		const int n = k > 0.5f ? 3 : 2;
		for( int i = 0; i < n; i++ )
		{
			Vector p = pev->origin + Vector( RANDOM_FLOAT( -r, r ) * 0.6f, RANDOM_FLOAT( -r, r ) * 0.6f, 0 );
			TraceResult trf;
			UTIL_TraceLine( p + Vector( 0, 0, 24 ), p - Vector( 0, 0, 40 ), ignore_monsters, edict(), &trf );
			if( trf.flFraction >= 1.0f || trf.fStartSolid || trf.vecPlaneNormal.z < 0.6f )
				continue;
			p = trf.vecEndPos + Vector( 0, 0, 1 );
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, p );
				WRITE_BYTE( TE_SPRITE );
				WRITE_VECTOR( p );
				WRITE_SHORT( g_iFlame );
				WRITE_BYTE( (int)( 3 + 3 * k ));	// scale * 10
				WRITE_BYTE( (int)( 120 + 80 * k ));	// brightness
			MESSAGE_END();
		}
		// light: a warm flicker
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_DLIGHT );
			WRITE_VECTOR( pev->origin + Vector( 0, 0, 16 ));
			WRITE_BYTE( (int)( r * 0.35f * RANDOM_FLOAT( 0.8f, 1.1f )));	// radius * 10
			WRITE_BYTE( 255 ); WRITE_BYTE( (int)( 120 * RANDOM_FLOAT( 0.8f, 1.1f ))); WRITE_BYTE( 40 );
			WRITE_BYTE( 4 );	// life * 10
			WRITE_BYTE( 0 );
		MESSAGE_END();
		// smoke now and then
		if( gpGlobals->time > m_flNextSmoke )
		{
			m_flNextSmoke = gpGlobals->time + RANDOM_FLOAT( 0.8f, 1.5f );
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
				WRITE_BYTE( TE_SMOKE );
				WRITE_VECTOR( pev->origin + Vector( RANDOM_FLOAT( -8, 8 ), RANDOM_FLOAT( -8, 8 ), 32 ));
				WRITE_SHORT( g_iFireSmoke );
				WRITE_BYTE( (int)( 12 + 12 * k ));
				WRITE_BYTE( 12 );
			MESSAGE_END();
		}
		// it burns what stands in it
		if( fx_explosion_fire_damage.value > 0 && gpGlobals->time > m_flNextBurn )
		{
			m_flNextBurn = gpGlobals->time + 0.5f;
			CBaseEntity *pList[32];
			const Vector ext( r * 0.6f, r * 0.6f, 40 );
			const int count = UTIL_EntitiesInBox( pList, 32, pev->origin - ext, pev->origin + ext, FL_CLIENT | FL_MONSTER );
			for( int i = 0; i < count; i++ )
				if( pList[i]->pev->takedamage != DAMAGE_NO )
					pList[i]->TakeDamage( pev, pev->owner ? VARS( pev->owner ) : pev, DamageInfo( fx_explosion_fire_damage.value, DMG_BURN ));
		}
		pev->nextthink = gpGlobals->time + 0.25f;
	}

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];
	float m_flDie, m_flLife, m_flSize, m_flNextSmoke, m_flNextBurn;
	int m_iSound;
	bool m_bQuiet = false;	// small fires from debris: no crackle loop each
};
LINK_ENTITY_TO_CLASS( hlfx_fire, CHLFXFire )

TYPEDESCRIPTION CHLFXFire::m_SaveData[] =
{
	DEFINE_FIELD( CHLFXFire, m_flDie, FIELD_TIME ),
	DEFINE_FIELD( CHLFXFire, m_flLife, FIELD_FLOAT ),
	DEFINE_FIELD( CHLFXFire, m_flSize, FIELD_FLOAT ),
	DEFINE_FIELD( CHLFXFire, m_iSound, FIELD_INTEGER ),
	DEFINE_FIELD( CHLFXFire, m_bQuiet, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CHLFXFire, CPointEntity )

//=========================================================================
// hlfx_debris: a burning bit thrown out by an explosion. It flies with a flame and a
// smoke trail and, where it lands, keeps burning on the ground for a few seconds.
//=========================================================================
class CHLFXDebris : public CBaseEntity
{
public:
	void Spawn() override
	{
		pev->movetype = MOVETYPE_BOUNCE;
		pev->solid = SOLID_NOT;	// it hits the world (MOVETYPE_BOUNCE), nothing else
		pev->effects = EF_NODRAW;
		pev->gravity = 0.9f;
		pev->friction = 0.5f;
		SET_MODEL( edict(), "sprites/hotglow.spr" );
		UTIL_SetSize( pev, Vector( -1, -1, -1 ), Vector( 1, 1, 1 ));
		m_flDie = gpGlobals->time + RANDOM_FLOAT( 1.6f, 2.6f );
		SetThink( &CHLFXDebris::FlyThink );
		pev->nextthink = gpGlobals->time + 0.05f;
	}
	void EXPORT FlyThink()
	{
		pev->nextthink = gpGlobals->time + 0.07f;
		if( UTIL_PointContents( pev->origin ) == CONTENTS_WATER || UTIL_PointContents( pev->origin ) == CONTENTS_SOLID )
		{
			UTIL_Remove( this );
			return;
		}
		const bool landed = FBitSet( pev->flags, FL_ONGROUND ) && pev->velocity.Length() < 40.0f;
		if( landed || gpGlobals->time > m_flDie )
		{
			if( landed && fx_explosion_fire.value > 0 )
			{
				CHLFXFire *pFire = GetClassPtr( (CHLFXFire *)NULL );
				pFire->pev->classname = MAKE_STRING( "hlfx_fire" );
				UTIL_SetOrigin( pFire->pev, pev->origin );
				pFire->pev->owner = pev->owner;
				pFire->m_flLife = RANDOM_FLOAT( 2.5f, 5.0f );
				pFire->m_flSize = RANDOM_FLOAT( 14.0f, 22.0f );
				pFire->m_bQuiet = true;
				pFire->Spawn();
			}
			UTIL_Remove( this );
			return;
		}
		// the flame on it and its smoke trail
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SPRITE );
			WRITE_VECTOR( pev->origin );
			WRITE_SHORT( g_iEmber );
			WRITE_BYTE( RANDOM_LONG( 2, 3 ));
			WRITE_BYTE( 200 );
		MESSAGE_END();
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
			WRITE_BYTE( TE_SMOKE );
			WRITE_VECTOR( pev->origin );
			WRITE_SHORT( g_iDarkSmoke );
			WRITE_BYTE( RANDOM_LONG( 3, 5 ));
			WRITE_BYTE( 25 );
		MESSAGE_END();
	}
	float m_flDie;
};
LINK_ENTITY_TO_CLASS( hlfx_debris, CHLFXDebris )

//=========================================================================
// hlfx_boom: the part of an explosion that takes time - more fireballs bursting out
// around the first one, then thick smoke rolling up for a couple of seconds
//=========================================================================
class CHLFXBoom : public CPointEntity
{
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		pev->effects = EF_NODRAW;
		m_flStart = gpGlobals->time;
		SetThink( &CHLFXBoom::BoomThink );
		pev->nextthink = gpGlobals->time + 0.06f;
	}
	void EXPORT BoomThink()
	{
		const float t = gpGlobals->time - m_flStart;
		const float mag = m_flMag;
		pev->nextthink = gpGlobals->time + 0.08f;
		// fireballs: the first 0.35 s, out from the centre
		if( t < 0.35f && m_iFireballs > 0 )
		{
			m_iFireballs--;
			const float rr = mag * 0.45f;
			Vector p = pev->origin + Vector( RANDOM_FLOAT( -rr, rr ), RANDOM_FLOAT( -rr, rr ), RANDOM_FLOAT( 0, rr ));
			TraceResult tr;
			UTIL_TraceLine( pev->origin, p, ignore_monsters, edict(), &tr );
			p = tr.vecEndPos - ( p - pev->origin ).Normalize() * 8.0f;
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, p );
				WRITE_BYTE( TE_EXPLOSION );
				WRITE_VECTOR( p );
				WRITE_SHORT( g_iFireball[RANDOM_LONG( 0, 4 )] );
				WRITE_BYTE( (int)Q_max( 3.0f, Q_min( 18.0f, mag * RANDOM_FLOAT( 0.04f, 0.07f ))));	// scale * 10 (256 px frames: ~mag across)
				WRITE_BYTE( RANDOM_LONG( 22, 32 ));	// framerate
				WRITE_BYTE( TE_EXPLFLAG_NOSOUND | TE_EXPLFLAG_NODLIGHTS | TE_EXPLFLAG_NOPARTICLES );
			MESSAGE_END();
		}
		// thick smoke rolling up
		if( t > 0.3f && t < 2.4f && m_bSmoke )
		{
			const Vector p = pev->origin + Vector( RANDOM_FLOAT( -mag, mag ) * 0.3f, RANDOM_FLOAT( -mag, mag ) * 0.3f, t * mag * 0.5f );
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, p );
				WRITE_BYTE( TE_SMOKE );
				WRITE_VECTOR( p );
				WRITE_SHORT( g_iDarkSmoke );
				WRITE_BYTE( (int)Q_min( 120.0f, 15 + mag * 0.25f ));	// scale * 10
				WRITE_BYTE( RANDOM_LONG( 8, 14 ));	// framerate
			MESSAGE_END();
		}
		if( t > 2.4f )
			UTIL_Remove( this );
	}
	float m_flStart, m_flMag;
	int m_iFireballs;
	bool m_bSmoke;
};
LINK_ENTITY_TO_CLASS( hlfx_boom, CHLFXBoom )

static bool MModIsLiquidAt( const Vector &p )
{
	const int c = UTIL_PointContents( p );
	return c == CONTENTS_WATER || c == CONTENTS_SLIME || c == CONTENTS_LAVA;
}

//=========================================================================
void HLFX_Explosion( const Vector &vecOrigin, const Vector &vecNormal, float flMagnitude, int flags, edict_t *pOwner )
{
	if( MModIsLiquidAt( vecOrigin ))
		return;	// underwater: the water burst (mmod_fx.cpp) is enough
	const float mag = Q_max( 20.0f, flMagnitude );

	// embers
	if( fx_explosion_embers.value > 0 && !( flags & HLFX_NOPARTICLES ))
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
			WRITE_BYTE( TE_SPRITETRAIL );
			WRITE_VECTOR( vecOrigin + vecNormal * 8 );
			WRITE_VECTOR( vecOrigin + vecNormal * 40 );
			WRITE_SHORT( g_iEmber );
			WRITE_BYTE( (int)Q_min( 40.0f, 6 + mag / 12 ));	// count
			WRITE_BYTE( RANDOM_LONG( 10, 25 ));		// life * 10
			WRITE_BYTE( 1 );		// scale * 10
			WRITE_BYTE( (int)Q_min( 255.0f, 20 + mag / 4 ));	// speed along the line * 10
			WRITE_BYTE( (int)Q_min( 255.0f, 20 + mag / 3 ));	// random speed * 10
		MESSAGE_END();
	}

	// Half-Life FX style: more fireballs bursting out, a shower of sparks,
	// burning debris thrown about, thick smoke rolling up
	if( !( flags & HLFX_NOPARTICLES ))
	{
		CHLFXBoom *pBoom = GetClassPtr( (CHLFXBoom *)NULL );
		pBoom->pev->classname = MAKE_STRING( "hlfx_boom" );
		UTIL_SetOrigin( pBoom->pev, vecOrigin + vecNormal * 8 );
		pBoom->m_flMag = mag;
		pBoom->m_iFireballs = (int)Q_min( 6.0f, 2 + mag / 50 );
		pBoom->m_bSmoke = fx_explosion_smoke.value > 0 && !( flags & HLFX_NOSMOKE );
		pBoom->Spawn();

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
			WRITE_BYTE( TE_STREAK_SPLASH );
			WRITE_VECTOR( vecOrigin + vecNormal * 4 );
			WRITE_VECTOR( vecNormal * 0.6f + Vector( 0, 0, 0.4f ));
			WRITE_BYTE( 5 );	// colour: yellow-orange
			WRITE_SHORT( (int)Q_min( 120.0f, 20 + mag / 3 ));	// count
			WRITE_SHORT( (int)Q_min( 900.0f, 150 + mag * 2 ));	// speed
			WRITE_SHORT( (int)Q_min( 600.0f, 200 + mag * 2 ));	// random velocity
		MESSAGE_END();


		if( fx_explosion_fire.value > 0 && !( flags & HLFX_NOFIRE ) && mag >= 40 )
		{
			const int n = (int)Q_min( 8.0f, 2 + mag / 40 );
			for( int i = 0; i < n; i++ )
			{
				CHLFXDebris *pDeb = GetClassPtr( (CHLFXDebris *)NULL );
				pDeb->pev->classname = MAKE_STRING( "hlfx_debris" );
				UTIL_SetOrigin( pDeb->pev, vecOrigin + vecNormal * 12 );
				pDeb->pev->owner = pOwner;
				pDeb->Spawn();
				const float sp = Q_min( 600.0f, 200 + mag * 1.5f ) * RANDOM_FLOAT( 0.5f, 1.0f );
				pDeb->pev->velocity = ( vecNormal * 0.5f + Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( 0.4f, 1.2f ))).Normalize() * sp;
			}
		}
	}

	// smoke column
	if( fx_explosion_smoke.value > 0 && !( flags & HLFX_NOSMOKE ))
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
			WRITE_BYTE( TE_SPRITE );
			WRITE_VECTOR( vecOrigin + Vector( 0, 0, mag * 0.6f ));
			WRITE_SHORT( g_iSmokeColumn );
			WRITE_BYTE( (int)Q_min( 25.0f, 4 + mag / 25 ));
			WRITE_BYTE( 110 );
		MESSAGE_END();
	}

	// shake
	if( fx_explosion_shake.value > 0 && !( flags & HLFX_NOSHAKE ))
		UTIL_ScreenShake( vecOrigin, Q_min( 16.0f, 2 + mag / 15 ), 120.0f, 0.6f + mag / 400.0f, mag * 4.0f );

	// fire left burning on the floor
	if( fx_explosion_fire.value > 0 && !( flags & HLFX_NOFIRE ) && mag >= 60 )
	{
		TraceResult tr;
		// explosions sit up to (magnitude - 24) * 0.6 above the floor (env_explosion / grenades lift out of it)
		UTIL_TraceLine( vecOrigin + Vector( 0, 0, 8 ), vecOrigin - Vector( 0, 0, 48 + mag * 0.7f ), ignore_monsters, NULL, &tr );
		if( tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f && !tr.fAllSolid && UTIL_PointContents( tr.vecEndPos + Vector( 0, 0, 4 )) == CONTENTS_EMPTY )
		{
			CHLFXFire *pFire = GetClassPtr( (CHLFXFire *)NULL );
			pFire->pev->classname = MAKE_STRING( "hlfx_fire" );
			UTIL_SetOrigin( pFire->pev, tr.vecEndPos + Vector( 0, 0, 2 ));
			pFire->pev->owner = pOwner;
			pFire->m_flLife = RANDOM_FLOAT( 5.0f, 8.0f ) * Q_min( 1.6f, mag / 100.0f );
			pFire->m_flSize = Q_min( 96.0f, 24 + mag / 4 );
			pFire->Spawn();
		}
	}
}

