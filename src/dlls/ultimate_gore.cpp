/*
ultimate_gore.cpp - Delta Particles style gore for Half-Life: Ultimate.

Delta Particles ships its game code compiled only. Its gore is re-created here
on top of Featureful's gibbing, using DP's NPC models (they carry "headless"
body parts and meat textures):

  * bodies burst into gibs on big hits (explosions, crushing, point blank
    shotgun), with blood streams and splatter around the body;
  * strong headshots on a killing blow decapitate: the model switches to its
    headless body part, a head gib flies off and the neck spurts blood;
  * gibs bleed while flying and can stick to walls (see combat.cpp, CGib).

Cvars (skill.cfg / console): gore_enable, gore_gib_damage, gore_gib_count,
gore_gib_life, gore_gib_stick, gore_headshot_damage.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "basemonster.h"
#include "animation.h"
#include "studio.h"
#include "decals.h"
#include "game.h"
#include "ultimate_gore.h"
#include "global_models.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"
#include "combat.h"
#include "func_break.h"

cvar_t gore_enable          = { "gore_enable", "1", FCVAR_SERVER };
cvar_t gore_gib_damage      = { "gore_gib_damage", "30", FCVAR_SERVER };
cvar_t gore_gib_count       = { "gore_gib_count", "6", FCVAR_SERVER };
cvar_t gore_gib_life        = { "gore_gib_life", "60", FCVAR_SERVER };
cvar_t gore_gib_stick       = { "gore_gib_stick", "0.35", FCVAR_SERVER };
cvar_t gore_headshot_damage = { "gore_headshot_damage", "1", FCVAR_SERVER };
cvar_t gore_debug           = { "gore_debug", "0", FCVAR_SERVER };
cvar_t ult_fsc_variant      = { "ult_fsc_variant", "0.25", FCVAR_SERVER };
cvar_t ult_fsc_variant_pick = { "ult_fsc_variant_pick", "0", FCVAR_SERVER };	// developer: 1 = always the Scarlet look, 2 = always the Ptheresa look	// share of female scientists with her other look (scientist.cpp)
cvar_t gore_head_burst      = { "gore_head_burst", "1", FCVAR_SERVER };	// 1: shooting or hitting a severed head bursts it (0: only explosions do)
cvar_t gore_head_health     = { "gore_head_health", "40", FCVAR_SERVER };	// damage a severed head takes before it bursts
cvar_t gore_gib_props       = { "gore_gib_props", "48", FCVAR_SERVER };	// most gibs you have picked up / hit that are physics objects at once
cvar_t gore_heads           = { "gore_heads", "1", FCVAR_SERVER };		// severed heads you can pick up and throw: 1 crowbar kills (gun head shots burst the head, Delta Particles), 2 every decapitation, 0 never
cvar_t gore_head_life       = { "gore_head_life", "0", FCVAR_SERVER };	// seconds a severed head stays (0: until the level ends; gore_head_max still applies)
cvar_t gore_head_max        = { "gore_head_max", "32", FCVAR_SERVER };	// most heads at once (the oldest goes)
cvar_t gore_bloodpools      = { "gore_bloodpools", "1", FCVAR_SERVER };	// blood spreads into a pool under bodies (HLFX)
#define GORE_LOG( ... ) do { if( gore_debug.value > 0 ) ALERT( at_console, __VA_ARGS__ ); } while( 0 )

// last hit per entity index (damage, damage bits)
struct GoreHit { float damage; int bits; float time; bool pellets; bool playerBullet; bool playerMelee; float headTime; };
static GoreHit g_GoreHits[2048];

static GoreHit *HitFor( CBaseEntity *pEnt )
{
	int idx = pEnt ? pEnt->entindex() : 0;
	if( idx <= 0 || idx >= (int)( sizeof( g_GoreHits ) / sizeof( g_GoreHits[0] ) ) )
		return NULL;
	return &g_GoreHits[idx];
}

// developer test: shoot every monster in the level in the head from 64 units
// (gore_test_heads [damage]) and log what happened
static void Gore_TestHeads()
{
	CBaseEntity *pPlayer = UTIL_PlayerByIndex( 1 );
	if( !pPlayer )
		return;
	const float flDamage = CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 ) ) : 200.0f;
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free )
			continue;
		CBaseEntity *pEnt = CBaseEntity::Instance( ed );
		CBaseMonster *pMon = pEnt ? pEnt->MyMonsterPointer() : NULL;
		if( !pMon || pMon->IsPlayer() || !pMon->IsAlive() || pMon->pev->takedamage == DAMAGE_NO )
			continue;
		const Vector eye = pMon->EyePosition();
		Vector dir = ( pPlayer->EyePosition() - eye ).Normalize();
		TraceResult tr;
		UTIL_TraceLine( eye + dir * 64, eye - dir * 32, dont_ignore_monsters, pPlayer->edict(), &tr );
		ALERT( at_console, "gore test: %s hit %s group %d\n", STRING( pMon->pev->classname ),
			tr.pHit ? STRING( VARS( tr.pHit )->classname ) : "nothing", tr.iHitgroup );
		if( tr.pHit != pMon->edict() )
			continue;
		g_vecAttackDir = -dir;
		ClearMultiDamage();
		pMon->TraceAttack( pPlayer->pev, pPlayer->pev, DamageInfo( flDamage, DMG_BULLET ).SetGibPolicy( GIB_NEVER ), -dir, &tr );
		ApplyMultiDamage( pPlayer->pev, pPlayer->pev );
		ALERT( at_console, "gore test: %s alive %d body %d\n", STRING( pMon->pev->classname ), pMon->IsAlive(), pMon->pev->body );
	}
}

// developer test: break the nearest func_breakable (ult_breaktest), to measure explosions
static void Ult_BreakTest()
{
	CBaseEntity *pPlayer = UTIL_PlayerByIndex( 1 );
	if( !pPlayer )
		return;
	CBaseEntity *pBest = NULL, *pEnt = NULL;
	float best = 1e9f;
	while(( pEnt = UTIL_FindEntityByClassname( pEnt, "func_breakable" )) != NULL )
	{
		if( pEnt->pev->takedamage == DAMAGE_NO || pEnt->pev->solid == SOLID_NOT )
			continue;
		const float d = ( VecBModelOrigin( pEnt->pev ) - pPlayer->pev->origin ).Length();
		if( d < best ) { best = d; pBest = pEnt; }
	}
	if( !pBest )
		return;
	ALERT( at_console, "breaktest: %s (%s) at %.0f\n", STRING( pBest->pev->model ), STRING( pBest->pev->targetname ), best );
	pBest->TakeDamage( pPlayer->pev, pPlayer->pev, DamageInfo( 5000, DMG_BULLET ));
}

void Gore_RegisterCvars()
{
	g_engfuncs.pfnAddServerCommand( "ult_breaktest", Ult_BreakTest );
	g_engfuncs.pfnAddServerCommand( "gore_test_heads", Gore_TestHeads );
	{ extern void Gore_WhereCmdExt(); g_engfuncs.pfnAddServerCommand( "gore_where", Gore_WhereCmdExt ); }
	{ extern void Gore_FlipCmd(); g_engfuncs.pfnAddServerCommand( "gore_flip", Gore_FlipCmd ); }
	{ extern void Gore_ThrowCmd(); g_engfuncs.pfnAddServerCommand( "gore_throw", Gore_ThrowCmd ); }
	{ extern void Gore_LookAtCmd(); g_engfuncs.pfnAddServerCommand( "gore_lookat", Gore_LookAtCmd ); }
	{ extern void Gore_TestBeheadCmd(); g_engfuncs.pfnAddServerCommand( "gore_test_behead", Gore_TestBeheadCmd ); }
	{ extern void Gore_ShowHeadCmd(); g_engfuncs.pfnAddServerCommand( "gore_showhead", Gore_ShowHeadCmd ); }
	CVAR_REGISTER( &gore_enable );
	CVAR_REGISTER( &gore_gib_damage );
	CVAR_REGISTER( &gore_gib_count );
	CVAR_REGISTER( &gore_gib_life );
	CVAR_REGISTER( &gore_gib_stick );
	CVAR_REGISTER( &gore_headshot_damage );
	CVAR_REGISTER( &gore_debug );
	CVAR_REGISTER( &gore_heads );
	CVAR_REGISTER( &gore_head_burst );
	CVAR_REGISTER( &ult_fsc_variant );
	CVAR_REGISTER( &ult_fsc_variant_pick );
	CVAR_REGISTER( &gore_head_health );
	CVAR_REGISTER( &gore_gib_props );
	CVAR_REGISTER( &gore_head_life );
	CVAR_REGISTER( &gore_head_max );
	CVAR_REGISTER( &gore_bloodpools );
}

// a gib or a severed head hitting the floor or a wall (Half-Life's flesh gib sounds)
static const char *s_fleshHit[] = { "debris/flesh1.wav", "debris/flesh2.wav", "debris/flesh3.wav",
	"debris/flesh5.wav", "debris/flesh6.wav", "debris/flesh7.wav" };
void Gore_FleshHitSound( CBaseEntity *pEnt, float volume )
{
	EMIT_SOUND_DYN( pEnt->edict(), CHAN_BODY, s_fleshHit[RANDOM_LONG( 0, 5 )], volume, ATTN_NORM, 0, RANDOM_LONG( 92, 108 ));
	if( gore_debug.value > 1 )
		ALERT( at_console, "gore: hit sound %s vol %.2f\n", STRING( pEnt->pev->classname ), volume );
}

void Gore_Precache()
{
	PRECACHE_SOUND( "common/bodysplat.wav" );
	for( const char *snd : s_fleshHit )
		PRECACHE_SOUND( snd );
	PRECACHE_MODEL( "models/hgibs.mdl" );
	PRECACHE_MODEL( "models/scientist.mdl" );
	extern void Gore_PrecacheHeads();
	Gore_PrecacheHeads();
}

void Gore_NoteDamage( CBaseEntity *pVictim, float flDamage, int bitsDamageType, entvars_t *pevAttacker )
{
	GoreHit *h = HitFor( pVictim );
	if( !h )
		return;
	GORE_LOG( "gore: %s lethal hit %.0f bits %x\n", STRING( pVictim->pev->classname ), flDamage, bitsDamageType );
	// a shotgun blast is many small pellets: in Delta Particles that bursts
	// the whole body even when it lands in the face (only a single big
	// bullet takes just the head off)
	h->pellets = false;
	h->playerBullet = false;
	h->playerMelee = false;
	CBaseEntity *pAttacker = pevAttacker ? CBaseEntity::Instance( pevAttacker ) : NULL;
	if( pAttacker && pAttacker->IsPlayer() )
	{
		h->playerBullet = ( bitsDamageType & DMG_BULLET ) != 0;
		h->playerMelee = ( bitsDamageType & DMG_CLUB ) != 0;	// crowbar, pipe wrench
		CBasePlayer *pPlayer = (CBasePlayer *)pAttacker;
		if( pPlayer->m_pActiveItem && FClassnameIs( pPlayer->m_pActiveItem->pev, "weapon_shotgun" ) && ( bitsDamageType & DMG_BULLET ) )
			h->pellets = true;
	}
	h->damage = flDamage;
	h->bits = bitsDamageType;
	h->time = gpGlobals->time;
}

static bool IsRecentHit( const GoreHit *h )
{
	return h && h->time > 0 && gpGlobals->time - h->time < 0.5f;
}

static bool FindHeadless( CBaseMonster *pEnt, int &group, int &value );
static bool StrHasI( const char *s, const char *sub );

// does the monster's model have a headless/faceless body part at all
bool HasHeadlessPart( CBaseMonster *pEnt )
{
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( pEnt->edict() );
	if( !phdr )
		return false;
	mstudiobodyparts_t *parts = (mstudiobodyparts_t *)( (byte *)phdr + phdr->bodypartindex );
	for( int i = 0; i < phdr->numbodyparts; i++ )
	{
		mstudiomodel_t *models = (mstudiomodel_t *)( (byte *)phdr + parts[i].modelindex );
		for( int j = 0; j < parts[i].nummodels; j++ )
		{
			const char *n = models[j].name;
			if( ( StrHasI( n, "headless" ) || StrHasI( n, "faceless" ) || StrHasI( n, "blankhead" ) ) && !StrHasI( n, "headless_body" ) )
				return true;
		}
	}
	return false;
}

// Was this trace a hit to the head? Half-Life's head hitgroup, or - for
// models whose head has its own hitgroup number (Delta Particles'
// houndeye, bullsquid and controller use 10) - the hitgroup of the head bone.
bool Gore_IsHeadHit( CBaseMonster *pEnt, int iHitgroup )
{
	if( iHitgroup == HITGROUP_HEAD )
		return true;
	if( iHitgroup <= 0 )
		return false;
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( pEnt->edict() );
	if( !phdr )
		return false;
	mstudiobbox_t *boxes = (mstudiobbox_t *)( (byte *)phdr + phdr->hitboxindex );
	mstudiobone_t *bones = (mstudiobone_t *)( (byte *)phdr + phdr->boneindex );
	bool bHasHeadGroup = false, bHeadInGroup = false;
	for( int i = 0; i < phdr->numhitboxes; i++ )
	{
		if( boxes[i].group == HITGROUP_HEAD )
			bHasHeadGroup = true;
		if( boxes[i].group == iHitgroup && boxes[i].bone >= 0 && boxes[i].bone < phdr->numbones
			&& StrHasI( bones[boxes[i].bone].name, "head" ) )
			bHeadInGroup = true;
	}
	return !bHasHeadGroup && bHeadInGroup;
}

static bool HitHead( CBaseMonster *pMonster, const GoreHit *h )
{
	if( pMonster->m_LastHitGroup == HITGROUP_HEAD )
		return true;
	return h && h->headTime > 0 && fabs( gpGlobals->time - h->headTime ) < 0.05f;
}


//=========================================================
// Delta Particles blood (worked out from its game code):
// red blood goes out as palette 71 (a deep red, HL's 247 has
// pink/white entries next to it), streams shoot mostly upwards and
// the burst is a full size (16) blood sprite, which throws ~20-30
// big drops around.
//=========================================================
static int Gore_FxColor( int bloodColor )
{
	return bloodColor == BLOOD_COLOR_RED ? 71 : bloodColor;
}

static void Gore_BloodSprite( const Vector &pos, int bloodColor, int size )
{
	if( bloodColor == DONT_BLEED || !UTIL_ShouldShowBlood( bloodColor ) )
		return;
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pos );
		WRITE_BYTE( TE_BLOODSPRITE );
		WRITE_VECTOR( pos );
		WRITE_SHORT( g_sModelIndexBloodSpray );
		WRITE_SHORT( g_sModelIndexBloodDrop );
		WRITE_BYTE( Gore_FxColor( bloodColor ) );
		WRITE_BYTE( size );
	MESSAGE_END();
}

static void Gore_Stream( const Vector &pos, int bloodColor, int speedMin, int speedMax, float spread = 10.0f )
{
	if( bloodColor == DONT_BLEED || !UTIL_ShouldShowBlood( bloodColor ) )
		return;
	const Vector org = pos + Vector( RANDOM_FLOAT( -spread, spread ), RANDOM_FLOAT( -spread, spread ), 0 );
	const Vector dir( RANDOM_FLOAT( -10, 10 ), RANDOM_FLOAT( -10, 10 ), RANDOM_FLOAT( 16, 100 ) );
	UTIL_BloodStream( org, dir.Normalize(), bloodColor, RANDOM_LONG( speedMin, speedMax ) );
}

// Living monster shot in the head: a spurt and a big splash (DP TraceAttack)
void Gore_HeadHit( CBaseMonster *pMonster, float flDamage, const Vector &vecPos )
{
	// remember that this volley reached the head (a shotgun's last pellet
	// may land in the chest, but one in the face still takes the head off)
	if( GoreHit *hh = HitFor( pMonster ) )
		if( flDamage > 0 )
			hh->headTime = gpGlobals->time;
	if( gore_enable.value <= 0 || pMonster->m_bloodColor == DONT_BLEED || pMonster->pev->deadflag == DEAD_DEAD )
		return;
	if( flDamage < 5.0f )
		return;
	Gore_BloodSprite( vecPos, pMonster->m_bloodColor, 8 );
	Gore_Stream( vecPos, pMonster->m_bloodColor, 65, 80, 0.0f );
}

bool Gore_ShouldGib( CBaseMonster *pMonster, int iGib, bool bDefault )
{
	if( gore_enable.value <= 0 )
		return bDefault;
	// the player's kick (ultimate_postal.cpp) never bursts anyone: a kicked headcrab stays whole
	extern bool g_bPostalKick;
	if( g_bPostalKick )
		return false;
	// bosses and creatures with their own death scenes keep them
	static const char *s_szKeepDeath[] = { "monster_gargantua", "monster_babygarg", "monster_bigmomma", "monster_nihilanth",
		"monster_tentacle", "monster_apache", "monster_osprey", "monster_blkop_apache", "monster_blkop_osprey", NULL };
	for( int i = 0; s_szKeepDeath[i]; i++ )
		if( FClassnameIs( pMonster->pev, s_szKeepDeath[i] ) )
			return bDefault;
	// bullets (glock, shotgun, deagle, sniper, crossbow bolt...) never burst
	// someone with a head that can come off: a killing headshot takes the
	// head off instead. Creatures without one (headcrabs, leeches,
	// barnacles...) still pop below.
	if( iGib == GIB_NEVER && HasHeadlessPart( pMonster ) )
		return bDefault;
	// the G-Man dies from one hit (Half-Payne: 1 health), so every hit is a huge "overkill" by
	// Half-Life's rules and a crowbar blow burst him. He goes by what the hit was instead: a
	// blast blows him apart, a hit to the head takes it off, only a massive hit (gauss) bursts him
	if( FClassnameIs( pMonster->pev, "monster_gman" ))
	{
		const GoreHit *g = HitFor( pMonster );
		if( !IsRecentHit( g ))
			return false;
		if( ( g->bits & ( DMG_BLAST | DMG_CRUSH | DMG_MORTAR )) && g->damage >= 20 )
			return true;
		int group, value;
		if( HitHead( pMonster, g ) && FindHeadless( pMonster, group, value ))
			return false;
		return g->damage >= 150.0f;
	}
	if( bDefault )
		return true;
	if( pMonster->m_bloodColor == DONT_BLEED )
		return false;

	const GoreHit *h = HitFor( pMonster );
	if( !IsRecentHit( h ) )
		return false;
	GORE_LOG( "gore: %s killed, dmg %.0f bits %x hitgroup %d\n", STRING( pMonster->pev->classname ), h->damage, h->bits, pMonster->m_LastHitGroup );

	// explosions and crushing blow bodies apart
	if( ( h->bits & ( DMG_BLAST | DMG_CRUSH | DMG_MORTAR ) ) && h->damage >= 20 )
		return true;

	// a killing headshot takes the head off instead of bursting the body
	// (unless it's truly massive, like the light gun)
	if( HitHead( pMonster, h ) && h->damage < 150.0f )
	{
		int group, value;
		if( FindHeadless( pMonster, group, value ) )
			return false;
	}

	const bool bTearing = !( h->bits & ( DMG_BURN | DMG_SHOCK | DMG_POISON | DMG_NERVEGAS | DMG_RADIATION | DMG_DROWN | DMG_FALL ) );
	if( !bTearing )
		return false;

	// very heavy single hits (point blank shotgun, sniper, gauss, crowbar on a weak body)
	if( h->damage >= gore_gib_damage.value )
		return true;

	// small creatures (headcrabs, houndeyes, snarks...) pop from any solid killing hit
	const float maxHealth = pMonster->pev->max_health > 0 ? pMonster->pev->max_health : 20.0f;
	if( maxHealth <= 40.0f && h->damage >= Q_max( 8.0f, maxHealth * 0.5f ) )
		return true;

	// massive overkill
	if( pMonster->pev->health <= -maxHealth * 0.75f )
		return true;

	return false;
}

int Gore_GibCount( int iDefault )
{
	if( gore_enable.value <= 0 )
		return iDefault;
	return Q_max( iDefault, (int)gore_gib_count.value );
}

float Gore_GibLife()
{
	return gore_enable.value > 0 ? gore_gib_life.value : 25.0f;
}

void Gore_Burst( CBaseMonster *pMonster )
{
	if( gore_enable.value <= 0 || pMonster->m_bloodColor == DONT_BLEED )
		return;

	const Vector center = pMonster->Center();
	const int color = pMonster->m_bloodColor;
	const Vector base = pMonster->pev->origin + Vector( 0, 0, 12 );

	// four geysers from where the body stood and one big burst of drops
	for( int i = 0; i < 4; i++ )
		Gore_Stream( base, color, 80, 150 );
	Gore_BloodSprite( center, color, 16 );
	Gore_BloodSprite( base, color, 16 );

	// splatter the surroundings
	TraceResult tr;
	for( int i = 0; i < 8; i++ )
	{
		Vector dir( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 0.3f ) );
		UTIL_TraceLine( center, center + dir.Normalize() * 160, ignore_monsters, pMonster->edict(), &tr );
		if( tr.flFraction < 1.0f )
			UTIL_BloodDecalTrace( &tr, color );
	}

	EMIT_SOUND_DYN( pMonster->edict(), CHAN_BODY, "common/bodysplat.wav", 1.0f, ATTN_NORM, 0, RANDOM_LONG( 90, 110 ) );
}

//=========================================================
// Torn body (DP barnacle: "body_gibbed" body part)
//=========================================================
void Gore_TearBody( CBaseMonster *pMonster )
{
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( pMonster->edict() );
	if( phdr )
	{
		mstudiobodyparts_t *parts = (mstudiobodyparts_t *)( (byte *)phdr + phdr->bodypartindex );
		for( int i = 0; i < phdr->numbodyparts; i++ )
		{
			mstudiomodel_t *models = (mstudiomodel_t *)( (byte *)phdr + parts[i].modelindex );
			for( int j = 0; j < parts[i].nummodels; j++ )
				if( StrHasI( models[j].name, "gibbed" ) )
					pMonster->SetBodygroup( i, j );
		}
	}
	Gore_Burst( pMonster );
	Visual gibVisual = pMonster->MyGibVisual();
	if( gibVisual.model )
		CGib::SpawnRandomGibs( pMonster->pev, 4, gibVisual );
}

//=========================================================
// Decapitation
//=========================================================
static bool StrHasI( const char *s, const char *sub )
{
	for( ; *s; s++ )
	{
		const char *a = s, *b = sub;
		while( *a && *b && tolower( *a ) == tolower( *b ) ) { a++; b++; }
		if( !*b ) return true;
	}
	return false;
}

// Finds a "headless" alternative for the monster's current model; returns true
// and the bodygroup/value to switch to.
static bool FindHeadless( CBaseMonster *pEnt, int &group, int &value )
{
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( pEnt->edict() );
	if( !phdr )
		return false;

	mstudiobodyparts_t *parts = (mstudiobodyparts_t *)( (byte *)phdr + phdr->bodypartindex );
	for( int i = 0; i < phdr->numbodyparts; i++ )
	{
		mstudiomodel_t *models = (mstudiomodel_t *)( (byte *)phdr + parts[i].modelindex );
		const int cur = pEnt->GetBodygroup( i );
		const char *curName = ( cur >= 0 && cur < parts[i].nummodels ) ? models[cur].name : "";
		if( !StrHasI( curName, "headless_body" ) && ( StrHasI( curName, "headless" ) || StrHasI( curName, "faceless" ) || StrHasI( curName, "blankhead" ) ) )
			return false; // already headless

		int best = -1;
		for( int j = 0; j < parts[i].nummodels; j++ )
		{
			const char *n = models[j].name;
			if( !( StrHasI( n, "headless" ) || StrHasI( n, "faceless" ) || StrHasI( n, "blankhead" ) ) )
				continue;
			if( StrHasI( n, "headless_body" ) )
				continue; // scientist: torso part, not a head option
			// prefer the variant that matches the current outfit (zombie suits)
			if( best < 0 )
				best = j;
			if( ( StrHasI( curName, "white_suit" ) && StrHasI( n, "white_suit" ) ) || ( StrHasI( curName, "technician" ) && StrHasI( n, "technician" ) ) )
				best = j;
		}
		if( best >= 0 )
		{
			group = i;
			value = best;
			return true;
		}
	}
	return false;
}

class CGoreNeckSpurt : public CPointEntity
{
public:
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
		pev->effects = EF_NODRAW;
		m_flDie = gpGlobals->time + 3.0f;
		SetThink( &CGoreNeckSpurt::SpurtThink );
		pev->nextthink = gpGlobals->time + 0.05f;
	}
	void EXPORT SpurtThink()
	{
		CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
		if( !pOwner || gpGlobals->time > m_flDie || ( pOwner->pev->effects & EF_NODRAW ) )
		{
			UTIL_Remove( this );
			return;
		}
		Vector vecNeck = pOwner->pev->origin + Vector( 0, 0, pOwner->pev->maxs.z * 0.35f );
		Vector dir( RANDOM_FLOAT( -0.4f, 0.4f ), RANDOM_FLOAT( -0.4f, 0.4f ), 1.0f );
		UTIL_BloodStream( vecNeck, dir.Normalize(), m_iColor, RANDOM_LONG( 40, 90 ) );
		pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.2f, 0.4f );
	}
	float m_flDie;
	int m_iColor;
};
LINK_ENTITY_TO_CLASS( gore_neck, CGoreNeckSpurt )

//=========================================================================
// gore_head: a severed head you can pick up (USE) and throw (ATTACK), kick around and
// shoot. It is the monster's own head - models/heads/<model>.mdl, a copy of its model that
// only draws the head (tools/mdl_headonly.py) - frozen in the pose it had, and a ball in
// the physics world (ultimate_physprops.cpp).
//=========================================================================
extern bool Phys_Ready();
extern void Phys_RemoveActor( CBaseEntity *e );
extern bool Phys_GibSettle( CBaseEntity *e, bool upright, float maxSpeed );
extern void Phys_WaterDrag( CBaseEntity *e );
extern void Phys_SetCenter( CBaseEntity *e, const Vector &pos );
extern void Phys_PointAxis( CBaseEntity *e, const Vector &local, const Vector &dir );
extern void Phys_Drag( CBaseEntity *e, float linear, float angular );
extern bool Phys_AddModelProp( CBaseEntity *e, const Vector &center, float radius, float mass, int material, const Vector &vel, const Vector &avel );
extern bool Phys_IsProp( CBaseEntity *e );
extern bool Phys_IsCarried( CBaseEntity *e );
extern float Phys_Speed( CBaseEntity *e );
extern Vector Phys_Center( CBaseEntity *e );
extern void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg );

static const char *s_headModels[] = { "barney", "fscientist", "gman", "hassassin", "hgrunt", "rosenberg", "scientist" };	// people only: aliens and zombies burst (Delta Particles)
static bool s_headPrecached[sizeof( s_headModels ) / sizeof( s_headModels[0] )];

void Gore_PrecacheHeads()
{
	for( size_t i = 0; i < sizeof( s_headModels ) / sizeof( s_headModels[0] ); i++ )
	{
		char path[64];
		snprintf( path, sizeof( path ), "models/heads/%s.mdl", s_headModels[i] );
		int len = 0;
		byte *f = LOAD_FILE_FOR_ME( path, &len );
		s_headPrecached[i] = f != NULL;
		if( f )
		{
			FREE_FILE( f );
			PRECACHE_MODEL( STRING( ALLOC_STRING( path )));
		}
	}
}

// models/heads/<name>.mdl for the monster's model, if there is one
static const char *HeadModelFor( CBaseMonster *pMonster )
{
	const char *m = STRING( pMonster->pev->model );
	const char *base = strrchr( m, '/' );
	base = base ? base + 1 : m;
	for( size_t i = 0; i < sizeof( s_headModels ) / sizeof( s_headModels[0] ); i++ )
	{
		const size_t n = strlen( s_headModels[i] );
		if( s_headPrecached[i] && !strnicmp( base, s_headModels[i], n ) && !stricmp( base + n, ".mdl" ))
		{
			static char path[64];
			snprintf( path, sizeof( path ), "models/heads/%s.mdl", s_headModels[i] );
			return path;
		}
	}
	return NULL;
}

static float HeadRadius( const char *model )
{
	if( StrHasI( model, "controller" )) return 11.0f;
	if( StrHasI( model, "bullsquid" ) || StrHasI( model, "agrunt" )) return 9.0f;
	if( StrHasI( model, "houndeye" )) return 8.0f;
	return 7.5f;	// a human head with its hair: 6.5 let the face and hair sink into the floor
}

static int HeadBone( CBaseEntity *e )
{
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( e->edict() );
	if( !phdr )
		return -1;
	mstudiobone_t *bones = (mstudiobone_t *)( (byte *)phdr + phdr->boneindex );
	for( int i = 0; i < phdr->numbones; i++ )
	{
		const size_t n = strlen( bones[i].name );
		if( n >= 4 && !stricmp( bones[i].name + n - 4, "head" ))
			return i;
	}
	return -1;
}

class CGoreHead : public CBaseAnimating
{
public:
	// Brutal Half-Life's severed heads are plain Half-Life gibs (hgibs1.mdl head bodies),
	// and so is this one: MOVETYPE_BOUNCE with friction 0.55, spinning as it flies, and
	// CGib::BounceGibTouch exactly as BHL's hl.dll has it (on the ground: velocity * 0.9,
	// pitch and roll 0 - it lies upright on its neck; in the air: a blood decal under it
	// and a flesh sound). The head model is re-rooted (tools/mdl_headonly.py --gib) so its
	// origin is the middle of the head and it spins about it. Only while you carry it is it
	// a physics object (ultimate_carry.cpp); thrown, it is a gib again.
	void Spawn() override
	{
		pev->solid = SOLID_TRIGGER;	// gibs don't block the player
		pev->movetype = MOVETYPE_BOUNCE;
		pev->takedamage = DAMAGE_YES;
		pev->health = gore_head_health.value;
		pev->framerate = 0;
		pev->gravity = 1.0f;
		pev->friction = 0.55f;	// CGib::Spawn
		m_cBloodDecals = 5;
		m_flDie = gore_head_life.value > 0 ? gpGlobals->time + gore_head_life.value : 1e9f;
		m_flBleedUntil = gpGlobals->time + 4.0f;	// the neck still drips
		SetTouch( &CGoreHead::BounceGibTouch );
		SetThink( &CGoreHead::HeadThink );
		pev->nextthink = gpGlobals->time + 0.1f;
	}
	void SetGibSize()
	{
		// a gib's box is a point (size 0); the head gets a small box as high as the head
		// (the model's own box, tools/mdl_headonly.py --gib) so it lies on top of the floor
		// The engine moves a gib by its origin alone (a point), whatever its box: the head
		// models have their origin at the bottom of the head (tools/mdl_headonly.py --gib),
		// so the head lies on the floor, not half in it. The box is the head's own height.
		const float r = m_flRadius > 0 ? m_flRadius : 6.0f;
		float h = r * 1.6f;
		void *pmodel = GET_MODEL_PTR( edict());
		if( pmodel )
		{
			float mins[3], maxs[3];
			::ExtractBbox( pmodel, 0, mins, maxs );
			if( maxs[2] > 4.0f && maxs[2] < 3.0f * r ) h = maxs[2];
		}
		m_vecCenter = Vector( 0, 0, h * 0.5f );	// the middle of the head (the ball while carried)
		UTIL_SetSize( pev, Vector( -2, -2, 0 ), Vector( 2, 2, h ));
	}
	int ObjectCaps() override { return FCAP_IMPULSE_USE; }
	int BloodColor() override { return m_iBlood; }

	// CGib::BounceGibTouch (Half-Life SDK; identical in Brutal Half-Life v3's hl.dll)
	void EXPORT BounceGibTouch( CBaseEntity *pOther )
	{
		if( pev->flags & FL_ONGROUND )
		{
			pev->velocity = pev->velocity * 0.9f;
			pev->angles.x = 0.0f;
			pev->angles.z = 0.0f;
			pev->avelocity.x = 0.0f;
			pev->avelocity.z = 0.0f;
		}
		else
		{
			if( UTIL_ShouldShowBlood( m_iBlood ) && m_cBloodDecals > 0 && m_iBlood != DONT_BLEED )
			{
				TraceResult tr;
				const Vector vecSpot = pev->origin + Vector( 0, 0, 8 );
				UTIL_TraceLine( vecSpot, vecSpot + Vector( 0, 0, -24 ), ignore_monsters, ENT( pev ), &tr );
				UTIL_BloodDecalTrace( &tr, m_iBlood );
				m_cBloodDecals--;
			}
			// the gibs' flesh sound on every hit (Half-Life plays it on one hit in three and
			// as loud as the fall is fast, so a head thrown at a wall made no sound at all)
			const float speed = pev->velocity.Length();
			if( speed > 40.0f && gpGlobals->time > m_flNextSound )
			{
				const float volume = Q_max( 0.35f, 0.9f * Q_min( 1.0f, speed / 450.0f ));
				extern void Gore_FleshHitSound( CBaseEntity *pEnt, float volume );
				Gore_FleshHitSound( this, volume );
				m_flNextSound = gpGlobals->time + 0.12f;
			}
		}
	}

	// back to a gib after you carried it (thrown or dropped)
	void BecomeGib( const Vector &vel, const Vector &avel )
	{
		pev->movetype = MOVETYPE_BOUNCE;
		pev->solid = SOLID_TRIGGER;
		pev->velocity = vel;
		pev->avelocity = avel;
		pev->flags &= ~FL_ONGROUND;
		SetGibSize();
		Unstick();
		SetTouch( &CGoreHead::BounceGibTouch );
	}

	// puts the head where its box is in the open: out of the floor (it would fall through
	// the map) and out of a wall, back towards 'from' (where the player's eyes are)
	void Unstick( const Vector *from = NULL )
	{
		Vector o = pev->origin;
		TraceResult tr;
		if( from )
		{
			UTIL_TraceLine( *from, o, ignore_monsters, edict(), &tr );
			if( tr.flFraction < 1.0f && !tr.fStartSolid )
				o = tr.vecEndPos - ( o - *from ).Normalize() * 4.0f;
		}
		// the floor under it: its origin (the bottom of the head) goes on top of it
		const float top = pev->maxs.z + 2.0f;
		UTIL_TraceLine( o + Vector( 0, 0, top ), o - Vector( 0, 0, 1 ), ignore_monsters, edict(), &tr );
		if( !tr.fStartSolid && tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f )
			o.z = Q_max( o.z, tr.vecEndPos.z + 0.5f );
		if( UTIL_PointContents( o + Vector( 0, 0, 1 )) == CONTENTS_SOLID && m_bHaveFree )
			o = m_vecLastFree;
		UTIL_SetOrigin( pev, o );
	}

	void EXPORT HeadThink()
	{
		pev->nextthink = gpGlobals->time + 0.1f;
		if( gpGlobals->time > m_flDie && !Phys_IsCarried( this ))
		{
			UTIL_Remove( this );
			return;
		}
		const Vector mid = pev->origin + Vector( 0, 0, 1 );
		if( !Phys_IsProp( this ) && UTIL_PointContents( mid ) != CONTENTS_SOLID && ( pev->flags & FL_ONGROUND ))
		{
			m_vecLastFree = pev->origin;	// lying in the open: somewhere to go back to
			m_bHaveFree = true;
		}
		else if( !Phys_IsProp( this ) && UTIL_PointContents( mid ) == CONTENTS_SOLID )
		{
			// got into the world after all: back to where it last lay, or up out of it
			if( m_bHaveFree ) UTIL_SetOrigin( pev, m_vecLastFree );
			else UTIL_SetOrigin( pev, pev->origin + Vector( 0, 0, 16 ));
			pev->velocity = g_vecZero;
		}
		if( gore_debug.value > 1 )
			ALERT( at_console, "head %d at %.0f %.0f %.0f ang %.0f %.0f %.0f prop %d speed %.0f\n", entindex(), pev->origin.x, pev->origin.y, pev->origin.z, pev->angles.x, pev->angles.y, pev->angles.z, Phys_IsProp( this ) ? 1 : 0, Phys_IsProp( this ) ? Phys_Speed( this ) : pev->velocity.Length());
		// bleeding: drips from the neck for a few seconds and while it flies fast
		const float speed = Phys_IsProp( this ) ? Phys_Speed( this ) : pev->velocity.Length();
		if( m_iBlood != DONT_BLEED && ( gpGlobals->time < m_flBleedUntil || speed > 250.0f ) && UTIL_ShouldShowBlood( m_iBlood ))
		{
			const Vector c = Phys_IsProp( this ) ? Phys_Center( this ) : pev->origin;
			UTIL_BloodDrips( c, g_vecZero, m_iBlood, speed > 250.0f ? 12 : 4 );
		}
	}

	bool AddPhysics( const Vector &vel, const Vector &avel )
	{
		return Phys_AddModelProp( this, m_vecCenter, m_flRadius, 8.0f, matFlesh, vel, avel );
	}

	void TraceAttack( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo &damageInfo, Vector vecDir, TraceResult *ptr ) override
	{
		const float flDamage = damageInfo.damage;
		if( m_iBlood != DONT_BLEED && UTIL_ShouldShowBlood( m_iBlood ))
		{
			UTIL_BloodDrips( ptr->vecEndPos, vecDir, m_iBlood, (int)flDamage );
			TraceBleed( flDamage, vecDir, ptr, damageInfo.type, m_iBlood );
		}
		// a shot or a whack knocks it along the floor, it doesn't fly off across the room
		if( Phys_IsProp( this ))
			Phys_Hit( this, ptr->vecEndPos, vecDir, Q_min( flDamage, 20.0f ));
		else
		{
			pev->velocity = pev->velocity + vecDir * Q_min( 200.0f, flDamage * 10.0f );
			pev->flags &= ~FL_ONGROUND;
		}
		AddMultiDamage( pevInflictor, pevAttacker, this, damageInfo, ptr );
	}

	TakeDamageResult TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, const DamageInfo &damageInfo ) override
	{
		TakeDamageResult result;
		if( Phys_IsCarried( this ) || pev->takedamage == DAMAGE_NO )
			return result;
		// shot or hit enough, it bursts (gore_head_burst 0: only explosions burst it)
		if( !( damageInfo.type & ( DMG_BLAST | DMG_MORTAR )) && gore_head_burst.value <= 0 )
			return result;
		if( damageInfo.type & ( DMG_BURN | DMG_SLOWBURN ))
			return result;	// the fire it lies in doesn't
		pev->health -= damageInfo.damage;
		if( pev->health <= 0 )
		{
			GORE_LOG( "gore: head %s burst\n", STRING( pev->model ));
			Burst();
		}
		return result;
	}

	// shot to pieces: the skull gib chunks and a burst of blood
	void Burst()
	{
		const Vector c = Phys_IsProp( this ) ? Phys_Center( this ) : pev->origin;
		if( m_iBlood == BLOOD_COLOR_RED )
		{
			for( int i = 0; i < 4; i++ )
			{
				CGib *pChunk = GetClassPtr( (CGib *)NULL );
				pChunk->SpawnGib( "models/hgibs.mdl" );
				pChunk->pev->body = i == 0 ? 0 : RANDOM_LONG( 1, 5 );
				pChunk->pev->origin = c;
				pChunk->pev->velocity = Vector( RANDOM_FLOAT( -180, 180 ), RANDOM_FLOAT( -180, 180 ), RANDOM_FLOAT( 120, 280 ));
				pChunk->pev->avelocity = Vector( RANDOM_FLOAT( 200, 600 ), RANDOM_FLOAT( 200, 600 ), 0 );
				pChunk->m_bloodColor = m_iBlood;
				pChunk->m_lifeTime = Gore_GibLife();
				pChunk->FinalizeGibSpawn();
			}
		}
		Gore_BloodSprite( c, m_iBlood, 14 );
		for( int i = 0; i < 2; i++ )
			Gore_Stream( c, m_iBlood, 60, 120, 2.0f );
		EMIT_SOUND_DYN( edict(), CHAN_BODY, "common/bodysplat.wav", 0.9f, ATTN_NORM, 0, RANDOM_LONG( 100, 115 ));
		pev->takedamage = DAMAGE_NO;
		pev->solid = SOLID_NOT;	// leaves the physics world (ultimate_physprops.cpp)
		pev->effects |= EF_NODRAW;
		SetThink( &CBaseEntity::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1f;
	}

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	Vector m_vecCenter;	// the ball's centre in model space
	Vector m_vecLastGood;	// where it last lay free (world space)
	float m_flNextTrail = 0;	// next blood decal while it rolls
	int m_cBloodDecals = 5;
	float m_flRadius;
	int m_iBlood;
	float m_flDie;
	float m_flBleedUntil;
	float m_flNextSplat;
	float m_flNextSound = 0;
	Vector m_vecLastFree;	// where it last lay on the floor in the open
	bool m_bHaveFree = false;
};
LINK_ENTITY_TO_CLASS( gore_head, CGoreHead )

TYPEDESCRIPTION CGoreHead::m_SaveData[] =
{
	DEFINE_FIELD( CGoreHead, m_vecCenter, FIELD_VECTOR ),
	DEFINE_FIELD( CGoreHead, m_flRadius, FIELD_FLOAT ),
	DEFINE_FIELD( CGoreHead, m_iBlood, FIELD_INTEGER ),
	DEFINE_FIELD( CGoreHead, m_flDie, FIELD_TIME ),
	DEFINE_FIELD( CGoreHead, m_flBleedUntil, FIELD_TIME ),
	DEFINE_FIELD( CGoreHead, m_vecLastGood, FIELD_POSITION_VECTOR ),
};
IMPLEMENT_SAVERESTORE( CGoreHead, CBaseAnimating )

// physics world rebuilt (a saved game, a new level): the head goes back in
static bool Gore_GibToProp( CBaseEntity *pEnt, const Vector &vel = g_vecZero );
void Gore_HeadPhysics( CBaseEntity *pHead )
{
	if( FClassnameIs( pHead->pev, "gib" ))
	{
		if( pHead->pev->iuser4 == 0x47505250 )	// it was a physics gib (carried when saved): a gib again
		{
			pHead->pev->iuser4 = 0;
			CGib *g = (CGib *)pHead;
			g->pev->movetype = MOVETYPE_BOUNCE;
			g->pev->solid = SOLID_TRIGGER;
			g->pev->friction = 0.55f;
			UTIL_SetSize( g->pev, g_vecZero, g_vecZero );
			UTIL_SetOrigin( g->pev, g->pev->origin + Vector( 0, 0, 2 ));
			g->m_bornTime = gpGlobals->time;
			g->SetTouch( &CGib::BounceGibTouch );
			g->SetThink( &CGib::WaitTillLand );
			g->pev->nextthink = gpGlobals->time + 0.5f;
		}
		return;
	}
	// a severed head is a gib, not a physics object (only while it is carried)
}

// you pick it up: a physics object while you carry it
bool Gore_HeadPickup( CBaseEntity *pHead )
{
	CGoreHead *h = (CGoreHead *)pHead;
	if( Phys_IsProp( h ))
		return true;
	if( !h->AddPhysics( h->pev->velocity, h->pev->avelocity ))
		return false;
	return true;
}

extern void Phys_RemoveProp( CBaseEntity *e, Vector *pVel, Vector *pAVel );
// let go (dropped or thrown): a gib again, flying with the speed it was let go with
// (from: the carrier's eyes - it is put back on this side of a wall or the floor)
void Gore_HeadReleased( CBaseEntity *pHead, const Vector &from )
{
	if( !Phys_IsProp( pHead ))
		return;
	if( FClassnameIs( pHead->pev, "gore_head" ))
	{
		Vector vel, avel;
		Phys_RemoveProp( pHead, &vel, &avel );
		CGoreHead *h = (CGoreHead *)pHead;
		h->BecomeGib( vel, avel );
		h->Unstick( &from );
		return;
	}
	if( FClassnameIs( pHead->pev, "gib" ))
	{
		// a gib you carried: a plain Half-Life gib again (CGib::Spawn), as it was before
		Vector vel, avel;
		Phys_RemoveProp( pHead, &vel, &avel );
		CGib *g = (CGib *)pHead;
		g->pev->movetype = MOVETYPE_BOUNCE;
		g->pev->solid = SOLID_TRIGGER;
		g->pev->friction = 0.55f;
		g->pev->gravity = 1.0f;
		g->pev->velocity = vel;
		g->pev->avelocity = avel;
		g->pev->flags &= ~FL_ONGROUND;
		UTIL_SetSize( g->pev, g_vecZero, g_vecZero );
		Vector o = g->pev->origin;
		TraceResult tr;
		UTIL_TraceLine( from, o, ignore_monsters, g->edict(), &tr );
		if( tr.flFraction < 1.0f && !tr.fStartSolid )
			o = tr.vecEndPos - ( o - from ).Normalize() * 2.0f;
		UTIL_TraceLine( o + Vector( 0, 0, 8 ), o - Vector( 0, 0, 1 ), ignore_monsters, g->edict(), &tr );
		if( !tr.fStartSolid && tr.flFraction < 1.0f )
			o.z = tr.vecEndPos.z + 1.0f;
		UTIL_SetOrigin( g->pev, o );
		g->pev->iuser4 = 0;
		g->m_bornTime = gpGlobals->time;
		g->SetTouch( &CGib::BounceGibTouch );
		g->SetThink( &CGib::WaitTillLand );
		g->pev->nextthink = gpGlobals->time + 0.5f;
	}
}

// hit something hard: a sound (physics) and blood where it landed
void Gore_HeadImpact( CBaseEntity *pHead, const Vector &pos, float speed )
{
	if( FClassnameIs( pHead->pev, "gib" ))
	{
		CGib *g = (CGib *)pHead;
		if( g->m_bloodColor == DONT_BLEED || speed < 120.0f || g->m_cBloodDecals <= 0 )
			return;
		g->m_cBloodDecals--;
		TraceResult tr;
		UTIL_TraceLine( Phys_Center( g ), pos + ( pos - Phys_Center( g )).Normalize() * 8.0f, ignore_monsters, g->edict(), &tr );
		if( tr.flFraction < 1.0f )
			UTIL_BloodDecalTrace( &tr, g->m_bloodColor );
		return;
	}
	CGoreHead *h = (CGoreHead *)pHead;
	if( !FClassnameIs( pHead->pev, "gore_head" ) || h->m_iBlood == DONT_BLEED || gpGlobals->time < h->m_flNextSplat || speed < 80.0f )
		return;
	h->m_flNextSplat = gpGlobals->time + 0.15f;
	const Vector c = Phys_Center( pHead );
	Vector dir = pos - c;
	if( dir.Length() < 0.1f )
		dir = Vector( 0, 0, -1 );
	TraceResult tr;
	UTIL_TraceLine( c, c + dir.Normalize() * ( h->m_flRadius + 16.0f ), ignore_monsters, pHead->edict(), &tr );
	if( tr.flFraction < 1.0f )
	{
		// a splat where it hit, and spatters around it on a hard hit (Half-Life FX)
		UTIL_BloodDecalTrace( &tr, h->m_iBlood );
		const int extra = speed > 300.0f ? 3 : speed > 150.0f ? 1 : 0;
		for( int i = 0; i < extra; i++ )
		{
			Vector r = tr.vecEndPos + tr.vecPlaneNormal * 4.0f + Vector( RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -24, 24 ));
			TraceResult t2;
			UTIL_TraceLine( r, r - tr.vecPlaneNormal * 16.0f, ignore_monsters, pHead->edict(), &t2 );
			if( t2.flFraction < 1.0f )
				UTIL_BloodDecalTrace( &t2, h->m_iBlood );
		}
	}
	UTIL_BloodDrips( pos, g_vecZero, h->m_iBlood, speed > 250.0f ? 30 : 12 );
	if( speed > 150.0f )
		Gore_Stream( pos, h->m_iBlood, 30, 60, 0.6f );
}

//=========================================================================
// Gibs you can play with (Half-Life FX: pick up, throw, shoot, destroy)
//
// A gib is a plain bouncing entity until you touch it: picking it up, shooting it or
// hitting it with the crowbar turns it into a physics object (a small Bullet ball, like
// the severed heads). It takes damage and bursts into blood when it has had enough.
// gore_gib_props caps how many are physics objects at once (the oldest goes).
//=========================================================================
extern bool Phys_AddModelProp( CBaseEntity *e, const Vector &center, float radius, float mass, int material, const Vector &vel, const Vector &avel );
extern void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg );

void CGib::PropThink()
{
	pev->nextthink = gpGlobals->time + 0.1f;
	if( !Phys_IsCarried( this ) && Phys_Speed( this ) < 200.0f )
	{
		TraceResult tr;
		const Vector c = Phys_Center( this );
		UTIL_TraceLine( c, c - Vector( 0, 0, 10 ), ignore_monsters, edict(), &tr );
		if( tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f )
		{
			Phys_Drag( this, 0.7f, 0.7f );	// slides to a stop like the other gibs
			Phys_GibSettle( this, true, 60.0f );
		}
	}
	if( gpGlobals->time < m_bornTime + Q_max( 60.0f, m_lifeTime ) || Phys_IsCarried( this ))
		return;
	SetThink( &CBaseEntity::SUB_StartFadeOut );
	pev->nextthink = gpGlobals->time;
}

static bool Gore_GibToProp( CBaseEntity *pEnt, const Vector &vel )
{
	if( !pEnt || !FClassnameIs( pEnt->pev, "gib" ) || FBitSet( pEnt->pev->flags, FL_KILLME ) || pEnt->pev->rendermode == kRenderTransTexture )
		return false;	// gone, or already fading out
	if( Phys_IsProp( pEnt ))
		return true;
	if( !Phys_Ready() || !pEnt->pev->model )
		return false;
	// the oldest physics gib goes when there are too many
	int count = 0;
	CBaseEntity *e = NULL, *oldest = NULL;
	float oldestBorn = 1e9f;
	while(( e = UTIL_FindEntityByClassname( e, "gib" )) != NULL )
	{
		if( e == pEnt || !Phys_IsProp( e ) || FBitSet( e->pev->flags, FL_KILLME ))
			continue;
		count++;
		const float born = ((CGib *)e)->m_bornTime;
		if( born < oldestBorn && !Phys_IsCarried( e )) { oldestBorn = born; oldest = e; }
	}
	if( count >= (int)gore_gib_props.value && oldest )
		UTIL_Remove( oldest );
	CGib *g = (CGib *)pEnt;
	const bool big = StrHasI( STRING( pEnt->pev->model ), "agib" ) || StrHasI( STRING( pEnt->pev->model ), "bone" );
	const Vector v = vel != g_vecZero ? vel : pEnt->pev->velocity;
	if( !Phys_AddModelProp( pEnt, g_vecZero, big ? 5.0f : 3.5f, big ? 4.0f : 2.0f, matFlesh, v, pEnt->pev->avelocity ))
		return false;
	pEnt->pev->iuser4 = 0x47505250;	// a physics gib (back in after a saved game)
	if( pEnt->pev->health <= 0 )
		pEnt->pev->health = big ? 30 : 15;
	pEnt->pev->takedamage = DAMAGE_YES;
	g->SetTouch( NULL );
	g->m_bornTime = gpGlobals->time;	// its life starts again
	g->SetThink( &CGib::PropThink );
	pEnt->pev->nextthink = gpGlobals->time + 1.0f;
	return true;
}

bool Gore_CanCarryGib( CBaseEntity *pEnt )
{
	return Gore_GibToProp( pEnt );
}

// a gib shot to pieces: a burst of blood
static void Gore_GibBurst( CBaseEntity *pEnt )
{
	CGib *g = (CGib *)pEnt;
	const Vector c = Phys_IsProp( pEnt ) ? Phys_Center( pEnt ) : pEnt->pev->origin;
	if( g->m_bloodColor != DONT_BLEED )
	{
		Gore_BloodSprite( c, g->m_bloodColor, 8 );
		Gore_Stream( c, g->m_bloodColor, 40, 80, 1.0f );
		UTIL_BloodDrips( c, g_vecZero, g->m_bloodColor, 30 );
		TraceResult tr;
		UTIL_TraceLine( c, c - Vector( 0, 0, 48 ), ignore_monsters, pEnt->edict(), &tr );
		if( tr.flFraction < 1.0f )
			UTIL_BloodDecalTrace( &tr, g->m_bloodColor );
	}
	EMIT_SOUND_DYN( pEnt->edict(), CHAN_BODY, "common/bodysplat.wav", 0.7f, ATTN_NORM, 0, RANDOM_LONG( 110, 130 ));
	pEnt->pev->solid = SOLID_NOT;
	pEnt->pev->effects |= EF_NODRAW;
	pEnt->SetThink( &CBaseEntity::SUB_Remove );
	pEnt->pev->nextthink = gpGlobals->time + 0.1f;
}

// A bullet or a melee swing from src to end: gibs and severed heads it passes close to
// take the hit (gibs are no solid boxes, a line would miss them; heads are small).
// skip: what the trace itself hit (it got the hit already). Only the nearest one is hit.
void Gore_ShotHitsGibs( const Vector &src, const Vector &end, float dmg, int bits, entvars_t *pevAttacker, edict_t *skip )
{
	if( gore_enable.value <= 0 || dmg <= 0 )
		return;
	const Vector dir = ( end - src ).Normalize();
	const float len = ( end - src ).Length();
	const bool melee = ( bits & DMG_CLUB ) != 0;
	CBaseEntity *best = NULL;
	float bestAlong = 1e9f;
	static const char *classes[] = { "gib", "gore_head", "ult_gman_case" };
	for( const char *cls : classes )
	{
		CBaseEntity *e = NULL;
		while(( e = UTIL_FindEntityByClassname( e, cls )) != NULL )
		{
			if( e->edict() == skip || FBitSet( e->pev->flags, FL_KILLME ) || e->pev->solid == SOLID_NOT || Phys_IsCarried( e ))
				continue;
			const Vector c = Phys_IsProp( e ) ? Phys_Center( e ) : ( e->pev->absmin + e->pev->absmax ) * 0.5f;
			const float along = DotProduct( c - src, dir );
			if( along < 0 || along > len + 4.0f )
				continue;
			const float off = ( c - ( src + dir * along )).Length();
			const float r = FClassnameIs( e->pev, "gore_head" ) ? ((CGoreHead *)e)->m_flRadius : FClassnameIs( e->pev, "ult_gman_case" ) ? 7.0f : 4.0f;
			if( off > r + ( melee ? 10.0f : 2.0f ))
				continue;
			if( along < bestAlong ) { bestAlong = along; best = e; }
		}
	}
	if( !best )
		return;
	const Vector hitPos = src + dir * bestAlong;
	if( FClassnameIs( best->pev, "ult_gman_case" ))
	{
		// the G-Man's briefcase: knocked about, a ricochet off the metal
		extern void Phys_Hit( CBaseEntity *e, const Vector &pos, const Vector &dir, float dmg );
		Phys_Hit( best, hitPos, dir, dmg );
		UTIL_Ricochet( hitPos, 0.5f );
		return;
	}
	if( FClassnameIs( best->pev, "gore_head" ))
	{
		TraceResult tr = {};
		tr.pHit = best->edict();
		tr.vecEndPos = hitPos;
		tr.flFraction = bestAlong / Q_max( 1.0f, len );
		tr.iHitgroup = HITGROUP_GENERIC;
		ClearMultiDamage();
		best->TraceAttack( pevAttacker, pevAttacker, DamageInfo( dmg, bits ), dir, &tr );
		ApplyMultiDamage( pevAttacker, pevAttacker );
		return;
	}
	CGib *g = (CGib *)best;
	// a shot knocks a gib along like Half-Life's gibs (it stays a gib, not a physics object)
	best->pev->velocity = best->pev->velocity + dir * Q_min( 300.0f, dmg * 15.0f ) + Vector( 0, 0, 80 );
	best->pev->flags &= ~FL_ONGROUND;
	if( g->m_bloodColor != DONT_BLEED && UTIL_ShouldShowBlood( g->m_bloodColor ))
		UTIL_BloodDrips( hitPos, -dir, g->m_bloodColor, (int)dmg );
	best->pev->health -= dmg;
	if( best->pev->health <= 0 )
		Gore_GibBurst( best );
}

// developer: list the severed heads (gore_where)
static void Gore_WhereCmd()
{
	CBaseEntity *e = NULL;
	while(( e = UTIL_FindEntityByClassname( e, "gore_head" )) != NULL )
	{
		const Vector c = Phys_IsProp( e ) ? Phys_Center( e ) : e->pev->origin;
		ALERT( at_console, "gore_where: %s at %.0f %.0f %.0f physics %d solid %d\n", STRING( e->pev->model ), c.x, c.y, c.z, Phys_IsProp( e ) ? 1 : 0, e->pev->solid );
	}
}

// the oldest heads go when there are too many
static void LimitHeads()
{
	int count = 0;
	CBaseEntity *e = NULL, *oldest = NULL;
	float oldestDie = 1e9f;
	while(( e = UTIL_FindEntityByClassname( e, "gore_head" )) != NULL )
	{
		if( FBitSet( e->pev->flags, FL_KILLME ))
			continue;
		count++;
		const float die = ((CGoreHead *)e)->m_flDie;
		if( die < oldestDie && !Phys_IsCarried( e ))
		{
			oldestDie = die;
			oldest = e;
		}
	}
	if( count >= (int)gore_head_max.value && oldest )
		UTIL_Remove( oldest );
}

// the severed head of pMonster; false: no head model for it (the skull gib is used)
static bool SpawnSeveredHead( CBaseMonster *pMonster, const Vector &vel, const Vector &avel )
{
	if( gore_heads.value <= 0 )
		return false;
	const char *model = HeadModelFor( pMonster );
	if( !model )
		return false;
	LimitHeads();
	CGoreHead *h = GetClassPtr( (CGoreHead *)NULL );
	h->pev->classname = MAKE_STRING( "gore_head" );
	SET_MODEL( h->edict(), model );
	h->pev->origin = pMonster->pev->origin;
	h->pev->angles = Vector( 0, pMonster->pev->angles.y, 0 );
	h->pev->body = pMonster->pev->body;	// before the head is taken off: the same face
	h->pev->skin = pMonster->pev->skin;
	h->pev->sequence = 0;	// the pose the head model was made for (its origin is under the head)
	h->pev->frame = 0;
	for( int i = 0; i < 4; i++ )
		h->pev->controller[i] = pMonster->pev->controller[i];
	h->pev->blending[0] = pMonster->pev->blending[0];
	h->pev->blending[1] = pMonster->pev->blending[1];
	h->pev->renderfx = pMonster->pev->renderfx;
	h->pev->rendercolor = pMonster->pev->rendercolor;
	h->pev->animtime = gpGlobals->time;
	h->Spawn();
	h->m_iBlood = pMonster->m_bloodColor;
	h->m_flRadius = HeadRadius( model );

	// where the head was: the monster's head bone, a little above it
	Vector bonePos = pMonster->EyePosition(), boneAng;
	const int bone = HeadBone( pMonster );
	if( bone >= 0 )
		pMonster->GetBonePosition( bone, bonePos, boneAng );
	Vector world = bonePos - Vector( 0, 0, 2 );	// the origin is the bottom of the head
	// in the open: from the body's middle to the head, stop short of a wall
	{
		const Vector mid = pMonster->Center();
		TraceResult tr;
		UTIL_TraceLine( mid, world, ignore_monsters, pMonster->edict(), &tr );
		if( tr.flFraction < 1.0f || tr.fStartSolid )
			world = tr.fStartSolid ? mid : tr.vecEndPos - ( world - mid ).Normalize() * ( h->m_flRadius + 1.0f );
	}
	h->pev->origin = world;
	h->SetGibSize();
	UTIL_SetOrigin( h->pev, world );
	h->pev->velocity = vel;
	h->pev->avelocity = avel;	// it spins as it flies, like a gib
	GORE_LOG( "gore: severed head %s at %.0f %.0f %.0f\n", model, world.x, world.y, world.z );
	return true;
}

bool Gore_Decapitate( CBaseMonster *pMonster, bool bSevered = true, bool bMelee = false );
bool Gore_HeadshotKill( CBaseMonster *pMonster )
{
	if( gore_enable.value <= 0 || pMonster->m_bloodColor == DONT_BLEED )
		return false;
	const GoreHit *h = HitFor( pMonster );
	// killed with the crowbar (Half-Life FX): the whole head comes off, to pick up and throw;
	// a hit to the head or the upper body, not an arm or a leg
	if( h && h->playerMelee && IsRecentHit( h ) && gore_heads.value > 0 )
	{
		const int g = pMonster->m_LastHitGroup;
		if( HitHead( pMonster, h ) || g == HITGROUP_CHEST || g == HITGROUP_GENERIC )
			return Gore_Decapitate( pMonster, true, true );
	}
	if( !HitHead( pMonster, h ) )
		return false;
	if( !IsRecentHit( h ) || h->damage < gore_headshot_damage.value )
		return false;
	if( h->bits & ( DMG_BURN | DMG_SHOCK | DMG_POISON | DMG_NERVEGAS | DMG_RADIATION | DMG_DROWN | DMG_FALL ) )
		return false;

	// a gun: the head bursts (Delta Particles); gore_heads 2: it comes off whole
	return Gore_Decapitate( pMonster, gore_heads.value >= 2 );
}

// takes the head off (headless body part, the severed head or skull, bits of the head, the
// neck spurting): a killing head shot, or scripted_behead
bool Gore_Decapitate( CBaseMonster *pMonster, bool bSevered, bool bMelee )
{
	int group, value;
	if( !FindHeadless( pMonster, group, value ) && StrHasI( STRING( pMonster->pev->model ), "scientist_sit" ) )
	{
		// sitting scientists wear Half-Life's own model (it sits right on the
		// chairs) which has no headless part: put them in the Delta Particles
		// scientist for their death, same head and skin
		const Vector mins = pMonster->pev->mins, maxs = pMonster->pev->maxs;
		const int body = pMonster->pev->body, skin = pMonster->pev->skin;
		SET_MODEL( pMonster->edict(), "models/scientist.mdl" );
		UTIL_SetSize( pMonster->pev, mins, maxs );
		pMonster->pev->body = body;
		pMonster->pev->skin = skin;
		pMonster->ResetSequenceInfo();
	}
	if( !FindHeadless( pMonster, group, value ) )
	{
		GORE_LOG( "gore: %s has no headless body part\n", STRING( pMonster->pev->classname ) );
		return false;
	}

	GORE_LOG( "gore: decapitating %s (group %d -> %d)\n", STRING( pMonster->pev->classname ), group, value );
	Vector vecHeadVel = Vector( RANDOM_FLOAT( -120, 120 ), RANDOM_FLOAT( -120, 120 ), RANDOM_FLOAT( 200, 320 )) - g_vecAttackDir * 150;
	Vector vecHeadAVel( RANDOM_FLOAT( 100, 300 ), RANDOM_FLOAT( 100, 300 ), RANDOM_FLOAT( -100, 100 ));
	if( bMelee )
	{
		// knocked off: it tumbles off the shoulders and lands next to the body
		vecHeadVel = Vector( RANDOM_FLOAT( -40, 40 ), RANDOM_FLOAT( -40, 40 ), RANDOM_FLOAT( 60, 120 )) - g_vecAttackDir * 110;
		vecHeadAVel = Vector( RANDOM_FLOAT( 60, 180 ), RANDOM_FLOAT( 60, 180 ), RANDOM_FLOAT( -60, 60 ));
	}
	const bool bHead = bSevered && SpawnSeveredHead( pMonster, vecHeadVel, vecHeadAVel );	// before the body loses it
	pMonster->SetBodygroup( group, value );

	const Vector vecHead = pMonster->EyePosition();
	if( pMonster->m_bloodColor == BLOOD_COLOR_RED )
	{
		if( !bHead )
		{
			CGib *pGib = GetClassPtr( (CGib *)NULL );
			pGib->SpawnGib( "models/hgibs.mdl" );
			pGib->pev->body = 0; // skull
			pGib->pev->origin = vecHead;
			pGib->pev->velocity = vecHeadVel;
			pGib->pev->avelocity = vecHeadAVel;
			pGib->m_bloodColor = pMonster->m_bloodColor;
			pGib->m_lifeTime = Gore_GibLife();
			pGib->FinalizeGibSpawn();
		}

		// and bits of the head: brain and flesh chunks
		for( int i = 0; i < ( bHead ? 2 : 4 ); i++ )	// the head came off whole: fewer bits
		{
			CGib *pChunk = GetClassPtr( (CGib *)NULL );
			pChunk->SpawnGib( "models/hgibs.mdl" );
			pChunk->pev->body = RANDOM_LONG( 1, 5 );
			pChunk->pev->origin = vecHead + Vector( RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( -4, 4 ), RANDOM_FLOAT( 0, 6 ) );
			pChunk->pev->velocity = Vector( RANDOM_FLOAT( -160, 160 ), RANDOM_FLOAT( -160, 160 ), RANDOM_FLOAT( 160, 300 ) ) + g_vecAttackDir * 120;
			pChunk->pev->avelocity = Vector( RANDOM_FLOAT( 200, 600 ), RANDOM_FLOAT( 200, 600 ), 0 );
			pChunk->m_bloodColor = pMonster->m_bloodColor;
			pChunk->m_lifeTime = Gore_GibLife();
			pChunk->FinalizeGibSpawn();
		}
	}

	else
	{
		// no skull for aliens: two chunks of their own meat
		Visual gibVisual = pMonster->MyGibVisual();
		if( gibVisual.model && pMonster->HasAlienGibs() )
			CGib::SpawnRandomGibs( pMonster->pev, 2, gibVisual );
	}

	// the head bursts: a full size blood sprite and three jets out of the neck
	Gore_BloodSprite( vecHead, pMonster->m_bloodColor, 16 );
	for( int i = 0; i < 3; i++ )
		Gore_Stream( vecHead, pMonster->m_bloodColor, 80, 150 );

	TraceResult tr;
	UTIL_TraceLine( vecHead, vecHead - g_vecAttackDir * -128, ignore_monsters, pMonster->edict(), &tr );
	if( tr.flFraction < 1.0f )
		UTIL_BloodDecalTrace( &tr, pMonster->m_bloodColor );

	CGoreNeckSpurt *pSpurt = (CGoreNeckSpurt *)CBaseEntity::Create( "gore_neck", vecHead, g_vecZero, pMonster->edict() );
	if( pSpurt )
		pSpurt->m_iColor = pMonster->m_bloodColor;

	EMIT_SOUND_DYN( pMonster->edict(), CHAN_BODY, "common/bodysplat.wav", 0.9f, ATTN_NORM, 0, RANDOM_LONG( 105, 120 ) );
	{ extern void Ach_Decapitated( CBaseMonster * ); Ach_Decapitated( pMonster ); }
	return true;
}

// A living monster must never show a headless body part. Maps set "body"
// with Half-Life's body part layout; on the Delta Particles models (which
// have an extra headless option) that value can select the headless body.
void Gore_FixLivingHead( CBaseMonster *pMonster )
{
	// a killed monster keeps whatever head it has left (BecomeDead gives the
	// corpse health again before its death animation starts, so it looked
	// alive here and got its head back: the decapitated scientist turned
	// into "another scientist")
	if( pMonster->HasMemory( bits_MEMORY_KILLED ) || pMonster->m_IdealMonsterState == MONSTERSTATE_DEAD
		|| pMonster->m_MonsterState == MONSTERSTATE_DEAD || pMonster->pev->deadflag != DEAD_NO )
		return;
	studiohdr_t *phdr = (studiohdr_t *)GET_MODEL_PTR( pMonster->edict() );
	if( !phdr )
		return;
	mstudiobodyparts_t *parts = (mstudiobodyparts_t *)( (byte *)phdr + phdr->bodypartindex );
	for( int i = 0; i < phdr->numbodyparts; i++ )
	{
		if( parts[i].nummodels < 2 )
			continue;
		mstudiomodel_t *models = (mstudiomodel_t *)( (byte *)phdr + parts[i].modelindex );
		const int cur = pMonster->GetBodygroup( i );
		if( cur < 0 || cur >= parts[i].nummodels )
			continue;
		const char *n = models[cur].name;
		if( StrHasI( n, "headless_body" ) )
			continue;
		if( StrHasI( n, "headless" ) || StrHasI( n, "faceless" ) || StrHasI( n, "blankhead" ) || StrHasI( n, "gibbed" ) )
		{
			// first option of the same outfit (zombies: white suit / technician)
			int fix = 0;
			if( StrHasI( n, "technician" ) )
				for( int j = 0; j < parts[i].nummodels; j++ )
					if( StrHasI( models[j].name, "technician" ) && !StrHasI( models[j].name, "headless" ) ) { fix = j; break; }
			pMonster->SetBodygroup( i, fix );
		}
	}
}

void Gore_WhereCmdExt() { Gore_WhereCmd(); }

// developer: a killing head shot for every monster that has a severed head model
// (gore_test_behead [classname part] [gun]: a crowbar blow, or a pistol shot)
void Gore_TestBeheadCmd()
{
	CBaseEntity *pPlayer = UTIL_PlayerByIndex( 1 );
	if( !pPlayer ) return;
	const char *want = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : "";
	const bool gun = CMD_ARGC() > 2 && !stricmp( CMD_ARGV( 2 ), "gun" );
	for( int i = 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *ed = INDEXENT( i );
		if( !ed || ed->free ) continue;
		CBaseEntity *pEnt = CBaseEntity::Instance( ed );
		CBaseMonster *pMon = pEnt ? pEnt->MyMonsterPointer() : NULL;
		if( !pMon || pMon->IsPlayer() || !pMon->IsAlive() || pMon->pev->takedamage == DAMAGE_NO || !HeadModelFor( pMon ))
			continue;
		if( want[0] && !StrHasI( STRING( pMon->pev->classname ), want ))
			continue;
		TraceResult tr = {};
		tr.pHit = pMon->edict();
		tr.iHitgroup = HITGROUP_HEAD;
		tr.vecEndPos = pMon->EyePosition();
		tr.flFraction = 0.5f;
		UTIL_MakeVectors( pMon->pev->angles );
		const Vector dir = -gpGlobals->v_forward;
		g_vecAttackDir = -dir;
		ClearMultiDamage();
		pMon->TraceAttack( pPlayer->pev, pPlayer->pev, DamageInfo( 200, gun ? DMG_BULLET : DMG_CLUB ).SetGibPolicy( GIB_NEVER ), dir, &tr );
		ApplyMultiDamage( pPlayer->pev, pPlayer->pev );
		ALERT( at_console, "gore_test_behead: %s alive %d\n", STRING( pMon->pev->classname ), pMon->IsAlive());
	}
}

// developer: puts the nearest severed head in front of the player and throws it where
// the player looks (gore_throw [speed]) - to test how heads fly and land
extern void Phys_Release( CBaseEntity *e, const Vector &vel, bool thrown );
void Gore_ThrowCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl ) return;
	CBaseEntity *e = NULL, *best = NULL;
	float bd = 1e9f;
	while(( e = UTIL_FindEntityByClassname( e, "gore_head" )) != NULL )
	{
		const float d = ( e->pev->origin - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = e; }
	}
	if( !best ) return;
	const float speed = CMD_ARGC() > 1 ? atof( CMD_ARGV( 1 )) : 600.0f;
	UTIL_MakeVectors( pl->pev->v_angle );
	const Vector eye = pl->pev->origin + pl->pev->view_ofs + gpGlobals->v_forward * 24.0f;
	extern void Gore_HeadThrown( CBaseEntity *pHead, const Vector &pos, const Vector &vel );
	Gore_HeadThrown( best, eye, gpGlobals->v_forward * speed );
}

void Gore_HeadThrown( CBaseEntity *pHead, const Vector &pos, const Vector &vel )
{
	if( Phys_IsProp( pHead ))
		Gore_HeadReleased( pHead, pos );
	UTIL_SetOrigin( pHead->pev, pos );
	((CGoreHead *)pHead)->BecomeGib( vel, Vector( RANDOM_FLOAT( -400, 400 ), RANDOM_FLOAT( -400, 400 ), RANDOM_FLOAT( -200, 200 )));
}

// developer: gore_showhead <model> [body] [skin] [turn] - a severed head model standing still 40 units in
// front of the player at eye height, facing him (to check how the head models are drawn)
void Gore_ShowHeadCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl || CMD_ARGC() < 2 ) return;
	char path[64];
	snprintf( path, sizeof( path ), "models/heads/%s.mdl", CMD_ARGV( 1 ));
	CBaseEntity *e = CBaseEntity::Create( "info_target", pl->pev->origin, g_vecZero, NULL );
	if( !e ) return;
	SET_MODEL( e->edict(), path );
	UTIL_MakeVectors( Vector( 0, pl->pev->v_angle.y, 0 ));
	const Vector pos = pl->pev->origin + pl->pev->view_ofs + gpGlobals->v_forward * 40.0f - Vector( 0, 0, 6 ) + gpGlobals->v_right * ( CMD_ARGC() > 5 ? atof( CMD_ARGV( 5 )) : 0.0f );
	UTIL_SetOrigin( e->pev, pos );
	e->pev->angles = Vector( 0, pl->pev->v_angle.y + 180.0f, 0 );
	e->pev->body = CMD_ARGC() > 2 ? atoi( CMD_ARGV( 2 )) : 0;
	e->pev->skin = CMD_ARGC() > 3 ? atoi( CMD_ARGV( 3 )) : 0;
	if( CMD_ARGC() > 4 ) e->pev->angles.y += atof( CMD_ARGV( 4 ));
	e->pev->movetype = MOVETYPE_NONE; e->pev->solid = SOLID_NOT;
	e->pev->sequence = 0; e->pev->frame = 0; e->pev->framerate = 0;
	e->pev->effects &= ~EF_NODRAW;
}

// developer: turns the nearest severed head so its neck faces the player (gore_flip)
void Gore_FlipCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl ) return;
	CBaseEntity *e = NULL, *best = NULL;
	float bd = 1e9f;
	while(( e = UTIL_FindEntityByClassname( e, "gore_head" )) != NULL )
	{
		const float d = ( Phys_Center( e ) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = e; }
	}
	if( best && Phys_IsProp( best ))
		Phys_PointAxis( best, Vector( 0, 0, -1 ), ( pl->pev->origin + pl->pev->view_ofs ) - Phys_Center( best ));
	else if( best )
	{
		best->pev->angles.x = 180.0f;	// upside down: the neck faces up
		best->pev->origin.z += 8.0f;
		UTIL_SetOrigin( best->pev, best->pev->origin );
		best->pev->velocity = g_vecZero;
		best->pev->avelocity = g_vecZero;
		best->pev->movetype = MOVETYPE_NONE;
	}
}

// developer: stand 48 units from the nearest severed head, looking at it (gore_lookat)
void Gore_LookAtCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( !pl ) return;
	CBaseEntity *e = NULL, *best = NULL;
	float bd = 1e9f;
	const char *want = CMD_ARGC() > 1 ? CMD_ARGV( 1 ) : "";
	const bool gib = !stricmp( want, "gib" );	// gore_lookat gib: the nearest gib
	const bool cls = !stricmp( want, "ult_gman_case" );	// gore_lookat ult_gman_case: the G-Man's case
	while(( e = UTIL_FindEntityByClassname( e, cls ? want : gib ? "gib" : "gore_head" )) != NULL )
	{
		if( gib && ( FBitSet( e->pev->flags, FL_KILLME ) || e->pev->solid == SOLID_NOT ))
			continue;
		if( want[0] && !gib && !cls && !StrHasI( STRING( e->pev->model ), want ))
			continue;
		const float d = ( Phys_Center( e ) - pl->pev->origin ).Length();
		if( d < bd ) { bd = d; best = e; }
	}
	if( !best ) return;
	const Vector c = Phys_Center( best );
	Vector from = c + Vector( -40, 0, 30 );
	static const Vector dirs[] = { Vector( -24, 0, 10 ), Vector( 24, 0, 10 ), Vector( 0, -24, 10 ), Vector( 0, 24, 10 ) };
	for( const Vector &d : dirs )
	{
		TraceResult tr;
		UTIL_TraceHull( c + Vector( 0, 0, 10 ), c + d, ignore_monsters, head_hull, best->edict(), &tr );
		if( tr.flFraction >= 1.0f && !tr.fStartSolid ) { from = c + d; break; }
	}
	Vector eye = from;
	// gore_lookat <model|gib> low: the eye 2 units above the floor it lies on, from the side
	// (noclip) - to see whether it sinks into the floor
	const bool low = CMD_ARGC() > 2 && !stricmp( CMD_ARGV( 2 ), "low" );
	if( low )
	{
		TraceResult tr;
		UTIL_TraceLine( c, c - Vector( 0, 0, 64 ), ignore_monsters, best->edict(), &tr );
		const float floorZ = tr.vecEndPos.z;
		eye = Vector( from.x, from.y, best->pev->absmin.z + 3.0f );
		pl->pev->movetype = MOVETYPE_NOCLIP;
		ALERT( at_console, "gore_lookat low: floor %.1f origin %.1f box %.1f..%.1f\n", floorZ, best->pev->origin.z, best->pev->absmin.z, best->pev->absmax.z );
		TraceResult t2;
		UTIL_TraceLine( c, c - Vector( 0, 0, 64 ), dont_ignore_monsters, best->edict(), &t2 );
		{
			TraceResult t3;
			UTIL_TraceLine( Vector( c.x, c.y, c.z + 120 ), Vector( c.x, c.y, c.z - 120 ), ignore_monsters, best->edict(), &t3 );
			ALERT( at_console, "gore_lookat low: from above: floor at %.1f (startsolid %d allsolid %d)\n", t3.vecEndPos.z, t3.fStartSolid, t3.fAllSolid );
		}
		edict_t *ge = best->pev->groundentity;
		ALERT( at_console, "gore_lookat low: ground %s (%s) solid %d; dont_ignore hit %.1f %s; contents below %d\n",
			ge ? STRING( ge->v.classname ) : "none", ge ? STRING( ge->v.model ) : "-", ge ? ge->v.solid : -1,
			t2.vecEndPos.z, t2.pHit ? STRING( t2.pHit->v.classname ) : "-", UTIL_PointContents( c - Vector( 0, 0, 9 )));
	}
	Vector ang = UTIL_VecToAngles( c - eye );
	ang.x = -ang.x;
	pl->pev->origin = eye - pl->pev->view_ofs;
	UTIL_SetOrigin( pl->pev, pl->pev->origin );
	pl->pev->angles = pl->pev->v_angle = ang;
	pl->pev->fixangle = TRUE;
	pl->pev->velocity = g_vecZero;
	ALERT( at_console, "gore_lookat: %s at %.0f %.0f %.0f\n", STRING( best->pev->classname ), c.x, c.y, c.z );
}

//=========================================================================
// scripted_behead (Half-Life FX map entity): beheads the monster(s) named in "target".
// dmg: damage to simulate; flag 1: once only; flag 2: kill the victim (otherwise it
// just loses its head - HLFX recommends killing, people don't walk around without one).
//=========================================================================
class CScriptedBehead : public CPointEntity
{
public:
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( FStrEq( pkvd->szKeyName, "dmg" ))
		{
			pev->dmg = atof( pkvd->szValue );
			pkvd->fHandled = TRUE;
		}
		else
			CPointEntity::KeyValue( pkvd );
	}
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		if( FStringNull( pev->target ))
			return;
		CBaseEntity *pTarget = NULL;
		while(( pTarget = UTIL_FindEntityByTargetname( pTarget, STRING( pev->target ))) != NULL )
		{
			CBaseMonster *pMon = pTarget->MyMonsterPointer();
			if( !pMon || pMon->IsPlayer() || !pMon->IsAlive() )
				continue;
			UTIL_MakeVectors( pMon->pev->angles );
			g_vecAttackDir = -gpGlobals->v_forward;
			if( pev->spawnflags & 2 )
			{
				// a killing shot in the head: the mod's own decapitation
				TraceResult tr = {};
				tr.pHit = pMon->edict();
				tr.iHitgroup = HITGROUP_HEAD;
				tr.vecEndPos = pMon->EyePosition();
				tr.flFraction = 0.5f;
				const float dmg = Q_max( pev->dmg > 0 ? pev->dmg : 30.0f, pMon->pev->health + 10.0f );
				ClearMultiDamage();
				pMon->TraceAttack( pev, pev, DamageInfo( dmg, DMG_BULLET ).SetGibPolicy( GIB_NEVER ), g_vecAttackDir, &tr );
				ApplyMultiDamage( pev, pev );
			}
			else
				Gore_Decapitate( pMon );
		}
		if( pev->spawnflags & 1 )
			UTIL_Remove( this );
	}
};
LINK_ENTITY_TO_CLASS( scripted_behead, CScriptedBehead )
