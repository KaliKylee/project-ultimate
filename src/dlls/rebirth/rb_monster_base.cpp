// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_monster_base.cpp - REBIRTH's additions to CBaseMonster (REBIRTH monsterstate.cpp,
combat.cpp): vision check, corpse bouncing, angle normalisation, velocity limit.
Only the ported REBIRTH monsters call these.
*/
#include "rb_compat.h"
#include "monsters.h"
#include "basemonster.h"

bool CBaseMonster :: VisionCheck()
{											
	CBaseEntity *pLooker;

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

		if (!pSeen)
		{
		// must be a classname.
			pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
		else
		{
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
}

bool CBaseMonster :: CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen)
{
	if (pev->frags && (pLooker->pev->origin - pSeen->pev->origin).Length() > pev->frags)
		return FALSE;

//	if (pev->max_health < 360)
//	{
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
//	}

	//si no tiene NO LINE OF SIGHT, entonces tiene

	/*
	TraceResult tr;
	UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
	
	if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
		return FALSE;
	*/

	return TRUE;
}
void CBaseMonster :: NormalizeAngles( float *angles )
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

void CBaseMonster::BounceCorpse( CBaseEntity *pOther )
{
	if (!IsInWorld())
	{
		UTIL_Remove( this );
		return;
	}

	if (pev->flags & FL_ONGROUND)
	{
	// add a bit of static friction
	pev->velocity = pev->velocity * CVAR_GET_FLOAT("phys_velocity" );//0.95
	pev->avelocity = pev->avelocity * CVAR_GET_FLOAT("phys_avelocity" );//0.9
	
	Vector savedangles = Vector( 0, 0, 0 );
	int negate = 0;
	TraceResult tr;
	// look down directly to know the surface we're lying.
			
	UTIL_TraceLine( pev->origin, pev->origin - Vector(0,0,64), ignore_monsters, edict(), &tr );

#ifndef M_PI
#define M_PI 3.14159265358979
#endif
#define ang2rad (2 * M_PI / 360)

	if ( rb::phys_enable.value != 0  ) //no es cero esta _Activado_
	{
		if ( rb::phys_normalize_angles.value != 0  ) //no es cero esta _Activado_
		{
			if ( tr.flFraction < 1.0 )
			{
				Vector forward, right, angdir, angdiry;
				Vector Angles = pev->angles;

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
		}
	}
	#undef ang2rad
}
		
	if ( pOther->IsBSPModel() )
	{		
		Vector vecForward = gpGlobals->v_forward;	
		Vector vecRight = gpGlobals->v_right;
		Vector vecUp = gpGlobals->v_up;

		Vector vecSrc;

		vecSrc = pev->origin + vecForward * RANDOM_FLOAT( -4, 4 ) + vecRight * RANDOM_FLOAT( -4, 4 ) + vecUp * RANDOM_FLOAT( 2, 8 );//!!-32??

		int pitch = 95 + RANDOM_LONG(0,29);
/*
		switch (RANDOM_LONG(0,3))
		{
			case 0: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "common/bodydrop1.wav", 1, ATTN_NORM, 0, pitch); break;
			case 1: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "common/bodydrop2.wav", 1, ATTN_NORM, 0, pitch); break;
			case 2: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "common/bodydrop3.wav", 1, ATTN_NORM, 0, pitch); break;
			case 3: EMIT_SOUND_DYN( ENT(pev), CHAN_VOICE, "common/bodydrop4.wav", 1, ATTN_NORM, 0, pitch); break;
		}*/	
/*
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
			WRITE_SHORT(0);
			WRITE_BYTE(0);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_SHORT(iDefaultDrop);
		MESSAGE_END();*/
	}
	LimitVelocity();

	UTIL_SetOrigin( pev, pev->origin );// link into world.
}

void CBaseMonster :: LimitVelocity()
{
	float length = pev->velocity.Length();

	// ceiling at 1500.  The gib velocity equation is not bounded properly.  Rather than tune it
	// in 3 separate places again, I'll just limit it here.
	if ( length > 1500.0 )
		pev->velocity = pev->velocity.Normalize() * 1500;		// This should really be sv_maxvelocity * 0.75 or something
}
