// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_entities.cpp - ArrangeMode: REBIRTH world entities: models/props, cables, bugs, doors, sky,
rain settings, func_phy, func_lamp, func_collision/func_shine/func_wall_detail,
func_tbutton, silencer/parachute/xp items, prop_fire, hud_sprite, bullet,
monster grenades (from REBIRTH effects/bmodels/buttons/func_break/items/
monsters/player/combat/weapons.cpp).
*/
#include "rb_compat.h"
#include "player.h"
#include "saverestore.h"
#include "effects.h"
#include "func_break.h"
#include "weapons.h"
#include "items.h"
#include "explode.h"
#include "decals.h"
#include "soundent.h"
#include "gamerules.h"
#include "shake.h"
#include "skill.h"
#include "basemonster.h"
#include "monsters.h"
#include "doors.h"
#include "ggrenade.h"
#include "func_wall.h"
#include "rb_grenade.h"
#include "rb_bullet.h"
#include "rb_gibs.h"

#ifndef EFFECTS_H
#define EFFECTS_H
#endif
#ifndef SF_BEAM_STARTON
#define SF_BEAM_STARTON			0x0001
#endif
#ifndef SF_BEAM_TOGGLE
#define SF_BEAM_TOGGLE			0x0002
#endif
#ifndef SF_BEAM_RANDOM
#define SF_BEAM_RANDOM			0x0004
#endif
#ifndef SF_BEAM_RING
#define SF_BEAM_RING			0x0008
#endif
#ifndef SF_BEAM_SPARKSTART
#define SF_BEAM_SPARKSTART		0x0010
#endif
#ifndef SF_BEAM_SPARKEND
#define SF_BEAM_SPARKEND		0x0020
#endif
#ifndef SF_BEAM_DECALS
#define SF_BEAM_DECALS			0x0040
#endif
#ifndef SF_BEAM_SHADEIN
#define SF_BEAM_SHADEIN			0x0080
#endif
#ifndef SF_BEAM_SHADEOUT
#define SF_BEAM_SHADEOUT		0x0100
#endif
#ifndef SF_BEAM_TEMPORARY
#define SF_BEAM_TEMPORARY		0x8000
#endif
#ifndef SF_SPRITE_STARTON
#define SF_SPRITE_STARTON		0x0001
#endif
#ifndef SF_SPRITE_ONCE
#define SF_SPRITE_ONCE			0x0002
#endif
#ifndef SF_SPRITE_TEMPORARY
#define SF_SPRITE_TEMPORARY		0x8000
#endif
#ifndef SF_MESSAGE_ONCE
#define SF_MESSAGE_ONCE			0x0001
#endif
#ifndef SF_MESSAGE_ALL
#define SF_MESSAGE_ALL			0x0002
#endif
#ifndef SF_GIBSHOOTER_REPEATABLE
#define SF_GIBSHOOTER_REPEATABLE	1
#endif
#ifndef SF_FUNNEL_REVERSE
#define SF_FUNNEL_REVERSE			1
#endif
#ifndef SF_BUBBLES_STARTOFF
#define SF_BUBBLES_STARTOFF		0x0001
#endif
#ifndef SF_BLOOD_RANDOM
#define SF_BLOOD_RANDOM		0x0001
#endif
#ifndef SF_BLOOD_STREAM
#define SF_BLOOD_STREAM		0x0002
#endif
#ifndef SF_BLOOD_PLAYER
#define SF_BLOOD_PLAYER		0x0004
#endif
#ifndef SF_BLOOD_DECAL
#define SF_BLOOD_DECAL		0x0008
#endif
#ifndef SF_SHAKE_EVERYONE
#define SF_SHAKE_EVERYONE	0x0001
#endif
#ifndef SF_SHAKE_DISRUPT
#define SF_SHAKE_DISRUPT	0x0002
#endif
#ifndef SF_SHAKE_INAIR
#define SF_SHAKE_INAIR		0x0004
#endif
#ifndef SF_FADE_IN
#define SF_FADE_IN				0x0001
#endif
#ifndef SF_FADE_MODULATE
#define SF_FADE_MODULATE		0x0002
#endif
#ifndef SF_FADE_ONLYONE
#define SF_FADE_ONLYONE			0x0004
#endif
#ifndef SF_FADE_PERMANENT
#define SF_FADE_PERMANENT		0x0008
#endif
#ifndef SF_FADE_CAMERA
#define SF_FADE_CAMERA			0x0010
#endif
#ifndef MAX_RAIN_BEAMS
#define MAX_RAIN_BEAMS 32
#endif
#ifndef AXIS_X
#define AXIS_X 1
#endif
#ifndef AXIS_Y
#define AXIS_Y 2
#endif
#ifndef AXIS_Z
#define AXIS_Z 0
#endif
#ifndef EXTENT_OBSTRUCTED
#define EXTENT_OBSTRUCTED 1
#endif
#ifndef EXTENT_ARCING
#define EXTENT_ARCING 2
#endif
#ifndef EXTENT_OBSTRUCTED_REVERSE
#define EXTENT_OBSTRUCTED_REVERSE 3
#endif
#ifndef EXTENT_ARCING_REVERSE
#define EXTENT_ARCING_REVERSE 4
#endif
#ifndef EXTENT_ARCING_THROUGH
#define EXTENT_ARCING_THROUGH 5
#endif
#ifndef SF_RAIN_START_OFF
#define SF_RAIN_START_OFF	1
#endif
#ifndef SF_FOG_ACTIVE
#define SF_FOG_ACTIVE 1
#endif
#ifndef SF_FOG_FADING
#define SF_FOG_FADING 0x8000
#endif
#ifndef SF_ENVMODEL_OFF
#define SF_ENVMODEL_OFF			1
#endif
#ifndef SF_ENVMODEL_DROPTOFLOOR
#define SF_ENVMODEL_DROPTOFLOOR	2
#endif
#ifndef SF_ENVMODEL_SOLID
#define SF_ENVMODEL_SOLID		4
#endif
#ifndef SF_DONTUSELOD
#define SF_DONTUSELOD			8
#endif
#ifndef SF_USELOD_HIGH
#define SF_USELOD_HIGH			16
#endif
#ifndef SF_USELOD_LOW
#define SF_USELOD_LOW			32
#endif
#ifndef SF_DONTCHECK_FOV
#define SF_DONTCHECK_FOV		64
#endif
#ifndef SF_CREATELIGHT
#define SF_CREATELIGHT			128
#endif
#ifndef SF_ONSIGHT_STATECHECK
#define SF_ONSIGHT_STATECHECK	0x00004
#endif
#ifndef BODY_GROUP
#define BODY_GROUP				0
#endif
#ifndef HEAD_GROUP
#define HEAD_GROUP				1
#endif
#ifndef OTHER_GROUP
#define OTHER_GROUP				2
#endif
#ifndef SF_BRUSH_ACCDCC
#define SF_BRUSH_ACCDCC	16
#endif
#ifndef SF_BRUSH_HURT
#define SF_BRUSH_HURT		32
#endif
#ifndef SF_ROTATING_NOT_SOLID
#define SF_ROTATING_NOT_SOLID	64
#endif
#ifndef noiseStart
#define noiseStart		noise1
#endif
#ifndef noiseStop
#define noiseStop		noise2
#endif
#ifndef noiseRunning
#define noiseRunning	noise3
#endif
#ifndef SF_PENDULUM_SWING
#define SF_PENDULUM_SWING		2
#endif
#ifndef SF_WALL_START_OFF
#define SF_WALL_START_OFF		0x0001
#endif
#ifndef SF_DONTCOLLIDE
#define SF_DONTCOLLIDE			8
#endif
#ifndef SF_CONVEYOR_VISUAL
#define SF_CONVEYOR_VISUAL		0x0001
#endif
#ifndef SF_CONVEYOR_NOTSOLID
#define SF_CONVEYOR_NOTSOLID	0x0002
#endif
#ifndef SF_SHINE_ACTIVE
#define SF_SHINE_ACTIVE 1
#endif
#ifndef FANPITCHMIN
#define FANPITCHMIN		30
#endif
#ifndef FANPITCHMAX
#define FANPITCHMAX		100
#endif
#ifndef SF_BUTTON_DONTMOVE
#define SF_BUTTON_DONTMOVE		1
#endif
#ifndef SF_ROTBUTTON_NOTSOLID
#define SF_ROTBUTTON_NOTSOLID	1
#endif
#ifndef SF_BUTTON_ONLYDIRECT
#define SF_BUTTON_ONLYDIRECT	16
#endif
#ifndef SF_BUTTON_TOGGLE
#define SF_BUTTON_TOGGLE		32
#endif
#ifndef SF_BUTTON_SPARK_IF_OFF
#define SF_BUTTON_SPARK_IF_OFF	64
#endif
#ifndef SF_BUTTON_TOUCH_ONLY
#define SF_BUTTON_TOUCH_ONLY	256
#endif
#ifndef SF_GLOBAL_SET
#define SF_GLOBAL_SET			1
#endif
#ifndef SF_MULTI_INIT
#define SF_MULTI_INIT		1
#endif
#ifndef SF_MOMENTARY_DOOR
#define SF_MOMENTARY_DOOR		0x0001
#endif
#ifndef SF_BTARGET_USE
#define SF_BTARGET_USE		0x0001
#endif
#ifndef SF_BTARGET_ON
#define SF_BTARGET_ON		0x0002
#endif
#ifndef M_PI
#define M_PI 3.14159265358979
#endif
#ifndef ang2rad
#define ang2rad (2 * M_PI / 360)
#endif
#ifndef SF_START_ON
#define SF_START_ON				0x1
#endif
#ifndef SF_NOTSOLID
#define SF_NOTSOLID				0x2
#endif
#ifndef SF_SUIT_SHORTLOGON
#define SF_SUIT_SHORTLOGON		0x0001
#endif
#ifndef MONSTER_CUT_CORNER_DIST
#define MONSTER_CUT_CORNER_DIST		8
#endif
#ifndef LOCAL_STEP_SIZE
#define LOCAL_STEP_SIZE	16
#endif
#ifndef DIST_TO_CHECK
#define DIST_TO_CHECK	200
#endif
#ifndef COVER_CHECKS
#define COVER_CHECKS	5
#endif
#ifndef COVER_DELTA
#define COVER_DELTA		48
#endif
#ifndef SF_MONSTERTARGET_OFF
#define SF_MONSTERTARGET_OFF 1
#endif
#ifndef SF_MONSTERFIRED_OFF
#define SF_MONSTERFIRED_OFF 1
#endif
#ifndef TRAIN_ACTIVE
#define TRAIN_ACTIVE	0x80
#endif
#ifndef TRAIN_NEW
#define TRAIN_NEW		0xc0
#endif
#ifndef TRAIN_OFF
#define TRAIN_OFF		0x00
#endif
#ifndef TRAIN_NEUTRAL
#define TRAIN_NEUTRAL	0x01
#endif
#ifndef TRAIN_SLOW
#define TRAIN_SLOW		0x02
#endif
#ifndef TRAIN_MEDIUM
#define TRAIN_MEDIUM	0x03
#endif
#ifndef TRAIN_FAST
#define TRAIN_FAST		0x04
#endif
#ifndef TRAIN_BACK
#define TRAIN_BACK		0x05
#endif
#ifndef FLASH_DRAIN_TIME
#define FLASH_DRAIN_TIME	 1.2
#endif
#ifndef FLASH_CHARGE_TIME
#define FLASH_CHARGE_TIME	 0.1
#endif
#ifndef ARMOR_RATIO
#define ARMOR_RATIO	 0.2
#endif
#ifndef ARMOR_BONUS
#define ARMOR_BONUS  0.5
#endif
#ifndef AIRTIME
#define AIRTIME	12
#endif
#ifndef CLIMB_SHAKE_FREQUENCY
#define CLIMB_SHAKE_FREQUENCY	22
#endif
#ifndef MAX_CLIMB_SPEED
#define MAX_CLIMB_SPEED			200
#endif
#ifndef CLIMB_SPEED_DEC
#define CLIMB_SPEED_DEC			15
#endif
#ifndef CLIMB_PUNCH_X
#define CLIMB_PUNCH_X			-7
#endif
#ifndef CLIMB_PUNCH_Z
#define CLIMB_PUNCH_Z			7
#endif
#ifndef DOOR
#define DOOR		1
#endif
#ifndef LADDER
#define LADDER		2
#endif
#ifndef BREKABLE
#define BREKABLE	3
#endif
#ifndef TRAIN
#define TRAIN		4
#endif
#ifndef PLAT
#define PLAT		5
#endif
#ifndef SF_DOOR_USE_ONLY
#define SF_DOOR_USE_ONLY			256
#endif
#ifndef GEIGERDELAY
#define GEIGERDELAY 0.25
#endif
#ifndef SUITUPDATETIME
#define SUITUPDATETIME	3.5
#endif
#ifndef SUITFIRSTUPDATETIME
#define SUITFIRSTUPDATETIME 0.1
#endif
#ifndef RADAR_MAX_X
#define RADAR_MAX_X 900
#endif
#ifndef RADAR_MAX_Y
#define RADAR_MAX_Y 900
#endif
#ifndef RADAR_MAX_Z
#define RADAR_MAX_Z 100
#endif
#ifndef RADAR_MAX_ENTITIES
#define RADAR_MAX_ENTITIES 15
#endif
#ifndef DOT_1DEGREE
#define DOT_1DEGREE   0.9998476951564
#endif
#ifndef DOT_2DEGREE
#define DOT_2DEGREE   0.9993908270191
#endif
#ifndef DOT_3DEGREE
#define DOT_3DEGREE   0.9986295347546
#endif
#ifndef DOT_4DEGREE
#define DOT_4DEGREE   0.9975640502598
#endif
#ifndef DOT_5DEGREE
#define DOT_5DEGREE   0.9961946980917
#endif
#ifndef DOT_6DEGREE
#define DOT_6DEGREE   0.9945218953683
#endif
#ifndef DOT_7DEGREE
#define DOT_7DEGREE   0.9925461516413
#endif
#ifndef DOT_8DEGREE
#define DOT_8DEGREE   0.9902680687416
#endif
#ifndef DOT_9DEGREE
#define DOT_9DEGREE   0.9876883405951
#endif
#ifndef DOT_10DEGREE
#define DOT_10DEGREE  0.9848077530122
#endif
#ifndef DOT_15DEGREE
#define DOT_15DEGREE  0.9659258262891
#endif
#ifndef DOT_20DEGREE
#define DOT_20DEGREE  0.9396926207859
#endif
#ifndef DOT_25DEGREE
#define DOT_25DEGREE  0.9063077870367
#endif
#ifndef SF_HUDSPR_ACTIVE
#define SF_HUDSPR_ACTIVE 1
#endif
#ifndef GERMAN_GIB_COUNT
#define GERMAN_GIB_COUNT		4
#endif
#ifndef ALIEN_GIB_COUNT
#define ALIEN_GIB_COUNT			4
#endif
#ifndef HUMAN_GIB_COUNT
#define HUMAN_GIB_COUNT			13
#endif
#ifndef NOT_USED
#define NOT_USED 255
#endif
#ifndef TRACER_FREQ
#define TRACER_FREQ		4
#endif
#ifndef SF_GRENADE_ON
#define SF_GRENADE_ON 1
#endif

// globals of this SDK used by the REBIRTH code
extern short g_sModelIndexLaser;

namespace rb {

//==================== from REBIRTH effects.h ====================
class CRainSettings : public CBaseEntity
{
public:
	void	Spawn();
	void	KeyValue( KeyValueData *pkvd );

	int	ObjectCaps() { return (CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION); }

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	float Rain_Distance;
	int Rain_Mode;
};

class CRainModify : public CBaseEntity
{
public:
	void	Spawn();
	void	KeyValue( KeyValueData *pkvd );
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int	ObjectCaps() { return (CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION); }

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	int Rain_Drips;
	float Rain_windX, Rain_windY;
	float Rain_randX, Rain_randY;
	float fadeTime;
};


//==================== from REBIRTH effects.cpp ====================
class CTestMiniEffect : public CBaseDelay
{
public:
	void	Spawn();
	void	Precache();
	// void	KeyValue( KeyValueData *pkvd );
	void EXPORT TestThink();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int		m_iLoop;
	int		m_iBeam;
	CBeam	*m_pBeam[24];
	float	m_flBeamTime[24];
	float	m_flStartTime;
};



LINK_ENTITY_TO_CLASS( test_effectmini, CTestMiniEffect );

void CTestMiniEffect::Spawn()
{
	Precache( );
}

void CTestMiniEffect::Precache()
{
	PRECACHE_MODEL( "sprites/lgtning.spr" );
}

void CTestMiniEffect::TestThink()
{
	int i;
	float t = (gpGlobals->time - m_flStartTime);

	if (m_iBeam < 24)
	{
		CBeam *pbeam = CBeam::BeamCreate( "sprites/lgtning.spr", 100 );

		TraceResult		tr;

		Vector vecSrc = pev->origin;
		Vector vecDir = Vector( RANDOM_FLOAT( -1.0, 1.0 ), RANDOM_FLOAT( -1.0, 1.0 ),RANDOM_FLOAT( -1.0, 1.0 ) );
		vecDir = vecDir.Normalize();
		UTIL_TraceLine( vecSrc, vecSrc + vecDir * 32, ignore_monsters, ENT(pev), &tr);

		pbeam->PointsInit( vecSrc, tr.vecEndPos );
		// pbeam->SetColor( 80, 100, 255 );
		pbeam->SetColor( 255, 180, 100 );
		pbeam->SetWidth( 100 );
		pbeam->SetScrollRate( 12 );
		
		m_flBeamTime[m_iBeam] = gpGlobals->time;
		m_pBeam[m_iBeam] = pbeam;
		m_iBeam++;


		Vector vecMid = (vecSrc + tr.vecEndPos) * 0.5;
		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			WRITE_BYTE(TE_DLIGHT);
			WRITE_COORD(vecMid.x);	// X
			WRITE_COORD(vecMid.y);	// Y
			WRITE_COORD(vecMid.z);	// Z
			WRITE_BYTE( 10 );		// radius * 0.1
			WRITE_BYTE( 255 );		// r
			WRITE_BYTE( 180 );		// g
			WRITE_BYTE( 100 );		// b
			WRITE_BYTE( 20 );		// time * 10
			WRITE_BYTE( 0 );		// decay * 0.1
		MESSAGE_END( );
	}

	if (t < 3.0)
	{
		for (i = 0; i < m_iBeam; i++)
		{
			t = (gpGlobals->time - m_flBeamTime[i]) / ( 3 + m_flStartTime - m_flBeamTime[i]);
			m_pBeam[i]->SetBrightness( 255 * t );
			// m_pBeam[i]->SetScrollRate( 20 * t );
		}
		pev->nextthink = gpGlobals->time + 0.1;
	}
	else
	{
		for (i = 0; i < m_iBeam; i++)
		{
			UTIL_Remove( m_pBeam[i] );
		}
		m_flStartTime = gpGlobals->time;
		m_iBeam = 0;
		// pev->nextthink = gpGlobals->time;
		SetThink( NULL );
	}
}

void CTestMiniEffect::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetThink( &CTestMiniEffect::TestThink );
	pev->nextthink = gpGlobals->time + 0.1;
	m_flStartTime = gpGlobals->time;
}

class CEnvWarpBall : public CBaseEntity
{
public:
	void	Precache();
	void	Spawn() { Precache(); }
	void	Think();
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};


LINK_ENTITY_TO_CLASS( env_teleport, CEnvWarpBall );

// (this SDK already has env_warpball) LINK_ENTITY_TO_CLASS( env_warpball, CEnvWarpBall );

void CEnvWarpBall::Precache()
{
	PRECACHE_MODEL( "sprites/lgtning.spr" );
	PRECACHE_MODEL( "sprites/c-tele1.spr" );
	PRECACHE_MODEL( "sprites/XFlare1.spr" );
	PRECACHE_SOUND( "debris/beamstart2.wav" );
	PRECACHE_SOUND( "debris/beamstart7.wav" );
}

void CEnvWarpBall::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int iTimes = 0;
	int iDrawn = 0;
	TraceResult tr;
	Vector vecDest;
	CBeam *pBeam;
	while (iDrawn<pev->frags && iTimes<(pev->frags * 3)) // try to draw <frags> beams, but give up after 3x<frags> tries.
	{
		vecDest = pev->health * (Vector(RANDOM_FLOAT(-1,1), RANDOM_FLOAT(-1,1), RANDOM_FLOAT(-1,1)).Normalize());
		UTIL_TraceLine( pev->origin, pev->origin + vecDest, ignore_monsters, NULL, &tr);
		if (tr.flFraction != 1.0)
		{
			// we hit something.
			iDrawn++;
			pBeam = CBeam::BeamCreate("sprites/lgtning.spr",200);
			pBeam->PointsInit( pev->origin, tr.vecEndPos );
			pBeam->SetColor( 197, 243, 169 );
			pBeam->SetNoise( 65 );
			pBeam->SetBrightness( 150 );
			pBeam->SetWidth( 18 );
			pBeam->SetScrollRate( 35 );
			pBeam->SetThink(&CBeam:: SUB_Remove );
			//pBeam->RB_SetNextThink( this,  1 );
//			pBeam->pev->nextthink = 1;
			pBeam->pev->nextthink = gpGlobals->time + 1;

		}
		iTimes++;
	}
	EMIT_SOUND( edict(), CHAN_BODY, "debris/beamstart2.wav", 1, ATTN_NORM );

	CSprite *pSpr = RB_SpriteCreate( "sprites/c-tele1.spr", pev->origin, TRUE );
	pSpr->AnimateAndDie( 10 );
	pSpr->SetTransparency(kRenderGlow,  77, 210, 130,  255, kRenderFxNoDissipation);

	pSpr = RB_SpriteCreate( "sprites/XFlare1.spr", pev->origin, TRUE );
	pSpr->AnimateAndDie( 10 );
	pSpr->SetTransparency(kRenderGlow,  184, 250, 214,  255, kRenderFxNoDissipation);

	if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
	{		
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
			WRITE_SHORT(0);
			WRITE_BYTE(0);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_SHORT(iDefaultTeleportWave);
		MESSAGE_END();
			
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
			WRITE_SHORT(0);
			WRITE_BYTE(0);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_SHORT(iDefaultTeleportWave2);
		MESSAGE_END();

		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
			WRITE_SHORT(0);
			WRITE_BYTE(0);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_SHORT(iDefaultTeleportWave3);
		MESSAGE_END();
	}

	RB_SetNextThink( this,  0.5 );
//old code
//	pev->nextthink = gpGlobals->time + 0.1;
}

void CEnvWarpBall::Think()
{
	EMIT_SOUND( edict(), CHAN_ITEM, "debris/beamstart7.wav", 1, ATTN_NORM );
	SUB_UseTargets( this, USE_TOGGLE, 0);
}

class CEnvSky : public CBaseEntity
{
public:
	void Activate();
//	void DesiredAction();

	void Spawn();

	void  Use ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT Think();
};

void CEnvSky :: Activate ()
{
	/*
//	UTIL_DesiredAction( this );
	pev->effects |= EF_NODRAW;
	pev->nextthink = gpGlobals->time + 1.0;
	*/
}

// PrimeXT's renderer (the client's) draws the 3D sky from the entity marked as its sky
// camera; EF_MERGE_VISIBILITY makes the engine send it and what it sees
#define RB_EF_SKYCAMERA			( 1 << 9 )
#define RB_EF_MERGE_VISIBILITY	( 1 << 29 )

void CEnvSky :: Spawn ()
{
	PRECACHE_MODEL( "sprites/null.spr" );
	SET_MODEL( ENT( pev ), "sprites/null.spr" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->effects &= ~EF_NODRAW;
	pev->effects |= RB_EF_SKYCAMERA | RB_EF_MERGE_VISIBILITY;

	SetThink (&CEnvSky::Think);
	pev->nextthink = gpGlobals->time + 1.0;
}

void CEnvSky :: Think ()
{

	MESSAGE_BEGIN(MSG_BROADCAST, gmsgSetSky, NULL);
		WRITE_BYTE(1); // mode
		WRITE_COORD(pev->origin.x); // view position
		WRITE_COORD(pev->origin.y);
		WRITE_COORD(pev->origin.z);
	MESSAGE_END();
	
	//AJH scale of the skybox 1/x (0=infinitly large/far away = no parallax)
		//No parallax is the default behaviour. FGD's can set a new default.
		//WRITE_BYTE(pev->frags);

		//WRITE_BYTE(ENTINDEX(edict()));

	pev->nextthink = gpGlobals->time + 1.0;
}

void CEnvSky :: Use ( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	ALERT(at_console, "Env_Sky is Used!\n");

	//DesiredAction();
	Think();
}


LINK_ENTITY_TO_CLASS( env_sky, CEnvSky );

class CEnvModel : public CBaseAnimating
{
public://move it to public, so that it can be access by another class
	void Spawn();
	void Precache();
	void EXPORT Think();
	void KeyValue( KeyValueData *pkvd );
	STATE GetState();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void SetSequence();

	string_t m_iszSequence_On;
	string_t m_iszSequence_Off; 
	int m_iAction_On;
	int m_iAction_Off;

	//SysOp- New
	bool VisionCheck();
	bool CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen);

	bool m_CeIsRope;
	bool m_bDoRealLOD;
};

TYPEDESCRIPTION CEnvModel::m_SaveData[] =
{
	DEFINE_FIELD( CEnvModel, m_iszSequence_On, FIELD_STRING ),
	DEFINE_FIELD( CEnvModel, m_iszSequence_Off, FIELD_STRING ),
	DEFINE_FIELD( CEnvModel, m_iAction_On, FIELD_INTEGER ),
	DEFINE_FIELD( CEnvModel, m_iAction_Off, FIELD_INTEGER ),
	DEFINE_FIELD( CEnvModel, m_CeIsRope, FIELD_BOOLEAN ),
	DEFINE_FIELD( CEnvModel, m_bDoRealLOD, FIELD_BOOLEAN )
};


IMPLEMENT_SAVERESTORE( CEnvModel, CBaseAnimating );

// (this SDK already has env_model) LINK_ENTITY_TO_CLASS( env_model, CEnvModel );

LINK_ENTITY_TO_CLASS( env_custom_model, CEnvModel );


LINK_ENTITY_TO_CLASS( mi_model_static, CEnvModel );

LINK_ENTITY_TO_CLASS( mi_model, CEnvModel );


LINK_ENTITY_TO_CLASS( prop_palm01, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_palm02, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_bush01, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_bush02, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_fern01, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_pipe, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_pipe_long, CEnvModel );

LINK_ENTITY_TO_CLASS( prop_pipeT, CEnvModel );

void CEnvModel::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iszSequence_On"))
	{
		m_iszSequence_On = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszSequence_Off"))
	{
		m_iszSequence_Off = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iAction_On"))
	{
		m_iAction_On = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iAction_Off"))
	{
		m_iAction_Off = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
	{
		CBaseAnimating::KeyValue( pkvd );
	}
}

void CEnvModel :: Spawn()
{
	Precache();

	SET_MODEL( ENT(pev), STRING(pev->model) );
//	UTIL_SetModel( ENT(pev), STRING(pev->model) );

	UTIL_SetOrigin(pev, pev->origin);

	if (pev->spawnflags & SF_ENVMODEL_SOLID)
	{
		pev->solid = SOLID_SLIDEBOX;
		UTIL_SetSize(pev, Vector(-10, -10, -10), Vector(10, 10, 10));	//LRCT
	}

	if (pev->spawnflags & SF_ENVMODEL_DROPTOFLOOR)
	{
		pev->origin.z += 1;
		DROP_TO_FLOOR ( ENT(pev) );
	}

	SetBoneController( 0, 0 );
	SetBoneController( 1, 0 );

	SetSequence();

	//Sys: All env_models now using FAKE LOD, unless the mapper don't want it.
	
	if (!(pev->spawnflags & SF_DONTUSELOD))//si no tiene NO usar lod = Usa LOD
	{			
		pev->effects |= EF_NODRAW;//hide it by def

		//EDIT: this it's really stupid
		pev->rendermode = kRenderTransTexture;//this is needed? YEP
		pev->renderamt = 0;//dont draw
	}

	//sys shadow hack test
	pev->renderfx = 255;

	if (m_CeIsRope)
	{
		if (pev->skin == 4)//random
		{
			switch (RANDOM_LONG(0,3))
			{
				case 0: pev->skin = 0; break;//black
				case 1: pev->skin = 1; break;//green
				case 2: pev->skin = 2; break;//red
				case 3: pev->skin = 3; break;//blue
			}
		}	
		
		pev->origin.z -= 0.1;// move it down to prevent the cable get stucked in world

		pev->framerate = RANDOM_LONG(0.5,2);//move the cables at random velocities
	}

	if ( FClassnameIs( pev, "prop_palm01" ) || FClassnameIs( pev, "prop_palm02" ) || FClassnameIs( pev, "prop_palmC01" ) || FClassnameIs( pev, "prop_fern01" ) || FClassnameIs( pev, "prop_bush01" ) || FClassnameIs( pev, "prop_bush02" ))
	{
		pev->angles.y = RANDOM_LONG(0,360);
		m_bDoRealLOD = TRUE;
	}

	pev->nextthink = 0.1;
}

void CEnvModel::Think()
{
	if (pev->spawnflags & SF_CREATELIGHT)
	{
		Vector vecSrc = pev->origin ;

		//edit: only create light if the player can see the model. If don't check fov is used, well draw it
		if (pev->spawnflags & SF_DONTCHECK_FOV)
		{
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
				WRITE_BYTE(TE_DLIGHT);
				WRITE_COORD(vecSrc.x);	// X
				WRITE_COORD(vecSrc.y);	// Y
				WRITE_COORD(vecSrc.z);	// Z
				WRITE_BYTE( pev->scale );		// noise is radius * 0.1 -12
				WRITE_BYTE( pev->rendercolor.x );		// r
				WRITE_BYTE( pev->rendercolor.y );		// g
				WRITE_BYTE( pev->rendercolor.z );		// b
				WRITE_BYTE( 0 );		// time * 10
				WRITE_BYTE( 0 );		// decay * 0.1
			MESSAGE_END( );
		}
		else
		{
			if (VisionCheck())
			{
				MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
					WRITE_BYTE(TE_DLIGHT);
					WRITE_COORD(vecSrc.x);	// X
					WRITE_COORD(vecSrc.y);	// Y
					WRITE_COORD(vecSrc.z);	// Z
					WRITE_BYTE( pev->scale );		// noise is radius * 0.1 -12
					WRITE_BYTE( pev->rendercolor.x );		// r
					WRITE_BYTE( pev->rendercolor.y );		// g
					WRITE_BYTE( pev->rendercolor.z );		// b
					WRITE_BYTE( 0 );		// time * 10
					WRITE_BYTE( 0 );		// decay * 0.1
				MESSAGE_END( );
			}
		}
	}

	int iTemp;

	StudioFrameAdvance ( ); // set m_fSequenceFinished if necessary

	if (m_fSequenceFinished && !m_fSequenceLoops)
	{
		if (pev->spawnflags & SF_ENVMODEL_OFF)
			iTemp = m_iAction_Off;
		else
			iTemp = m_iAction_On;

		switch (iTemp)
		{
		case 2: // change state
			if (pev->spawnflags & SF_ENVMODEL_OFF)
				pev->spawnflags &= ~SF_ENVMODEL_OFF;
			else
				pev->spawnflags |= SF_ENVMODEL_OFF;
			SetSequence();
			break;
		default: //remain frozen
			return;
		}
	}

	if ( CVAR_GET_FLOAT( "cl_drawprops" ) == 0 )
	{
		pev->effects |= EF_NODRAW;//hide
	}
	else
	{
		if (!(pev->spawnflags & SF_DONTCHECK_FOV))//check fov
		{
			if (VisionCheck())//can we see the model?
			{
				pev->effects &= ~EF_NODRAW;//ok, draw it
			}
			else
			{
				pev->effects |= EF_NODRAW;//hide it
			}
		}

		//MAKE FAKE Level Of Detail
		//if the model its too far away... let's hide it
		CBaseEntity *pEntity = NULL;
	
//PERFORMANCE FIX: This func it's too slow! Let's check only if we can see the player
//		while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 9999 )) != NULL) 
		while ((pEntity = UTIL_FindEntityByClassname(pEntity, "player")) != NULL) 
		{
			if ( pEntity->IsPlayer() )//this is stupid because only are looking for the player, yes, you know...
			{
				float flDist = (pEntity->Center() - pev->origin).Length();

				if (!(pev->spawnflags & SF_DONTUSELOD))//si no tiene NO usar lod = Usa LOD
				{
					if (pev->spawnflags & SF_USELOD_HIGH)//demasiado LOD
					{
						if ( flDist >= 300)
						pev->effects |= EF_NODRAW;//hide
					
						if (flDist >= 300)//mÃ¡s rapido
							pev->renderamt = 0;

						else if (flDist >= 295)
								pev->renderamt = 10;
						else if (flDist >= 290)
								pev->renderamt = 20;
						else if (flDist >= 285)
								pev->renderamt = 30;
						else if (flDist >= 280)
								pev->renderamt = 40;
						else if (flDist >= 275)
								pev->renderamt = 50;
						else if (flDist >= 270)
								pev->renderamt = 60;
						else if (flDist >= 265)
								pev->renderamt = 70;
						else if (flDist >= 260)
								pev->renderamt = 80;
						else if (flDist >= 255)
								pev->renderamt = 90;
						else if (flDist >= 250)
								pev->renderamt = 100;
						else if (flDist >= 245)
								pev->renderamt = 110;
						else if (flDist >= 240)
								pev->renderamt = 120;
						else if (flDist >= 235)
								pev->renderamt = 130;
						else if (flDist >= 230)
								pev->renderamt = 140;
						else if (flDist >= 225)
								pev->renderamt = 150;
						else if (flDist >= 220)
								pev->renderamt = 160;
						else if (flDist >= 215)
								pev->renderamt = 170;
						else if (flDist >= 210)
								pev->renderamt = 180;
						else if (flDist >= 200)
								pev->renderamt = 190;
						else if (flDist >= 195)
								pev->renderamt = 200;
						else if (flDist >= 190)
								pev->renderamt = 210;
						else if (flDist >= 185)
								pev->renderamt = 220;
						else if (flDist >= 180)
								pev->renderamt = 230;
						else if (flDist >= 175)
								pev->renderamt = 240;
						else
								pev->renderamt = 255;
					}
					else if (pev->spawnflags & SF_USELOD_LOW)//poco LOD
					{
						if ( flDist >= 900)
						pev->effects |= EF_NODRAW;//hide
					
						if (flDist >= 900)
							pev->renderamt = 0;

						else if (flDist >= 890)
								pev->renderamt = 10;
						else if (flDist >= 880)
								pev->renderamt = 20;
						else if (flDist >= 870)
								pev->renderamt = 30;
						else if (flDist >= 860)
								pev->renderamt = 40;
						else if (flDist >= 850)
								pev->renderamt = 50;
						else if (flDist >= 840)
								pev->renderamt = 60;
						else if (flDist >= 830)
								pev->renderamt = 70;
						else if (flDist >= 820)
								pev->renderamt = 80;
						else if (flDist >= 810)
								pev->renderamt = 90;
						else if (flDist >= 800)
								pev->renderamt = 100;
						else if (flDist >= 790)
								pev->renderamt = 110;
						else if (flDist >= 780)
								pev->renderamt = 120;
						else if (flDist >= 770)
								pev->renderamt = 130;
						else if (flDist >= 760)
								pev->renderamt = 140;
						else if (flDist >= 750)
								pev->renderamt = 150;
						else if (flDist >= 740)
								pev->renderamt = 160;
						else if (flDist >= 730)
								pev->renderamt = 170;
						else if (flDist >= 720)
								pev->renderamt = 180;
						else if (flDist >= 710)
								pev->renderamt = 190;
						else if (flDist >= 700)
								pev->renderamt = 200;
						else if (flDist >= 690)
								pev->renderamt = 210;
						else if (flDist >= 680)
								pev->renderamt = 220;
						else if (flDist >= 670)
								pev->renderamt = 230;
						else if (flDist >= 660)
								pev->renderamt = 240;
						else
								pev->renderamt = 255;
					}
					else//normal LOD
					{
						if ( flDist >= 500)//900 it's too larger... using 500
						pev->effects |= EF_NODRAW;//hide
				
						if (flDist >= 500)
							pev->renderamt = 0;

						else if (flDist >= 490)
								pev->renderamt = 10;
						else if (flDist >= 480)
								pev->renderamt = 20;
						else if (flDist >= 470)
								pev->renderamt = 30;
						else if (flDist >= 460)
								pev->renderamt = 40;
						else if (flDist >= 450)
								pev->renderamt = 50;
						else if (flDist >= 440)
								pev->renderamt = 60;
						else if (flDist >= 430)
								pev->renderamt = 70;
						else if (flDist >= 420)
								pev->renderamt = 80;
						else if (flDist >= 410)
								pev->renderamt = 90;
						else if (flDist >= 400)
								pev->renderamt = 100;
						else if (flDist >= 390)
								pev->renderamt = 110;
						else if (flDist >= 380)
								pev->renderamt = 120;
						else if (flDist >= 370)
								pev->renderamt = 130;
						else if (flDist >= 360)
								pev->renderamt = 140;
						else if (flDist >= 350)
								pev->renderamt = 150;
						else if (flDist >= 340)
								pev->renderamt = 160;
						else if (flDist >= 330)
								pev->renderamt = 170;
						else if (flDist >= 320)
								pev->renderamt = 180;
						else if (flDist >= 310)
								pev->renderamt = 190;
						else if (flDist >= 300)
								pev->renderamt = 200;
						else if (flDist >= 290)
								pev->renderamt = 210;
						else if (flDist >= 280)
								pev->renderamt = 220;
						else if (flDist >= 270)
								pev->renderamt = 230;
						else if (flDist >= 260)
								pev->renderamt = 240;
						else
								pev->renderamt = 255;
					}
									
					//using a prop model. it's doesn't use any custom lod feature, just normal
					//run the optimizations here
					if(m_bDoRealLOD)
					{
						if (flDist >= 1000)
							pev->body = 2;
						else if (flDist >= 500)
							pev->body = 1;
						else
							pev->body = 0;
						
						//draw it, no matter why (VisionCheck() will override this)
						pev->renderamt = 255;	
						pev->effects &= ~EF_NODRAW;
					}
				}//eo cvar check
			}//eo is player
		}//eo while
	}//eo cvar check
						
	pev->nextthink = 0.1;
}

void CEnvModel::Precache()
{
	PRECACHE_MODEL( (char *)STRING(pev->model) );
}

STATE CEnvModel::GetState()
{
	if (pev->spawnflags & SF_ENVMODEL_OFF)
		return STATE_OFF;
	else
		return STATE_ON;
}

void CEnvModel::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (ShouldToggle(useType, !(pev->spawnflags & SF_ENVMODEL_OFF)))
	{
		if (pev->spawnflags & SF_ENVMODEL_OFF)
			pev->spawnflags &= ~SF_ENVMODEL_OFF;
		else
			pev->spawnflags |= SF_ENVMODEL_OFF;

		SetSequence();
	//	RB_SetNextThink( this,  0.1 );
		pev->nextthink = 0.1;
	}
}

void CEnvModel :: SetSequence()
{
	int iszSeq;

	if (pev->spawnflags & SF_ENVMODEL_OFF)
		iszSeq = m_iszSequence_Off;
	else
		iszSeq = m_iszSequence_On;

	if (!iszSeq)
		return;
	pev->sequence = LookupSequence( STRING( iszSeq ));

	if (pev->sequence == -1)
	{
		if (pev->targetname)
			ALERT( at_error, "env_model %s: unknown sequence \"%s\"\n", STRING( pev->targetname ), STRING( iszSeq ));
		else
			ALERT( at_error, "env_model: unknown sequence \"%s\"\n", STRING( pev->targetname ), STRING( iszSeq ));
		pev->sequence = 0;
	}

	pev->frame = 0;
	ResetSequenceInfo( );

	if (pev->spawnflags & SF_ENVMODEL_OFF)
	{
		if (m_iAction_Off == 1)
			m_fSequenceLoops = 1;
		else
			m_fSequenceLoops = 0;
	}
	else
	{
		if (m_iAction_On == 1)
			m_fSequenceLoops = 1;
		else
			m_fSequenceLoops = 0;
	}
}

bool CEnvModel :: VisionCheck()
{											
	CBaseEntity *pLooker;
	if (pev->netname)
	{
		pLooker = UTIL_FindEntityByTargetname(NULL, STRING(pev->netname));
		while (pLooker!=NULL)
		{
			if (!(pev->spawnflags & SF_ONSIGHT_STATECHECK) || (pev->spawnflags & SF_ONSIGHT_STATECHECK && pLooker->RB_State()!=STATE_OFF)){

				CBaseEntity *pSeen;
				if (pev->message)
				{
					pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
					if (!pSeen)
					{
						// must be a classname.
						pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));

						while (pSeen != NULL)
						{
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
						}
					}
					else
					{
						while (pSeen != NULL){
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
						}
					}
				}
				else{
					if (CanSee(pLooker, this))
						return TRUE;
				}
			}
			pLooker = UTIL_FindEntityByTargetname(pLooker, STRING(pev->netname));
		}
		return FALSE;
	}
	else
	{
		pLooker = UTIL_FindEntityByClassname(NULL, "player");
		if (!pLooker)
		{
			return FALSE;
		}
		CBaseEntity *pSeen;
		if (pev->message)
			pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
		else
			return CanSee(pLooker, this);

		if (!pSeen){
		// must be a classname.
			pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
		else{
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
	}
}

bool CEnvModel :: CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen)
{
	if (pev->frags && (pLooker->pev->origin - pSeen->pev->origin).Length() > pev->frags)
		return FALSE;

	if (pev->max_health < 360)
	{
		Vector2D	vec2LOS;
		float	flDot;
		float flComp = pev->health;
		UTIL_MakeVectors ( pLooker->pev->angles );
		vec2LOS = ( pSeen->pev->origin - pLooker->pev->origin ).Make2D();
		vec2LOS = vec2LOS.Normalize();
		flDot = DotProduct (vec2LOS , gpGlobals->v_forward.Make2D() );
		if ( pev->max_health == -1 )
		{
			CBaseMonster *pMonst = pLooker->MyMonsterPointer();
			if (pMonst)
				flComp = pMonst->m_flFieldOfView;
			else
				return FALSE; // not a monster, can't use M-M-M-MonsterVision
		}
		if (flDot <= flComp)
			return FALSE;
	}

	//si no tiene NO LINE OF SIGHT, entonces tiene

	/*
	TraceResult tr;
	UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
	
	if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
		return FALSE;
	*/

	return TRUE;
}

class CPropCableNormal : public CEnvModel
{
public:
	void Spawn();
	void Precache();
};

LINK_ENTITY_TO_CLASS( prop_cable, CPropCableNormal );

void CPropCableNormal :: Spawn()//this function overrides the normal EnvModel :: Spawn() func
{
	Precache();
	SET_MODEL(ENT(pev), "models/props/prop_cable.mdl");

	UTIL_SetOrigin(pev, pev->origin);

	m_CeIsRope = TRUE;

	pev->spawnflags |= SF_DONTUSELOD;//dont use lod
	pev->spawnflags |= SF_DONTCHECK_FOV;//dont check field of view

	CEnvModel :: Spawn();
}

void CPropCableNormal::Precache()
{
	PRECACHE_MODEL("models/props/prop_cable.mdl");
}

class CPropCableSmall : public CEnvModel
{
public:
	void Spawn();
	void Precache();
};

LINK_ENTITY_TO_CLASS( prop_cable_small, CPropCableSmall );

void CPropCableSmall :: Spawn()//this function overrides the normal EnvModel :: Spawn() func
{
	Precache();
	SET_MODEL(ENT(pev), "models/props/prop_cable_small.mdl");

	UTIL_SetOrigin(pev, pev->origin);

	m_CeIsRope = TRUE;

	pev->spawnflags |= SF_DONTUSELOD;//dont use lod
	pev->spawnflags |= SF_DONTCHECK_FOV;//dont check field of view

	CEnvModel :: Spawn();
}

void CPropCableSmall::Precache()
{
	PRECACHE_MODEL("models/props/prop_cable_small.mdl");
}

class CPropBugs : public CEnvModel
{
public:
	void Spawn();
	void Precache();
};

LINK_ENTITY_TO_CLASS( prop_bugs, CPropBugs );

void CPropBugs :: Spawn()//this function overrides the normal EnvModel :: Spawn() func
{
	Precache();
	SET_MODEL(ENT(pev), "models/props/prop_bugs.mdl");

	UTIL_SetOrigin(pev, pev->origin);

	pev->spawnflags |= SF_DONTUSELOD;//dont use lod
	pev->spawnflags |= SF_DONTCHECK_FOV;//dont check field of view

	CEnvModel :: Spawn();
}

void CPropBugs::Precache()
{
	PRECACHE_MODEL("models/props/prop_bugs.mdl");
}

class CPropDoor : public CBaseAnimating
{
public:
	void 	Spawn();    
	void 	Precache() { PRECACHE_MODEL ( "models/door.mdl" ); }
	void 	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void EXPORT OpenDoor();
	int m_iHandle;	
	int ObjectCaps(){ return FCAP_IMPULSE_USE;}

	STATE	m_iState;
	virtual STATE GetState() { return m_iState; };
		
	void SetObjectCollisionBox()
	{
		pev->absmin = pev->origin + Vector( -80, -80, 0 );
		pev->absmax = pev->origin + Vector( 80, 80, 0 );
	}
};


LINK_ENTITY_TO_CLASS( prop_door, CPropDoor );

void CPropDoor :: Spawn( )
{
	Precache( );

	SET_MODEL(ENT(pev), "models/door.mdl" );
/*
	pev->mins.x = 5;
	pev->mins.y = -55;
	pev->mins.z = -5;

	pev->maxs.x = 53;
	pev->maxs.y = 53;
	pev->maxs.z = 7;
*/
//	UTIL_SetSize( pev, Vector(5,55,0), Vector(53,53,0));
	//UTIL_SetSize( pev, pev->mins, pev->maxs);
	UTIL_SetSize( pev, Vector(-80, -80, 0), Vector(-80, -80, 0));
	//bsp?
	pev->solid		= SOLID_BBOX;//solid not
	pev->movetype	= MOVETYPE_NONE; //MOVETYPE_NOCLIP; 

	UTIL_SetOrigin( pev, pev->origin );

	SetBoneController( 0, 0 );
}

void CPropDoor :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	SetThink(&CPropDoor::OpenDoor);
	pev->nextthink = gpGlobals->time + 0.1;
}

void CPropDoor :: OpenDoor()
{
	if(!pev->impulse)
	{
		pev->angles.y += 0.9;//this control the spped? 0.8
		m_iState = STATE_TURN_ON;
		if(pev->angles.y >= 90)
		{
			SetThink(NULL);

			pev->frags = 0;
			m_iState = STATE_ON;
			pev->impulse = 1;//door is opened
		}
	}
	else
	{
		m_iState = STATE_TURN_OFF;
		pev->angles.y -= 0.9;
		if(pev->angles.y <= 0)
		{
			m_iState = STATE_OFF;
			SetThink(NULL);
			pev->frags = 0;
			pev->impulse = 0;//door is closed
		}
	}

	if(!pev->frags)
	{
          	m_iHandle -= 3;
		if(m_iHandle <= -70) pev->frags = 1;
	}
	else if(pev->frags == 1)
	{
		m_iHandle += 3;
		if(m_iHandle >= 0) pev->frags = 2;
	}
	SetBoneController( 0, -m_iHandle);
//	SetBoneController( 0, m_iHandle);
	pev->nextthink = gpGlobals->time + 0.01;
}

void CRainSettings::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype	= MOVETYPE_NONE;
	pev->effects |= EF_NODRAW;
}

void CRainSettings::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_flDistance"))
	{
		Rain_Distance = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iMode"))
	{
		Rain_Mode = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else	
	{
		CBaseEntity::KeyValue( pkvd );
	}
}


LINK_ENTITY_TO_CLASS( rain_settings, CRainSettings );

TYPEDESCRIPTION	CRainSettings::m_SaveData[] = 
{
	DEFINE_FIELD( CRainSettings, Rain_Distance, FIELD_FLOAT ),
	DEFINE_FIELD( CRainSettings, Rain_Mode, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CRainSettings, CBaseEntity );

void CRainModify::Spawn()
{
	pev->solid = SOLID_NOT;
	pev->movetype	= MOVETYPE_NONE;
	pev->effects |= EF_NODRAW;

	if (FStringNull(pev->targetname))
		pev->spawnflags |= 1;
}

void CRainModify::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iDripsPerSecond"))
	{
		Rain_Drips = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flWindX"))
	{
		Rain_windX = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flWindY"))
	{
		Rain_windY = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flRandX"))
	{
		Rain_randX = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flRandY"))
	{
		Rain_randY = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_flTime"))
	{
		fadeTime = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else	
	{
		CBaseEntity::KeyValue( pkvd );
	}
}

void CRainModify::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (pev->spawnflags & 1)
		return; // constant

	if (gpGlobals->deathmatch)
	{
		ALERT(at_console, "Rain error: only static rain in multiplayer\n");
		return; // not in multiplayer
	}

	CBasePlayer *pPlayer;
	pPlayer = (CBasePlayer *)CBaseEntity::Instance(g_engfuncs.pfnPEntityOfEntIndex(1));

	if (fadeTime)
	{ // write to 'ideal' settings
		RB_PlayerData( pPlayer ).Rain_ideal_dripsPerSecond = Rain_Drips;
		RB_PlayerData( pPlayer ).Rain_ideal_randX = Rain_randX;
		RB_PlayerData( pPlayer ).Rain_ideal_randY = Rain_randY;
		RB_PlayerData( pPlayer ).Rain_ideal_windX = Rain_windX;
		RB_PlayerData( pPlayer ).Rain_ideal_windY = Rain_windY;

		RB_PlayerData( pPlayer ).Rain_endFade = gpGlobals->time + fadeTime;
		RB_PlayerData( pPlayer ).Rain_nextFadeUpdate = gpGlobals->time + 1;
	}
	else
	{
		RB_PlayerData( pPlayer ).Rain_dripsPerSecond = Rain_Drips;
		RB_PlayerData( pPlayer ).Rain_randX = Rain_randX;
		RB_PlayerData( pPlayer ).Rain_randY = Rain_randY;
		RB_PlayerData( pPlayer ).Rain_windX = Rain_windX;
		RB_PlayerData( pPlayer ).Rain_windY = Rain_windY;

		RB_PlayerData( pPlayer ).Rain_needsUpdate = 1;
	}
}


LINK_ENTITY_TO_CLASS( rain_modify, CRainModify );

TYPEDESCRIPTION	CRainModify::m_SaveData[] = 
{
	DEFINE_FIELD( CRainModify, fadeTime, FIELD_FLOAT ),
	DEFINE_FIELD( CRainModify, Rain_Drips, FIELD_INTEGER ),
	DEFINE_FIELD( CRainModify, Rain_randX, FIELD_FLOAT ),
	DEFINE_FIELD( CRainModify, Rain_randY, FIELD_FLOAT ),
	DEFINE_FIELD( CRainModify, Rain_windX, FIELD_FLOAT ),
	DEFINE_FIELD( CRainModify, Rain_windY, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CRainModify, CBaseEntity );


//==================== from REBIRTH bmodels.cpp ====================
class CFuncCollideWall : public CFuncWall
{
public:
	void	Spawn();
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void	TurnOff();
	void	TurnOn();
	bool	IsOn();
	
	// Overridden takedamage
//	virtual TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo );
	
	TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo );
	
	void Touch( CBaseEntity *pOther );
	void EXPORT Think();
};


LINK_ENTITY_TO_CLASS( func_collision, CFuncCollideWall );

void CFuncCollideWall :: Spawn()
{
	CFuncWall::Spawn();

	pev->takedamage = DAMAGE_YES;
	pev->health			= 9999999;//bit of hack...

	if ( pev->spawnflags & SF_WALL_START_OFF )
		TurnOff();
				
	SetThink (&CFuncCollideWall::Think);
	pev->nextthink = gpGlobals->time + 0.01;
	SetTouch (&CFuncCollideWall::Touch);
	pev->nextthink = gpGlobals->time + 0.01;
}

void CFuncCollideWall :: TurnOff()
{
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	pev->takedamage = DAMAGE_NO;
	pev->health			= 0;
	UTIL_SetOrigin( pev, pev->origin );
}

void CFuncCollideWall :: TurnOn()
{
	pev->solid = SOLID_BSP;
	pev->effects &= ~EF_NODRAW;
	UTIL_SetOrigin( pev, pev->origin );
}

bool CFuncCollideWall :: IsOn()
{
	if ( pev->solid == SOLID_NOT )
		return FALSE;
	return TRUE;
}

void CFuncCollideWall :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int status = IsOn();

	if ( ShouldToggle( useType, status ) )
	{
		if ( status )
			TurnOff();
		else
			TurnOn();
	}
}

void CFuncCollideWall::Touch( CBaseEntity *pOther )
{
	if ( pOther && (pOther->IsPlayer() || (pOther->pev->flags & FL_MONSTER)) )
	{
		ALERT ( at_notice, "pOther && (pOther->IsPlayer() || (pOther->pev->flags & FL_MONSTER\n");
		
		if (pev->spawnflags & SF_DONTCOLLIDE)// not collidable
		{
			pev->solid = SOLID_NOT;
			pev->nextthink = gpGlobals->time + 0.01;

			return;
		}
	}
}

void CFuncCollideWall::Think()
{
	ALERT ( at_notice, "Think()\n");
	
	if (pev->spawnflags & SF_DONTCOLLIDE)// not collidable
	{
		pev->solid = SOLID_BSP;//send solidify and return
		pev->nextthink = gpGlobals->time + 0.01;

		return;
	}
}

TakeDamageResult CFuncCollideWall :: TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo )
{
	float flDamage = rbDamageInfo.damage; int bitsDamageType = rbDamageInfo.type; (void)flDamage; (void)bitsDamageType;
	ALERT ( at_notice, "TakeDamage()\n");

	TraceResult trace = UTIL_GetGlobalTrace( );

//== 1) //metal
//== 5) //wood
//== 5) //water
//== -1/0) //not defined (default concrete)

	float flVolume = RANDOM_FLOAT ( 0.7 , 1.0 );//random volume range
	bool	b_CanMakeParticles = TRUE;

	if ( CVAR_GET_FLOAT( "r_paintball" ) == 0 )
	if ( CVAR_GET_FLOAT( "cl_wallpuff" ) >= 1 )
	{			
		if (pev->frags == 1) //metal
		{								
			UTIL_Ricochet( trace.vecEndPos, 0.5 );

			switch ( RANDOM_LONG(0,2) )
			{
				case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
			}

			if (RANDOM_LONG( 0, 99 ) < 40)
			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 500 );//chispas

			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 9, 5, 5, 100 );//puntos
			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 20 );//chispas
												
			b_CanMakeParticles = FALSE;
		}
		if (pev->frags == 5) //wood
		{
			switch ( RANDOM_LONG(0,2) )
			{
				case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood1.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood2.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood3.wav", flVolume, ATTN_NORM, 0, 100); break;
			}
		}
		else if (pev->frags == 6) //water
		{
			switch ( RANDOM_LONG(0,2) )
			{
				case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/water1.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/water2.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/water3.wav", flVolume, ATTN_NORM, 0, 100); break;
			}
		}
		else if (pev->frags == 7) //gas canister
		{
			switch ( RANDOM_LONG(0,1) )
			{
				case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/gascan1.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/gascan2.wav", flVolume, ATTN_NORM, 0, 100); break;
			}
		}

		else
		{
			switch ( RANDOM_LONG(0,2) )
			{
				case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
				case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
			}
		}	
		
		if (b_CanMakeParticles)
		{
			if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
			{
				MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
					WRITE_SHORT(0);
					WRITE_BYTE(0);
					WRITE_COORD( trace.vecEndPos.x );
					WRITE_COORD( trace.vecEndPos.y );
					WRITE_COORD( trace.vecEndPos.z );
					WRITE_COORD( 0 );
					WRITE_COORD( 0 );
					WRITE_COORD( 0 );
					if (pev->frags == 5) //wood
					WRITE_SHORT(iDefaultHitWood1);
					else if (pev->frags == 6) //water
					WRITE_SHORT(iDefaultWaterSplash);
					else if (pev->frags == 7) //gas canister
					WRITE_SHORT(iDefaultGasCanister);
					else
					WRITE_SHORT(iDefaultWallSmoke);
				MESSAGE_END();
			}
		}
	}//eo cvar check
	return TakeDamageResult().SetTookDamageToHealth();
}

class CFuncWallDetail : public CFuncWall
{
public:
	void	Spawn();
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void	TurnOff();
	void	TurnOn();
	bool	IsOn();

	//
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];
	//
		
	void KeyValue( KeyValueData *pkvd );
	void EXPORT Think();

	string_t m_iszWallLow;
	string_t m_iszWallNormal;
	string_t m_iszWallDetail; 
};


LINK_ENTITY_TO_CLASS( func_wall_detail, CFuncWallDetail );

TYPEDESCRIPTION CFuncWallDetail::m_SaveData[] =
{
	DEFINE_FIELD( CFuncWallDetail, m_iszWallLow, FIELD_STRING ),
	DEFINE_FIELD( CFuncWallDetail, m_iszWallNormal, FIELD_STRING ),//letras
	DEFINE_FIELD( CFuncWallDetail, m_iszWallDetail, FIELD_STRING ),
};


IMPLEMENT_SAVERESTORE( CFuncWallDetail, CFuncWall );

void CFuncWallDetail::KeyValue( KeyValueData *pkvd )
{
	if (FStrEq(pkvd->szKeyName, "m_iszWallLow"))
	{
		m_iszWallLow = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszWallNormal"))
	{
		m_iszWallNormal = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "m_iszWallDetail"))
	{
		m_iszWallDetail = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
	{
		CFuncWall::KeyValue( pkvd );
	}
}

void CFuncWallDetail :: Spawn()
{
	CFuncWall::Spawn();
	if ( pev->spawnflags & SF_WALL_START_OFF )
		TurnOff();
		
	UTIL_SetOrigin(pev, pev->origin);		// set size and link into world
	UTIL_SetSize(pev, pev->mins, pev->maxs);

	SetThink (&CFuncWallDetail::Think);
	pev->nextthink = gpGlobals->time + 0.1;
}

void CFuncWallDetail::Think()
{
	//MAKE FAKE Level Of Detail
	CBaseEntity *pEntity = NULL;

    while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 9999 )) != NULL) 
	{
		if ( pEntity->IsPlayer() ) 
		{
			float flDist = (pEntity->Center() - pev->origin).Length();
							
			ALERT ( at_console, "flDist is: %f\n",flDist );

			if ( flDist >= 800)
			{
				//ALERT ( at_console, "m_iszWallNormal\n" );
				FireTargets( STRING(m_iszWallLow), this, this, USE_ON, 0 );//LOW
				FireTargets( STRING(m_iszWallNormal), this, this, USE_OFF, 0 );
				FireTargets( STRING(m_iszWallDetail), this, this, USE_OFF, 0 );
			}
			else if ( flDist >= 400)
			{
				//ALERT ( at_console, "m_iszWallLow\n" );
				FireTargets( STRING(m_iszWallLow), this, this, USE_OFF, 0 );
				FireTargets( STRING(m_iszWallNormal), this, this, USE_ON, 0 );//NORMAL
				FireTargets( STRING(m_iszWallDetail), this, this, USE_OFF, 0 );
			}
			else//detallado
			{
				//ALERT ( at_console, "m_iszWallDetail\n" );
				FireTargets( STRING(m_iszWallLow), this, this, USE_OFF, 0 );
				FireTargets( STRING(m_iszWallNormal), this, this, USE_OFF, 0 );
				FireTargets( STRING(m_iszWallDetail), this, this, USE_ON, 0 );//DETAILED
			}	
		}
	}

	pev->nextthink = gpGlobals->time + 0.1;
}

void CFuncWallDetail :: TurnOff()
{
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	UTIL_SetOrigin( pev, pev->origin );
}

void CFuncWallDetail :: TurnOn()
{
	pev->solid = SOLID_BSP;
	pev->effects &= ~EF_NODRAW;
	UTIL_SetOrigin( pev, pev->origin );
}

bool CFuncWallDetail :: IsOn()
{
	if ( pev->solid == SOLID_NOT )
		return FALSE;
	return TRUE;
}

void CFuncWallDetail :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int status = IsOn();

	if ( ShouldToggle( useType, status ) )
	{
		if ( status )
			TurnOff();
		else
			TurnOn();
	}
}

class CFuncShine : public CBaseEntity
{
public:
	void Spawn();
	void Precache();
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }//?

	void EXPORT ResumeThink();
	void EXPORT TurnOn();
	void EXPORT TurnOff();

	void SendData();

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	STATE GetState();
};

STATE CFuncShine::GetState()
{
	if (pev->spawnflags & SF_SHINE_ACTIVE)
	{
		return STATE_ON;
	}
	else
	{
		return STATE_OFF;
	}
}

void CFuncShine :: Spawn ()
{
	pev->solid = SOLID_NOT;// always solid_not 
	SET_MODEL( ENT(pev), STRING(pev->model) );
	pev->effects |= EF_NODRAW;

	if ( FStringNull( pev->targetname ))
	{
		pev->spawnflags |= SF_SHINE_ACTIVE;
		ALERT(at_console, "WARNING: CFuncShine :: Spawn, Can't find targetname.\n");
	}

	if (pev->spawnflags & SF_SHINE_ACTIVE)
	{
		ALERT (at_console, "CFuncShine Spawn in <ON> Mode\nNextthink in 0.5 Seconds\n");

		SetThink( &CFuncShine::TurnOn );
		pev->nextthink = gpGlobals->time + 0.5;
	}
}

void CFuncShine :: Precache ()
{
	// not that we actually need to precache it here, but we do need to make sure it exists
	PRECACHE_MODEL( (char*)STRING(pev->message) );

	if (pev->spawnflags & SF_SHINE_ACTIVE)
	{
		SetThink(&CFuncShine :: ResumeThink );

		pev->nextthink = 0.1;
	}
}

void CFuncShine :: TurnOn ()
{
	ALERT(at_console, "CFuncShine :: TurnOn, Current Time: %f\n", gpGlobals->time);

	pev->spawnflags |= SF_SHINE_ACTIVE;

	SendData();
}

void CFuncShine :: TurnOff ()
{
	ALERT(at_console, "CFuncShine :: TurnOff\n");
	SendData();
	ALERT(at_console, "CFuncShine :: RB_DontThink( this );\n");
	RB_DontThink( this );
}

void CFuncShine :: ResumeThink ()
{
	ALERT(at_console, "CFuncShine :: ResumeThink, Current Time: %f\n", gpGlobals->time);
	SetThink(&CFuncShine ::TurnOff);

	pev->nextthink = 0.1;
}

void CFuncShine :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (RB_ShouldToggle( useType, GetState() ))
	{
		if (pev->spawnflags & SF_SHINE_ACTIVE)
			TurnOff();
		else
			TurnOn();
	}
}

void CFuncShine :: SendData ( )
{
	ALERT(at_console, "CFuncShine :: SendData\n");
	
	MESSAGE_BEGIN(MSG_BROADCAST, gmsgAddShine, NULL);
		WRITE_BYTE(pev->scale);
		WRITE_BYTE(pev->renderamt);
		WRITE_COORD(pev->absmin.x + 2); // take off 2: mins values are padded, but we just want to hug the surface
		WRITE_COORD(pev->absmax.x - 2);
		WRITE_COORD(pev->absmin.y + 2);
		WRITE_COORD(pev->absmax.y - 2);
		WRITE_COORD(pev->absmin.z + 2);
		WRITE_STRING(STRING(pev->message));
	MESSAGE_END();
}


LINK_ENTITY_TO_CLASS( func_shine, CFuncShine );


//==================== from REBIRTH buttons.cpp ====================
class CFuncTButton : public CBaseToggle
{
public:

	void Spawn			();

	virtual void KeyValue	( KeyValueData *pkvd );
	virtual void Use		( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	void EXPORT BThink	();

	virtual int  ObjectCaps	()
	{ 
		return (CBaseToggle :: ObjectCaps() | FCAP_CONTINUOUS_USE) & ~FCAP_ACROSS_TRANSITION;
	}

	bool		m_bState;
	bool		b_in_use;
	float		f_on_time;
	float		f_off_time;
	float		f_starttime;
	float		f_lastacttime;
	edict_t		*last_owner;
	string_t	s_second_target;

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

	static	TYPEDESCRIPTION m_SaveData[];
};

TYPEDESCRIPTION CFuncTButton::m_SaveData[] =
{
	DEFINE_FIELD( CFuncTButton, m_bState, FIELD_BOOLEAN),
	DEFINE_FIELD( CFuncTButton, b_in_use, FIELD_BOOLEAN),
	DEFINE_FIELD( CFuncTButton, f_on_time, FIELD_FLOAT),
	DEFINE_FIELD( CFuncTButton, f_off_time, FIELD_FLOAT),
	DEFINE_FIELD( CFuncTButton, f_starttime, FIELD_FLOAT),//FIELD_TIME??
	DEFINE_FIELD( CFuncTButton, f_lastacttime, FIELD_FLOAT),//FIELD_TIME??
	DEFINE_FIELD( CFuncTButton, s_second_target, FIELD_STRING),
};


IMPLEMENT_SAVERESTORE( CFuncTButton, CBaseEntity );

void CFuncTButton::Spawn()
{
	/*

	 On est obligÃ© de mettre un solid_bbox au lieu d'un solid_bsp
	 tout simplement parceque solid_bsp implique movetype_push
	 et que la movetype_push implique lui mÃªme que le Think ne soit
	 lancÃ© que quand l'objet bouge, alors on fait un vieux HACK
	 pour permettre au bouton d'avoir des decals quand mÃªme !
	
	*/

	pev->movetype	= MOVETYPE_PUSHSTEP;
	pev->solid		= SOLID_BBOX;

	UTIL_SetOrigin(pev, pev->origin);
	SET_MODEL(ENT(pev), STRING(pev->model));

	m_bState		= false;
	b_in_use		= false;
	f_starttime		= 0.0;
	f_lastacttime	= 0.0;
	pev->owner		= NULL;

	// On lance le Think
	SetThink( &CFuncTButton::BThink );
	RB_Nextthink( this,  0 );
}


LINK_ENTITY_TO_CLASS( func_tbutton, CFuncTButton );

void CFuncTButton::KeyValue( KeyValueData *pkvd )
{
	// Temps pour une activation
	if (FStrEq(pkvd->szKeyName, "on_time"))
	{
		f_on_time = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}

	// Temps pour une dÃ©sactivation
	else if (FStrEq(pkvd->szKeyName, "off_time"))
	{
		f_off_time = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}

	// Cible lors de la dÃ©sactivation
	else if (FStrEq(pkvd->szKeyName, "starget"))
	{
		s_second_target = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}

	else
		CBaseToggle::KeyValue( pkvd );
}

void CFuncTButton::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	// Uniquement si c'est un joueur
	if ( !pActivator->IsPlayer() )
		return;

	// Et en vie
	if ( !pActivator->IsAlive() )
		return;

	// Pas trop vite non plus
	if ( ( ( f_lastacttime + 2.0 ) > gpGlobals->time ) &&
		( pActivator->edict() == last_owner ) )
		return;

	// Un seul Ã  la fois !
	if ( b_in_use && pActivator->edict() != pev->owner )
		return;

	// Si c'est la premiÃ¨re fois qu'on cherche Ã  l'utiliser, alors
	// on envoie le message
	if ( !b_in_use )
	{
		// On envoi le message uniquement si on a un temps
		if ( !m_bState )
		{
			if ( f_on_time > 0 )
			{
				EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM);

				UTIL_ShowMessage( STRING(pev->noise), pActivator );

				MESSAGE_BEGIN( MSG_ONE, gmsgTbutton, NULL, pActivator->edict() );
					WRITE_SHORT( f_on_time );
				MESSAGE_END();
			}
		}
		else if ( m_bState )
		{
			if ( f_off_time > 0 )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgTbutton, NULL, pActivator->edict() );
					WRITE_SHORT( f_off_time );
				MESSAGE_END();
			}
		}

		// Et on sauvegarde le temps Ã  ce moment
		f_starttime = gpGlobals->time;

		// Et le joueur qui cherche Ã  activer l'entitÃ©
		pev->owner = pActivator->edict();

		// On utilise le bouton
		b_in_use = true;
	}

	// On cherche Ã  activer l'animal
	if ( !m_bState )
	{
		// On verifie si le bouton doit Ãªtre activÃ©
		if ( ( f_starttime + f_on_time ) <= gpGlobals->time )
		{
			// On change l'Ã©tat
			m_bState = true;

			// On revoie un message au cas oÃ¹ Ã§a est merdÃ©
			if ( f_on_time > 0 )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgTbutton, NULL, pev->owner );
					WRITE_SHORT( 0 );
				MESSAGE_END();
			}

			// On change la texture
			pev->frame = 1;

			// On active le target
			SUB_UseTargets( CBaseEntity::Instance( pev->owner ), USE_TOGGLE, 0 );

			//SysOp: Active le targetÃ¨ au sendeerÃ¨ mÃ¡'ssegÃ© (jejeje... I'm a French boy)
			UTIL_ShowMessage( STRING(pev->message), pActivator );

			f_lastacttime	= gpGlobals->time;
			last_owner		= pev->owner;

			// Le bouton n'est plus utilisÃ©
			b_in_use		= false;
			f_starttime		= 0.0;
			pev->owner		= NULL;

			return;
		}
	}
	// On veut le dÃ©sactiver
	else
	{
		// On verifie si le bouton doit Ãªtre dÃ©sactivÃ©
		if ( ( f_starttime + f_off_time ) <= gpGlobals->time )
		{
			// On change l'Ã©tat
			m_bState = false;

			// On revoie un message au cas oÃ¹ Ã§a est merdÃ©
			if ( f_off_time > 0 )
			{
				MESSAGE_BEGIN( MSG_ONE, gmsgTbutton, NULL, pev->owner );
					WRITE_SHORT( 0 );
				MESSAGE_END();
			}

			// On change la texture
			pev->frame = 0;

			f_lastacttime	= gpGlobals->time;
			last_owner		= pev->owner;

			// On active le target
			if ( !FStringNull( s_second_target ) )
				FireTargets( STRING( s_second_target ), CBaseEntity::Instance( pev->owner ), this, USE_TOGGLE, 0 );

			// Le bouton n'est plus utilisÃ©
			b_in_use		= false;
			f_starttime		= 0.0;
			pev->owner		= NULL;

			return;
		}
	}
}

void CFuncTButton::BThink()
{
	Vector		vecLOS;
	float		flMaxDot = VIEW_FIELD_NARROW;
	float		flDot;
	float		fldist;

	// On vÃ©rifie ici si le bonhomme Ã  pas lachÃ© le bouton
	if ( pev->owner && CBaseEntity::Instance( pev->owner ) )
	{
		// On fait bien attention maintenant Ã  ce que le joueur voit le bouton
		UTIL_MakeVectors ( VARS( pev->owner )->v_angle );
		vecLOS	= ( VecBModelOrigin( pev ) - ( VARS( pev->owner )->origin + VARS( pev->owner )->view_ofs) );
		fldist	= vecLOS.Length();
		vecLOS	= UTIL_ClampVectorToBox( vecLOS, pev->size * 0.5 );	
		flDot	= DotProduct ( vecLOS , gpGlobals->v_forward );

		if ( !( VARS( pev->owner )->button & IN_USE ) || ( flDot <= flMaxDot ) || ( fldist > PLAYER_SEARCH_RADIUS ) )
		{
			// Le bouton n'est plus utilisÃ©
			b_in_use		= false;
			f_starttime		= 0.0;

			// On envoi le message
			MESSAGE_BEGIN( MSG_ONE, gmsgTbutton, NULL, pev->owner );
				WRITE_SHORT( 0 );
			MESSAGE_END();

			pev->owner		= NULL;
		}
	}
	else
	{
		// Le bouton n'est pas utilisÃ©
		b_in_use		= false;
		f_starttime		= 0.0;
		pev->owner		= NULL;
	}

	// On calcule le pourcentage
	float currenttime = gpGlobals->time;
	float var	= ( currenttime - f_starttime ) / f_on_time;

//	ALERT ( at_aiconsole, "pourcentage: %f\n", var);

	if(b_in_use)
	{
		char szText[201];
		hudtextparms_t     hText;
		sprintf(szText, "Decoding: %f", var*100);
		memset(&hText, 0, sizeof(hText));
		hText.channel = 6;
		hText.x = -1;
		hText.y = 0.4;//0.4
		hText.effect = 1;
		hText.r1 = hText.g1 = hText.b1 = 128;
		hText.a1 = 255;
		hText.r2 = hText.g2 = hText.b2 = 255;
		hText.a2 = 255;
		hText.fadeinTime = 0.5;
		hText.fadeoutTime = 0.5;
		hText.holdTime = 0.1;
		hText.fxTime = 0.5;							
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( 1 );
				
		if ( pPlayer )
		if ( ( pPlayer->pev->weapons & (1<<WEAPON_SUIT) ) )//FIX
		UTIL_HudMessage( pPlayer, hText, szText );
	}
	
//	ALERT ( at_aiconsole, "f_starttime: %f, f_lastacttime: %f, f_on_time: %f, f_off_time: %f\n", f_starttime, f_lastacttime, f_on_time, f_off_time );

	RB_Nextthink( this,  0 );
}


//==================== from REBIRTH func_break.cpp ====================
class CPhy : public CBreakable
{
public:
	void	Spawn ();
	void	Precache();
	void	EXPORT PushableThink();
	void	Touch ( CBaseEntity *pOther );
	void	Move( CBaseEntity *pMover, int push );
	void	KeyValue( KeyValueData *pkvd );
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void	EXPORT StopSound();
	int DefaultClassify() { return CLASS_FACTION_C; };//??????????

	virtual int	ObjectCaps() { return (CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION) | FCAP_CONTINUOUS_USE; }
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

		
	void EXPORT		Die();
	void TestBeam( Vector org, Vector end, Vector color, int life, int width );

	inline float MaxSpeed() { return m_maxSpeed; }
	
	// breakables use an overridden takedamage
	virtual TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo );
	
	static	TYPEDESCRIPTION m_SaveData[];

	int		m_lastSound;	// no need to save/restore, just keeps the same sound from playing twice in a row
	float	m_maxSpeed;
	float	m_soundTime;
};

TYPEDESCRIPTION	CPhy::m_SaveData[] = 
{
	DEFINE_FIELD( CPhy, m_maxSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( CPhy, m_soundTime, FIELD_TIME ),
};


IMPLEMENT_SAVERESTORE( CPhy, CBreakable );


LINK_ENTITY_TO_CLASS( func_phy, CPhy );

void CPhy :: Spawn()
{
	Vector vecMins = pev->mins;
	Vector vecMaxs = pev->maxs;

	CBreakable::Spawn();

	//sys movido aca
	if ( pev->speed == 0 )
	{// !!!BUGBUG - why doesn't zero delay work?
		pev->speed = 0.1;
	}

	if ( pev->speed == -1 )//random
	{				
		switch ( RANDOM_LONG(0,4) )
		{
			case 0:	pev->speed = 1;	break;
			case 1:	pev->speed = 1.5; break;
			case 2:	pev->speed = 2;	break;
			case 3:	pev->speed = 2.5; break;
			case 4:	pev->speed = 3;	break;
		}
		
	}

	if ( FStringNull( pev->speed ))
		pev->speed = 0.1;
	
	if ( FStringNull( pev->health ))
		pev->health = 999999;//Fix para mapas con anteriores entidades func_phy

	if ( FStringNull( pev->gravity ))
		pev->gravity = 1;//Fix para mapas con anteriores entidades func_phy

	if ( FStringNull( pev->friction ))
		pev->friction = 0.5;//Fix para mapas con anteriores entidades func_phy

	pev->movetype	= MOVETYPE_BOUNCE;//MOVETYPE_PUSHSTEP;
	pev->solid		= SOLID_BBOX;


	//The order must work?
	if (pev->spawnflags & SF_MOVETYPE_PUSHSTEP)
	pev->movetype	= MOVETYPE_NONE;

//	if (pev->spawnflags & SF_SOLID_BSP)
//	pev->solid		= SOLID_BSP;

	SET_MODEL( ENT(pev), STRING(pev->model) );

	if ( pev->friction > 399 )
		pev->friction = 399;

	m_maxSpeed = 400 - pev->friction;
	SetBits( pev->flags, FL_FLOAT );

//	pev->friction = 0.5;

	//SYS: Now this is FGD-able
//	pev->gravity = 0.1;

	pev->gravity = CVAR_GET_FLOAT("phys_gravity");
	pev->friction = CVAR_GET_FLOAT("phys_friction");
	
	pev->origin.z += 1;	// Pick up off of the floor

	if (pev->spawnflags & SF_DONT_PICKUPFLOOR)//FGd fix
	pev->origin.z = 0;	// Dont Pick up off of the floor

	UTIL_SetOrigin( pev, pev->origin );

	SetThink(&CPhy:: PushableThink );
	pev->nextthink = 0.1;

	// Multiply by area of the box's cross-section (assume 1000 units^3 standard volume)
	pev->skin = ( pev->skin * (pev->maxs.x - pev->mins.x) * (pev->maxs.y - pev->mins.y) ) * 0.0005;
	m_soundTime = 0;
}

void CPhy :: Precache()
{
//UNDONE: do a specific precaches, that depends of the material. Don't precache aaaalll the sounds...

//PRECACHE STUFF
//0 - no sound
//1 - metal
//2 - plaster
//3 - glass
//4 - concrete
//5 - wood

		//wood
			PRECACHE_SOUND("fisica/madera/move1.wav");
			PRECACHE_SOUND("fisica/madera/move2.wav");
			PRECACHE_SOUND("fisica/madera/impact1.wav");
			PRECACHE_SOUND("fisica/madera/impact2.wav");

		//concrete sounds
		PRECACHE_SOUND("fisica/concreto/move1.wav");
		PRECACHE_SOUND("fisica/concreto/move2.wav");
		PRECACHE_SOUND("debris/concrete1.wav");
		PRECACHE_SOUND("debris/concrete3.wav");

		//metal
		PRECACHE_SOUND("fisica/metal/impact1.wav");
		PRECACHE_SOUND("fisica/metal/impact2.wav");
			PRECACHE_SOUND("fisica/metal/move1.wav");
			PRECACHE_SOUND("fisica/metal/move2.wav");
		PRECACHE_SOUND("fisica/metal/b_impact1.wav");
		PRECACHE_SOUND("fisica/metal/b_impact2.wav");
		PRECACHE_SOUND("fisica/metal/b_impact3.wav");

		//plastic sounds
		PRECACHE_SOUND("fisica/plastico/impact1.wav");
		PRECACHE_SOUND("fisica/plastico/impact2.wav");
		PRECACHE_SOUND("fisica/plastico/impact3.wav");
			PRECACHE_SOUND("fisica/plastico/move1.wav");
			PRECACHE_SOUND("fisica/plastico/move2.wav");

		CBreakable::Precache( );
}

void CPhy :: KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq(pkvd->szKeyName, "size") )
	{
		int bbox = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;

		switch( bbox )
		{
		case 0:	// Point
			UTIL_SetSize(pev, Vector(-8, -8, -8), Vector(8, 8, 8));
			break;

		case 2: // Big Hull!?!?	!!!BUGBUG Figure out what this hull really is
			UTIL_SetSize(pev, VEC_DUCK_HULL_MIN*2, VEC_DUCK_HULL_MAX*2);
			break;

		case 3: // Player duck
			UTIL_SetSize(pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX);
			break;

		default:
		case 1: // Player
			UTIL_SetSize(pev, VEC_HULL_MIN, VEC_HULL_MAX);
			break;
		}

	}
	else if ( FStrEq(pkvd->szKeyName, "buoyancy") )
	{
		pev->skin = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBreakable::KeyValue( pkvd );
}

void CPhy :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !pActivator || !pActivator->IsPlayer() )
	{
			this->CBreakable::Use( pActivator, pCaller, useType, value );
		return;
	}

	if ( pActivator->pev->velocity != g_vecZero )
		Move( pActivator, 0 );
}

void CPhy :: PushableThink()
{
	if (pev->health <= 0)
	{
		CSprite *pSprite = RB_SpriteCreate( "sprites/exp_end.spr", pev->origin, TRUE );
					
		pSprite->SetTransparency( kRenderTransAlpha, 222, 222, 222, 88, kRenderFxNone );
		pSprite->SetScale( 5.0 );
		pSprite->Expand( 5 , RANDOM_FLOAT( 40.0, 60.0 )  );
		pSprite->pev->frame = 0;
	}

//	ALERT( at_debug, "Think !\n" );
//	pev->velocity = pev->velocity * 0.8;
//	pev->avelocity = pev->avelocity * 0.8;
//	ALERT( at_debug, "Angles yaw: %3.2f\n", pev->angles.y );

	//test
	/*
if( pev->angles.x >= 360 )
		pev->angles.x -= 360;
	if( pev->angles.x >= -360 )
		pev->angles.x += 360;
		*/


	if( pev->flags & FL_ONGROUND )
	{
		
		//pev->avelocity = pev->avelocity * 0.5;

	}

//	RB_SetNextThink( this,  0.1 );
	pev->nextthink = 0.1;
}

void CPhy :: Touch( CBaseEntity *pOther )
{
	Vector savedangles = Vector( 0, 0, 0 );
	int negate = 0;
	TraceResult tr;
	// look down directly to know the surface we're lying.
	UTIL_TraceLine( pev->origin, pev->origin - Vector(0,0,64), ignore_monsters, edict(), &tr );

	//ALERT( at_debug, "Velocity Touch : %3.2f\n", pev->velocity.x );
	pev->velocity = pev->velocity * 0.8;
//	pev->avelocity = pev->avelocity * 0.5;

	if( !(pev->flags & FL_ONGROUND) )
	{
		//pev->avelocity.x = RANDOM_FLOAT( -400, 400 );//fooz
		if (pev->frags == 0)
		{
			//no sound
		}
/*****
Sys:
This code will do a impact sounds when the entity colides whit another entity or worldspawn, or it's damaged.
UNDONE: Use a switch func, to make a code more easy to see.
*****/
		if (pev->frags == 1) //metal
		{
			if( RANDOM_LONG( 0, 1 ))
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/metal/impact1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
			else
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/metal/impact2.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		}

		if (pev->frags == 2) //plaster
		{			
			switch (RANDOM_LONG(0,2)) 
			{
				case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/plastico/impact1.wav", 1, ATTN_NORM, 0, PITCH_NORM); break;
				case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/plastico/impact2.wav", 1, ATTN_NORM, 0, PITCH_NORM); break;
				case 2:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/plastico/impact3.wav", 1, ATTN_NORM, 0, PITCH_NORM); break;
			}			
		}
		
		if (pev->frags == 3) //glass
		{
			if( RANDOM_LONG( 0, 1 ))
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/glass3.wav", 1, ATTN_NORM, 0, PITCH_NORM);
			else
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/glass1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		}

		if (pev->frags == 4) //concrete
		{
			if( RANDOM_LONG( 0, 1 ))
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/concrete1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
			else
				EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/concrete3.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		}

		if (pev->frags == 5) //wood
		{
			switch (RANDOM_LONG(0,1)) 
			{
				case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/madera/impact1.wav", 1, ATTN_NORM, 0, PITCH_NORM); break;
				case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "fisica/madera/impact2.wav", 1, ATTN_NORM, 0, PITCH_NORM); break;
			}
		}
	}
	else
/******
This code is nice, but has a bug: 
The angles of the entity it's normalized, but if you touch or move the entity, and if it have another initial
angle, the entity will move too quickly in the reverse angle.

Look that:
1- We have a stand barrel.

	------
	||||||
	|    |
	|    |
	|    |
	------

2- and you hit the barrel and the barrel fall of and it's lie on the ground

  -----------
  |	 	   ||
  |		   ||
  -----------

3- Well, do a simple touch to the barrel...

  -----------
  || 	    |
  ||		|
  -----------

If you have a barrel, don't make any diference, but if you have a more complex object (a monitor i suposed), 
you will see the bug.

It's too hard to explain, you need see it...
******/
	{	
		for( int i = 0; i<3; i++ )
		{
		if( pev->angles.x < 0 )
			negate = 1;

			if( fabs(pev->angles.x) < 45 )
				savedangles.x = 0;
			else if( fabs(pev->angles.x) >= 45 && fabs(pev->angles.x) <= 135 )
				savedangles.x = 90;
			else if( fabs(pev->angles.x) > 135 && fabs(pev->angles.x) <= 180 )
				savedangles.x = 180;
		}

		#ifndef M_PI
		#define M_PI 3.14159265358979
		#endif
		#define ang2rad (2 * M_PI / 360)

          if ( tr.flFraction < 1.0 )
          {
			Vector forward, right, angdir, angdiry;
			Vector Angles = pev->angles;
			//Fooz
			NormalizeAngles( Angles );
		
			UTIL_MakeVectorsPrivate( Angles, forward, right, NULL );
			angdir = forward;
			Vector left = -right;
			angdiry = left;

			pev->angles.x = -UTIL_VecToAngles( angdir - DotProduct(angdir, tr.vecPlaneNormal) * tr.vecPlaneNormal).x;
			pev->angles.y = UTIL_VecToAngles( angdir - DotProduct(angdir, tr.vecPlaneNormal) * tr.vecPlaneNormal).y;
		
			pev->angles.z = UTIL_VecToAngles( angdiry - DotProduct(angdiry, tr.vecPlaneNormal) * tr.vecPlaneNormal).x;
			
//			pev->angles.z = UTIL_VecToAngles( angdiry - DotProduct(angdiry, tr.vecPlaneNormal) * right ).x;
          }

		#undef ang2rad
		  
		  if( negate )
			pev->angles.x -= savedangles.x;
		  else
			pev->angles.x += savedangles.x;
	}


	if ( FClassnameIs( pOther->pev, "worldspawn" ) )
		return;

	Move( pOther, 1 );
}

void CPhy :: Move( CBaseEntity *pOther, int push )
{
	entvars_t*	pevToucher = pOther->pev;
	int playerTouch = 0;

	// Is entity standing on this pushable ?
	if ( FBitSet(pevToucher->flags,FL_ONGROUND) && pevToucher->groundentity && VARS(pevToucher->groundentity) == pev )
	{
		// Only push if floating
		if ( pev->waterlevel > 0 && pev->watertype > CONTENT_FLYFIELD)
			pev->velocity.z += pevToucher->velocity.z * 0.1;

		return;
	}

	if ( pOther->IsPlayer() )
	{
		if ( push && !(pevToucher->button & (IN_FORWARD|IN_USE)) )	// Don't push unless the player is pushing forward and NOT use (pull)
			return;
		playerTouch = 1;
	}

	float factor;

	if ( playerTouch )
	{
		if ( !(pevToucher->flags & FL_ONGROUND) )	// Don't push away from jumping/falling players unless in water
		{
			if ( pev->waterlevel < 1 || pev->watertype <= CONTENT_FLYFIELD)
				return;
			else 
				factor = 0.1;
		}
		else
			factor = 1;
	}
	else 
		factor = 0.25;

	if (!push)
		factor = factor*0.5;

	pev->velocity.x += pevToucher->velocity.x * factor;
	pev->velocity.y += pevToucher->velocity.y * factor;

	float length = sqrt( pev->velocity.x * pev->velocity.x + pev->velocity.y * pev->velocity.y );
	if ( push && (length > MaxSpeed()) )
	{
		pev->velocity.x = (pev->velocity.x * MaxSpeed() / length );
		pev->velocity.y = (pev->velocity.y * MaxSpeed() / length );
	}
	if ( playerTouch )
	{
		pevToucher->velocity.x = pev->velocity.x;
		pevToucher->velocity.y = pev->velocity.y;
		if ( (gpGlobals->time - m_soundTime) > 0.7 )
		{
			m_soundTime = gpGlobals->time;
			if ( length > 0 && FBitSet(pev->flags,FL_ONGROUND) )
			{
/******			
When you move the entity, it will make a sound. 

There are 6 materials type:	 
	-No defined (no material) The entity doesn't make any sound.
	-Metal (metal rough sound)
	-Plaster (a plastic tube sound)
	-Glass (UNDONE: glass move sound??)
	-Cement (concrete sound)
	-Wood (wood sound)
*******/
				if (pev->frags == 0)
				{
					//no sound
				}

				if (pev->frags == 1) //metal
				{
					if (RANDOM_LONG(0,1))
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/metal/move1.wav", 0.5, ATTN_NORM);
					else
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/metal/move2.wav", 0.5, ATTN_NORM);
					
				}

				if (pev->frags == 2) //plaster
				{
					if (RANDOM_LONG(0,1))
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/plastico/move1.wav", 0.5, ATTN_NORM);
					else
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/plastico/move2.wav", 0.5, ATTN_NORM);
				}
				
				if (pev->frags == 3) { }//glass

				if (pev->frags == 4) //cemento
				{
					if (RANDOM_LONG(0,1))
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/concreto/move1.wav", 0.5, ATTN_NORM);
					else
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/concreto/move2.wav", 0.5, ATTN_NORM);
				}

				if (pev->frags == 5) //wood
				{
					if (RANDOM_LONG(0,1))
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/madera/move1.wav", 0.5, ATTN_NORM);
					else
						EMIT_SOUND(ENT(pev), CHAN_WEAPON, "fisica/madera/move2.wav", 0.5, ATTN_NORM);
				}
		//		SetThink( StopSound );
		//		pev->nextthink = 0.1;
			}
		}
	}
}

void CPhy :: TestBeam( Vector org, Vector end, Vector color, int life, int width )
{

		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			WRITE_BYTE( TE_BEAMPOINTS );
			WRITE_COORD( org.x );
			WRITE_COORD( org.y );
			WRITE_COORD( org.z );

			WRITE_COORD( end.x );
			WRITE_COORD( end.y );
			WRITE_COORD( end.z );
			WRITE_SHORT( g_sModelIndexLaser );
			WRITE_BYTE( 0 ); // framerate
			WRITE_BYTE( 0 ); // framerate

			WRITE_BYTE( life ); // life
			WRITE_BYTE( width );  // width

			WRITE_BYTE( 0 );   // noise
			WRITE_BYTE( color.x );   // r, g, b
			WRITE_BYTE( color.y );   // r, g, b
			WRITE_BYTE( color.z );   // r, g, b
			WRITE_BYTE( 160 );	// brightness
			WRITE_BYTE( 0 );		// speed
		MESSAGE_END();
}

TakeDamageResult CPhy :: TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo )
{
	float flDamage = rbDamageInfo.damage; int bitsDamageType = rbDamageInfo.type; (void)flDamage; (void)bitsDamageType;
	if (pev->spawnflags & SF_TAKEDAMAGE_NO)
		return TakeDamageResult();//no damage

//	if (!(pev->spawnflags & SF_SOLID_BSP))
	pev->movetype	= MOVETYPE_BOUNCE;//This should work?

	Vector			vecDir, r, anorm, rforward, rup, rright;
//	float a;
	float force = flDamage * 10;
	TraceResult trace = UTIL_GetGlobalTrace( );
	//UTIL_MakeVectors( pev->angles );

	// grab the vector of the incoming attack. ( pretend that the inflictor is a little lower than it really is, so the body will tend to fly upward a bit).
	vecDir = r = Vector( 0, 0, 0 );
	if (!FNullEnt( pevInflictor ))
	{			
		if ( FClassnameIs( pevInflictor, "projectile" ) )
			pevInflictor = VARS( pevInflictor->owner );

		CBaseEntity *pInflictor = CBaseEntity :: Instance( pevInflictor );
		if (pInflictor)
		{	
			vecDir = g_vecAttackDir = ( trace.vecEndPos - pInflictor->Center() ).Normalize();
			r = ( trace.vecEndPos - Center() ).Normalize();
		}
	}

	anorm = UTIL_VecToAngles( r );
	anorm.x = -anorm.x;
	UTIL_MakeVectorsPrivate( anorm, rforward, rright, rup );

/*****
Let's do a material sound when you hit the entity and big sparks when you hit the material 'metal'
This only work whit certain damage types, like a crowbar-knife hit, o a bullet impact.
******/

			float flVolume = RANDOM_FLOAT ( 0.7 , 1.0 );//random volume range
			bool	b_CanMakeParticles;

			if ( CVAR_GET_FLOAT( "r_paintball" ) == 0 )
			if ( CVAR_GET_FLOAT( "cl_wallpuff" ) >= 1 )
			{			
					if (pev->frags == 1) //metal
					{								
						UTIL_Ricochet( trace.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 20 );//chispas
															
						b_CanMakeParticles = FALSE;
					}
					if (pev->frags == 5) //wood
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/wood3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
					}
					else
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), trace.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
					}	
					
					if (b_CanMakeParticles)
					{
						if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
						{
							MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
								WRITE_SHORT(0);
								WRITE_BYTE(0);
								WRITE_COORD( trace.vecEndPos.x );
								WRITE_COORD( trace.vecEndPos.y );
								WRITE_COORD( trace.vecEndPos.z );
								WRITE_COORD( 0 );
								WRITE_COORD( 0 );
								WRITE_COORD( 0 );
								if (pev->frags == 5) //wood
								WRITE_SHORT(iDefaultHitWood1);
								else
								WRITE_SHORT(iDefaultWallSmoke);
							MESSAGE_END();
						}
					}
				}//eo cvar check
/*
	if (pev->frags == 1) //metal
	{
		//if ( bitsDamageType & (DMG_BULLET | DMG_CLUB) )
		if ( ( bitsDamageType & DMG_BULLET)|| ( bitsDamageType & DMG_CLUB) )
		{
			UTIL_Ricochet( trace.vecEndPos, 0.5 );
			
			switch (RANDOM_LONG(0,2)) 
			{
				case 0:	EMIT_SOUND(ENT(pev), CHAN_BODY, "fisica/metal/b_impact1.wav", 0.9, ATTN_NORM); break;
				case 1:	EMIT_SOUND(ENT(pev), CHAN_BODY, "fisica/metal/b_impact2.wav", 0.9, ATTN_NORM); break;
				case 2:	EMIT_SOUND(ENT(pev), CHAN_BODY, "fisica/metal/b_impact3.wav", 0.9, ATTN_NORM); break;			
			}

		//int color, int count, int speed, int velocityRange//PARAMs

//The big white sparks... I use my own function, but you can use the StreakSplash() to do a similar sparks
//Just copy the func in gargantua.cpp, and paste in this file. Remember! You must declare the func too! 

//	StreakSplash( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 500 );
			if (RANDOM_LONG( 0, 99 ) < 40)
			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 500 );//chispas

			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 9, 5, 5, 100 );//puntos
			UTIL_WhiteSparks( trace.vecEndPos, trace.vecPlaneNormal, 0, 5, 500, 20 );//chispas

		}
	}
	
	if (pev->frags == 3) //glass
		UTIL_Ricochet( trace.vecEndPos, 0.5 );

	if (pev->frags == 4) //cement
		UTIL_Sparks( trace.vecEndPos );
	
	if (pev->frags == 5) //wood
	{
		switch (RANDOM_LONG(0,2)) 
		{
			case 0:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "debris/wood1.wav", 0.9, ATTN_NORM); break;
			case 1:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "debris/wood2.wav", 0.9, ATTN_NORM); break;
			case 2:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "debris/wood3.wav", 0.9, ATTN_NORM); break;			
		}
	}
*/
//	if ( bitsDamageType & DMG_BULLET )
/*******
Sys: What the ....

If the material is "plaster" let's do more movement.
*******/
	if (pev->frags == 2) //plastico
	{
		force *= 1;//0.8
		pev->avelocity.z = cos( AngleBetweenVectors( vecDir, rup ) ) * force * 1;//fooz	(yeah! that work)
	}
	else// Isn't plaster
	{
		if ( ( bitsDamageType & DMG_BULLET)|| ( bitsDamageType & DMG_CLUB) )
			force *= 0.5;
	}
	
/*
	CSprite *pSprite = RB_SpriteCreate( "sprites/exp_end.spr", trace.vecEndPos, TRUE );
					
	pSprite->SetTransparency( kRenderTransAlpha, 222, 222, 222, 111, kRenderFxNone );
	pSprite->SetScale( 5.0 );
	pSprite->Expand( 5 , RANDOM_FLOAT( 140.0, 160.0 )  );
*/
	pev->flags &= ~FL_ONGROUND;
	pev->origin.z += 1;

	pev->avelocity.x = cos( AngleBetweenVectors( vecDir, rup ) ) * 100;
	pev->avelocity.y = cos( AngleBetweenVectors( vecDir, -rright ) ) * 200;

	ALERT( at_console, "X : %3.1f %3.1fÂ° Y: %3.1f %3.1fÂ°\n", pev->avelocity.x, AngleBetweenVectors( vecDir, rup ), pev->avelocity.y, AngleBetweenVectors( vecDir, -rright ) );

//	pev->velocity = pev->velocity /*+ gpGlobals->v_up * force * RANDOM_FLOAT( 0, 0.5 )*/ + vecDir * force * RANDOM_FLOAT( 0.5, 1.0 );

	pev->velocity = pev->velocity + gpGlobals->v_up * force * RANDOM_FLOAT( 0, 0.5 ) + vecDir * force * RANDOM_FLOAT( 0.5, 1.0 );

	//sys test:
	//return 1:damage was done

	//**************************************************************************************
		//if ( pev->spawnflags & SF_PUSH_BREAKABLE )
//	CBreakable::TakeDamage( pevInflictor, pevAttacker, RB_DI( rbDamageInfo, flDamage, bitsDamageType ) );
		
	Vector	vecTemp;

	// if Attacker == Inflictor, the attack was a melee or other instant-hit attack.
	// (that is, no actual entity projectile was involved in the attack so use the shooter's origin). 
	if ( pevAttacker == pevInflictor )	
	{
		vecTemp = pevInflictor->origin - ( pev->absmin + ( pev->size * 0.5 ) );
				
		// if a client hit the breakable with a crowbar, and breakable is crowbar-sensitive, break it now.
			if ( FBitSet ( pevAttacker->flags, FL_CLIENT ) &&
					 FBitSet ( pev->spawnflags, SF_BREAK_CROWBAR ) && (bitsDamageType & DMG_CLUB))
				flDamage = pev->health;
	}
	else
	// an actual missile was involved.
	{
		vecTemp = pevInflictor->origin - ( pev->absmin + ( pev->size * 0.5 ) );
	}
	
	if (!IsBreakable())
		return TakeDamageResult();

	// Breakables take double damage from the crowbar
	if ( bitsDamageType & DMG_CLUB )
		flDamage *= 2;

	// Boxes / glass / etc. don't take much poison damage, just the impact of the dart - consider that 10%
	if ( bitsDamageType & DMG_POISON )
		flDamage *= 0.1;

	g_vecAttackDir = vecTemp.Normalize();
		
	pev->health -= flDamage;
	if (pev->health <= 0)
	{
		SetThink ( &CPhy::Die );		
		pev->nextthink = gpGlobals->time + pev->speed;

		pev->takedamage = DAMAGE_NO;
		return TakeDamageResult();
	}

	DamageSound();

	return TakeDamageResult().SetTookDamageToHealth();
}

void CPhy::Die()
{	
//	Killed( pevAttacker, pevAttacker, GIB_NORMAL  );

	//esto es lo mismo q la funcion Killed()

	//movido a TakeDamage() func, para decir que ya no puede recibir mas daÃ±o
//	pev->takedamage = DAMAGE_NO;

	pev->deadflag = DEAD_DEAD;
	UTIL_Remove( this );

	Vector vecSpot;// shard origin
	Vector vecVelocity;// shard velocity
	CBaseEntity *pEntity = NULL;
	char cFlag = 0;
	int pitch;
	float fvol;
	
	pitch = 95 + RANDOM_LONG(0,29);

	if (pitch > 97 && pitch < 103)
		pitch = 100;

	// The more negative pev->health, the louder
	// the sound should be.

	fvol = RANDOM_FLOAT(0.85, 1.0) + (abs(pev->health) / 100.0);

	if (fvol > 1.0)
		fvol = 1.0;

	switch (m_Material)
	{
	case matGlass:
		switch ( RANDOM_LONG(0,1) )
		{
		case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustglass1.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustglass2.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		}
		cFlag = BREAK_GLASS;
		break;

	case matWood:
		switch ( RANDOM_LONG(0,1) )
		{
		case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustcrate1.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustcrate2.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		}
		cFlag = BREAK_WOOD;
		break;

	case matComputer:
	case matMetal:
		switch ( RANDOM_LONG(0,1) )
		{
		case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustmetal1.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustmetal2.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		}
		cFlag = BREAK_METAL;
		break;

	case matFlesh:
		switch ( RANDOM_LONG(0,1) )
		{
		case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustflesh1.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustflesh2.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		}
		cFlag = BREAK_FLESH;
		break;

	case matRocks:
	case matCinderBlock:
		switch ( RANDOM_LONG(0,1) )
		{
		case 0:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustconcrete1.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		case 1:	EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustconcrete2.wav", fvol, ATTN_NORM, 0, pitch);	
			break;
		}
		cFlag = BREAK_CONCRETE;
		break;

	case matCeilingTile:
		EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "debris/bustceiling.wav", fvol, ATTN_NORM, 0, pitch);
		break;
	}
    
		
	if (m_Explosion == expDirected)
		vecVelocity = g_vecAttackDir * 200;
	else
	{
		vecVelocity.x = 0;
		vecVelocity.y = 0;
		vecVelocity.z = 0;
	}

	//Sys0p: that's why the BounceGibTouch() is not called... :(
	vecSpot = pev->origin + (pev->mins + pev->maxs) * 0.5;
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSpot );
		WRITE_BYTE( TE_BREAKMODEL);

		// position
		WRITE_COORD( vecSpot.x );
		WRITE_COORD( vecSpot.y );
		WRITE_COORD( vecSpot.z );

		// size
		WRITE_COORD( pev->size.x);
		WRITE_COORD( pev->size.y);
		WRITE_COORD( pev->size.z);

		// velocity
		WRITE_COORD( vecVelocity.x ); 
		WRITE_COORD( vecVelocity.y );
		WRITE_COORD( vecVelocity.z );

		// randomization
		WRITE_BYTE( 10 ); 

		// Model
		WRITE_SHORT( m_idShard );	//model id#

		// # of shards
		WRITE_BYTE( 0 );	// let client decide

		// duration
		WRITE_BYTE( 25 );// 2.5 seconds

		// flags
		WRITE_BYTE( cFlag );
	MESSAGE_END();

	float size = pev->size.x;
	if ( size < pev->size.y )
		size = pev->size.y;
	if ( size < pev->size.z )
		size = pev->size.z;

	// !!! HACK  This should work!
	// Build a box above the entity that looks like an 8 pixel high sheet
	Vector mins = pev->absmin;
	Vector maxs = pev->absmax;
	mins.z = pev->absmax.z;
	maxs.z += 8;

	// BUGBUG -- can only find 256 entities on a breakable -- should be enough
	CBaseEntity *pList[256];
	int count = UTIL_EntitiesInBox( pList, 256, mins, maxs, FL_ONGROUND );
	if ( count )
	{
		for ( int i = 0; i < count; i++ )
		{
			ClearBits( pList[i]->pev->flags, FL_ONGROUND );
			pList[i]->pev->groundentity = NULL;
		}
	}

	// Don't fire something that could fire myself
	pev->targetname = 0;
	pev->solid = SOLID_NOT;

	// Fire targets on break
	SUB_UseTargets( NULL, USE_TOGGLE, 0 );

	SetThink( &CPhy::SUB_Remove );
	pev->nextthink = pev->ltime + 0.1;
	if ( m_iszSpawnObject )
		CBaseEntity::Create( (char *)STRING(m_iszSpawnObject), VecBModelOrigin(pev), pev->angles, edict() );


	if ( Explodable() )
	{
		ExplosionCreate( Center(), pev->angles, edict(), ExplosionMagnitude(), (bool)TRUE );
	}
}

class CFuncLamp : public CBreakable
{
public:
	void Spawn();
	void Precache(){ CBreakable::Precache(); }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo );
	void TraceAttack( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo, Vector vecDir, TraceResult *ptr );
	void EXPORT Flicker();
	void Die();
	
	STATE	m_iState;
	virtual STATE GetState() { return m_iState; };
	int				m_iStyle; // LRC - almost anything can have a lightstyle these days...
};

LINK_ENTITY_TO_CLASS( func_lamp, CFuncLamp );

void CFuncLamp :: Spawn()
{	
	CBreakable::Spawn();
         
	pev->movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	pev->solid    = SOLID_BSP;
	SET_MODEL( ENT(pev), STRING(pev->model) );
	
//	if(!(pev->spawnflags & SF_START_ON)) 
		Use( this, this, USE_OFF, 0 );
}

void CFuncLamp :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{	
	if(m_iState == STATE_OFF)
		return;//lamp is broken

	if (useType == USE_TOGGLE)
	{
		if(m_iState == STATE_OFF) useType = USE_ON;
		else useType = USE_OFF;
	}
	if (useType == USE_ON)
	{
		if(m_flDelay)//make flickering delay
		{
			pev->frame = 0;//light texture is on
			m_iState = STATE_TURN_ON;
			LIGHT_STYLE(m_iStyle, "mmamammmmammamamaaamammma");
			SetThink( &CFuncLamp::Flicker );
			pev->nextthink = gpGlobals->time + m_flDelay;
		}
		else
		{         //instantly enable
			m_iState = STATE_ON;
			pev->frame = 0;//light texture is on
			LIGHT_STYLE(m_iStyle, "k");
			//FireTargets( pev->target, this, this, USE_ON, 0 );//lamp enable
			//FireTargets( "pev->target", this, this, USE_ON, 0 );//LOW
		}
	}
	else if (useType == USE_OFF)
	{
		pev->frame = 1;//light texture is off
		LIGHT_STYLE(m_iStyle, "a");
		//FireTargets( "pev->target", this, this, USE_OFF, 0 );//LOW
		m_iState = STATE_OFF;
	}
	else if (useType == USE_SET)
		Die();//broke lamp with sfx
}

void CFuncLamp::TraceAttack( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo, Vector vecDir, TraceResult *ptr )
{
	float flDamage = rbDamageInfo.damage; int bitsDamageType = rbDamageInfo.type; (void)flDamage; (void)bitsDamageType;
	if(m_iState == STATE_OFF) return;
	const char *pTextureName;
	Vector start = pevAttacker->origin + pevAttacker->view_ofs;
	Vector end = start + vecDir * 1024;
	edict_t *pWorld = ptr->pHit;
	if ( pWorld )pTextureName = TRACE_TEXTURE( pWorld, start, end );
	if(strstr(pTextureName, "+0~") || strstr(pTextureName, "~") )//take damage only at light texture
	{
		UTIL_Sparks( ptr->vecEndPos );
		pev->oldorigin = ptr->vecEndPos;//save last point of damage
		pev->takedamage = DAMAGE_YES;//inflict damage only at light texture
	}
	else	pev->takedamage = DAMAGE_NO;
	CBreakable::TraceAttack( pevInflictor, pevAttacker, RB_DI( rbDamageInfo, flDamage, bitsDamageType ), vecDir, ptr );
}

TakeDamageResult CFuncLamp::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo& rbDamageInfo )
{
	float flDamage = rbDamageInfo.damage; int bitsDamageType = rbDamageInfo.type; (void)flDamage; (void)bitsDamageType;
	if ( bitsDamageType & DMG_BLAST ) flDamage *= 3;
	else if ( bitsDamageType & DMG_CLUB) flDamage *= 2;
	else if ( bitsDamageType & DMG_SONIC ) flDamage *= 1.2;
	else if ( bitsDamageType & DMG_SHOCK ) flDamage *= 10;//!!!! over voltage
	else if ( bitsDamageType & DMG_BULLET) flDamage *= 0.5;//half damage at bullet
	pev->health -= flDamage;//calculate health

	if (pev->health <= 0)
	{
		Die();
		return TakeDamageResult();
	}
	CBreakable::DamageSound();

	return TakeDamageResult().SetTookDamageToHealth();
}

void CFuncLamp::Die()
{
	//lamp is random choose die style
	if(m_iState == STATE_OFF)
	{
		pev->frame = 1;//light texture is off
		LIGHT_STYLE(m_iStyle, "a");
		RB_DontThink( this );
	}
	else
	{         //simple randomization
		pev->impulse = RANDOM_LONG(1, 2);
		SetThink( &CFuncLamp::Flicker );
		pev->nextthink = 0.1 + (RANDOM_LONG(1, 2) * 0.1);
	}

	m_iState = STATE_OFF;//lamp is die
	pev->health = 0;//set health to NULL
	pev->takedamage = DAMAGE_NO;
	//FireTargets( "pev->target", this, this, USE_OFF, 0 );//LOW

	switch ( RANDOM_LONG(0,1))
	{
		case 0: EMIT_SOUND(ENT(pev), CHAN_VOICE, "materials/glass/bustglass1.wav", 0.7, ATTN_IDLE); break;
		case 1: EMIT_SOUND(ENT(pev), CHAN_VOICE, "materials/glass/bustglass2.wav", 0.8, ATTN_IDLE); break;
	}
	Vector vecSpot = pev->origin + (pev->mins + pev->maxs) * 0.5;
}

void CFuncLamp :: Flicker()
{
	if(m_iState == STATE_TURN_ON)//flickering on enable
	{
		LIGHT_STYLE(m_iStyle, "k");
		//FireTargets( "pev->target", this, this, USE_OFF, 0 );//LOW
		m_iState = STATE_ON;
		RB_DontThink( this );
		return;
	}
	if(pev->impulse == 1)//fadeout on break
	{
		pev->frame = 1;//light texture is off
		LIGHT_STYLE(m_iStyle, "a");
		SetThink( NULL );
		return;
	}
	if(pev->impulse == 2)//broken flickering
	{
		//make different flickering
		switch ( RANDOM_LONG(0,3))
		{
			case 0: LIGHT_STYLE(m_iStyle, "abcaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"); break;
			case 1: LIGHT_STYLE(m_iStyle, "acaaabaaaaaaaaaaaaaaaaaaaaaaaaaaa"); break;
			case 2: LIGHT_STYLE(m_iStyle, "aaafbaaaaaaaaaaaaaaaaaaaaaaaaaaaa"); break;
			case 3: LIGHT_STYLE(m_iStyle, "aaaaaaaaaaaaagaaaaaaaaacaaaacaaaa"); break;
		}		
		pev->frags = RANDOM_FLOAT(0.5, 10);
                   	UTIL_Sparks( pev->oldorigin );

		switch ( RANDOM_LONG(0, 2) )
		{
			case 0: EMIT_SOUND(ENT(pev), CHAN_VOICE, "materials/spark1.wav", 0.4, ATTN_IDLE); break;
			case 1: EMIT_SOUND(ENT(pev), CHAN_VOICE, "materials/spark2.wav", 0.3, ATTN_IDLE); break;
			case 2: EMIT_SOUND(ENT(pev), CHAN_VOICE, "materials/spark3.wav", 0.35, ATTN_IDLE); break;
		}
		if(pev->frags > 6.5) pev->impulse = 1;//stop sparking obsolete
	}
	pev->nextthink = gpGlobals->time + pev->frags;
}


//==================== from REBIRTH items.cpp ====================
class CCoin : public CItem
{	
public:
	void Spawn();
	void BounceCode();
	void NormalizeAngles( float *angles );
	void EXPORT ItemTouch( CBaseEntity *pOther );
	bool MyTouch( CBasePlayer *pPlayer );

	void Precache();
};

bool CCoin::MyTouch( CBasePlayer *pPlayer )
{
	return FALSE;
	//overloaded function
}

void CCoin::Spawn()
{ 
	Precache( );
		
	SET_MODEL( ENT(pev),"models/coin.mdl");
	
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;

	pev->gravity = 0.5;
	pev->friction = 0.5;
		
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize(pev, Vector(-10, -10, 0), Vector(10, 10, 10));
		
	SetTouch( &CCoin::ItemTouch );
}

LINK_ENTITY_TO_CLASS(xp_point_coin, CCoin);

void CCoin::Precache()
{
	PRECACHE_MODEL ("models/coin.mdl"); //this just precaches the model, otherwise you would get an error that it''s not precached. You can''t use unprecached models
	
	PRECACHE_SOUND( "coins/pickup1.wav" );
	PRECACHE_SOUND( "coins/pickup2.wav" );	
	
	PRECACHE_SOUND( "coins/coinBounce1.wav" );
	PRECACHE_SOUND( "coins/coinBounce2.wav" );

}

void CCoin :: NormalizeAngles( float *angles )
{
	int i;
	// Normalize angles
	for ( i = 0; i < 3; i++ )
	{
		if ( angles[i] > 180.0 )
		{
			angles[i] -= 360.0;
		}
		else if ( angles[i] < -180.0 )
		{
			angles[i] += 360.0;
		}
	}
}

void CCoin::BounceCode()
{
	if (pev->flags & FL_ONGROUND)
	{
		// add a bit of static friction
	pev->velocity = pev->velocity * CVAR_GET_FLOAT("phys_friction" );
	pev->gravity = pev->gravity * CVAR_GET_FLOAT("phys_gravity" );

	//FOOZ FUNC PHY CODE
	//FOOZ FUNC PHY CODE
	//FOOZ FUNC PHY CODE
		
	Vector savedangles = Vector( 0, 0, 0 );
	int negate = 0;
	TraceResult tr;
	// look down directly to know the surface we're lying.
			
	UTIL_TraceLine( pev->origin, pev->origin - Vector(0,0,64), ignore_monsters, edict(), &tr );

		for( int i = 0; i<3; i++ )
		{
		if( pev->angles.x < 0 )
			negate = 1;
		}

		#ifndef M_PI
		#define M_PI 3.14159265358979
		#endif
		#define ang2rad (2 * M_PI / 360)

          if ( tr.flFraction < 1.0 )
          {
			Vector forward, right, angdir, angdiry;
			Vector Angles = pev->angles;
			//Fooz
			NormalizeAngles( Angles );
		
			UTIL_MakeVectorsPrivate( Angles, forward, right, NULL );
			angdir = forward;
			Vector left = -right;
			angdiry = left;
//-?
			pev->angles.x = UTIL_VecToAngles( angdir - DotProduct(angdir, tr.vecPlaneNormal) * tr.vecPlaneNormal).x;
			pev->angles.y = UTIL_VecToAngles( angdir - DotProduct(angdir, tr.vecPlaneNormal) * tr.vecPlaneNormal).y;
			pev->angles.z = UTIL_VecToAngles( angdiry - DotProduct(angdiry, tr.vecPlaneNormal) * tr.vecPlaneNormal).x;
		}

		#undef ang2rad
		  
		  if( negate )
			pev->angles.x -= savedangles.x;
		  else
			pev->angles.x += savedangles.x;
		  			
		pev->avelocity = Vector ( 0, RANDOM_FLOAT( 50, 100 ), 0 );
	}
}

void CCoin::ItemTouch( CBaseEntity *pOther )
{
	if (!(pev->flags & FL_ONGROUND))
	{
		if ( pOther->IsBSPModel() )
		{
			pev->avelocity.x = RANDOM_FLOAT( -500, 500 );
			pev->avelocity.y = RANDOM_FLOAT( -500, 500 );
			pev->avelocity.z = RANDOM_FLOAT( -500, 500 );
		}
			
		if (RANDOM_LONG(0,1))
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/coinBounce1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		else
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/coinBounce2.wav", 1, ATTN_NORM, 0, PITCH_NORM);
	}

	BounceCode();

	// if it's not a player, ignore
	if ( !pOther->IsPlayer() )
	{
		return;
	}

	CBasePlayer *pPlayer = (CBasePlayer *)pOther;

	// ok, a player is touching this item, but can he have it?
	if ( !g_pGameRules->CanHaveItem( pPlayer, this ) )
	{
		// no? Ignore the touch.
		return;
	}

	if (MyTouch( pPlayer ))
	{
		SUB_UseTargets( pOther, USE_TOGGLE, 0 );
		SetTouch( NULL );
		
		// player grabbed the item. 
		g_pGameRules->PlayerGotItem( pPlayer, this );
				
		UTIL_Remove( this );
	}
	else if (gEvilImpulse101)
	{
		UTIL_Remove( this );
	}
}

class CGoldCoin : public CCoin
{
	void Spawn();
	bool MyTouch( CBasePlayer *pPlayer );
	void Precache();
};

bool CGoldCoin::MyTouch( CBasePlayer *pPlayer )
{
	if ( ( pPlayer->pev->weapons & (1<<WEAPON_SUIT) ) )//FIX
	{
		int iXPPoints = CVAR_GET_FLOAT( "xp_points" );

		CVAR_SET_FLOAT( "xp_points", ( iXPPoints += 10) );

		if (RANDOM_LONG(0,1))
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		else
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup2.wav", 1, ATTN_NORM, 0, PITCH_NORM);

		return TRUE; //return true to avoid errors
	}
	return FALSE;
}

void CGoldCoin::Spawn()
{ 
	Precache( );
		
	SET_MODEL( ENT(pev),"models/coins/goldXP.mdl");
	
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;

	pev->gravity = 0.8;
	pev->friction = 0.8;
		
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize(pev, Vector(-5, -5, 0), Vector(5, 5, 5));
	
	SetTouch( &CGoldCoin::ItemTouch );
}

LINK_ENTITY_TO_CLASS(xp_point_gold, CGoldCoin);

void CGoldCoin::Precache()
{
	PRECACHE_SOUND( "coins/pickup1.wav" );
	PRECACHE_SOUND( "coins/pickup2.wav" );	
	
	PRECACHE_SOUND( "coins/coinBounce1.wav" );
	PRECACHE_SOUND( "coins/coinBounce2.wav" );

	PRECACHE_MODEL ("models/coins/goldXP.mdl"); //this just precaches the model, otherwise you would get an error that it''s not precached. You can''t use unprecached models
}

class CPlateCoin : public CCoin
{
	void Spawn();
	bool MyTouch( CBasePlayer *pPlayer );
	void Precache();
};

bool CPlateCoin::MyTouch( CBasePlayer *pPlayer )
{
	if ( ( pPlayer->pev->weapons & (1<<WEAPON_SUIT) ) )//FIX
	{
		int iXPPoints = CVAR_GET_FLOAT( "xp_points" );

		CVAR_SET_FLOAT( "xp_points", ( iXPPoints += 5) );

		if (RANDOM_LONG(0,1))
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		else
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup2.wav", 1, ATTN_NORM, 0, PITCH_NORM);

		return TRUE; //return true to avoid errors
	}
	return FALSE;
}

void CPlateCoin::Spawn()
{ 
	Precache( );
		
	SET_MODEL( ENT(pev),"models/coins/PlateXP.mdl");
	
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;

	pev->gravity = 0.8;
	pev->friction = 0.8;
		
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize(pev, Vector(-5, -5, 0), Vector(5, 5, 5));
		
	SetTouch( &CPlateCoin::ItemTouch );
}

LINK_ENTITY_TO_CLASS(xp_point_plate, CPlateCoin);

void CPlateCoin::Precache()
{
	PRECACHE_MODEL ("models/coins/PlateXP.mdl"); //this just precaches the model, otherwise you would get an error that it''s not precached. You can''t use unprecached models
}

class CBrownCoin : public CCoin
{
	void Spawn();
	bool MyTouch( CBasePlayer *pPlayer );
	void Precache();
};

bool CBrownCoin::MyTouch( CBasePlayer *pPlayer )
{
	if ( ( pPlayer->pev->weapons & (1<<WEAPON_SUIT) ) )//FIX
	{
		int iXPPoints = CVAR_GET_FLOAT( "xp_points" );

		CVAR_SET_FLOAT( "xp_points", ( iXPPoints += 1) );

		if (RANDOM_LONG(0,1))
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup1.wav", 1, ATTN_NORM, 0, PITCH_NORM);
		else
			EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE, "coins/pickup2.wav", 1, ATTN_NORM, 0, PITCH_NORM);

		return TRUE; //return true to avoid errors
	}
	return FALSE;
}

void CBrownCoin::Spawn()
{ 
	Precache( );
		
	SET_MODEL( ENT(pev),"models/coins/BrownXP.mdl");
	
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid = SOLID_BBOX;

	pev->gravity = 0.8;
	pev->friction = 0.8;
		
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize(pev, Vector(-5, -5, 0), Vector(5, 5, 5));
		
	SetTouch( &CBrownCoin::ItemTouch );
}

LINK_ENTITY_TO_CLASS(xp_point_brown, CBrownCoin);

void CBrownCoin::Precache()
{
	PRECACHE_MODEL ("models/coins/BrownXP.mdl"); //this just precaches the model, otherwise you would get an error that it''s not precached. You can''t use unprecached models
}


//==================== from REBIRTH monsters.cpp ====================
class CMonsterFired : public CBaseMonster//BaseEntity//monster?
{
public:
	void Spawn();
	void Precache();

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	int DefaultClassify();

	STATE GetState()
	{
		return pev->health?STATE_ON:STATE_OFF;
	};
};

LINK_ENTITY_TO_CLASS( prop_fire, CMonsterFired );

void CMonsterFired :: Spawn ()
{
	pev->movetype = MOVETYPE_NONE;

//	pev->solid		= SOLID_BBOX;
	UTIL_SetSize( pev, Vector(-16, -16, -32), Vector(16, 16, 0) );

	pev->origin.z += 64; //dont stuck in floor 16???

	if(pev->health == 0)
	pev->health = 999999;

	m_MonsterState		= MONSTERSTATE_NONE;

	MonsterInit();//init RUNAI and add damage later...
		
	if (pev->spawnflags & SF_MONSTERFIRED_OFF)
	{
		//perhaps add code later
	}
	else
	{
		TakeDamage( pev, pev, DamageInfo( 1, DMG_SPECIALBURN ) );
	}
}

void CMonsterFired::Precache()
{
}

int CMonsterFired :: DefaultClassify()
{
	return CLASS_NONE;
}

void CMonsterFired::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (RB_ShouldToggle( useType, GetState() ))
	{
		TakeDamage( pev, pev, DamageInfo( 1, DMG_SPECIALBURN ) );//burn always
	}
}


//==================== from REBIRTH Player.cpp ====================
class CHudSprite:public CBaseEntity
{
	void Spawn();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	STATE GetState() { return pev->spawnflags & SF_HUDSPR_ACTIVE? STATE_ON:STATE_OFF; }
	void Think();
//	void	Precache();//sys
};

void CHudSprite::Spawn()
{
//	Precache();//sys
//	SET_MODEL( ENT(pev), STRING(pev->model) );

	if (FStringNull(pev->targetname))
	{
		pev->spawnflags |= SF_HUDSPR_ACTIVE;
	}

	if (pev->spawnflags & SF_HUDSPR_ACTIVE)
	{
	//	RB_SetNextThink( this, 2);
		pev->nextthink = 2;
	}
}

void CHudSprite::Think()
{
	Use(this, this, USE_ON, 0);
}

void CHudSprite::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( !pActivator || !pActivator->IsPlayer() )
	{
		pActivator = CBaseEntity::Instance(g_engfuncs.pfnPEntityOfEntIndex( 1 ));
	}

	if (RB_ShouldToggle( useType, GetState() ))
	{
		if (pev->spawnflags & SF_HUDSPR_ACTIVE)
			pev->spawnflags &= ~SF_HUDSPR_ACTIVE;
		else
			pev->spawnflags |= SF_HUDSPR_ACTIVE;
	}

//		byte   : TRUE = ENABLE icon, FALSE = DISABLE icon
//		string : the sprite name to display
//		byte   : red
//		byte   : green
//		byte   : blue
	MESSAGE_BEGIN( MSG_ONE, gmsgStatusIcon, NULL, pActivator->pev );
		WRITE_BYTE(pev->spawnflags & SF_HUDSPR_ACTIVE);
		WRITE_STRING(STRING(pev->model));
		WRITE_BYTE(pev->rendercolor.x);
		WRITE_BYTE(pev->rendercolor.y);
		WRITE_BYTE(pev->rendercolor.z);
	MESSAGE_END();
}


LINK_ENTITY_TO_CLASS( hud_sprite, CHudSprite );


//==================== from REBIRTH combat.cpp ====================
CBullet *CBullet::BulletCreate()
{
    CBullet *pBullet = GetClassPtr( (CBullet *)NULL );
    pBullet->pev->classname = MAKE_STRING("bullet");
    pBullet->Spawn();

    return pBullet;
}

void CBullet:: Spawn()
{
	//precache resources before spawn()
	Precache();

	pev->movetype = MOVETYPE_FLY;
//	pev->classname = MAKE_STRING( "bullet" );
	
	pev->solid = SOLID_BBOX;

	SET_MODEL(ENT(pev), "models/weapons/bullet.mdl");

	UTIL_SetSize( pev, Vector( 0, 0, 0), Vector(0, 0, 0) );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 5 ); // life
		WRITE_BYTE( 1 );  // width
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 100 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)
		  
	SetThink( &CBullet::PreThink );             // Das hier ist geÃ¤ndert
    pev->nextthink = gpGlobals->time + 0.2;

//	SetThink( Think );
//	pev->nextthink = gpGlobals->time + 0.1;
}

LINK_ENTITY_TO_CLASS( bullet, CBullet );

void CBullet::Precache( )
{
//	m_iTrail = PRECACHE_MODEL("sprites/streak.spr");
}

void CBullet::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CBullet *pShoot = GetClassPtr( (CBullet *)NULL );
	pShoot->Spawn();

//	pShoot->BulletCreate();

	UTIL_SetOrigin( pShoot->pev, vecStart );
	pShoot->pev->velocity = vecVelocity;
	pShoot->pev->owner = ENT(pevOwner);
}

void CBullet :: Touch ( CBaseEntity *pOther )
{
	//dont hit itself
	if (FClassnameIs(pOther->pev, "bullet"))
	return;

	TraceResult tr;
	int		iPitch;

	// splat sound
	iPitch = RANDOM_FLOAT( 90, 110 );

	EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "player/damage/ric_conc1.wav", 1, ATTN_NORM, 0, iPitch );	

	if ( !pOther->pev->takedamage )
	{
		// make a splat on the wall
		UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 10, dont_ignore_monsters, ENT( pev ), &tr );
/*		UTIL_DecalTrace(&tr, DECAL_GUNSHOT1 + RANDOM_LONG(0,3));
				
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
			WRITE_BYTE( TE_BREAKMODEL);	// position
			WRITE_COORD( tr.vecEndPos.x );
			WRITE_COORD( tr.vecEndPos.y );
			WRITE_COORD( tr.vecEndPos.z );		// size
			WRITE_COORD( 1 );
			WRITE_COORD( 1 );
			WRITE_COORD( 1 );
			WRITE_COORD( 55 );
			WRITE_COORD( 55 );
			WRITE_COORD( 55 );
			WRITE_BYTE( 10 ); 

			WRITE_SHORT( g_sConcreteGib );	//model id#

			WRITE_BYTE( 10 ); //5 gibs
			WRITE_BYTE( 2 );// 1 seconds

			WRITE_BYTE( 0 );//no sounds
		MESSAGE_END();
*/
	}
	else
	{
		pOther->TakeDamage( pev, pev, DamageInfo( rbSkill.hgruntShotgunPellets, DMG_BULLET ) );
	}

	SetTouch( NULL );
	SetThink( NULL );

	UTIL_Remove( this );
}

void CBullet::PreThink()
{
    pev->nextthink = gpGlobals->time + 0.01;
/*
 //   CBullet *pFollower = CBullet::BulletCreate();
	CBullet *pFollower = GetClassPtr( (CBullet *)NULL );

    pFollower->pev->origin = pev->origin - gpGlobals->v_forward * 10; //Etwas nach hinten verschoben
    pFollower->pev->angles = pev->angles;
    pFollower->pev->v_angle = UTIL_VecToAngles(pev->angles);
    pFollower->pev->owner = pev->owner;
    pFollower->pev->velocity = pev->velocity;
    pFollower->pev->speed = pev->speed;

    pFollower->pev->avelocity.z = -30; // Das bringt Action rein. Damit dreht sich die Kamera wÃ¤hrend des Fluges.
                        //Wer's nicht mag, macht es raus.

    SET_VIEW( pev->owner, pFollower->edict() ); //Das ist es endlich!
	*/
}

void CBullet :: Think ( )
{
	if ( CVAR_GET_FLOAT("slowmo" ) == 0 )			
	{
		SetTouch( NULL );

		UTIL_Remove( this );
	}
	else
	{
		EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/bullet.wav", 1.0, ATTN_NORM);
	}
	
	pev->nextthink = gpGlobals->time + 0.1;
}


//==================== from REBIRTH weapons.cpp ====================
class CHandGrenadeMonster : public CBaseMonster
{
public:
	void Spawn();
	void Precache();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

void CHandGrenadeMonster :: Spawn()
{
	Precache( );

	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;

	if (pev->spawnflags & SF_GRENADE_ON)
	CGrenade::ShootTimed( CBaseEntity::Instance( pev ), pev->origin, pev->angles, 3.5 );

	pev->nextthink = gpGlobals->time + 0.1;
}

LINK_ENTITY_TO_CLASS( monster_he_grenade, CHandGrenadeMonster );

LINK_ENTITY_TO_CLASS( monster_handgrenade, CHandGrenadeMonster );

void CHandGrenadeMonster :: Precache()
{	
//No precaches needed because these models are used by weapons
}

void CHandGrenadeMonster::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{	
	CGrenade::ShootTimed( CBaseEntity::Instance( pev ), pev->origin, pev->angles, 3.5 );
	
	pev->nextthink = gpGlobals->time + 0.1;
}

class CSmokeGrenadeMonster : public CBaseMonster
{
public:
	void Spawn();
	void Precache();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

void CSmokeGrenadeMonster :: Spawn()
{
	Precache( );

	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;

	if (pev->spawnflags & SF_GRENADE_ON)
	CRBGrenade::ShootTimedSmoke( pev, pev->origin, pev->angles, 25 );

	pev->nextthink = gpGlobals->time + 0.1;
}

LINK_ENTITY_TO_CLASS( monster_smoke_grenade, CSmokeGrenadeMonster );

void CSmokeGrenadeMonster :: Precache()
{	
//No precaches needed because these models are used by weapons
}

void CSmokeGrenadeMonster::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{	
	CRBGrenade::ShootTimedSmoke( pev, pev->origin, pev->angles, 25 );
	
	pev->nextthink = gpGlobals->time + 0.1;
}


} // namespace rb

// accessors for rb_player.cpp (REBIRTH's player read these classes directly)
namespace rb {
bool RB_GetRainSettings( float &distance, float &height, int &mode )
{
	edict_t *pFind = FIND_ENTITY_BY_CLASSNAME( NULL, "rain_settings" );
	if( FNullEnt( pFind ))
		return false;
	CRainSettings *p = (CRainSettings *)CBaseEntity::Instance( pFind );
	distance = p->Rain_Distance;
	height = p->pev->origin.z;
	mode = p->Rain_Mode;
	return true;
}
bool RB_GetConstantRainModify( int &drips, float &windX, float &windY, float &randX, float &randY )
{
	edict_t *pFind = FIND_ENTITY_BY_CLASSNAME( NULL, "rain_modify" );
	while( !FNullEnt( pFind ))
	{
		if( pFind->v.spawnflags & 1 )
		{
			CRainModify *p = (CRainModify *)CBaseEntity::Instance( pFind );
			drips = p->Rain_Drips; windX = p->Rain_windX; windY = p->Rain_windY;
			randX = p->Rain_randX; randY = p->Rain_randY;
			return true;
		}
		pFind = FIND_ENTITY_BY_CLASSNAME( pFind, "rain_modify" );
	}
	return false;
}
}
