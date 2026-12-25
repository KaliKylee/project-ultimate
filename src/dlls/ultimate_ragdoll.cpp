/*
ultimate_ragdoll.cpp - server side of the ragdolls (Project: Ultimate)

The physics run on the client (cl_dll/ultimate_ragdoll.cpp, Bullet). The
server only says when it happens:
  * a monster finishes its death animation (TASK_DIE) -> the client turns the
    body into a ragdoll from that last frame, so the death animation always
    plays first;
  * a corpse is hit (bullets, crowbar, anything) -> push the limb that was hit;
  * an explosion -> push every ragdoll around it;
  * the corpse is gibbed / removed -> drop the ragdoll.
The client reports where the body came to rest ("rag_pos"), and the corpse's
hit box is moved there, so you can still shoot, gib and behead what you see.

Gibbing and dismemberment are untouched: heads come off before the body goes
limp (the headless body is what gets ragdolled), explosions still gib.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "player.h"
#include "weapons.h"

cvar_t rag_enable = { "rag_enable", "1", FCVAR_SERVER };
cvar_t rag_deathanim = { "rag_deathanim", "0", FCVAR_SERVER | FCVAR_ARCHIVE };	// 1: play the death animation first (old behaviour)

// the hit that killed: the ragdoll starts with its push (like Half-Life 2)
struct RagLastHit { Vector pos, dir; float dmg, time; };
static RagLastHit g_lastHit[2048];
struct RagLastBlast { Vector pos; float radius, dmg, time; };
static RagLastBlast g_lastBlast[4];
static int g_blastNext;

static int gmsgRagdoll = 0;
static float g_flRagResendTime = 0;

enum { RAG_START = 1, RAG_KILL = 2, RAG_HIT = 3, RAG_BLAST = 4, RAG_KICK = 6, RAG_CARRY = 7 };

void Rag_RegisterCvars()
{
	CVAR_REGISTER( &rag_enable );
	CVAR_REGISTER( &rag_deathanim );
}

void Rag_LinkUserMessages()
{
	if( !gmsgRagdoll )
		gmsgRagdoll = REG_USER_MSG( "Ragdoll", -1 );
}

// monsters that keep their own death: bosses, things that hang or fly, turrets
static bool Rag_Excluded( CBaseEntity *pEnt )
{
	static const char *s_szNo[] = {
		"monster_gargantua", "monster_babygarg", "monster_bigmomma", "monster_nihilanth",
		"monster_tentacle", "monster_apache", "monster_osprey",
		"monster_barnacle", "monster_ichthyosaur", "monster_leech", "monster_flyer",
		"monster_turret", "monster_miniturret", "monster_sentry", "monster_hornet",
		"monster_snark", "monster_cockroach", "monster_bloater", "monster_furniture",
		"monster_generic", "monster_kingpin", "monster_pitworm", "monster_pitworm_up",
		"monster_geneworm", "monster_blkop_apache", "monster_mortar", "monster_tripmine",
		"monster_satchel", "monster_rat", "monster_flybee", "monster_scientist_sitting",
		NULL };
	const char *cls = STRING( pEnt->pev->classname );
	for( int i = 0; s_szNo[i]; i++ )
		if( !stricmp( cls, s_szNo[i] ) )
			return true;
	if( pEnt->pev->movetype == MOVETYPE_FLY )
		return true;
	return false;
}

static bool Rag_IsCorpse( CBaseEntity *pEnt )
{
	return pEnt && FBitSet( pEnt->pev->flags, FL_MONSTER ) && pEnt->pev->deadflag == DEAD_DEAD
		&& !FBitSet( pEnt->pev->effects, EF_NODRAW ) && pEnt->pev->modelindex && !Rag_Excluded( pEnt );
}

static void Rag_SendStart( CBaseEntity *pEnt, bool fresh = false )
{
	const int idx = pEnt->entindex();
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_START );
		WRITE_SHORT( idx );
		// a fresh death: the body keeps its speed and gets the killing hit /
		// the blasts around it (a corpse re-sent after a level load does not)
		const RagLastHit *h = ( fresh && idx > 0 && idx < 2048 && gpGlobals->time - g_lastHit[idx].time < 1.0f ) ? &g_lastHit[idx] : NULL;
		int flags = fresh ? 1 : 0;
		if( h ) flags |= 2;
		// blood pool under the body once it lies still (client, ultimate_blood.cpp):
		// 4 = red blood, 8 = alien (yellow)
		{
			CBaseMonster *pMon = pEnt->MyMonsterPointer();
			const int col = pMon ? pMon->m_bloodColor : DONT_BLEED;
			extern cvar_t gore_bloodpools;
			if( fresh && col != DONT_BLEED && UTIL_ShouldShowBlood( col ) && gore_bloodpools.value > 0 )
				flags |= IsReddishBlood( col ) ? 4 : 8;
		}
		WRITE_BYTE( flags );
		if( fresh )
		{
			WRITE_COORD( pEnt->pev->velocity.x );
			WRITE_COORD( pEnt->pev->velocity.y );
			WRITE_COORD( pEnt->pev->velocity.z );
		}
		if( h )
		{
			WRITE_COORD( h->pos.x ); WRITE_COORD( h->pos.y ); WRITE_COORD( h->pos.z );
			WRITE_COORD( h->dir.x * 100 ); WRITE_COORD( h->dir.y * 100 ); WRITE_COORD( h->dir.z * 100 );
			WRITE_SHORT( (int)Q_min( h->dmg, 30000.0f ) );
		}
	MESSAGE_END();
	if( fresh )
	{
		// explosions a moment ago: send them again so they throw the new ragdoll
		for( int i = 0; i < 4; i++ )
		{
			const RagLastBlast &b = g_lastBlast[i];
			if( gpGlobals->time - b.time > 1.0f || b.radius <= 0 || ( b.pos - pEnt->Center() ).Length() > b.radius + 64 )
				continue;
			MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
				WRITE_BYTE( 5 /* RAG_BLASTONE */ );
				WRITE_SHORT( idx );
				WRITE_COORD( b.pos.x ); WRITE_COORD( b.pos.y ); WRITE_COORD( b.pos.z );
				WRITE_SHORT( (int)Q_min( b.radius, 30000.0f ) );
				WRITE_SHORT( (int)Q_min( b.dmg, 30000.0f ) );
			MESSAGE_END();
		}
	}
}

// combat.cpp TraceAttack: remember the last hit of every monster
void Rag_RecordHit( CBaseEntity *pEnt, const Vector &vecPos, const Vector &vecDir, float flDamage )
{
	const int idx = pEnt ? pEnt->entindex() : 0;
	if( idx <= 0 || idx >= 2048 ) return;
	RagLastHit &h = g_lastHit[idx];
	if( gpGlobals->time - h.time < 0.05f && h.dmg > 0 )
		h.dmg += flDamage;	// shotgun pellets add up
	else
		h.dmg = flDamage;
	h.pos = vecPos; h.dir = vecDir; h.time = gpGlobals->time;
}

// schedule.cpp TASK_DIE: Half-Life 2 style - no death animation, the body
// goes limp the moment it dies (bosses and other excluded monsters keep theirs)
bool Rag_SkipDeathAnimation( CBaseMonster *pMonster )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 || rag_deathanim.value > 0 || !pMonster )
		return false;
	if( FBitSet( pMonster->pev->effects, EF_NODRAW ) || !pMonster->pev->modelindex || Rag_Excluded( pMonster ) )
		return false;
	return true;
}

// schedule.cpp, TASK_DIE: the death animation just ended
// corpses whose server pose is still the first frame of the death animation (the body
// went limp at once): a moment later it is set to the animation's last frame, lying down -
// the client has its ragdoll by then, and whenever the client has to build the ragdoll
// again (a level load, coming back to this level, the client dropped it) it starts from
// a body lying on the floor instead of one standing up in its idle pose
static struct { EHANDLE h; float time; } g_layDown[64];
void Rag_MonsterDead( CBaseMonster *pMonster )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 || !Rag_IsCorpse( pMonster ) )
		return;
	Rag_SendStart( pMonster, true );
	for( auto &l : g_layDown )
		if( !( (CBaseEntity *)l.h ) || l.time == 0 )
		{
			l.h = pMonster; l.time = gpGlobals->time + 0.6f;
			return;
		}
	pMonster->pev->frame = 255;	// list full: now
}
static void Rag_LayDownFrame()
{
	for( auto &l : g_layDown )
	{
		if( l.time == 0 || gpGlobals->time < l.time ) continue;
		CBaseEntity *e = l.h;
		l.time = 0; l.h = NULL;
		if( e && e->pev->deadflag == DEAD_DEAD )
		{
			e->pev->frame = 255;
			e->pev->framerate = 0;
		}
	}
}

void Rag_EntityRemoved( CBaseEntity *pEnt )
{
	if( !gmsgRagdoll || !pEnt || !FBitSet( pEnt->pev->flags, FL_MONSTER ) )
		return;
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_KILL );
		WRITE_SHORT( pEnt->entindex() );
	MESSAGE_END();
}

// a corpse was hit: push the limb nearest to the hit
void Rag_CorpseHit( CBaseMonster *pMonster, const Vector &vecPos, const Vector &vecDir, float flDamage )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 || !Rag_IsCorpse( pMonster ) )
		return;
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_HIT );
		WRITE_SHORT( pMonster->entindex() );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_COORD( vecDir.x * 100 );
		WRITE_COORD( vecDir.y * 100 );
		WRITE_COORD( vecDir.z * 100 );
		WRITE_SHORT( (int)Q_min( flDamage, 30000.0f ) );
	MESSAGE_END();
}

// the player picks up / lets go of a small body (ultimate_carry.cpp): headcrabs and houndeyes
bool Rag_IsCarryable( CBaseEntity *pEnt )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 || !Rag_IsCorpse( pEnt ) || FBitSet( pEnt->pev->flags, FL_KILLME ))
		return false;
	return FClassnameIs( pEnt->pev, "monster_headcrab" ) || FClassnameIs( pEnt->pev, "monster_babycrab" ) || FClassnameIs( pEnt->pev, "monster_houndeye" );
}
void Rag_Carry( CBaseEntity *pEnt, bool on, float dist, const Vector &vel )
{
	if( !gmsgRagdoll ) return;
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_CARRY );
		WRITE_SHORT( pEnt->entindex() );
		WRITE_BYTE( on ? 1 : 0 );
		if( on ) WRITE_COORD( dist );
		else { WRITE_COORD( vel.x ); WRITE_COORD( vel.y ); WRITE_COORD( vel.z ); }
	MESSAGE_END();
}

// the player's kick (ultimate_postal.cpp): the client boots every ragdoll with a limb near the foot
void Rag_Kick( const Vector &pos, const Vector &dir, float radius, float dmg )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 )
		return;
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_KICK );
		WRITE_COORD( pos.x ); WRITE_COORD( pos.y ); WRITE_COORD( pos.z );
		WRITE_COORD( dir.x * 100 ); WRITE_COORD( dir.y * 100 ); WRITE_COORD( dir.z * 100 );
		WRITE_SHORT( (int)radius );
		WRITE_SHORT( (int)dmg );
	MESSAGE_END();
}

// combat.cpp RadiusDamage
void Rag_Explosion( const Vector &vecPos, float flRadius, float flDamage )
{
	if( !gmsgRagdoll || rag_enable.value <= 0 || flDamage <= 0 )
		return;
	RagLastBlast &lb = g_lastBlast[g_blastNext++ & 3];
	lb.pos = vecPos; lb.radius = flRadius; lb.dmg = flDamage; lb.time = gpGlobals->time;
	MESSAGE_BEGIN( MSG_ALL, gmsgRagdoll );
		WRITE_BYTE( RAG_BLAST );
		WRITE_COORD( vecPos.x );
		WRITE_COORD( vecPos.y );
		WRITE_COORD( vecPos.z );
		WRITE_SHORT( (int)Q_min( flRadius, 30000.0f ) );
		WRITE_SHORT( (int)Q_min( flDamage, 30000.0f ) );
	MESSAGE_END();
}

// ServerActivate (new level or a loaded save): corpses lying around become
// ragdolls again once the client is in
void Rag_LevelStart()
{
	g_flRagResendTime = gpGlobals->time + 1.5f;
}

void Rag_StartFrame()
{
	Rag_LayDownFrame();
	if( !g_flRagResendTime || gpGlobals->time < g_flRagResendTime || !gmsgRagdoll )
		return;
	CBaseEntity *pPlayer = UTIL_PlayerByIndex( 1 );
	if( !pPlayer )
		return;
	g_flRagResendTime = 0;
	if( rag_enable.value <= 0 )
		return;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free )
			continue;
		CBaseEntity *pEnt = CBaseEntity::Instance( ed );
		if( Rag_IsCorpse( pEnt ) && pEnt->MyMonsterPointer() )
		{
			// an old save: a corpse still standing in the first frame of its death
			pEnt->pev->frame = 255; pEnt->pev->framerate = 0;
			Rag_SendStart( pEnt );
			ALERT( at_aiconsole, "ragdoll: corpse %d (%s) sent again at %.0f %.0f %.0f\n", i, STRING( pEnt->pev->classname ), pEnt->pev->origin.x, pEnt->pev->origin.y, pEnt->pev->origin.z );
		}
	}
}

// client.cpp ClientCommand: "rag_pos <entindex> <x> <y> <z>" - where the ragdoll lies
bool Rag_ClientCommand( CBasePlayer *pPlayer, const char *pcmd )
{
	if( stricmp( pcmd, "rag_pos" ) || CMD_ARGC() < 5 )
		return false;
	const int idx = atoi( CMD_ARGV( 1 ) );
	if( idx <= gpGlobals->maxClients || idx >= gpGlobals->maxEntities )
		return true;
	edict_t *ed = INDEXENT( idx );
	if( !ed || ed->free )
		return true;
	CBaseEntity *pEnt = CBaseEntity::Instance( ed );
	if( !Rag_IsCorpse( pEnt ) )
		return true;
	Vector pos( atof( CMD_ARGV( 2 ) ), atof( CMD_ARGV( 3 ) ), atof( CMD_ARGV( 4 ) ) );
	if( ( pos - pEnt->pev->origin ).Length() > 1024 )
		return true;
	// the origin of a corpse is on the floor under it
	TraceResult tr;
	UTIL_TraceLine( pos + Vector( 0, 0, 4 ), pos - Vector( 0, 0, 96 ), ignore_monsters, ed, &tr );
	if( tr.fAllSolid || tr.fStartSolid )
		return true;
	UTIL_SetOrigin( pEnt->pev, tr.vecEndPos + Vector( 0, 0, 1 ) );
	pEnt->pev->velocity = g_vecZero;	// the box stays with the body (it used to slide on from the death shove)
	return true;
}

// rag_test_kill [radius] - test: kills the monsters around you (no gibbing) and
// turns you to face the nearest one, so you can watch death animation -> ragdoll
bool Rag_TestCommand( CBasePlayer *pPlayer, const char *pcmd )
{
	if( !stricmp( pcmd, "ult_setpos" ) && CMD_ARGC() >= 4 )
	{
		// dev: ult_setpos x y z [pitch yaw]
		Vector pos( atof( CMD_ARGV( 1 )), atof( CMD_ARGV( 2 )), atof( CMD_ARGV( 3 )));
		UTIL_SetOrigin( pPlayer->pev, pos );
		Vector ang( CMD_ARGC() > 4 ? atof( CMD_ARGV( 4 )) : 0, CMD_ARGC() > 5 ? atof( CMD_ARGV( 5 )) : 0, 0 );
		pPlayer->pev->angles = pPlayer->pev->v_angle = ang;
		pPlayer->pev->fixangle = 1;
		pPlayer->pev->velocity = g_vecZero;
		return true;
	}
	if( !stricmp( pcmd, "rag_test_blast" ) )
	{
		// a physics-only blast (no damage) under the nearest corpse
		CBaseEntity *pBest = NULL; float best = 1e9;
		for( int i = 1; i < gpGlobals->maxEntities; i++ )
		{
			edict_t *ed = INDEXENT( i );
			if( !ed || ed->free ) continue;
			CBaseEntity *pEnt = CBaseEntity::Instance( ed );
			if( !Rag_IsCorpse( pEnt ) ) continue;
			float d = ( pEnt->pev->origin - pPlayer->pev->origin ).Length();
			if( d < best ) { best = d; pBest = pEnt; }
		}
		if( pBest && CMD_ARGC() > 2 )
		{
			// rag_test_blast look: face the corpse
			Vector ang = UTIL_VecToAngles( pBest->pev->origin - ( pPlayer->pev->origin + pPlayer->pev->view_ofs ) );
			ang.x = -ang.x;
			pPlayer->pev->angles = pPlayer->pev->v_angle = ang;
			pPlayer->pev->fixangle = 1;
			return true;
		}
		if( pBest )
			Rag_Explosion( pBest->pev->origin + Vector( RANDOM_FLOAT( -16, 16 ), RANDOM_FLOAT( -16, 16 ), -8 ), 250, CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 ) ) : 120 );
		return true;
	}
	if( stricmp( pcmd, "rag_test_kill" ) )
		return false;
	float radius = CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 ) ) : 384;
	const bool head = CMD_ARGC() > 2 && !stricmp( CMD_ARGV( 2 ), "head" );
	const bool shot = CMD_ARGC() > 2 && !stricmp( CMD_ARGV( 2 ), "shot" );
	const char *only = CMD_ARGC() > 3 ? CMD_ARGV( 3 ) : NULL;
	// go stand in front of the nearest living monster
	CBaseMonster *pTarget = NULL;
	float best = 1e9;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free ) continue;
		CBaseEntity *pEnt = CBaseEntity::Instance( ed );
		CBaseMonster *pMon = pEnt ? pEnt->MyMonsterPointer() : NULL;
		if( !pMon || pEnt->IsPlayer() || pEnt->pev->deadflag != DEAD_NO || pEnt->pev->health <= 0 || Rag_Excluded( pEnt ) )
			continue;
		if( only && stricmp( STRING( pEnt->pev->classname ), only ) )
			continue;
		float d = ( pEnt->pev->origin - pPlayer->pev->origin ).Length();
		if( d < best ) { best = d; pTarget = pMon; }
	}
	if( !pTarget )
		return true;
	UTIL_MakeVectors( Vector( 0, pTarget->pev->angles.y, 0 ) );
	Vector spot = pTarget->pev->origin;
	for( int k = 0; k < 8; k++ )
	{
		UTIL_MakeVectors( Vector( 0, pTarget->pev->angles.y + k * 45, 0 ) );
		Vector cand = pTarget->pev->origin + gpGlobals->v_forward * 110 + Vector( 0, 0, 40 );
		TraceResult tr;
		UTIL_TraceHull( cand, cand, dont_ignore_monsters, human_hull, pTarget->edict(), &tr );
		TraceResult tr2;
		UTIL_TraceLine( pTarget->pev->origin + Vector( 0, 0, 40 ), cand, ignore_monsters, pTarget->edict(), &tr2 );
		if( !tr.fStartSolid && !tr.fAllSolid && tr2.flFraction >= 1.0f ) { spot = cand; break; }
	}
	UTIL_SetOrigin( pPlayer->pev, spot );
	Vector ang = UTIL_VecToAngles( pTarget->pev->origin + Vector( 0, 0, 10 ) - ( spot + pPlayer->pev->view_ofs ) );
	ang.x = -ang.x;
	pPlayer->pev->angles = ang;
	pPlayer->pev->v_angle = ang;
	pPlayer->pev->fixangle = 1;
	int n = 0;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free ) continue;
		CBaseEntity *pEnt = CBaseEntity::Instance( ed );
		CBaseMonster *pMon = pEnt ? pEnt->MyMonsterPointer() : NULL;
		if( !pMon || pEnt->IsPlayer() || pEnt->pev->deadflag != DEAD_NO || pEnt->pev->health <= 0 )
			continue;
		if( ( pEnt->pev->origin - pTarget->pev->origin ).Length() > radius ) continue;
		if( head )
		{
			// a headshot from where you stand, like a real kill (gore takes the head off)
			const Vector eye = pMon->EyePosition();
			Vector dir = ( pPlayer->EyePosition() - eye ).Normalize();
			TraceResult tr;
			UTIL_TraceLine( eye + dir * 64, eye - dir * 32, dont_ignore_monsters, pPlayer->edict(), &tr );
			if( tr.pHit == pMon->edict() )
			{
				g_vecAttackDir = -dir;
				ClearMultiDamage();
				pMon->TraceAttack( pPlayer->pev, pPlayer->pev, DamageInfo( pEnt->pev->health + 50, DMG_BULLET ).SetGibPolicy( GIB_NEVER ), -dir, &tr );
				ApplyMultiDamage( pPlayer->pev, pPlayer->pev );
				n++;
				continue;
			}
		}
		if( shot )
		{
			// a chest shot from where you stand: the body is thrown back
			const Vector c = pMon->Center() + Vector( 0, 0, 8 );
			Vector dir = ( c - pPlayer->EyePosition() ).Normalize();
			TraceResult tr;
			UTIL_TraceLine( c - dir * 64, c + dir * 32, dont_ignore_monsters, pPlayer->edict(), &tr );
			if( tr.pHit == pMon->edict() )
			{
				g_vecAttackDir = dir;
				ClearMultiDamage();
				pMon->TraceAttack( pPlayer->pev, pPlayer->pev, DamageInfo( pEnt->pev->health + 30, DMG_BULLET ).SetGibPolicy( GIB_NEVER ), dir, &tr );
				ApplyMultiDamage( pPlayer->pev, pPlayer->pev );
				n++;
				continue;
			}
		}
		pEnt->pev->health = 0;
		pMon->Killed( pPlayer->pev, pPlayer->pev, GIB_NEVER );
		n++;
	}
	ALERT( at_console, "rag_test_kill: %d monsters around %s\n", n, STRING( pTarget->pev->classname ) );
	return true;
}
