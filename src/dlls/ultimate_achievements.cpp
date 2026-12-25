/***
*	Project: Ultimate - achievements
*
*	The list is ultimate/achievements.txt (id, goal, hidden, name, description - you can add
*	your own); what you have unlocked is ultimate/achievements.dat, one list for the whole game
*	(new games and saves don't reset it). Unlocks show a pop-up (client: hud_achievement.cpp)
*	and the main menu has an Achievements page (the mod's own menu.dll).
*
*	Hooks from the game code (Ach_* below), chapter tracking in the player (chapter, per-chapter
*	"took damage" / "used a gun" and whole-run "not on Hard" flags, saved with the game),
*	map events from a table here, and the ult_achievement entity for maps:
*		"achievement" "<id>"   "amount" "<n>" (optional: adds n to its progress instead)
*	Console: ult_ach_list, ult_ach_unlock <id> (sv_cheats), ult_ach_reset <id|all>.
***/
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "classify.h"
#include "hitgroup.h"
#include "skill.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define ACH_MAX		256
#define ACH_IDLEN	48

struct AchDef { char id[ACH_IDLEN]; int goal; };
struct AchState { char id[ACH_IDLEN]; int progress; int unlocked; long long when; unsigned bits; };

static AchDef g_def[ACH_MAX]; static int g_ndef = 0;
static AchState g_st[ACH_MAX]; static int g_nst = 0;
static bool g_loaded = false;
static char g_pending[8][ACH_IDLEN]; static int g_npending = 0;
int gmsgUltAch = 0;

// the built-in ones: unlocking all of them unlocks "ult_all"
static const char *s_builtin[] =
{
	"story_0", "story_1", "story_2", "story_3", "story_4", "story_5", "story_6", "story_7", "story_8",
	"story_9", "story_10", "story_11", "story_12", "story_13", "story_14", "story_15", "story_16",
	"story_17", "story_uplinked", "end_hired", "end_refuse", "story_anticlimax", "end_dark", "story_hazard",
	"mod_upgrade", "mod_health200", "mod_armor200", "mod_dash500",
	"mod_head", "mod_headthrow", "mod_lora", "mod_food", "mod_gman",
	"p2_headkick", "p2_balls", "p2_door", "p2_puke", "p2_flip",
	"cb_firstblood", "cb_kills500", "cb_kills2000", "cb_headshot", "cb_headshot100", "cb_behead25", "cb_gib100",
	"cb_crowbar100", "cb_arsenal", "cb_multikill", "cb_marines100", "cb_assassin", "cb_garg", "cb_ichthy",
	"ch_untouchable", "ch_crowbaronly", "ch_hard", "ch_hazardswim", "ch_skiprange", "ch_laserwall", "ch_doomslayer", "sec_microwave", "sec_vending", "sec_soda", "sec_vandal",
};

//=========================================================================
// files
//=========================================================================
static const char *Tok( const char *p, char *out, size_t n )
{
	while( *p == ' ' || *p == '\t' || *p == '\r' ) p++;
	size_t k = 0;
	if( *p == '"' )
	{
		p++;
		while( *p && *p != '"' && *p != '\n' ) { if( k + 1 < n ) out[k++] = *p; p++; }
		if( *p == '"' ) p++;
	}
	else
		while( *p && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' ) { if( k + 1 < n ) out[k++] = *p; p++; }
	out[k] = 0;
	return p;
}

static void DatPath( char *out, size_t n )
{
	char gd[256] = "";
	GET_GAME_DIR( gd );
	snprintf( out, n, "%s/achievements.dat", gd[0] ? gd : "ultimate" );
}

static void LoadDefs()
{
	g_ndef = 0;
	int len = 0;
	char *f = (char *)LOAD_FILE_FOR_ME( (char *)"achievements.txt", &len );
	if( !f )
	{
		ALERT( at_console, "achievements: no achievements.txt\n" );
		return;
	}
	char *buf = new char[len + 1];
	memcpy( buf, f, len ); buf[len] = 0;
	FREE_FILE( f );
	for( const char *line = buf; *line && g_ndef < ACH_MAX; )
	{
		const char *end = strchr( line, '\n' );
		char tmp[1024]; size_t ln = end ? (size_t)( end - line ) : strlen( line );
		if( ln >= sizeof( tmp )) ln = sizeof( tmp ) - 1;
		memcpy( tmp, line, ln ); tmp[ln] = 0;
		line = end ? end + 1 : line + strlen( line );
		const char *p = tmp;
		while( *p == ' ' || *p == '\t' ) p++;
		if( !*p || *p == '\r' || ( p[0] == '/' && p[1] == '/' ))
			continue;
		char id[ACH_IDLEN], goal[16];
		p = Tok( p, id, sizeof( id ));
		p = Tok( p, goal, sizeof( goal ));
		if( !id[0] ) continue;
		AchDef &d = g_def[g_ndef++];
		strncpy( d.id, id, sizeof( d.id ) - 1 ); d.id[sizeof( d.id ) - 1] = 0;
		d.goal = Q_max( 1, atoi( goal ));
	}
	delete[] buf;
}

static void LoadState()
{
	g_nst = 0;
	char path[300]; DatPath( path, sizeof( path ));
	FILE *fp = fopen( path, "r" );
	if( !fp ) return;
	char line[256];
	while( fgets( line, sizeof( line ), fp ) && g_nst < ACH_MAX )
	{
		AchState s = {};
		long long when = 0; unsigned bits = 0;
		if( sscanf( line, "%47s %d %d %lld %u", s.id, &s.progress, &s.unlocked, &when, &bits ) >= 3 )
		{
			s.when = when; s.bits = bits;
			g_st[g_nst++] = s;
		}
	}
	fclose( fp );
}

static void SaveState()
{
	char path[300]; DatPath( path, sizeof( path ));
	FILE *fp = fopen( path, "w" );
	if( !fp )
	{
		ALERT( at_console, "achievements: can't write %s\n", path );
		return;
	}
	fprintf( fp, "// Project: Ultimate achievements: id progress unlocked(1) when bits - delete this file to start over\n" );
	for( int i = 0; i < g_nst; i++ )
		fprintf( fp, "%s %d %d %lld %u\n", g_st[i].id, g_st[i].progress, g_st[i].unlocked, g_st[i].when, g_st[i].bits );
	fclose( fp );
}

static void EnsureLoaded()
{
	if( g_loaded ) return;
	g_loaded = true;
	LoadDefs();
	LoadState();
}

static const AchDef *Def( const char *id )
{
	for( int i = 0; i < g_ndef; i++ )
		if( !strcmp( g_def[i].id, id )) return &g_def[i];
	return NULL;
}

static AchState *St( const char *id )
{
	for( int i = 0; i < g_nst; i++ )
		if( !strcmp( g_st[i].id, id )) return &g_st[i];
	if( g_nst >= ACH_MAX ) return NULL;
	AchState &s = g_st[g_nst++];
	memset( &s, 0, sizeof( s ));
	strncpy( s.id, id, sizeof( s.id ) - 1 );
	return &s;
}

//=========================================================================
// unlocking
//=========================================================================
static void CheckAll();

void Ach_Unlock( const char *id )
{
	EnsureLoaded();
	const AchDef *d = Def( id );
	if( !d ) return;		// not in achievements.txt: nothing to unlock
	AchState *s = St( id );
	if( !s || s->unlocked ) return;
	s->unlocked = 1;
	s->progress = d->goal;
	s->when = (long long)time( NULL );
	SaveState();
	ALERT( at_console, "Achievement unlocked: %s\n", id );
	if( g_npending < 8 )
	{
		strncpy( g_pending[g_npending], id, ACH_IDLEN - 1 );
		g_pending[g_npending][ACH_IDLEN - 1] = 0;
		g_npending++;
	}
	CheckAll();
}

void Ach_Add( const char *id, int amount = 1 )
{
	EnsureLoaded();
	const AchDef *d = Def( id );
	if( !d ) return;
	AchState *s = St( id );
	if( !s || s->unlocked ) return;
	s->progress += amount;
	if( s->progress >= d->goal ) Ach_Unlock( id );
	else SaveState();
}

void Ach_Max( const char *id, int value )
{
	EnsureLoaded();
	const AchDef *d = Def( id );
	if( !d ) return;
	AchState *s = St( id );
	if( !s || s->unlocked || value <= s->progress ) return;
	s->progress = value;
	if( s->progress >= d->goal ) Ach_Unlock( id );
	else SaveState();
}

// a set of things to do (cb_arsenal: a kill with each weapon): bit n done, progress = how many
static void Ach_Bit( const char *id, int bit )
{
	EnsureLoaded();
	const AchDef *d = Def( id );
	if( !d ) return;
	AchState *s = St( id );
	if( !s || s->unlocked || ( s->bits & ( 1u << bit ))) return;
	s->bits |= 1u << bit;
	int n = 0;
	for( unsigned b = s->bits; b; b &= b - 1 ) n++;
	s->progress = n;
	if( s->progress >= d->goal ) Ach_Unlock( id );
	else SaveState();
}

static void CheckAll()
{
	for( const char *id : s_builtin )
	{
		if( !Def( id )) continue;
		bool got = false;
		for( int i = 0; i < g_nst && !got; i++ )
			got = !strcmp( g_st[i].id, id ) && g_st[i].unlocked;
		if( !got ) return;
	}
	Ach_Unlock( "ult_all" );
}

// pop-ups go out from the player's think (a level is running, the client is there)
static void FlushPending()
{
	if( !g_npending || !gmsgUltAch ) return;
	for( int i = 0; i < g_npending; i++ )
	{
		MESSAGE_BEGIN( MSG_ALL, gmsgUltAch );
			WRITE_STRING( g_pending[i] );
		MESSAGE_END();
	}
	g_npending = 0;
}

//=========================================================================
// chapters
//=========================================================================
// the campaign's chapters, in order (Uplinked is a detour inside Forget About Freeman)
static int ChapterOf( const char *m )
{
	if( !strnicmp( m, "c0a0", 4 )) return 0;		// Black Mesa Inbound
	if( !strnicmp( m, "c1a0", 4 )) return 1;		// Anomalous Materials
	if( !strnicmp( m, "c1a1", 4 )) return 2;		// Unforeseen Consequences
	if( !strnicmp( m, "c1a2", 4 )) return 3;		// Office Complex
	if( !strnicmp( m, "c1a3", 4 )) return 4;		// We've Got Hostiles
	if( !strnicmp( m, "c1a4", 4 )) return 5;		// Blast Pit
	if( !strnicmp( m, "c2a1", 4 )) return 6;		// Power Up
	if( !strnicmp( m, "c2a2", 4 )) return 7;		// On A Rail
	if( !strnicmp( m, "c2a3", 4 )) return 8;		// Apprehension
	if( !stricmp( m, "c2a4" ) || !stricmp( m, "c2a4a" ) || !stricmp( m, "c2a4b" ) || !stricmp( m, "c2a4c" )) return 9;	// Residue Processing
	if( !strnicmp( m, "c2a4", 4 )) return 10;		// Questionable Ethics
	if( !strnicmp( m, "c2a5", 4 )) return 11;		// Surface Tension
	if( !strnicmp( m, "c3a1", 4 )) return 12;		// Forget About Freeman (and Uplinked)
	if( !strnicmp( m, "c3a2", 4 )) return 13;		// Lambda Core
	if( !stricmp( m, "c4a1" )) return 14;			// Xen
	if( !strnicmp( m, "c4a2", 4 )) return 15;		// Gonarch's Lair
	if( !strnicmp( m, "c4a1", 4 )) return 16;		// Interloper
	if( !strnicmp( m, "c4a3", 4 )) return 17;		// Nihilanth
	if( !strnicmp( m, "c5a1", 4 )) return 18;		// Endgame
	if( !strnicmp( m, "anticlimax", 10 )) return 19;	// Anti-Climax
	return -1;
}

static bool IsChapterStart( const char *m )
{
	static const char *starts[] = { "c0a0", "c1a0", "c1a1", "c1a2", "c1a3", "c1a4", "c2a1", "c2a2", "c2a3", "c2a4",
		"c2a4d", "c2a5", "c3a1", "c3a2e", "c3a2", "c4a1", "c4a2", "c4a1a", "c4a3", "c5a1", "anticlimax" };
	for( const char *s : starts ) if( !stricmp( m, s )) return true;
	return false;
}

#define ACHF_HURT	1	// took damage in this chapter
#define ACHF_GUN	2	// fired something other than the crowbar in this chapter
#define ACHF_NOTHARD	4	// this run was not all on Hard (or didn't start at the beginning)

static void ChapterDone( CBasePlayer *pl, int chapter )
{
	if( chapter >= 0 && chapter <= 17 )
	{
		char id[32]; snprintf( id, sizeof( id ), "story_%d", chapter );
		Ach_Unlock( id );
	}
	// the challenges: chapters with fighting in them (not the tram ride, the test lab or the G-Man's)
	const bool fight = chapter >= 2 && chapter != 18;
	if( fight && !( pl->m_ultAchFlags & ACHF_HURT )) Ach_Unlock( "ch_untouchable" );
	if( fight && !( pl->m_ultAchFlags & ACHF_GUN )) Ach_Unlock( "ch_crowbaronly" );
	pl->m_ultAchFlags &= ~( ACHF_HURT | ACHF_GUN );
}

//=========================================================================
// map events: these targetnames, fired in these maps, unlock these
//=========================================================================
static const struct { const char *map, *target, *id; } s_mapEvents[] =
{
	{ "c1a0d", "microwavepopmm1", "sec_microwave" },	// the casserole left in the microwave
	{ "c1a2", "soda_frame_1", "sec_vending" },		// a soda machine broken open
	{ "c1a2a", "busted_soda_spawner_1", "sec_vending" },
	{ "c2a2h", "dooropenmm", "mod_lora" },			// Lora set free
	{ "c2a2h", "lc_end", "addon_laid" },			// the "+18 scenes" addon: the scene with Lora (lora_test) played to its end
	{ "c3a1u8", "comlink_ac", "story_uplinked" },		// the USNRC on the transmitter
	{ "c5a1", "end_hired_title", "end_hired" },		// "HIRED"
	{ "c5a1", "start_loser_mm", "end_refuse" },		// refused: off to Anti-Climax
	{ "anticlimax3", "end_credits", "story_anticlimax" },
	{ "anticlimax3", "bad_ending", "end_dark_arm" },	// the bad ending starts (kept in the global "ult_bad_ending")
	{ "anticlimax3", "gman_walk", "end_dark_arm" },		// (7 s later: only the bad ending walks the G-Man in)
	{ "anticlimax3", "end_credits", "end_dark" },		// only in the bad ending (the vortigaunts died: global slaves_dead)
	{ "hazard05", "tr_endchange", "story_hazard" },
	{ "c2a4e", "explode", "ch_laserwall" },
	{ "c2a4f", "explode", "ch_laserwall" },			// the wall in front of the big laser gun is blasted open (c2a4f has the laser)
	{ "hazard04", "sent_drown", "ch_skiprange" },		// past the shooting range's exit gate (the drowning hologram) before every target was hit
	{ "hazard04", "ARMORTEXT", "ch_hazardswim" },		// the armor room, in case the landing was missed (only if you never went under: Ach_HazardDry)
};

// Highly Trained Professional: the Hazard Course's underwater swim (hazard04) skipped - from the
// start of the level (the shooting range side) to the armor room without ever having your head
// under water (long jumps, double jumps, dashes). 0 not seen at the start, 1 dry so far, 2 went under
static int s_hzSwim = 0;
static int s_dryC2a5 = 0;	// Surface Tension dam: 1 = up top and dry so far, 2 = went in the water
static bool Ach_HazardDry() { return s_hzSwim == 1; }

class CUltAchievement : public CPointEntity
{
public:
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( FStrEq( pkvd->szKeyName, "achievement" )) { pev->message = ALLOC_STRING( pkvd->szValue ); pkvd->fHandled = true; }
		else if( FStrEq( pkvd->szKeyName, "amount" )) { pev->frags = atof( pkvd->szValue ); pkvd->fHandled = true; }
		else CPointEntity::KeyValue( pkvd );
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		const char *id = STRING( pev->message );
		if( !id[0] ) return;
		CBasePlayer *pl = (CBasePlayer *)UTIL_PlayerByIndex( 1 );
		if( !strcmp( id, "end_hired" ) || !strcmp( id, "end_refuse" ))
		{
			if( pl )
			{
				ChapterDone( pl, 18 );
				if( !( pl->m_ultAchFlags & ACHF_NOTHARD ) && g_iSkillLevel >= 3 ) Ach_Unlock( "ch_hard" );
			}
		}
		else if( !strcmp( id, "story_anticlimax" ) && pl )
			ChapterDone( pl, 19 );
		else if( !strcmp( id, "ch_hazardswim" ) && !Ach_HazardDry() )
			return;
		else if( !strcmp( id, "ch_skiprange" ))
		{
			// the range is done once its multisource "rangedone" has all 7 targets (that opens the exit gate)
			CBaseEntity *ms = UTIL_FindEntityByTargetname( NULL, "rangedone" );
			if( !ms || ms->IsTriggered( pl )) return;
			ALERT( at_aiconsole, "achievements: target range skipped\n" );
		}
		else if( !strcmp( id, "end_dark_arm" ))
		{
			if( gGlobalState.EntityInTable( MAKE_STRING( "ult_bad_ending" )))
				gGlobalState.EntitySetState( MAKE_STRING( "ult_bad_ending" ), GLOBAL_ON );
			else
				gGlobalState.EntityAdd( MAKE_STRING( "ult_bad_ending" ), gpGlobals->mapname, GLOBAL_ON );
			ALERT( at_aiconsole, "achievements: Anti-Climax bad ending\n" );
			return;
		}
		else if( !strcmp( id, "end_dark" ))
		{
			extern bool Ult_BadEnding();
			if( !Ult_BadEnding()) return;
		}
		if( pev->frags > 0 ) Ach_Add( id, (int)pev->frags );
		else Ach_Unlock( id );
	}
};
LINK_ENTITY_TO_CLASS( ult_achievement, CUltAchievement )

static void SpawnMapEvents()
{
	const char *map = STRING( gpGlobals->mapname );
	for( const auto &e : s_mapEvents )
	{
		if( stricmp( map, e.map )) continue;
		// already there (a saved game brings them back)
		bool have = false;
		CBaseEntity *p = NULL;
		while(( p = UTIL_FindEntityByTargetname( p, e.target )) != NULL )
			if( FClassnameIs( p->pev, "ult_achievement" ) && !strcmp( STRING( p->pev->message ), e.id )) have = true;
		if( have ) continue;
		CBaseEntity *a = CBaseEntity::Create( "ult_achievement", g_vecZero, g_vecZero, NULL );
		if( !a ) continue;
		a->pev->targetname = MAKE_STRING( e.target );
		a->pev->message = MAKE_STRING( e.id );
	}
}

//=========================================================================
// hooks
//=========================================================================
static string_t s_lastMap = 0;
static float s_lastMapTime = -1;
static float s_lastHealth = 0;
void Ach_PlayerThink( CBasePlayer *pl )
{
	EnsureLoaded();
	// a new level (or this one loaded from a save)
	if( s_lastMap != gpGlobals->mapname || gpGlobals->time < s_lastMapTime )
	{
		s_lastMap = gpGlobals->mapname;
		const char *map = STRING( gpGlobals->mapname );
		SpawnMapEvents();
		const int cur = ChapterOf( map );
		const int prev = pl->m_ultAchChapter - 1;
		ALERT( at_aiconsole, "achievements: %s chapter %d (was %d)%s\n", map, cur, prev, pl->m_ultAchFresh ? " new player" : "" );
		if( cur >= 0 )
		{
			if( prev >= 0 && cur > prev )
				for( int c = prev; c < cur; c++ ) ChapterDone( pl, c );	// one chapter on (or a skip)
			else if( prev < 0 )
			{
				// a new game: clean only from the very start of a chapter
				pl->m_ultAchFlags = 0;
				if( !( pl->m_ultAchFresh && IsChapterStart( map )))
					pl->m_ultAchFlags |= ACHF_HURT | ACHF_GUN;
				if( !( pl->m_ultAchFresh && cur == 0 ))
					pl->m_ultAchFlags |= ACHF_NOTHARD;	// the whole game: from the tram ride
			}
			else if( cur < prev )
				pl->m_ultAchFlags |= ACHF_HURT | ACHF_GUN;
			pl->m_ultAchChapter = cur + 1;
		}
		if( g_iSkillLevel < 3 ) pl->m_ultAchFlags |= ACHF_NOTHARD;
		pl->m_ultAchFresh = false;
		s_lastHealth = pl->pev->health;
		s_hzSwim = 0;
		s_dryC2a5 = 0;
	}
	if( !stricmp( STRING( gpGlobals->mapname ), "hazard04" ))
	{
		if( s_hzSwim == 0 && pl->pev->origin.x > 400 ) s_hzSwim = 1;	// at the start of the level
		if( pl->pev->waterlevel >= 3 ) s_hzSwim = 2;			// head under water
		// landed past the last pool (the long one south of the air hole) without going under:
		// the moment the long-jump / double-jump / dash flight over the pools ends
		const Vector &o = pl->pev->origin;
		if( s_hzSwim == 1 && ( pl->pev->flags & FL_ONGROUND ) && pl->pev->waterlevel == 0
			&& o.x > -1300 && o.x < -800 && o.y < -390 && o.y > -900 )
			Ach_Unlock( "ch_hazardswim" );
	}
	if( !stricmp( STRING( gpGlobals->mapname ), "c2a5" ))
	{
		// "Bro Thinks His Doom Slayer": the bridge over the dam breaks and drops you in the water;
		// climb along the cliffs instead and reach the big pipe (to c2a5w) without ever going in
		const Vector &o = pl->pev->origin;
		if( s_dryC2a5 == 0 && o.z > -200 ) s_dryC2a5 = 1;		// up top, where the level starts
		if( pl->pev->waterlevel >= 2 ) s_dryC2a5 = 2;
		if( s_dryC2a5 == 1 && ( o - Vector( 1322, -3624, -1056 )).Length() < 160 )
		{
			ALERT( at_aiconsole, "achievements: c2a5 water skipped\n" );
			Ach_Unlock( "ch_doomslayer" );
			s_dryC2a5 = 3;
		}
	}
	s_lastMapTime = gpGlobals->time;
	// took damage (health went down)
	if( pl->pev->health < s_lastHealth - 0.01f ) pl->m_ultAchFlags |= ACHF_HURT;
	s_lastHealth = pl->pev->health;

	// anything but the crowbar fired (throwing a carried thing doesn't count)
	if(( pl->m_afButtonPressed & ( IN_ATTACK | IN_ATTACK2 )) && pl->m_pActiveItem )
	{
		extern bool Carry_IsCarrying( CBasePlayer *pPlayer );
		if( !FClassnameIs( pl->m_pActiveItem->pev, "weapon_crowbar" ) && !Carry_IsCarrying( pl ))
			pl->m_ultAchFlags |= ACHF_GUN;
	}
	// upgrades (also ones from before achievements existed)
	if( pl->pev->max_health > 100 ) Ach_Max( "mod_health200", (int)( pl->pev->max_health - 100 ) / 20 );
	if( pl->MaxArmor() > 100 ) Ach_Max( "mod_armor200", ( pl->MaxArmor() - 100 ) / 20 );
	if( pl->pev->max_health > 100 || pl->MaxArmor() > 100 ) Ach_Unlock( "mod_upgrade" );

	FlushPending();
}

// simple things that happened
void Ach_Event( const char *what )
{
	if( !strcmp( what, "dash" )) Ach_Add( "mod_dash500" );
	else if( !strcmp( what, "headpick" )) Ach_Unlock( "mod_head" );
	else if( !strcmp( what, "headthrow" )) Ach_Unlock( "mod_headthrow" );
	else if( !strcmp( what, "food" )) Ach_Add( "mod_food" );
	else if( !strcmp( what, "soda" )) Ach_Add( "sec_soda" );
	else if( !strcmp( what, "breakable" )) Ach_Add( "sec_vandal" );
}

// the dash and the double jump happen in the shared movement code (pm_shared.cpp)
static void PM_AchHook( int playerIndex, int event )
{
	Ach_Event( event == 1 ? "dash" : "djump" );
}

static bool ByPlayer( entvars_t *pevAttacker )
{
	if( !pevAttacker ) return false;
	if( FClassnameIs( pevAttacker, "player" )) return true;
	edict_t *o = pevAttacker->owner;
	return o && !FNullEnt( o ) && FClassnameIs( &o->v, "player" );
}

// which weapon: bit for cb_arsenal (-1: none of them)
static int WeaponBit( entvars_t *pevInflictor, entvars_t *pevAttacker )
{
	static const char *weapons[] = { "weapon_crowbar", "weapon_9mmhandgun", "weapon_357", "weapon_9mmAR", "weapon_shotgun",
		"weapon_crossbow", "weapon_rpg", "weapon_gauss", "weapon_egon", "weapon_hornetgun", "weapon_handgrenade",
		"weapon_satchel", "weapon_tripmine", "weapon_snark" };
	static const struct { const char *cls; int bit; } thrown[] = {
		{ "crossbow_bolt", 5 }, { "rpg_rocket", 6 }, { "hornet", 9 }, { "grenade", 10 },
		{ "monster_satchel", 11 }, { "monster_tripmine", 12 }, { "monster_snark", 13 } };
	if( pevInflictor && pevInflictor != pevAttacker )
	{
		for( const auto &t : thrown ) if( FClassnameIs( pevInflictor, t.cls )) return t.bit;
		return -1;
	}
	CBasePlayer *pl = (CBasePlayer *)CBaseEntity::Instance( pevAttacker );
	if( !pl || !pl->IsPlayer() || !pl->m_pActiveItem ) return -1;
	for( int i = 0; i < (int)( sizeof( weapons ) / sizeof( weapons[0] )); i++ )
		if( FClassnameIs( pl->m_pActiveItem->pev, weapons[i] )) return i;
	return -1;
}

static CBaseMonster *s_lastPlayerKill = NULL;
static edict_t *s_blastInflictor = NULL;
static float s_blastTime = -1;
static int s_blastKills = 0;

void Ach_MonsterKilled( CBaseMonster *m, entvars_t *pevInflictor, entvars_t *pevAttacker, bool gibbed )
{
	if( !m || m->IsPlayer() ) return;
	const char *cls = STRING( m->pev->classname );
	if( !strcmp( cls, "monster_gargantua" )) Ach_Unlock( "cb_garg" );	// however it went down (the air strike too)
	if( !ByPlayer( pevAttacker )) return;
	if( !strcmp( cls, "monster_gman" )) { Ach_Unlock( "mod_gman" ); return; }
	if( !strcmp( cls, "monster_cockroach" )) return;	// (the old "Exterminator" achievement was removed)
	const int c = m->Classify();
	if( c == CLASS_NONE || c == CLASS_PLAYER || c == CLASS_PLAYER_ALLY || c == CLASS_HUMAN_PASSIVE || c == CLASS_INSECT
		|| c == CLASS_PLAYER_ALLY_MILITARY || c == CLASS_PLAYER_BIOWEAPON || c == CLASS_SNARK )
		return;		// friends and harmless things don't count
	s_lastPlayerKill = m;
	Ach_Unlock( "cb_firstblood" );
	Ach_Add( "cb_kills500" );
	Ach_Add( "cb_kills2000" );
	if( m->m_LastHitGroup == HITGROUP_HEAD ) { Ach_Unlock( "cb_headshot" ); Ach_Add( "cb_headshot100" ); }
	if( gibbed ) Ach_Add( "cb_gib100" );
	const int bit = WeaponBit( pevInflictor, pevAttacker );
	if( bit >= 0 ) Ach_Bit( "cb_arsenal", bit );
	if( bit == 0 ) Ach_Add( "cb_crowbar100" );
	if( !strncmp( cls, "monster_human_grunt", 19 ) || !strncmp( cls, "monster_hgrunt", 14 )) Ach_Add( "cb_marines100" );
	if( !strcmp( cls, "monster_human_assassin" ) || !strcmp( cls, "monster_male_assassin" )) Ach_Unlock( "cb_assassin" );
	if( !strcmp( cls, "monster_ichthyosaur" )) Ach_Unlock( "cb_ichthy" );
	// three or more with one explosion (a grenade, a rocket, a satchel...)
	if( pevInflictor && pevInflictor != pevAttacker )
	{
		edict_t *e = ENT( pevInflictor );
		if( e == s_blastInflictor && gpGlobals->time - s_blastTime < 0.25f ) s_blastKills++;
		else { s_blastInflictor = e; s_blastKills = 1; }
		s_blastTime = gpGlobals->time;
		if( s_blastKills >= 3 ) Ach_Unlock( "cb_multikill" );
	}
}

void Ach_Decapitated( CBaseMonster *m )
{
	if( m && m == s_lastPlayerKill ) Ach_Add( "cb_behead25" );
}

//=========================================================================
// console
//=========================================================================
static void Ach_ListCmd()
{
	EnsureLoaded();
	int n = 0;
	for( int i = 0; i < g_ndef; i++ )
	{
		AchState *s = St( g_def[i].id );
		if( s && s->unlocked ) n++;
		ALERT( at_console, "%s %-18s %d/%d\n", s && s->unlocked ? "[X]" : "[ ]", g_def[i].id, s ? Q_min( s->progress, g_def[i].goal ) : 0, g_def[i].goal );
	}
	ALERT( at_console, "%d of %d unlocked\n", n, g_ndef );
}

static void Ach_UnlockCmd()
{
	if( CMD_ARGC() < 2 ) return;
	if( CVAR_GET_FLOAT( "sv_cheats" ) <= 0 ) { ALERT( at_console, "ult_ach_unlock needs sv_cheats 1\n" ); return; }
	Ach_Unlock( CMD_ARGV( 1 ));
}

static void Ach_ResetCmd()
{
	EnsureLoaded();
	if( CMD_ARGC() < 2 ) { ALERT( at_console, "ult_ach_reset <id> | all\n" ); return; }
	if( !strcmp( CMD_ARGV( 1 ), "all" )) g_nst = 0;
	else
	{
		AchState *s = St( CMD_ARGV( 1 ));
		if( s ) { s->progress = 0; s->unlocked = 0; s->when = 0; s->bits = 0; }
	}
	SaveState();
	ALERT( at_console, "achievements reset: %s\n", CMD_ARGV( 1 ));
}

static void Ach_ReloadCmd() { g_loaded = false; EnsureLoaded(); }

extern void ( *g_pfnPMAchHook )( int playerIndex, int event );
void Ach_Init()
{
	g_engfuncs.pfnAddServerCommand( "ult_ach_list", Ach_ListCmd );
	g_engfuncs.pfnAddServerCommand( "ult_ach_unlock", Ach_UnlockCmd );
	g_engfuncs.pfnAddServerCommand( "ult_ach_reset", Ach_ResetCmd );
	g_engfuncs.pfnAddServerCommand( "ult_ach_reload", Ach_ReloadCmd );
	g_pfnPMAchHook = PM_AchHook;
}

void Ach_LinkUserMessages()
{
	if( !gmsgUltAch )
		gmsgUltAch = REG_USER_MSG( "UltAch", -1 );
}
