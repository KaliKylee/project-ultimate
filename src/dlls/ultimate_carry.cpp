/*
ultimate_carry.cpp - pick up and carry objects (Half-Life: Ultimate)

Press USE on a pushable crate or box (func_pushable) to lift it; it floats in
front of you and follows your view. USE again sets it down, ATTACK throws it.
Too heavy (big) crates can't be lifted, and you can't lift the one you stand on.

Cvars: carry_enable (1), carry_maxsize (100 units), carry_throw (600).
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"

// physics props (ultimate_physprops.cpp)
extern bool Phys_IsProp( CBaseEntity *e );
extern bool Phys_Carry( CBaseEntity *e, CBaseEntity *pCarrier );
extern void Phys_CarryTarget( CBaseEntity *e, const Vector &target );
extern void Phys_Release( CBaseEntity *e, const Vector &vel, bool thrown );
extern Vector Phys_Center( CBaseEntity *e );
extern Vector Phys_Size( CBaseEntity *e );

cvar_t carry_enable  = { "carry_enable", "1", FCVAR_SERVER };
cvar_t carry_maxsize = { "carry_maxsize", "100", FCVAR_SERVER };
cvar_t carry_throw   = { "carry_throw", "600", FCVAR_SERVER };

struct CarryState
{
	EHANDLE hObject;
	float flDistance;
	edict_t *pOldOwner;
	bool ragdoll;		// a dead headcrab / houndeye: its ragdoll (client physics) is held
};
extern bool Rag_IsCarryable( CBaseEntity *pEnt );
extern void Rag_Carry( CBaseEntity *pEnt, bool on, float dist, const Vector &vel );
static CarryState g_Carry[MAX_CLIENTS + 1];

static CarryState *StateFor( CBasePlayer *pPlayer )
{
	const int idx = pPlayer->entindex();
	if( idx < 1 || idx > MAX_CLIENTS )
		return NULL;
	return &g_Carry[idx];
}

void Carry_RegisterCvars()
{
	CVAR_REGISTER( &carry_enable );
	CVAR_REGISTER( &carry_maxsize );
	CVAR_REGISTER( &carry_throw );
}

// bTake: it is the one picked up (a head or a gib becomes a physics object only then -
// looking for the nearest one must not turn every head and gib near it into one)
static bool CanCarry( CBasePlayer *pPlayer, CBaseEntity *pEnt, bool bTake = false )
{
	if( !pEnt || pEnt->IsPlayer() || pEnt->MyMonsterPointer() )
		return false;
	if( FClassnameIs( pEnt->pev, "gore_head" ) || FClassnameIs( pEnt->pev, "gib" ))
	{
		if( FBitSet( pEnt->pev->flags, FL_KILLME ) || pEnt->pev->solid == SOLID_NOT || pEnt->pev->rendermode == kRenderTransTexture )
			return false;	// gone, or fading out
		if( !bTake )
			return true;
		extern bool Gore_HeadPickup( CBaseEntity *pHead );
		extern bool Gore_CanCarryGib( CBaseEntity *pEnt );
		// a physics object while carried, a gib again when let go
		return FClassnameIs( pEnt->pev, "gore_head" ) ? Gore_HeadPickup( pEnt ) : Gore_CanCarryGib( pEnt );
	}
	// the G-Man's briefcase (gman.cpp): always a physics object
	if( FClassnameIs( pEnt->pev, "ult_gman_case" ))
		return !FBitSet( pEnt->pev->flags, FL_KILLME ) && Phys_IsProp( pEnt );
	if( !FClassnameIs( pEnt->pev, "func_pushable" ) )
		return false;
	if( FBitSet( pEnt->pev->spawnflags, ( 1 << 24 ) ) )	// SF_PUSHABLE_DISABLED: a map wants it fixed
		return false;
	const Vector size = Phys_Size( pEnt );
	const float flMax = carry_maxsize.value;
	if( size.x > flMax || size.y > flMax || size.z > flMax )
		return false;
	if( pPlayer->pev->groundentity == pEnt->edict() )
		return false;
	return true;
}

static void Drop( CBasePlayer *pPlayer, CarryState *st, const Vector &vecVelocity, bool thrown = false )
{
	CBaseEntity *pObj = st->hObject;
	if( st->ragdoll )
	{
		if( pObj ) Rag_Carry( pObj, false, 0, vecVelocity );
		st->hObject = NULL; st->pOldOwner = NULL; st->ragdoll = false;
		pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.3f;
		return;
	}
	if( pObj && thrown )	// thrown with ATTACK, not let go
	{
		extern void Ach_Event( const char * );
		Ach_Event( FClassnameIs( pObj->pev, "gore_head" ) ? "headthrow" : "throw" );
	}
	if( pObj && Phys_IsProp( pObj ))
	{
		Phys_Release( pObj, vecVelocity, thrown );
		pObj->pev->owner = st->pOldOwner;
		extern void Gore_HeadReleased( CBaseEntity *pHead, const Vector &from );
		const bool gib = FClassnameIs( pObj->pev, "gore_head" ) || FClassnameIs( pObj->pev, "gib" );
		Gore_HeadReleased( pObj, pPlayer->pev->origin + pPlayer->pev->view_ofs );	// a severed head or a gib: a gib again
		if( gib )
			pObj->pev->owner = pPlayer->edict();	// it flies through you, it never lands on you or sticks in you
	}
	else if( pObj )
	{
		pObj->pev->velocity = vecVelocity;
		pObj->pev->owner = st->pOldOwner;
		pObj->pev->gravity = 1.0f;
	}
	st->hObject = NULL;
	st->pOldOwner = NULL;
	pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.3f;
}

void Carry_Drop( CBasePlayer *pPlayer )
{
	CarryState *st = StateFor( pPlayer );
	if( st && st->hObject )
		Drop( pPlayer, st, g_vecZero );
}

// the player kicks what he holds (ultimate_postal.cpp): let go with that speed, as a throw
CBaseEntity *Carry_Kick( CBasePlayer *pPlayer, const Vector &vel )
{
	CarryState *st = StateFor( pPlayer );
	if( !st || !st->hObject ) return NULL;
	CBaseEntity *pObj = st->hObject;
	Drop( pPlayer, st, vel, true );
	return pObj;
}

// Called when USE is pressed. Returns true when the press was used for carrying.
bool Carry_UsePressed( CBasePlayer *pPlayer )
{
	CarryState *st = StateFor( pPlayer );
	if( !st || carry_enable.value <= 0 )
		return false;

	if( st->hObject )
	{
		Drop( pPlayer, st, pPlayer->pev->velocity * 0.5f );
		return true;
	}

	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	const Vector vecSrc = pPlayer->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 96, dont_ignore_monsters, pPlayer->edict(), &tr );
	CBaseEntity *pEnt = ( tr.flFraction < 1.0f && tr.pHit ) ? CBaseEntity::Instance( tr.pHit ) : NULL;
	// a dead headcrab or houndeye near where you look: pick its body up (the ragdoll)
	if( !CanCarry( pPlayer, pEnt ))
	{
		TraceResult trFar;
		UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 128, ignore_monsters, pPlayer->edict(), &trFar );
		const float reach = 128.0f * trFar.flFraction + 24.0f;
		CBaseEntity *best = NULL; float bestAlong = 1e9f;
		for( CBaseEntity *c = NULL; ( c = UTIL_FindEntityInSphere( c, vecSrc, reach + 32 )) != NULL; )
		{
			if( !Rag_IsCarryable( c )) continue;
			const Vector o = c->pev->origin + Vector( 0, 0, 6 );
			const float along = DotProduct( o - vecSrc, gpGlobals->v_forward );
			if( along < 0 || along > reach ) continue;
			const float off = ( o - ( vecSrc + gpGlobals->v_forward * along )).Length();
			if( off < 24.0f + along * 0.25f && along < bestAlong ) { bestAlong = along; best = c; }
		}
		if( best )
		{
			st->hObject = best; st->pOldOwner = NULL; st->ragdoll = true;
			st->flDistance = FClassnameIs( best->pev, "monster_houndeye" ) ? 56.0f : 44.0f;
			Rag_Carry( best, true, st->flDistance, g_vecZero );
			EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "common/wpn_select.wav", 0.4f, ATTN_NORM );
			return true;
		}
	}
	if( !CanCarry( pPlayer, pEnt ))
	{
		// small things (severed heads, gibs) are hard to hit with a line: take the nearest
		// one near where you look (a cone: 16 units close up, more further away), up to
		// 128 units, in front of the wall you look at
		pEnt = NULL;
		float best = 1e9f;
		TraceResult trFar;
		UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 128, ignore_monsters, pPlayer->edict(), &trFar );
		const float reach = 128.0f * trFar.flFraction + 16.0f;
		static const char *classes[] = { "gore_head", "gib", "ult_gman_case" };
		for( const char *cls : classes )
		{
			CBaseEntity *pSmall = NULL;
			while(( pSmall = UTIL_FindEntityByClassname( pSmall, cls )) != NULL )
			{
				if( FBitSet( pSmall->pev->flags, FL_KILLME ) || pSmall->pev->solid == SOLID_NOT )
					continue;
				const Vector c = Phys_IsProp( pSmall ) ? Phys_Center( pSmall ) : pSmall->pev->origin;
				const float along = DotProduct( c - vecSrc, gpGlobals->v_forward );
				if( along < 0 || along > reach )
					continue;
				const float off = ( c - ( vecSrc + gpGlobals->v_forward * along )).Length();
				// heads first: a gib must be clearly nearer to win
				const float score = along + ( cls[0] == 'g' && cls[1] == 'i' ? 24.0f : 0.0f );
				if( off < 16.0f + along * 0.2f && score < best && CanCarry( pPlayer, pSmall ))
				{
					best = score;
					pEnt = pSmall;
				}
			}
		}
		if( !pEnt )
			return false;
	}

	if(( FClassnameIs( pEnt->pev, "gore_head" ) || FClassnameIs( pEnt->pev, "gib" )) && !CanCarry( pPlayer, pEnt, true ))
		return false;
	const Vector size = Phys_Size( pEnt );
	st->hObject = pEnt;
	st->ragdoll = false;
	st->pOldOwner = pEnt->pev->owner;
	st->flDistance = Q_max( size.x, size.y ) * 0.5f + 40.0f;
	pEnt->pev->owner = pPlayer->edict();	// no collision with the carrier
	if( !Phys_Carry( pEnt, pPlayer ))
		pEnt->pev->gravity = 0.01f;
	{ extern void Ach_Event( const char * ); Ach_Event( FClassnameIs( pEnt->pev, "gore_head" ) ? "headpick" : "carry" ); }
	EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "common/wpn_select.wav", 0.4f, ATTN_NORM );
	return true;
}

// Called every frame from PostThink, before the weapons
void Carry_Think( CBasePlayer *pPlayer )
{
	CarryState *st = StateFor( pPlayer );
	if( !st || !st->hObject )
		return;
	CBaseEntity *pObj = st->hObject;
	if( st->ragdoll )
	{
		UTIL_MakeVectors( pPlayer->pev->v_angle );
		if( !pPlayer->IsAlive() || !pObj || !Rag_IsCarryable( pObj ))
			Drop( pPlayer, st, g_vecZero );
		else if( pPlayer->m_afButtonPressed & IN_ATTACK )
		{
			Drop( pPlayer, st, gpGlobals->v_forward * carry_throw.value + pPlayer->pev->velocity, true );
			pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5f;
		}
		else
			pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.2f;
		return;
	}
	if( !pPlayer->IsAlive() || carry_enable.value <= 0 || !pObj || pObj->pev->solid == SOLID_NOT )
	{
		Drop( pPlayer, st, g_vecZero );
		return;
	}

	UTIL_MakeVectors( pPlayer->pev->v_angle );
	const Vector vecEye = pPlayer->pev->origin + pPlayer->pev->view_ofs;
	Vector vecTarget = vecEye + gpGlobals->v_forward * st->flDistance;
	const Vector vecCenter = Phys_Center( pObj );

	// keep it out of the floor below your feet
	const float flMinZ = pPlayer->pev->origin.z + pPlayer->pev->mins.z + Phys_Size( pObj ).z * 0.5f + 1.0f;
	if( vecTarget.z < flMinZ && vecCenter.z <= flMinZ + 8.0f )
		vecTarget.z = flMinZ;

	// never into a wall or the floor: the physics spring pulls hard and would push a small
	// thing (a severed head) half way into the floor when you look down
	{
		const float r = Phys_Size( pObj ).z * 0.5f + 1.0f;
		TraceResult tr;
		UTIL_TraceLine( vecEye, vecTarget, ignore_monsters, pPlayer->edict(), &tr );
		if( tr.flFraction < 1.0f )
			vecTarget = tr.vecEndPos - gpGlobals->v_forward * r;
		UTIL_TraceLine( vecTarget + Vector( 0, 0, r ), vecTarget - Vector( 0, 0, r ), ignore_monsters, pPlayer->edict(), &tr );
		if( !tr.fStartSolid && tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f )
			vecTarget.z = Q_max( vecTarget.z, tr.vecEndPos.z + r );
	}

	Vector vecDelta = vecTarget - vecCenter;
	const float flDist = vecDelta.Length();
	if( flDist > st->flDistance + 96.0f )
	{
		Drop( pPlayer, st, g_vecZero );	// snagged on something
		return;
	}

	// no shooting while you hold something: ATTACK throws it
	if( Phys_IsProp( pObj ))
	{
		Phys_CarryTarget( pObj, vecTarget );
		if( pPlayer->m_afButtonPressed & IN_ATTACK )
		{
			Drop( pPlayer, st, gpGlobals->v_forward * carry_throw.value + pPlayer->pev->velocity, true );
			pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5f;
			return;
		}
		pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.2f;
		return;
	}

	Vector vecVel = vecDelta * 12.0f + pPlayer->pev->velocity * 0.3f;
	if( vecVel.Length() > 900.0f )
		vecVel = vecVel.Normalize() * 900.0f;
	pObj->pev->velocity = vecVel;
	ClearBits( pObj->pev->flags, FL_ONGROUND );

	// no shooting while you hold something: ATTACK throws it
	if( pPlayer->m_afButtonPressed & IN_ATTACK )
	{
		Drop( pPlayer, st, gpGlobals->v_forward * carry_throw.value + pPlayer->pev->velocity, true );	// thrown: only props use the flag for themselves
		pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5f;
		return;
	}
	pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.2f;
}

bool Carry_IsCarrying( CBasePlayer *pPlayer )
{
	CarryState *st = StateFor( pPlayer );
	return st && st->hObject;
}
