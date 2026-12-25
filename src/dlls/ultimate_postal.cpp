/***
*	Project: Ultimate - Postal 2 moves (Postal 2 / Paradise Lost) and Brutal Half-Life's kick
*
*	ult_zip (R)		zipper down: the weapon is put away (nothing in your hands). Hold
*				the attack button (mouse 1) to piss; R again zips up and the weapon
*				comes back. Anyone the stream hits says something in their own
*				Half-Life voice, turns to you, bends over and pukes (p2_puke).
*	+ult_piss / -ult_piss	(console) unzip and piss while held / zip up.
*	ult_kick (X)		Brutal Half-Life's kick (its HEV leg, models/v_bhl_kick.mdl): a
*				stomp when you look down. Hits anything in front - people, corpses
*				(ragdolls), physics props, breakables; doors you could open burst
*				open. Men take it in the groin (their pain voice, p2_groin, more
*				damage); women take an ordinary kick.
*	ult_flip (G)		the middle finger (Paradise Lost's arm in the HEV suit, drawn with
*				its own view model FOV: ult_postal_vmfov, client) and one of the
*				Dude's lines. Everyone who sees it reacts with their own voice.
*
*	p2_puke / p2_groin are sequences added to the friendly people's models by
*	tools/p2/npc_puke_anims.py (activities 190 / 191); without them the old flinch is used.
***/
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "basemonster.h"
#include "talkmonster.h"
#include "schedule.h"
#include "classify.h"
#include "hitgroup.h"
#include "doors.h"
#include "studio.h"
#include "blood_types.h"
#include "animation.h"
#include "scripted.h"
#include "trinity.h"

#define P2_FLIP_MODEL	"models/v_p2_flip.mdl"
#define BHL_KICK_MODEL	"models/v_bhl_kick.mdl"

enum { FLIP_IDLE, FLIP_1, FLIP_2 };
// Brutal Half-Life's crowbar view model: CROWBAR_KICK / CROWBAR_STOMP; body 41 = only the HEV leg
#define BHL_KICK_SEQ	27
#define BHL_STOMP_SEQ	33
#define BHL_KICK_BODY	41

#define ACT_P2_PUKE	190
#define ACT_P2_GROIN	191

enum P2State { P2_NONE, P2_UNZIPPED, P2_PISSING, P2_ZIPPING, P2_KICK, P2_FLIP };

struct P2Player
{
	int state;
	float next;		// next state change
	float nextDrop;		// piss: next piece of the stream
	float kickHit;		// kick: when the foot lands (0 done)
	bool stomp;
	bool holdPiss;		// +ult_piss held
	EHANDLE weapon;		// the weapon put away
	bool hadWeapon;
	float flipReact;	// flip: when the people react
};
static P2Player s_p2[33];
bool g_bPostalKick = false;	// ultimate_gore.cpp: a kick never gibs
static int s_beamSprite = 0, s_urineSprite = 0, s_pukeSprite = 0;
static float s_lastPuddle[33];
static Vector s_lastPuddlePos[33];

static const char *s_fuckLines[] = {
	"postal/dude_fuckyou01.wav", "postal/dude_fuckyou02.wav", "postal/dude_fuckyou03.wav", "postal/dude_fuckyou04.wav",
	"postal/dude_fuckyou.wav", "postal/dude_fuckyoupal.wav", "postal/dude_fuckyoubuddy.wav",
	"postal/dude_gofuckyourself.wav", "postal/dude_fuckoff.wav" };
static const char *s_hitBody[] = { "weapons/cbar_hitbod1.wav", "weapons/cbar_hitbod2.wav", "weapons/cbar_hitbod3.wav" };
static const char *s_hitWorld[] = { "weapons/cbar_hit1.wav", "weapons/cbar_hit2.wav" };

void Postal_Precache()
{
	PRECACHE_MODEL( P2_FLIP_MODEL );
	PRECACHE_MODEL( BHL_KICK_MODEL );
	s_beamSprite = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	s_urineSprite = PRECACHE_MODEL( "sprites/p2_urine.spr" );	// Postal 2's urine (tools/p2/make_p2_fx.py)
	s_pukeSprite = PRECACHE_MODEL( "sprites/p2_puke.spr" );
	static const char *snd[] = { "postal/piss_zipperdown.wav", "postal/piss_zipperup.wav",
		"postal/piss_loop.wav", "postal/piss_end.wav", "postal/fluidsplash.wav", "postal/bhl_kick.wav",
		"postal/foot_kickguy.wav", "postal/foot_kickdoor.wav", "postal/foot_kickbody.wav",
		"postal/vomit_start.wav", "postal/vomit_end.wav", "postal/pukesplash.wav" };
	for( const char *s : snd ) PRECACHE_SOUND( s );
	for( const char *s : s_fuckLines ) PRECACHE_SOUND( s );
	for( const char *s : s_hitBody ) PRECACHE_SOUND( s );
	for( const char *s : s_hitWorld ) PRECACHE_SOUND( s );
	memset( s_p2, 0, sizeof( s_p2 ));
	memset( s_lastPuddle, 0, sizeof( s_lastPuddle ));
}

//=========================================================================
// who is who
//=========================================================================
static bool IsFemale( CBaseEntity *e )
{
	const char *m = STRING( e->pev->model );
	return strstr( m, "fscientist" ) || strstr( m, "lora" ) || strstr( m, "kate" ) || strstr( m, "hassassin" )
		|| strstr( m, "female" ) || FClassnameIs( e->pev, "monster_human_assassin" );
}

// people (not aliens, animals or machines)
static bool IsPerson( CBaseMonster *m )
{
	if( !m || m->IsPlayer() ) return false;
	if( m->MyTalkMonsterPointer() ) return true;
	const char *c = STRING( m->pev->classname );
	return !strncmp( c, "monster_human_", 14 ) || !strncmp( c, "monster_hgrunt", 14 ) || !strncmp( c, "monster_male_assassin", 21 )
		|| !strcmp( c, "monster_gman" ) || !strncmp( c, "monster_sitting_", 16 ) || strstr( c, "grunt" ) != NULL;
}

// their own voice, a nasty reply: a sentence group of theirs ("SC_STOP" -> "SC_") with one of
// these endings, picked at random among the ones they have
static bool SayRude( CBaseMonster *m, const char *const *ends, int n )
{
	CTalkMonster *t = m->MyTalkMonsterPointer();
	if( !t || !m->IsAlive()) return false;
	const char *probe = t->SentenceGroup( TLK_STOP );
	if( !probe || !probe[0] ) probe = t->SentenceGroup( TLK_HELLO );
	if( !probe || !probe[0] ) return false;
	char prefix[32];
	strncpy( prefix, probe, sizeof( prefix ) - 1 ); prefix[sizeof( prefix ) - 1] = 0;
	char *us = strrchr( prefix, '_' );
	if( !us ) return false;
	us[1] = 0;
	char have[8][48]; int k = 0;
	for( int i = 0; i < n && k < 8; i++ )
	{
		snprintf( have[k], sizeof( have[k] ), "%s%s", prefix, ends[i] );
		if( SENTENCEG_GetIndex( have[k] ) >= 0 ) k++;
	}
	if( !k ) return false;
	const char *g = have[RANDOM_LONG( 0, k - 1 )];
	t->PlaySentence( g, RANDOM_FLOAT( 2.5f, 3.5f ), VOL_NORM, ATTN_NORM );
	ALERT( at_aiconsole, "postal: %s says %s\n", STRING( m->pev->classname ), g );
	return true;
}
static const char *s_flipReplies[] = { "MAD", "PLFEAR", "SHOT", "STOP" };
static const char *s_pissReplies[] = { "SMELL", "SHOT", "PLFEAR", "MAD" };

// their own voice: what they say when the Dude is rude (talkers: mad / shot / stop lines), or their pain
static void SayOffended( CBaseMonster *m )
{
	if( !m->IsAlive() ) return;
	CTalkMonster *t = m->MyTalkMonsterPointer();
	if( t && t->CanPlaySentence( false ))
	{
		static const int groups[] = { TLK_MAD, TLK_SHOT, TLK_STOP, TLK_NOSHOOT };
		for( int g : groups )
		{
			const char *s = t->SentenceGroup( g );
			if( s && s[0] )
			{
				t->PlaySentence( s, RANDOM_FLOAT( 2.0f, 3.0f ), VOL_NORM, ATTN_NORM );
				return;
			}
		}
	}
	m->AlertSound();
}

static void Hurt( CBaseMonster *m )
{
	if( m->IsAlive()) m->PainSound();
}

// a scripted sequence that may be interrupted (as when they get hurt) is broken off
static void BreakScript( CBaseMonster *m )
{
	if( m->m_MonsterState == MONSTERSTATE_SCRIPT && m->m_pCine && m->m_pCine->CanInterruptByPlayerCall())
	{
		ALERT( at_aiconsole, "postal: %s stops its script\n", STRING( m->pev->classname ));
		m->m_pCine->CancelScript( SCRIPT_CANCELLATION_REASON_INTERRUPTED );
	}
}

static bool CanAct( CBaseMonster *m )
{
	return m->IsAlive() && m->m_MonsterState != MONSTERSTATE_SCRIPT && m->m_MonsterState != MONSTERSTATE_DEAD;
}

static void Flinch( CBaseMonster *m )
{
	if( !CanAct( m )) return;
	Schedule_t *s = m->GetScheduleOfType( SCHED_SMALL_FLINCH );
	if( s ) m->ChangeSchedule( s );
}

// the Postal reactions (sequences added by tools/p2/npc_puke_anims.py)
static Task_t tlP2Puke[] = { { TASK_STOP_MOVING, 0.0f }, { TASK_PLAY_SEQUENCE_OR_COMPLETE, (float)ACT_P2_PUKE } };
static Schedule_t slP2Puke[] = { { tlP2Puke, ARRAYSIZE( tlP2Puke ), 0, 0, "P2 Puke" } };
static Task_t tlP2Groin[] = { { TASK_STOP_MOVING, 0.0f }, { TASK_PLAY_SEQUENCE_OR_COMPLETE, (float)ACT_P2_GROIN } };
static Schedule_t slP2Groin[] = { { tlP2Groin, ARRAYSIZE( tlP2Groin ), 0, 0, "P2 Groin" } };

static bool PlayReaction( CBaseMonster *m, int act, Schedule_t *s )
{
	if( !CanAct( m ) || m->LookupActivity( act ) == ACTIVITY_NOT_AVAILABLE ) return false;
	m->ChangeSchedule( s );
	return true;
}

static void FaceMe( CBaseMonster *m, CBaseEntity *pl )
{
	if( CanAct( m ))
	{
		m->MakeIdealYaw( pl->pev->origin );
		m->ChangeYaw( 360 );
	}
}

void Ach_Unlock( const char *id );
void Ach_Add( const char *id, int amount );

static int FindBone( CBaseEntity *e, const char *name )
{
	studiohdr_t *h = (studiohdr_t *)GET_MODEL_PTR( e->edict());
	if( !h ) return -1;
	mstudiobone_t *b = (mstudiobone_t *)((byte *)h + h->boneindex );
	for( int i = 0; i < h->numbones; i++ )
		if( strstr( b[i].name, name )) return i;
	return -1;
}

static bool LiquidArc( const Vector &start, Vector vel, edict_t *ignore, int r, int g, int b, int width, TraceResult &tr, int sprite = 0, float dt = 0.04f, int steps = 14 );
static void Drop( const Vector &from, edict_t *ignore, const char *decal, int chance );
static void Splash( const TraceResult &tr, int color );

//=========================================================================
// puking (pissed on)
//=========================================================================
class CPostalPuke : public CPointEntity
{
public:
	void Spawn() override
	{
		m_start = gpGlobals->time; m_t0 = 0; m_flags = 0;
		pev->nextthink = gpGlobals->time + 0.1f;
		SetThink( &CPostalPuke::PukeThink );
	}
	void EXPORT PukeThink()
	{
		CBaseMonster *m = m_hVictim ? m_hVictim->MyMonsterPointer() : NULL;
		const float since = gpGlobals->time - m_start;
		if( !m || !m->IsAlive() || since > 6.0f )
		{
			if( m ) m->pev->iuser4 = 0;
			UTIL_Remove( this );
			return;
		}
		// they say their line first, then bend over (p2_puke) or just heave where they stand
		if( !( m_flags & 1 ) && since >= 0.5f )
		{
			m_flags |= 1;
			m_t0 = gpGlobals->time;
			m_anim = PlayReaction( m, ACT_P2_PUKE, slP2Puke );
			if( !m_anim ) Flinch( m );
			m_head = FindBone( m, "Mouth" );
			if( m_head < 0 ) m_head = FindBone( m, "Head" );
		}
		if( !( m_flags & 1 )) { pev->nextthink = gpGlobals->time + 0.05f; return; }
		const float t = gpGlobals->time - m_t0;		// p2_puke time
		const int pitch = IsFemale( m ) ? 118 : 100;
		if( !( m_flags & 2 ) && t >= 0.3f ) { m_flags |= 2; EMIT_SOUND_DYN( m->edict(), CHAN_VOICE, "postal/vomit_start.wav", 1.0f, ATTN_NORM, 0, pitch ); }
		if( !( m_flags & 4 ) && t >= 2.9f ) { m_flags |= 4; EMIT_SOUND_DYN( m->edict(), CHAN_VOICE, "postal/vomit_end.wav", 1.0f, ATTN_NORM, 0, pitch ); }
		if( CTalkMonster *tk = m->MyTalkMonsterPointer())
			tk->m_flStopTalkTime = Q_max( tk->m_flStopTalkTime, gpGlobals->time + 0.5f );	// no chatting while puking
		if( t > 4.1f )
		{
			m->pev->iuser4 = 0;
			UTIL_Remove( this );
			return;
		}
		if( t >= 0.8f && t <= 3.2f )
		{
			if( !( m_flags & 16 )) { m_flags |= 16; Ach_Unlock( "p2_puke" ); }
			// three heaves (as in the animation): the stream comes in gushes
			const float u = ( t - 0.7f ) / 2.6f * 3.0f;
			const float h = powf( Q_max( 0.0f, sinf( M_PI * ( u - floorf( u )))), 2.0f );
			UTIL_MakeVectors( Vector( 0, m->pev->angles.y, 0 ));
			const Vector fwd = gpGlobals->v_forward, right = gpGlobals->v_right;
			Vector mouth;
			if( m_anim && m_head >= 0 )
			{
				Vector a;
				m->GetBonePosition( m_head, mouth, a );
				mouth = mouth + fwd * 4 - Vector( 0, 0, 3 );
			}
			else
				mouth = m->EyePosition() + fwd * 5 - Vector( 0, 0, 3 );
			const int n = h > 0.4f ? 2 : 1;	// (few beam pieces: a packet full of them is dropped)
			for( int k = 0; k < n; k++ )
			{
				Vector vel = fwd * RANDOM_FLOAT( 25.0f, 45.0f + 60.0f * h ) + right * RANDOM_FLOAT( -12.0f, 12.0f ) - Vector( 0, 0, m_anim ? 40.0f : 10.0f );
				TraceResult tr;
				if( LiquidArc( mouth, vel, m->edict(), 255, 200, 160, 30, tr, s_pukeSprite, 0.06f, 8 ))
				{
					if( RANDOM_LONG( 0, 3 ) == 0 && tr.flFraction < 1.0f ) UTIL_CustomDecalAt( tr.vecEndPos, tr.vecPlaneNormal, "p2puke" );	// the puddle
					if( RANDOM_LONG( 0, 3 ) == 0 ) Splash( tr, 4 );
					if( !( m_flags & 8 ) && h > 0.5f ) { m_flags |= 8; EMIT_AMBIENT_SOUND( m->edict(), tr.vecEndPos, "postal/pukesplash.wav", 0.8f, ATTN_NORM, 0, 100 ); }
				}
			}
			if( h < 0.2f ) m_flags &= ~8;
		}
		pev->nextthink = gpGlobals->time + 0.07f;
	}
	EHANDLE m_hVictim;
	float m_start, m_t0;
	int m_flags, m_head = -1;
	bool m_anim = false;
};
LINK_ENTITY_TO_CLASS( postal_puke, CPostalPuke )

static void PissedOn( CBaseMonster *m, CBasePlayer *pl )
{
	if( !IsPerson( m ) || !m->IsAlive() || m->pev->iuser4 == 777 ) return;	// already puking
	m->pev->iuser4 = 777;
	ALERT( at_aiconsole, "postal: pissed on %s\n", STRING( m->pev->classname ));
	BreakScript( m );
	// someone who is going to throw up says nothing - just the heaving (on the voice channel, so
	// the mouth opens); only those who can't (a scene, no animation) complain
	const bool willPuke = CanAct( m ) && m->LookupActivity( ACT_P2_PUKE ) != ACTIVITY_NOT_AVAILABLE;
	if( !willPuke && !SayRude( m, s_pissReplies, ARRAYSIZE( s_pissReplies ))) SayOffended( m );
	if( willPuke )
	{
		STOP_SOUND( m->edict(), CHAN_VOICE, "" );
		if( CTalkMonster *tk = m->MyTalkMonsterPointer()) tk->m_flStopTalkTime = gpGlobals->time + 4.5f;
	}
	FaceMe( m, pl );
	CPostalPuke *p = GetClassPtr( (CPostalPuke *)NULL );
	p->pev->classname = MAKE_STRING( "postal_puke" );
	p->m_hVictim = m;
	p->Spawn();
}

//=========================================================================
// a kicked door bursts open (the ones you could open yourself), 4x as fast
//=========================================================================
class CPostalDoorFix : public CPointEntity
{
public:
	void EXPORT FixThink()
	{
		CBaseEntity *d = m_hDoor;
		if( !d || d->GetToggleState() != TS_GOING_UP || gpGlobals->time > pev->fuser1 )
		{
			if( d ) d->pev->speed = m_speed;
			UTIL_Remove( this );
			return;
		}
		pev->nextthink = gpGlobals->time + 0.1f;
	}
	EHANDLE m_hDoor;
	float m_speed;
};
LINK_ENTITY_TO_CLASS( postal_doorfix, CPostalDoorFix )

static bool IsDoor( CBaseEntity *e )
{
	return e && ( FClassnameIs( e->pev, "func_door" ) || FClassnameIs( e->pev, "func_door_rotating" ));
}

// open one door with a kick: returns whether it is now swinging / sliding open
static bool KickOne( CBaseEntity *e, CBasePlayer *pl, const Vector &dir, bool check = true )
{
	if( e->GetToggleState() != TS_AT_BOTTOM ) return false;
	// every door: swinging doors always; a sliding func_door when it is shaped like a door (thin,
	// at least 40 tall) or nobody else opens it - a named flat func_door is a lift or a platform
	// (rotating "doors" are also signs, pipes and lids that turn: only ones that swing round a
	// vertical hinge and are door-shaped; a named sliding one must be door-shaped too)
	const bool rotating = FClassnameIs( e->pev, "func_door_rotating" );
	const Vector size = rotating ? e->pev->maxs - e->pev->mins : e->pev->absmax - e->pev->absmin;
	const bool doorShaped = Q_min( size.x, size.y ) <= 24.0f && Q_max( size.x, size.y ) >= 24.0f && size.z >= 40.0f;
	if( check && rotating && ( !e->pev->movedir.y || e->pev->movedir.x || e->pev->movedir.z || !doorShaped ))
		return false;
	if( check && !rotating && !FStringNull( e->pev->targetname ) && !doorShaped )
		return false;
	extern Vector g_vecDoorKick;
	const float speed = e->pev->speed;
	e->pev->speed = speed * 4.0f;
	g_vecDoorKick = dir;		// doors.cpp: swing away from the boot
	// Use: as if its button was pressed - named doors open too; a master that isn't ready keeps
	// it shut (with its locked sound)
	e->Use( pl, pl, USE_ON, 0 );
	if( e->GetToggleState() == TS_AT_BOTTOM )
		e->Use( pl, pl, USE_TOGGLE, 0 );
	g_vecDoorKick = g_vecZero;
	if( e->GetToggleState() != TS_GOING_UP )
	{
		e->pev->speed = speed;
		return false;
	}
	ALERT( at_aiconsole, "postal: kicked %s open\n", STRING( e->pev->classname ));
	CPostalDoorFix *f = GetClassPtr( (CPostalDoorFix *)NULL );
	f->pev->classname = MAKE_STRING( "postal_doorfix" );
	f->m_hDoor = e; f->m_speed = speed;
	f->pev->fuser1 = gpGlobals->time + 6.0f;
	f->SetThink( &CPostalDoorFix::FixThink );
	f->pev->nextthink = gpGlobals->time + 0.1f;
	return true;
}

static Vector Leaf( CBaseEntity *e )
{
	return FClassnameIs( e->pev, "func_door_rotating" ) ? e->pev->origin + ( e->pev->mins + e->pev->maxs ) * 0.5f : ( e->pev->absmin + e->pev->absmax ) * 0.5f;
}

static bool KickDoor( CBaseEntity *e, CBasePlayer *pl )
{
	if( !IsDoor( e )) return false;
	UTIL_MakeVectors( pl->pev->v_angle );
	const Vector dir = Vector( gpGlobals->v_forward.x, gpGlobals->v_forward.y, 0 ).Normalize();
	bool opened = KickOne( e, pl, dir );
	if( !opened ) return true;
	// the parts that move with it (a window, a handle: the same name) and the other wing of a
	// double door (a door right next to it, at the same height)
	CBaseEntity *list[16]; int n = 0;
	if( !FStringNull( e->pev->targetname ))
		for( CBaseEntity *o = NULL; ( o = UTIL_FindEntityByTargetname( o, STRING( e->pev->targetname ))) != NULL && n < 16; )
			if( o != e && IsDoor( o )) list[n++] = o;
	const Vector c = Leaf( e );
	for( CBaseEntity *o = NULL; ( o = UTIL_FindEntityInSphere( o, c, 220 )) != NULL && n < 16; )
	{
		if( o == e || !IsDoor( o ) || !FClassnameIs( o->pev, STRING( e->pev->classname ))) continue;
		const Vector l = Leaf( o );
		if(( l - c ).Length() < 130.0f && fabs( l.z - c.z ) < 16.0f )
		{
			list[n++] = o;
			if( !FStringNull( o->pev->targetname ))	// its own parts
				for( CBaseEntity *q = NULL; ( q = UTIL_FindEntityByTargetname( q, STRING( o->pev->targetname ))) != NULL && n < 16; )
					if( q != o && IsDoor( q )) list[n++] = q;
		}
	}
	for( int i = 0; i < n; i++ )
		KickOne( list[i], pl, dir, false );
	Ach_Unlock( "p2_door" );
	return true;
}

//=========================================================================
// the moves
//=========================================================================
static void ViewAnim( CBasePlayer *pl, int seq, int body = 0 )
{
	pl->pev->weaponanim = seq;
	MESSAGE_BEGIN( MSG_ONE, SVC_WEAPONANIM, NULL, pl->pev );
		WRITE_BYTE( seq );
		WRITE_BYTE( body );
	MESSAGE_END();
}

// put the weapon away; model: the view model for the move (NULL: empty hands, nothing drawn)
static void StopStream( CBasePlayer *pl );
static bool Begin( CBasePlayer *pl, P2Player &st, const char *model )
{
	if( model && ( st.state == P2_UNZIPPED || st.state == P2_PISSING ) && pl->IsAlive())
	{
		// a kick or the finger while unzipped: zip up on the way (the weapon is already away)
		if( st.state == P2_PISSING ) StopStream( pl );
		EMIT_SOUND( pl->edict(), CHAN_ITEM, "postal/piss_zipperup.wav", 1.0f, ATTN_NORM );
		st.holdPiss = false;
		pl->pev->viewmodel = MAKE_STRING( model );
		pl->pev->weaponmodel = 0;
		ALERT( at_aiconsole, "postal: %s (zipped up)\n", model );
		return true;
	}
	if( !pl->IsAlive() || st.state != P2_NONE || ( pl->pev->flags & FL_FROZEN ) || pl->m_hTankControls != NULL ) return false;
	extern bool Carry_IsCarrying( CBasePlayer *pPlayer );
	if( Carry_IsCarrying( pl ) && !( model && !strcmp( model, BHL_KICK_MODEL ))) return false;	// the kick punts what you hold
	st.weapon = pl->m_pActiveItem;
	st.hadWeapon = pl->m_pActiveItem != NULL;
	if( pl->m_pActiveItem )
	{
		pl->m_pActiveItem->Holster();
		pl->m_pActiveItem = NULL;
	}
	pl->pev->viewmodel = model ? MAKE_STRING( model ) : 0;
	pl->pev->weaponmodel = 0;
	ALERT( at_aiconsole, "postal: %s\n", model ? model : "zipper down" );
	return true;
}

static void Finish( CBasePlayer *pl, P2Player &st )
{
	st.state = P2_NONE;
	st.holdPiss = false;
	CBasePlayerWeapon *w = st.weapon ? (CBasePlayerWeapon *)( (CBaseEntity *)st.weapon ) : NULL;
	if( !pl->m_pActiveItem && w && st.hadWeapon && w->m_pPlayer == pl )
	{
		pl->m_pActiveItem = w;
		w->Deploy();
		w->UpdateItemInfo();
	}
	else if( !pl->m_pActiveItem )
	{
		pl->pev->viewmodel = 0;
		pl->pev->weaponmodel = 0;
	}
	STOP_SOUND( pl->edict(), CHAN_STATIC, "postal/piss_loop.wav" );
}

static void StopStream( CBasePlayer *pl )
{
	STOP_SOUND( pl->edict(), CHAN_STATIC, "postal/piss_loop.wav" );
	EMIT_SOUND( pl->edict(), CHAN_STATIC, "postal/piss_end.wav", 0.8f, ATTN_NORM );
}

static void ZipUp( CBasePlayer *pl, P2Player &st )
{
	if( st.state == P2_PISSING ) StopStream( pl );
	EMIT_SOUND( pl->edict(), CHAN_ITEM, "postal/piss_zipperup.wav", 1.0f, ATTN_NORM );
	st.state = P2_ZIPPING;
	st.holdPiss = false;
	st.next = gpGlobals->time + 0.45f;
}

// R: zipper down / up
void Postal_Zip( CBasePlayer *pl )
{
	P2Player &st = s_p2[pl->entindex()];
	if( st.state == P2_UNZIPPED || st.state == P2_PISSING ) { ZipUp( pl, st ); return; }
	if( !Begin( pl, st, NULL )) return;
	st.state = P2_UNZIPPED;
	EMIT_SOUND( pl->edict(), CHAN_ITEM, "postal/piss_zipperdown.wav", 1.0f, ATTN_NORM );
	st.next = gpGlobals->time + 0.6f;	// the zipper takes a moment
}

// console: +ult_piss unzips and pisses while held, -ult_piss zips up
void Postal_Piss( CBasePlayer *pl, bool down )
{
	P2Player &st = s_p2[pl->entindex()];
	if( down )
	{
		if( st.state == P2_NONE ) Postal_Zip( pl );
		if( st.state == P2_UNZIPPED || st.state == P2_PISSING ) st.holdPiss = true;
	}
	else if( st.state == P2_UNZIPPED || st.state == P2_PISSING )
		ZipUp( pl, st );
}

void Postal_Kick( CBasePlayer *pl )
{
	P2Player &st = s_p2[pl->entindex()];
	if( !Begin( pl, st, BHL_KICK_MODEL )) return;
	st.state = P2_KICK;
	st.stomp = pl->pev->v_angle.x > 35.0f;		// looking down: a stomp
	ViewAnim( pl, st.stomp ? BHL_STOMP_SEQ : BHL_KICK_SEQ, BHL_KICK_BODY );
	EMIT_SOUND_DYN( pl->edict(), CHAN_ITEM, "postal/bhl_kick.wav", 1.0f, ATTN_NORM, 0, RANDOM_LONG( 95, 105 ));
	st.kickHit = gpGlobals->time + ( st.stomp ? 0.3f : 0.18f );
	st.next = gpGlobals->time + ( st.stomp ? 0.8f : 0.6f );
}

void Postal_Flip( CBasePlayer *pl )
{
	P2Player &st = s_p2[pl->entindex()];
	if( !Begin( pl, st, P2_FLIP_MODEL )) return;
	st.state = P2_FLIP;
	const bool twice = RANDOM_LONG( 0, 2 ) == 0;
	ViewAnim( pl, twice ? FLIP_2 : FLIP_1 );
	EMIT_SOUND( pl->edict(), CHAN_VOICE, s_fuckLines[RANDOM_LONG( 0, ARRAYSIZE( s_fuckLines ) - 1 )], 1.0f, ATTN_NORM );
	st.flipReact = gpGlobals->time + 0.9f;
	st.next = gpGlobals->time + ( twice ? 1.1f : 1.0f );
}

// where the foot lands
static bool KickTrace( CBasePlayer *pl, bool stomp, TraceResult &tr )
{
	UTIL_MakeVectors( pl->pev->v_angle );
	const Vector eye = pl->pev->origin + pl->pev->view_ofs;
	const Vector fwd = gpGlobals->v_forward;
	const Vector flat = Vector( fwd.x, fwd.y, 0 ).Normalize();
	if( stomp )
	{
		UTIL_TraceLine( eye, eye + fwd * 96, dont_ignore_monsters, pl->edict(), &tr );
		if( tr.flFraction < 1.0f ) return true;
		UTIL_TraceHull( eye, eye + fwd * 80, dont_ignore_monsters, head_hull, pl->edict(), &tr );
		return tr.flFraction < 1.0f;
	}
	const float feet = pl->pev->origin.z + pl->pev->mins.z;
	const Vector starts[] = { eye, eye - Vector( 0, 0, 24 ), Vector( eye.x, eye.y, feet + 18 ), Vector( eye.x, eye.y, feet + 6 ) };
	for( int i = 0; i < 4; i++ )
	{
		const Vector dir = i == 0 ? fwd : flat;
		UTIL_TraceLine( starts[i], starts[i] + dir * 72, dont_ignore_monsters, pl->edict(), &tr );
		if( tr.flFraction < 1.0f ) return true;
	}
	UTIL_TraceHull( eye - Vector( 0, 0, 16 ), eye - Vector( 0, 0, 16 ) + flat * 60, dont_ignore_monsters, head_hull, pl->edict(), &tr );
	return tr.flFraction < 1.0f;
}

// gibs and severed heads lying around the foot (not solid for traces) fly too
static int KickLoose( CBasePlayer *pl, const Vector &foot, const Vector &push )
{
	extern void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg );
	extern bool Phys_IsProp( CBaseEntity *e );
	extern bool Phys_IsCarried( CBaseEntity *e );
	int n = 0;
	CBaseEntity *e = NULL;
	while(( e = UTIL_FindEntityInSphere( e, foot, 34 )) != NULL )
	{
		if( !FClassnameIs( e->pev, "gib" ) && !FClassnameIs( e->pev, "gore_head" )) continue;
		if( FClassnameIs( e->pev, "gore_head" )) Ach_Unlock( "p2_headkick" );
		if( Phys_IsProp( e ))
		{
			if( Phys_IsCarried( e )) continue;
			Phys_Hit( e, e->Center(), push, 120.0f );
		}
		else
			e->pev->velocity = e->pev->velocity + push * RANDOM_FLOAT( 380.0f, 460.0f );
		n++;
	}
	return n;
}

static void KickHit( CBasePlayer *pl, bool stomp )
{
	bool thud = false;	// a body / gib was booted (its sound is played)
	UTIL_MakeVectors( pl->pev->v_angle );
	{
		const Vector fwd0 = gpGlobals->v_forward;
		const Vector flat0 = Vector( fwd0.x, fwd0.y, 0 ).Normalize();
		const Vector push0 = stomp ? fwd0 : ( flat0 + Vector( 0, 0, 0.3f )).Normalize();
		const Vector feet = pl->pev->origin + Vector( 0, 0, pl->pev->mins.z );
		// what you hold: punted
		extern CBaseEntity *Carry_Kick( CBasePlayer *pPlayer, const Vector &vel );
		if( CBaseEntity *held = Carry_Kick( pl, push0 * 900.0f + pl->pev->velocity ))
		{
			ALERT( at_aiconsole, "postal: punted %s\n", STRING( held->pev->classname ));
			if( FClassnameIs( held->pev, "gore_head" )) Ach_Unlock( "p2_headkick" );
			EMIT_SOUND_DYN( pl->edict(), CHAN_WEAPON, "postal/foot_kickbody.wav", 1.0f, ATTN_NORM, 0, RANDOM_LONG( 96, 104 ));
			return;
		}
		// the foot: a little ahead, low (a stomp: where you look, on the floor)
		Vector foot = feet + flat0 * 34 + Vector( 0, 0, 12 );
		if( stomp )
		{
			TraceResult t2;
			const Vector eye = pl->pev->origin + pl->pev->view_ofs;
			UTIL_TraceLine( eye, eye + fwd0 * 96, ignore_monsters, pl->edict(), &t2 );
			foot = t2.vecEndPos - fwd0 * 4 + Vector( 0, 0, 6 );
		}
		// every ragdoll near the foot - aliens, soldiers, anyone (found where the body really is)
		extern void Rag_Kick( const Vector &pos, const Vector &dir, float radius, float dmg );
		Rag_Kick( foot, push0, stomp ? 40.0f : 46.0f, 30.0f );
		// a body there (the server's corpse follows its ragdoll: rag_pos) - the thud of the boot
		bool body = false;
		for( CBaseEntity *c = NULL; ( c = UTIL_FindEntityInSphere( c, foot, 60 )) != NULL; )
			if( FBitSet( c->pev->flags, FL_MONSTER ) && c->pev->deadflag == DEAD_DEAD && c != pl ) { body = true; break; }
		const bool loose = KickLoose( pl, foot, push0 ) > 0;
		if( body || loose )
		{
			EMIT_SOUND_DYN( pl->edict(), CHAN_WEAPON, s_hitBody[RANDOM_LONG( 0, 2 )], 1.0f, ATTN_NORM, 0, RANDOM_LONG( 96, 104 ));
			EMIT_SOUND_DYN( pl->edict(), CHAN_BODY, "postal/foot_kickbody.wav", 0.9f, ATTN_NORM, 0, RANDOM_LONG( 95, 105 ));
			ALERT( at_aiconsole, "postal: kicked %s\n", body ? "a body" : "a gib" );
			thud = true;
		}
	}
	TraceResult tr;
	if( !KickTrace( pl, stomp, tr )) return;
	CBaseEntity *e = CBaseEntity::Instance( tr.pHit );
	if( !e ) return;
	UTIL_MakeVectors( pl->pev->v_angle );
	const Vector fwd = gpGlobals->v_forward;
	const Vector push = stomp ? fwd : ( Vector( fwd.x, fwd.y, 0 ).Normalize() + Vector( 0, 0, 0.25f )).Normalize();
	CBaseMonster *m = e->MyMonsterPointer();
	const char *snd = s_hitWorld[RANDOM_LONG( 0, 1 )];
	if( m && !m->IsPlayer() && m->IsAlive())
	{
		const bool groin = !stomp && IsPerson( m ) && !IsFemale( m );
		float dmg = 10.0f;
		// a boot to the body (never the head: a head hit counts 3x and the gore takes the head off)
		tr.iHitgroup = HITGROUP_CHEST;
		if( groin )
		{
			dmg = 14.0f;	// right in the balls
			tr.iHitgroup = HITGROUP_STOMACH;
		}
		ClearMultiDamage();
		g_bPostalKick = true;
		e->TraceAttack( pl->pev, pl->pev, DamageInfo( dmg, DMG_CLUB ).SetGibPolicy( GIB_NEVER ), push, &tr );
		ApplyMultiDamage( pl->pev, pl->pev );
		g_bPostalKick = false;
		ALERT( at_aiconsole, "postal: kicked %s%s\n", STRING( m->pev->classname ), groin ? " in the balls" : "" );
		snd = s_hitBody[RANDOM_LONG( 0, 2 )];
		if( m->IsAlive())
		{
			if( groin )
			{
				EMIT_SOUND( pl->edict(), CHAN_BODY, "postal/foot_kickguy.wav", 1.0f, ATTN_NORM );
				Hurt( m );
				if( !PlayReaction( m, ACT_P2_GROIN, slP2Groin )) Flinch( m );
				Ach_Add( "p2_balls", 1 );
			}
			// knocked back
			m->pev->velocity = m->pev->velocity + push * 280;
		}
	}
	else if( m && !m->IsPlayer())
	{
		// a corpse: its ragdoll was kicked above (Rag_Kick) - no damage, a dead body would burst into gibs
		ALERT( at_aiconsole, "postal: kicked the body of %s\n", STRING( m->pev->classname ));
		snd = s_hitBody[RANDOM_LONG( 0, 2 )];
	}
	else if( KickDoor( e, pl ))
		snd = "postal/foot_kickdoor.wav";
	else
	{
		ClearMultiDamage();
		e->TraceAttack( pl->pev, pl->pev, DamageInfo( 15.0f, DMG_CLUB ), push, &tr );
		ApplyMultiDamage( pl->pev, pl->pev );
		extern void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg );
		extern bool Phys_IsProp( CBaseEntity *e );
		if( Phys_IsProp( e ))
		{
			Phys_Hit( e, tr.vecEndPos, push, 160.0f );	// a good boot
			snd = "postal/foot_kickbody.wav";
			ALERT( at_aiconsole, "postal: kicked a prop (%s)\n", STRING( e->pev->classname ));
		}
		else if( e->pev->movetype == MOVETYPE_PUSHSTEP || e->pev->movetype == MOVETYPE_TOSS || e->pev->movetype == MOVETYPE_BOUNCE )
		{
			e->pev->velocity = e->pev->velocity + push * 300;
			snd = "postal/foot_kickbody.wav";
		}
		else if( !e->IsBSPModel() || FClassnameIs( e->pev, "func_breakable" ) || FClassnameIs( e->pev, "func_pushable" ))
			snd = "postal/foot_kickbody.wav";
	}
	if( !thud || ( m && m->IsAlive()))
		EMIT_SOUND_DYN( pl->edict(), CHAN_WEAPON, snd, 1.0f, ATTN_NORM, 0, RANDOM_LONG( 96, 104 ));
}

// a liquid arc: short beam pieces along a thrown path (gravity 800), drawn for a moment;
// returns what it hit (tr) and whether it hit anything
static bool LiquidArc( const Vector &start, Vector vel, edict_t *ignore, int r, int g, int b, int width, TraceResult &tr, int sprite, float dt, int steps )
{
	if( !sprite ) sprite = s_beamSprite;
	Vector pos = start;
	for( int i = 0; i < steps; i++ )
	{
		const float st = i < 10 ? dt : dt * 2.0f;	// long arcs (pissing up): longer pieces after the first ten
		Vector next = pos + vel * st;
		vel.z -= 800.0f * st;
		UTIL_TraceLine( pos, next, dont_ignore_monsters, ignore, &tr );
		const Vector end = tr.vecEndPos;
		if( sprite )
		{
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pos );
				WRITE_BYTE( TE_BEAMPOINTS );
				WRITE_COORD( pos.x ); WRITE_COORD( pos.y ); WRITE_COORD( pos.z );
				WRITE_COORD( end.x ); WRITE_COORD( end.y ); WRITE_COORD( end.z );
				WRITE_SHORT( sprite );
				WRITE_BYTE( 0 );	// start frame
				WRITE_BYTE( 0 );	// frame rate
				WRITE_BYTE( 1 );	// life 0.1 s (width is in 1/10 units)
				WRITE_BYTE( width );
				WRITE_BYTE( 0 );	// noise
				WRITE_BYTE( r ); WRITE_BYTE( g ); WRITE_BYTE( b );
				WRITE_BYTE( sprite == s_beamSprite ? 170 : 230 );	// brightness
				WRITE_BYTE( 0 );
			MESSAGE_END();
		}
		if( tr.flFraction < 1.0f || tr.fAllSolid )
			return true;
		pos = next;
	}
	return false;
}

static void Splash( const TraceResult &tr, int color )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_STREAK_SPLASH );
		WRITE_COORD( tr.vecEndPos.x ); WRITE_COORD( tr.vecEndPos.y ); WRITE_COORD( tr.vecEndPos.z );
		WRITE_COORD( tr.vecPlaneNormal.x ); WRITE_COORD( tr.vecPlaneNormal.y ); WRITE_COORD( tr.vecPlaneNormal.z );
		WRITE_BYTE( color );
		WRITE_SHORT( 3 );
		WRITE_SHORT( 30 );
		WRITE_SHORT( 50 );
	MESSAGE_END();
}

// a drop falling from 'from' to whatever is below; sometimes a small stain where it lands
static void Drop( const Vector &from, edict_t *ignore, const char *decal, int chance )
{
	TraceResult tr;
	UTIL_TraceLine( from, from - Vector( 0, 0, 120 ), ignore_monsters, ignore, &tr );
	if( s_urineSprite )
	{
		const Vector to = from - Vector( 0, 0, 10 );
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, from );
			WRITE_BYTE( TE_BEAMPOINTS );
			WRITE_COORD( from.x ); WRITE_COORD( from.y ); WRITE_COORD( from.z );
			WRITE_COORD( to.x ); WRITE_COORD( to.y ); WRITE_COORD( to.z );
			WRITE_SHORT( s_urineSprite );
			WRITE_BYTE( 0 ); WRITE_BYTE( 0 );
			WRITE_BYTE( 2 );	// 0.2 s
			WRITE_BYTE( 14 );
			WRITE_BYTE( 0 );
			WRITE_BYTE( 255 ); WRITE_BYTE( 235 ); WRITE_BYTE( 150 );
			WRITE_BYTE( 255 );
			WRITE_BYTE( 0 );
		MESSAGE_END();
	}
	if( tr.flFraction < 1.0f && RANDOM_LONG( 1, chance ) == 1 )
		UTIL_CustomDecalAt( tr.vecEndPos, tr.vecPlaneNormal, decal );
}

//=========================================================================
// someone who was pissed on drips for a while (and leaves drops on the floor)
//=========================================================================
class CPostalWet : public CPointEntity
{
public:
	void EXPORT WetThink()
	{
		CBaseEntity *e = m_hWho;
		if( !e || gpGlobals->time > pev->fuser1 || ( e->MyMonsterPointer() && !e->IsAlive()))
		{
			UTIL_Remove( this );
			return;
		}
		// wetter right after, a drop now and then at the end
		const float left = pev->fuser1 - gpGlobals->time;
		const Vector lo = e->pev->origin + e->pev->mins, hi = e->pev->origin + e->pev->maxs;
		const Vector p( RANDOM_FLOAT( lo.x + 6, hi.x - 6 ), RANDOM_FLOAT( lo.y + 6, hi.y - 6 ), RANDOM_FLOAT( lo.z + 12, lo.z + ( hi.z - lo.z ) * 0.75f ));
		Drop( p, e->edict(), "p2drip", 4 );
		pev->nextthink = gpGlobals->time + ( left > 8.0f ? 0.08f : left > 3.0f ? 0.2f : 0.45f );
	}
	EHANDLE m_hWho;
};
LINK_ENTITY_TO_CLASS( postal_wet, CPostalWet )

static void MakeWet( CBaseEntity *e )
{
	CBaseEntity *w = NULL;
	while(( w = UTIL_FindEntityByClassname( w, "postal_wet" )) != NULL )
		if( ((CPostalWet *)w)->m_hWho == e ) { w->pev->fuser1 = gpGlobals->time + 15.0f; return; }
	CPostalWet *n = GetClassPtr( (CPostalWet *)NULL );
	n->pev->classname = MAKE_STRING( "postal_wet" );
	n->m_hWho = e;
	n->pev->fuser1 = gpGlobals->time + 15.0f;
	n->SetThink( &CPostalWet::WetThink );
	n->pev->nextthink = gpGlobals->time + 0.3f;
}

// the stream: from just under the view (where it shows), Postal 2's urine sprite, and where it lands
static void PissStream( CBasePlayer *pl )
{
	UTIL_MakeVectors( pl->pev->v_angle );
	Vector fwd = gpGlobals->v_forward;
	Vector flat = Vector( fwd.x, fwd.y, 0 ).Normalize();
	const Vector eye = pl->pev->origin + pl->pev->view_ofs;
	Vector start = eye - Vector( 0, 0, ( pl->pev->flags & FL_DUCKING ) ? 14 : 21 ) + flat * 12;
	Vector dir = ( fwd + Vector( 0, 0, 0.4f )).Normalize();
	Vector vel = dir * RANDOM_FLOAT( 320.0f, 345.0f ) + gpGlobals->v_right * RANDOM_FLOAT( -6.0f, 6.0f ) + pl->pev->velocity * 0.5f;
	TraceResult tr;
	if( LiquidArc( start, vel, pl->edict(), 255, 235, 150, 12, tr, s_urineSprite, 0.045f, 20 ))
	{
		CBaseEntity *e = CBaseEntity::Instance( tr.pHit );
		CBaseMonster *m = e ? e->MyMonsterPointer() : NULL;
		const int i = pl->entindex();
		if( m && !m->IsPlayer())
		{
			PissedOn( m, pl );
			if( m->IsAlive()) MakeWet( m );
		}
		else if( tr.flFraction < 1.0f && ( gpGlobals->time - s_lastPuddle[i] > 0.15f || ( tr.vecEndPos - s_lastPuddlePos[i] ).Length() > 10.0f ))
		{
			// the puddle: on the floor, walls, anything
			s_lastPuddle[i] = gpGlobals->time; s_lastPuddlePos[i] = tr.vecEndPos;
			UTIL_CustomDecalAt( tr.vecEndPos, tr.vecPlaneNormal, "p2urine" );
		}
		if( RANDOM_LONG( 0, 2 ) == 0 ) Splash( tr, 5 );
		// a ceiling: it rains back down (a thinner stream, a puddle where it lands)
		if( tr.flFraction < 1.0f && tr.vecPlaneNormal.z < -0.5f && !m )
		{
			TraceResult t2;
			const Vector from = tr.vecEndPos + tr.vecPlaneNormal * 2 + Vector( RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( -4, 4 ), 0 );
			if( LiquidArc( from, Vector( RANDOM_FLOAT( -15, 15 ), RANDOM_FLOAT( -15, 15 ), -20 ), pl->edict(), 255, 235, 150, 7, t2, s_urineSprite, 0.05f, 12 )
				&& t2.flFraction < 1.0f && RANDOM_LONG( 0, 2 ) == 0 )
				UTIL_CustomDecalAt( t2.vecEndPos, t2.vecPlaneNormal, "p2urine" );
		}
		// running down a wall or off a ledge
		else if( tr.flFraction < 1.0f && tr.vecPlaneNormal.z < 0.7f && RANDOM_LONG( 0, 3 ) == 0 )
			Drop( tr.vecEndPos + tr.vecPlaneNormal * 2, pl->edict(), "p2drip", 3 );
	}
}

static void FlipReact( CBasePlayer *pl )
{
	UTIL_MakeVectors( pl->pev->v_angle );
	const Vector eye = pl->pev->origin + pl->pev->view_ofs;
	const Vector fwd = gpGlobals->v_forward;
	CBaseEntity *e = NULL;
	int n = 0;
	ALERT( at_aiconsole, "postal: the finger\n" );
	while(( e = UTIL_FindEntityInSphere( e, eye, 900 )) != NULL && n < 6 )
	{
		CBaseMonster *m = e->MyMonsterPointer();
		if( !m || m->IsPlayer() || !m->IsAlive() ) continue;
		Vector to = ( m->EyePosition() - eye );
		if( DotProduct( to.Normalize(), fwd ) < 0.5f ) continue;	// not in front of me
		TraceResult tr;	// can see it (FVisible ignores a notarget player)
		UTIL_TraceLine( eye, m->EyePosition(), ignore_monsters, pl->edict(), &tr );
		if( tr.flFraction < 1.0f ) continue;
		n++;
		ALERT( at_aiconsole, "postal: %s saw the finger\n", STRING( m->pev->classname ));
		BreakScript( m );
		FaceMe( m, pl );
		if( !IsPerson( m )) { m->AlertSound(); continue; }
		// a nasty reply in their own voice (Barney / Otis: "step off" lines, scientists: "what
		// are you doing?! / get out of here", ...), else whatever they say when hurt
		if( !SayRude( m, s_flipReplies, ARRAYSIZE( s_flipReplies ))) SayOffended( m );
		Ach_Unlock( "p2_flip" );
	}
}

void Postal_Think( CBasePlayer *pl )
{
	P2Player &st = s_p2[pl->entindex()];
	if( st.state == P2_NONE ) return;
	// dead, or picked a weapon meanwhile: stop
	if( !pl->IsAlive() || pl->m_pActiveItem )
	{
		ALERT( at_aiconsole, "postal: cancelled (%s)\n", pl->m_pActiveItem ? STRING( pl->m_pActiveItem->pev->classname ) : "dead" );
		if( st.state == P2_PISSING ) StopStream( pl );
		if(( st.state == P2_UNZIPPED || st.state == P2_PISSING ) && pl->IsAlive())
			EMIT_SOUND( pl->edict(), CHAN_ITEM, "postal/piss_zipperup.wav", 1.0f, ATTN_NORM );
		st.state = P2_NONE;
		st.holdPiss = false;
		return;
	}
	pl->m_flNextAttack = UTIL_WeaponTimeBase() + 0.2f;
	const bool attack = ( pl->pev->button & IN_ATTACK ) || st.holdPiss;
	switch( st.state )
	{
	case P2_UNZIPPED:
		if( attack && gpGlobals->time >= st.next )
		{
			st.state = P2_PISSING;
			EMIT_SOUND( pl->edict(), CHAN_STATIC, "postal/piss_loop.wav", 0.8f, ATTN_NORM );
			st.nextDrop = 0;
		}
		break;
	case P2_PISSING:
		if( !attack )
		{
			StopStream( pl );
			st.state = P2_UNZIPPED;
			break;
		}
		if( gpGlobals->time >= st.nextDrop )
		{
			PissStream( pl );
			st.nextDrop = gpGlobals->time + 0.05f;
		}
		break;
	case P2_ZIPPING:
		if( gpGlobals->time >= st.next ) Finish( pl, st );
		break;
	case P2_KICK:
		if( st.kickHit && gpGlobals->time >= st.kickHit ) { st.kickHit = 0; KickHit( pl, st.stomp ); }
		if( gpGlobals->time >= st.next ) Finish( pl, st );
		break;
	case P2_FLIP:
		if( st.flipReact && gpGlobals->time >= st.flipReact ) { st.flipReact = 0; FlipReact( pl ); }
		if( gpGlobals->time >= st.next ) Finish( pl, st );
		break;
	}
}

// a new level / a loaded game: nothing in progress
void Postal_Reset( CBasePlayer *pl )
{
	P2Player &st = s_p2[pl->entindex()];
	if( st.state != P2_NONE && !pl->m_pActiveItem ) pl->pev->viewmodel = 0;
	memset( &st, 0, sizeof( st ));
}
