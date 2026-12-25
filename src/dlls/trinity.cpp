/*
trinity.cpp - server side of the Trinity Rendering Engine, merged into the
Featureful SDK for "Half-Life: Ultimate".

Trinity Rendering Engine - Copyright Andrew Lucas 2009-2012
Spirinity Rendering Engine - Copyright FranticDreamer 2020-2021
(halflife-planckepoch). Ported and adapted for Featureful.

Message names that already existed in Featureful were renamed:
  SetFog   -> TrFog       (Featureful has its own env_fog)
  Particle -> TrParticle  (Featureful's particle message)
Entity names that already existed in Featureful were renamed:
  env_dlight -> env_dlight_trinity
  env_decal  -> env_decal_trinity
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "trinity.h"

int gmsgTrFog = 0;
int gmsgLightStyle = 0;
int gmsgCreateDecal = 0;
int gmsgStudioDecal = 0;
int gmsgSkyMark_Sky = 0;
int gmsgSkyMark_World = 0;
int gmsgCreateDLight = 0;
int gmsgFreeEnt = 0;
int gmsgTrParticle = 0;
int gmsgPPGray = 0;
int gmsgViewmodelSkin = 0;

void Trinity_LinkUserMessages()
{
	if( gmsgTrFog )
		return;

	gmsgTrFog = REG_USER_MSG( "TrFog", -1 );
	gmsgLightStyle = REG_USER_MSG( "LightStyle", -1 );
	gmsgCreateDecal = REG_USER_MSG( "CreateDecal", -1 );
	gmsgStudioDecal = REG_USER_MSG( "StudioDecal", -1 );
	gmsgCreateDLight = REG_USER_MSG( "DynLight", -1 );
	gmsgFreeEnt = REG_USER_MSG( "FreeEnt", -1 );
	gmsgSkyMark_Sky = REG_USER_MSG( "SkyMark_S", -1 );
	gmsgSkyMark_World = REG_USER_MSG( "SkyMark_W", -1 );
	gmsgTrParticle = REG_USER_MSG( "TrParticle", -1 );
	gmsgPPGray = REG_USER_MSG( "PPGray", -1 );
	gmsgViewmodelSkin = REG_USER_MSG( "WpnSkn", -1 );
}

// Messages can only be broadcast once a client is in the game; before that
// they are resent by Trinity_SendInitMessages.
static bool g_bTrinityClientReady = false;

static bool CanBroadcast()
{
	return g_bTrinityClientReady && gmsgCreateDecal != 0;
}

//=========================================================
// Decals and particles
//=========================================================
void UTIL_CustomDecalAt( const Vector &pos, const Vector &normal, const char *name, int persistent, edict_t *pTo )
{
	if( !name || !name[0] )
		return;

	if( pTo )
		MESSAGE_BEGIN( MSG_ONE, gmsgCreateDecal, NULL, pTo );
	else
	{
		if( !CanBroadcast() )
			return;
		MESSAGE_BEGIN( MSG_ALL, gmsgCreateDecal );
	}
		WRITE_COORD( pos.x );
		WRITE_COORD( pos.y );
		WRITE_COORD( pos.z );
		WRITE_COORD( normal.x );
		WRITE_COORD( normal.y );
		WRITE_COORD( normal.z );
		WRITE_BYTE( persistent );
		WRITE_STRING( name );
	MESSAGE_END();
}

void UTIL_CustomDecal( const TraceResult *pTrace, const char *name, int persistent )
{
	if( pTrace->flFraction == 1.0f )
		return;

	UTIL_CustomDecalAt( pTrace->vecEndPos, pTrace->vecPlaneNormal, name, persistent );
}

void UTIL_StudioDecal( const Vector &normal, const Vector &position, const char *name, int entindex )
{
	if( !CanBroadcast() )
		return;

	MESSAGE_BEGIN( MSG_BROADCAST, gmsgStudioDecal );
		WRITE_COORD( position.x );
		WRITE_COORD( position.y );
		WRITE_COORD( position.z );
		WRITE_COORD( normal.x );
		WRITE_COORD( normal.y );
		WRITE_COORD( normal.z );
		WRITE_SHORT( entindex );
		WRITE_STRING( name );
	MESSAGE_END();
}

void UTIL_Particle( const char *szName, const Vector &vecOrigin, const Vector &vDirection, int iType )
{
	if( !CanBroadcast() )
		return;

	MESSAGE_BEGIN( MSG_ALL, gmsgTrParticle );
		WRITE_COORD( vecOrigin.x );
		WRITE_COORD( vecOrigin.y );
		WRITE_COORD( vecOrigin.z );
		WRITE_COORD( vDirection.x );
		WRITE_COORD( vDirection.y );
		WRITE_COORD( vDirection.z );
		WRITE_BYTE( iType );
		WRITE_STRING( szName );
		WRITE_LONG( 0 );
	MESSAGE_END();
}

void Trinity_FreeEntity( CBaseEntity *pEntity )
{
	if( !pEntity || !CanBroadcast() || !gmsgFreeEnt )
		return;

	MESSAGE_BEGIN( MSG_ALL, gmsgFreeEnt );
		WRITE_SHORT( pEntity->entindex() );
	MESSAGE_END();
}

//=========================================================
// Light styles
//=========================================================
#define TRINITY_MAX_LIGHTSTYLES 64
static char g_szLightStyles[TRINITY_MAX_LIGHTSTYLES][64];

void Trinity_ResetLightStyles()
{
	memset( g_szLightStyles, 0, sizeof(g_szLightStyles) );
	g_bTrinityClientReady = false;
}

static void SendLightStyle( int style, const char *pattern, edict_t *pTo )
{
	if( pTo )
		MESSAGE_BEGIN( MSG_ONE, gmsgLightStyle, NULL, pTo );
	else
		MESSAGE_BEGIN( MSG_ALL, gmsgLightStyle );
		WRITE_BYTE( style );
		WRITE_STRING( pattern );
	MESSAGE_END();
}

void Trinity_LightStyle( int style, const char *pattern )
{
	g_engfuncs.pfnLightStyle( style, (char *)pattern );

	if( style < 0 || style >= TRINITY_MAX_LIGHTSTYLES || !pattern )
		return;

	strncpy( g_szLightStyles[style], pattern, sizeof(g_szLightStyles[style]) - 1 );
	g_szLightStyles[style][sizeof(g_szLightStyles[style]) - 1] = 0;

	if( CanBroadcast() && gmsgLightStyle )
		SendLightStyle( style, g_szLightStyles[style], NULL );
}

//=========================================================
// Init messages (fog, light styles, static decals, ...)
//=========================================================
void Trinity_SendInitMessages( CBasePlayer *pPlayer )
{
	if( !pPlayer || !gmsgTrFog )
		return;

	// clear any fog left over from the previous map / save
	MESSAGE_BEGIN( MSG_ONE, gmsgTrFog, NULL, pPlayer->edict() );
		for( int i = 0; i < 6; i++ )
			WRITE_SHORT( 0 );
	MESSAGE_END();

	for( int i = 0; i < TRINITY_MAX_LIGHTSTYLES; i++ )
	{
		if( g_szLightStyles[i][0] )
			SendLightStyle( i, g_szLightStyles[i], pPlayer->edict() );
	}

	edict_t *pEdict = g_engfuncs.pfnPEntityOfEntIndex( 1 );
	if( pEdict )
	{
		for( int i = 1; i < gpGlobals->maxEntities; i++, pEdict++ )
		{
			if( pEdict->free )
				continue;
			CBaseEntity *pEntity = CBaseEntity::Instance( pEdict );
			if( !pEntity )
				continue;
			pEntity->SendInitMessage( pPlayer );
		}
	}

	g_bTrinityClientReady = true;
}

//=========================================================
// env_fog_trinity - Trinity distance fog (Featureful's env_fog also works:
// the client bridges it into Trinity's renderer)
//=========================================================
#define SF_FOG_STARTON 1

class CTrinityFog : public CBaseEntity
{
public:
	void Spawn() override;
	void KeyValue( KeyValueData *pkvd ) override;
	void SendInitMessage( CBasePlayer *player ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int m_iStartDist;
	int m_iEndDist;
	bool m_fActive;
	bool m_bDontAffectSky;
};

LINK_ENTITY_TO_CLASS( env_fog_trinity, CTrinityFog )

TYPEDESCRIPTION CTrinityFog::m_SaveData[] =
{
	DEFINE_FIELD( CTrinityFog, m_fActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTrinityFog, m_iStartDist, FIELD_INTEGER ),
	DEFINE_FIELD( CTrinityFog, m_iEndDist, FIELD_INTEGER ),
	DEFINE_FIELD( CTrinityFog, m_bDontAffectSky, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CTrinityFog, CBaseEntity )

void CTrinityFog::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "startdist" ) )
	{
		m_iStartDist = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}
	else if( FStrEq( pkvd->szKeyName, "enddist" ) )
	{
		m_iEndDist = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}
	else if( FStrEq( pkvd->szKeyName, "affectsky" ) )
	{
		m_bDontAffectSky = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
		return;
	}
	CBaseEntity::KeyValue( pkvd );
}

void CTrinityFog::Spawn()
{
	pev->effects |= EF_NODRAW;

	if( FStringNull( pev->targetname ) )
		pev->spawnflags |= SF_FOG_STARTON;

	if( pev->spawnflags & SF_FOG_STARTON )
		m_fActive = true;
}

void CTrinityFog::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	switch( useType )
	{
	case USE_OFF: m_fActive = false; break;
	case USE_ON: m_fActive = true; break;
	default: m_fActive = !m_fActive; break;
	}

	if( CanBroadcast() )
		SendInitMessage( NULL );
}

void CTrinityFog::SendInitMessage( CBasePlayer *player )
{
	if( player && !m_fActive )
		return;

	if( player )
		MESSAGE_BEGIN( MSG_ONE, gmsgTrFog, NULL, player->pev );
	else
		MESSAGE_BEGIN( MSG_ALL, gmsgTrFog );

	if( m_fActive )
	{
		WRITE_SHORT( (int)pev->rendercolor.x );
		WRITE_SHORT( (int)pev->rendercolor.y );
		WRITE_SHORT( (int)pev->rendercolor.z );
		WRITE_SHORT( m_iStartDist );
		WRITE_SHORT( m_iEndDist );
		WRITE_SHORT( m_bDontAffectSky ? 1 : 0 );
	}
	else
	{
		for( int i = 0; i < 6; i++ )
			WRITE_SHORT( 0 );
	}
	MESSAGE_END();
}

//=========================================================
// env_elight / env_spotlight / env_dlight_trinity
//=========================================================
#define SF_DYNLIGHT_STARTON 1

class CTrinityDynLight : public CPointEntity
{
public:
	void Spawn() override;
	void Precache() override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void EXPORT LightThink();
};

LINK_ENTITY_TO_CLASS( env_elight, CTrinityDynLight )
LINK_ENTITY_TO_CLASS( env_spotlight, CTrinityDynLight )
LINK_ENTITY_TO_CLASS( env_dlight_trinity, CTrinityDynLight )

void CTrinityDynLight::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;

	if( FStringNull( pev->targetname ) && FClassnameIs( pev, "env_elight" ) )
	{
		UTIL_Remove( this );
		return;
	}

	if( FStringNull( pev->targetname ) )
		pev->spawnflags |= SF_DYNLIGHT_STARTON;

	if( !( pev->spawnflags & SF_DYNLIGHT_STARTON ) )
		pev->effects |= EF_NODRAW;

	if( FClassnameIs( pev, "env_elight" ) )
		pev->effects |= FL_ELIGHT;
	else if( FClassnameIs( pev, "env_spotlight" ) )
		pev->effects = ( pev->effects & EF_NODRAW ) | FL_SPOTLIGHT;
	else
		pev->effects |= FL_DLIGHT;

	if( FClassnameIs( pev, "env_elight" ) && !FStringNull( pev->target ) )
	{
		edict_t *pentFind = FIND_ENTITY_BY_TARGETNAME( NULL, STRING( pev->target ) );
		pev->aiment = pentFind;
		pev->skin = pev->impulse; // attachment point
	}

	Precache();
	SET_MODEL( ENT( pev ), "sprites/null.spr" ); // must have a model to be sent to the client
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
}

void CTrinityDynLight::Precache()
{
	PRECACHE_MODEL( "sprites/null.spr" );
}

void CTrinityDynLight::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( useType == USE_ON )
		pev->effects &= ~EF_NODRAW;
	else if( useType == USE_OFF )
		pev->effects |= EF_NODRAW;
	else
		pev->effects ^= EF_NODRAW;

	if( !( pev->effects & EF_NODRAW ) && FClassnameIs( pev, "env_elight" ) && !FStringNull( pev->target ) )
	{
		edict_t *pentFind = FIND_ENTITY_BY_TARGETNAME( NULL, STRING( pev->target ) );
		if( ENTINDEX( pentFind ) )
		{
			pev->aiment = pentFind;
			pev->skin = pev->impulse;
		}
		else
		{
			SetThink( &CTrinityDynLight::LightThink );
			pev->nextthink = gpGlobals->time + 0.5f;
		}
	}
}

void CTrinityDynLight::LightThink()
{
	edict_t *pentFind = FIND_ENTITY_BY_TARGETNAME( NULL, STRING( pev->target ) );
	if( !ENTINDEX( pentFind ) )
	{
		pev->nextthink = gpGlobals->time + 0.5f;
	}
	else
	{
		pev->aiment = pentFind;
		pev->skin = pev->impulse;
		SetThink( NULL );
	}
}

//=========================================================
// envpos_sky / envpos_world - 3D skybox markers (by BUzer)
//=========================================================
class CEnvPos_Sky : public CPointEntity
{
public:
	void Spawn() override;
	void SendInitMessage( CBasePlayer *player ) override;
	void KeyValue( KeyValueData *pkvd ) override;
	int ObjectCaps() override { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int m_iStartDist;
	int m_iEndDist;
	bool m_bDontAffectSky;
};
LINK_ENTITY_TO_CLASS( envpos_sky, CEnvPos_Sky )

TYPEDESCRIPTION CEnvPos_Sky::m_SaveData[] =
{
	DEFINE_FIELD( CEnvPos_Sky, m_iStartDist, FIELD_INTEGER ),
	DEFINE_FIELD( CEnvPos_Sky, m_iEndDist, FIELD_INTEGER ),
	DEFINE_FIELD( CEnvPos_Sky, m_bDontAffectSky, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CEnvPos_Sky, CPointEntity )

void CEnvPos_Sky::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects |= EF_NODRAW;
}

void CEnvPos_Sky::KeyValue( KeyValueData *pkvd )
{
	if( FStrEq( pkvd->szKeyName, "enddist" ) )
	{
		m_iEndDist = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}
	else if( FStrEq( pkvd->szKeyName, "startdist" ) )
	{
		m_iStartDist = atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
		return;
	}
	else if( FStrEq( pkvd->szKeyName, "affectsky" ) )
	{
		m_bDontAffectSky = atoi( pkvd->szValue ) != 0;
		pkvd->fHandled = TRUE;
		return;
	}
	CPointEntity::KeyValue( pkvd );
}

void CEnvPos_Sky::SendInitMessage( CBasePlayer *player )
{
	MESSAGE_BEGIN( MSG_ONE, gmsgSkyMark_Sky, NULL, player->pev );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z );
		WRITE_SHORT( m_iEndDist );
		WRITE_SHORT( m_iStartDist );
		WRITE_BYTE( (int)pev->rendercolor.x );
		WRITE_BYTE( (int)pev->rendercolor.y );
		WRITE_BYTE( (int)pev->rendercolor.z );
		WRITE_SHORT( m_bDontAffectSky ? 1 : 0 );
	MESSAGE_END();
}

class CEnvPos_World : public CPointEntity
{
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		pev->effects |= EF_NODRAW;
	}

	void SendInitMessage( CBasePlayer *player ) override
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgSkyMark_World, NULL, player->pev );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( pev->health );
		MESSAGE_END();
	}
};
LINK_ENTITY_TO_CLASS( envpos_world, CEnvPos_World )

//=========================================================
// env_decal_trinity - persistent TGA/DDS decal from decalinfo.txt
//=========================================================
#define SF_TRDECAL_WAITTRIGGER 1
#define TRINITY_DECAL_NAME_LEN 32

class CTrinityDecal : public CPointEntity
{
public:
	void Spawn() override;
	void SendInitMessage( CBasePlayer *player ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	bool m_bActive;
	Vector m_vImpactNormal;
	Vector m_vImpactPosition;
	char m_szDecalName[TRINITY_DECAL_NAME_LEN];
};

TYPEDESCRIPTION CTrinityDecal::m_SaveData[] =
{
	DEFINE_FIELD( CTrinityDecal, m_bActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( CTrinityDecal, m_vImpactPosition, FIELD_VECTOR ),
	DEFINE_FIELD( CTrinityDecal, m_vImpactNormal, FIELD_VECTOR ),
	DEFINE_ARRAY( CTrinityDecal, m_szDecalName, FIELD_CHARACTER, TRINITY_DECAL_NAME_LEN ),
};
IMPLEMENT_SAVERESTORE( CTrinityDecal, CPointEntity )

LINK_ENTITY_TO_CLASS( env_decal_trinity, CTrinityDecal )

// Finds the surface closest to the entity origin (6 axis traces)
static bool FindDecalSurface( CBaseEntity *pEnt, TraceResult &tr )
{
	static const Vector s_vDirs[6] = { Vector(0,0,1), Vector(0,0,-1), Vector(0,1,0), Vector(0,-1,0), Vector(1,0,0), Vector(-1,0,0) };
	for( int i = 0; i < 6; i++ )
	{
		UTIL_TraceLine( pEnt->pev->origin + s_vDirs[i] * 10, pEnt->pev->origin - s_vDirs[i] * 10, ignore_monsters, pEnt->edict(), &tr );
		if( tr.flFraction < 1.0f && !tr.fAllSolid )
			return true;
	}
	return false;
}

void CTrinityDecal::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects = EF_NODRAW;

	strncpy( m_szDecalName, STRING( pev->message ), TRINITY_DECAL_NAME_LEN - 1 );
	if( !m_szDecalName[0] )
	{
		UTIL_Remove( this );
		return;
	}

	TraceResult tr;
	if( !FindDecalSurface( this, tr ) )
	{
		UTIL_Remove( this );
		return;
	}

	m_vImpactPosition = tr.vecEndPos;
	m_vImpactNormal = tr.vecPlaneNormal;

	if( !( pev->spawnflags & SF_TRDECAL_WAITTRIGGER ) || FStringNull( pev->targetname ) )
		m_bActive = true;
}

void CTrinityDecal::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_bActive = true;
	UTIL_CustomDecalAt( m_vImpactPosition, m_vImpactNormal, m_szDecalName, TRUE );
}

void CTrinityDecal::SendInitMessage( CBasePlayer *player )
{
	if( m_bActive )
		UTIL_CustomDecalAt( m_vImpactPosition, m_vImpactNormal, m_szDecalName, TRUE, player->edict() );
}

//=========================================================
// env_particle_system - Trinity script-driven particle system
//=========================================================
#define SF_PARTICLE_STARTON 1
#define SF_PARTICLE_KILLFIRE 2

class CEnvParticle : public CPointEntity
{
public:
	void Spawn() override;
	void SendInitMessage( CBasePlayer *player ) override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void EXPORT ParticleThink();

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	bool m_bActive;
	bool m_bSent;
};

TYPEDESCRIPTION CEnvParticle::m_SaveData[] =
{
	DEFINE_FIELD( CEnvParticle, m_bActive, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CEnvParticle, CPointEntity )

LINK_ENTITY_TO_CLASS( env_particle_system, CEnvParticle )

void CEnvParticle::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects = EF_NODRAW;

	if( FStringNull( pev->targetname ) || ( pev->spawnflags & SF_PARTICLE_STARTON ) )
		m_bActive = true;
}

void CEnvParticle::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	switch( useType )
	{
	case USE_OFF: m_bActive = false; break;
	case USE_ON: m_bActive = true; break;
	default: m_bActive = !m_bActive; break;
	}

	m_bSent = false;
	SetThink( &CEnvParticle::ParticleThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

void CEnvParticle::SendInitMessage( CBasePlayer *player )
{
	// systems are recreated on the client after every load / level change
	m_bSent = false;
	SetThink( &CEnvParticle::ParticleThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CEnvParticle::ParticleThink()
{
	SetThink( NULL );
	if( m_bSent || !gmsgTrParticle )
		return;

	if( !m_bActive )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgTrParticle );
			for( int i = 0; i < 6; i++ )
				WRITE_COORD( 0 );
			WRITE_BYTE( 2 );	// remove
			WRITE_STRING( "" );
			WRITE_LONG( entindex() );
		MESSAGE_END();
	}
	else
	{
		Vector vForward;
		g_engfuncs.pfnAngleVectors( pev->angles, vForward, NULL, NULL );
		MESSAGE_BEGIN( MSG_ALL, gmsgTrParticle );
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( vForward.x );
			WRITE_COORD( vForward.y );
			WRITE_COORD( vForward.z );
			WRITE_BYTE( (int)pev->frags );	// 0 = definition, 1 = cluster
			WRITE_STRING( STRING( pev->message ) );
			WRITE_LONG( entindex() );
		MESSAGE_END();
	}

	m_bSent = true;

	if( m_bActive && ( pev->spawnflags & SF_PARTICLE_KILLFIRE ) )
		UTIL_Remove( this );
}

//=========================================================
// item_prop - static studio prop rendered entirely by the Trinity client
// (read from the BSP entity lump), so the server copy just removes itself.
//=========================================================
class CTrinityClientProp : public CPointEntity
{
public:
	void Spawn() override { pev->flags |= FL_KILLME; } // DispatchSpawn deletes it
};
LINK_ENTITY_TO_CLASS( item_prop, CTrinityClientProp )
