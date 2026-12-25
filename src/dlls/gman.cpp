/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/
//=========================================================
// GMan - misunderstood servant of the people
//=========================================================
#include	"extdll.h"
#include	"util.h"
#include	"cbase.h"
#include	"monsters.h"
#include	"schedule.h"
#include	"combat.h"
#include	"func_break.h"
#include	"studio.h"

//=========================================================
// Monster's Anim Events Go Here
//=========================================================

class CGMan : public CBaseMonster
{
public:
	void Spawn() override;
	void Precache() override;
	const char* DefaultModel() override { return "models/gman.mdl"; }
	float DefaultHealth() override { return 1.0f; }	// Half-Payne: one hit
	void SetYawSpeed() override;
	int DefaultClassify() override;
	const char* DefaultDisplayName() override { return "G-man"; }
	void HandleAnimEvent( MonsterEvent_t *pEvent ) override;
	int DefaultISoundMask() override;

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	void StartTask( Task_t *pTask ) override;
	void RunTask( Task_t *pTask ) override;
	// Project: Ultimate - killable, like in Half-Payne (suXinjke): he bleeds, dies (his own
	// "gutshot"/"headshot" death animations, tools/gman_death_anims.py, or the ragdoll) and
	// explosions gib him. Nobody hates him (CLASS_NONE): only you can kill him.
	bool HasHumanGibs() override { return true; }
	// ...and he lets go of his briefcase (ult_gman_case below)
	KilledResult Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib ) override;

	void PlayScriptedSentence( const char *pszSentence, float duration, float volume, float attenuation, bool bConcurrent, CBaseEntity *pListener ) override;

	Vector DefaultMinHullSize() override { return VEC_HUMAN_HULL_MIN; }
	Vector DefaultMaxHullSize() override { return VEC_HUMAN_HULL_MAX; }

	EHANDLE m_hPlayer;
	EHANDLE m_hTalkTarget;
	float m_flTalkTime;
};

LINK_ENTITY_TO_CLASS( monster_gman, CGMan )

TYPEDESCRIPTION	CGMan::m_SaveData[] =
{
	DEFINE_FIELD( CGMan, m_hTalkTarget, FIELD_EHANDLE ),
	DEFINE_FIELD( CGMan, m_flTalkTime, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CGMan, CBaseMonster )

//=========================================================
// Classify - indicates this monster's place in the 
// relationship table.
//=========================================================
int CGMan::DefaultClassify()
{
	return CLASS_NONE;
}

//=========================================================
// SetYawSpeed - allows each sequence to have a different
// turn rate associated with it.
//=========================================================
void CGMan::SetYawSpeed()
{
	int ys;

	switch( m_Activity )
	{
	case ACT_IDLE:
	default:
		ys = 90;
	}

	pev->yaw_speed = ys;
}

//=========================================================
// HandleAnimEvent - catches the monster-specific messages
// that occur when tagged animation frames are played.
//=========================================================
void CGMan::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch( pEvent->event )
	{
	case 0:
	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

//=========================================================
// ISoundMask - generic monster can't hear.
//=========================================================
int CGMan::DefaultISoundMask()
{
	return 0;
}

//=========================================================
// Spawn
//=========================================================
void CGMan::Spawn()
{
	Precache();

	SetMyModel();
	SetMySize();

	pev->solid		= SOLID_SLIDEBOX;
	pev->movetype		= MOVETYPE_STEP;
	SetMyBloodColor( BLOOD_COLOR_RED );
	SetMyHealth();
	SetMyFieldOfView(0.5f);// indicates the width of this monster's forward view cone ( as a dotproduct result )
	m_MonsterState		= MONSTERSTATE_NONE;

	MonsterInit();
}

//=========================================================
// Precache - precaches all resources this monster needs
//=========================================================
void CGMan::Precache()
{
	PrecacheMyModel();
	PrecacheMyGibModel();
	UTIL_PrecacheOther( "ult_gman_case" );
}

//=========================================================
// Project: Ultimate - the G-Man's briefcase. When he dies his body switches to the option
// without it (gman.mdl body part 0, "gman_nocase", tools/gman_case.py) and the case falls
// from his hand as an object of its own (models/gman_case.mdl): a physics box you can push,
// shoot, carry (USE) and throw, like the crates.
//=========================================================
extern bool Phys_Ready();
extern bool Phys_IsProp( CBaseEntity *e );
extern bool Phys_AddModelBox( CBaseEntity *e, const Vector &half, float mass, int material, const Vector &vel, const Vector &avel );

class CGManCase : public CBaseAnimating
{
public:
	void Spawn() override
	{
		Precache();
		SET_MODEL( ENT( pev ), "models/gman_case.mdl" );
		UTIL_SetSize( pev, Vector( -7, -7, -7 ), Vector( 7, 7, 7 ));
		pev->solid = SOLID_TRIGGER;
		pev->movetype = MOVETYPE_TOSS;
		pev->takedamage = DAMAGE_NO;
		pev->sequence = 0; pev->frame = 0; pev->framerate = 0;
		SetThink( &CGManCase::CaseThink );
		pev->nextthink = gpGlobals->time + 0.01f;
	}
	void Precache() override
	{
		PRECACHE_MODEL( "models/gman_case.mdl" );
	}
	// a physics object as soon as the physics world is there (again: after a saved game
	// is loaded the props are made anew)
	void EXPORT CaseThink()
	{
		if( !Phys_IsProp( this ) && Phys_Ready() )
		{
			const Vector vel = pev->velocity, avel = pev->avelocity;
			Phys_AddModelBox( this, Vector( 7.2f, 1.4f, 6.5f ), 6.0f, matMetal, vel, avel );
		}
		pev->nextthink = gpGlobals->time + 0.5f;
	}
};
LINK_ENTITY_TO_CLASS( ult_gman_case, CGManCase )

KilledResult CGMan::Killed( entvars_t *pevInflictor, entvars_t *pevAttacker, int iGib )
{
	if( GetBodygroup( 0 ) == 0 )
	{
		// gman.mdl: body part 0 option 1 is his body without the case
		studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( edict() );
		mstudiobodyparts_t *parts = phdr ? (mstudiobodyparts_t *)( (byte *)phdr + phdr->bodypartindex ) : NULL;
		if( parts && parts[0].nummodels >= 2 )
		{
			SetBodygroup( 0, 1 );
			// the case hangs from his right hand: drop it there, as it was held
			Vector hand, ang;
			GetBonePosition( 35, hand, ang );	// Bip01 R Hand
			if( ( hand - pev->origin ).Length() > 80.0f )
				hand = pev->origin + Vector( 0, 0, 30 );
			UTIL_MakeVectors( pev->angles );
			CBaseEntity *pCase = CBaseEntity::Create( "ult_gman_case", hand + gpGlobals->v_right * 6.0f - Vector( 0, 0, 8 ), Vector( 0, pev->angles.y, 0 ), NULL );
			if( pCase )
			{
				pCase->pev->velocity = pev->velocity + gpGlobals->v_right * RANDOM_FLOAT( 20, 60 ) + Vector( 0, 0, 40 );
				pCase->pev->avelocity = Vector( RANDOM_FLOAT( -90, 90 ), RANDOM_FLOAT( -60, 60 ), RANDOM_FLOAT( -120, 120 ));
			}
		}
	}
	return CBaseMonster::Killed( pevInflictor, pevAttacker, iGib );
}

//=========================================================
// AI Schedules Specific to this monster
//=========================================================

void CGMan::StartTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_WAIT:
		if( m_hPlayer == 0 )
		{
			m_hPlayer = UTIL_FindEntityByClassname( NULL, "player" );
		}
		break;
	}
	CBaseMonster::StartTask( pTask );
}

void CGMan::RunTask( Task_t *pTask )
{
	switch( pTask->iTask )
	{
	case TASK_WAIT:
		// look at who I'm talking to
		if( m_flTalkTime > gpGlobals->time && m_hTalkTarget != 0 )
		{
			float yaw = VecToYaw( m_hTalkTarget->pev->origin - pev->origin ) - pev->angles.y;

			if( yaw > 180 )
				yaw -= 360;
			if( yaw < -180 )
				yaw += 360;

			// turn towards vector
			SetBoneController( 0, yaw );
		}
		// look at player, but only if playing a "safe" idle animation
		else if( m_hPlayer != 0 && pev->sequence == 0 )
		{
			float yaw = VecToYaw( m_hPlayer->pev->origin - pev->origin ) - pev->angles.y;

			if( yaw > 180 )
				yaw -= 360;
			if( yaw < -180 )
				yaw += 360;

			// turn towards vector
			SetBoneController( 0, yaw );
		}
		else 
		{
			SetBoneController( 0, 0 );
		}
		CBaseMonster::RunTask( pTask );
		break;
	case TASK_DIE:
		{
			// Half-Payne: his own death animations (he has no others): shot in the belly he
			// doubles over, anything else drops him like a head shot
			const int seq = LookupSequence( m_LastHitGroup == HITGROUP_STOMACH ? "gutshot" : "headshot" );
			if( seq >= 0 && pev->sequence != LookupSequence( "gutshot" ) && pev->sequence != LookupSequence( "headshot" ) )
			{
				SetBoneController( 0, 0 );
				pev->sequence = seq;
				pev->frame = 0;
				ResetSequenceInfo();
			}
			CBaseMonster::RunTask( pTask );
		}
		break;
	default:
		SetBoneController( 0, 0 );
		CBaseMonster::RunTask( pTask );
		break;
	}
}

void CGMan::PlayScriptedSentence(const char *pszSentence, float duration, float volume, float attenuation, bool bConcurrent, CBaseEntity *pListener )
{
	CBaseMonster::PlayScriptedSentence( pszSentence, duration, volume, attenuation, bConcurrent, pListener );

	m_flTalkTime = gpGlobals->time + duration;
	m_hTalkTarget = pListener;
}
