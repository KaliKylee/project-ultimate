/*
ultimate_blood.cpp - blood pools under bodies (Project: Ultimate, in the spirit of Half-Life FX).

Half-Life FX ("blood spreading under killed monsters") ships no source; this is our own.
When a body that bleeds (the server marks it in the ragdoll start message) has come to
rest, a pool spreads on the floor under its torso: the same pool decal laid down in
growing sizes over a few seconds (gfx/decals/decalinfo.txt groups ultpool_<texture>_<1..7>,
textures bloodpoolr1-6 and bloodpooly1-6). PrimeXT decals follow the floor, stop at its edges and
take its lighting.

cl_bloodpools 0 turns it off (the server's gore_bloodpools too).
*/
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "pm_defs.h"
#include "pmtrace.h"
#include "event_api.h"
#include "../primext_bridge/pxt_bridge.h"
#include "ultimate_blood.h"

#define POOL_STAGES		7
#define POOL_STEP		0.8f	// seconds between growth steps
#define MAX_POOLS		64

struct BloodPool
{
	bool used;
	Vector pos, normal;
	int entindex;
	char tex[16];		// texture group: r1..r6 / y1..y6
	int stage;
	float next;
};
static BloodPool g_pools[MAX_POOLS];
static cvar_t *cl_bloodpools;

void UBlood_Init()
{
	cl_bloodpools = gEngfuncs.pfnRegisterVariable( "cl_bloodpools", "1", FCVAR_ARCHIVE );
}

void UBlood_Reset()
{
	memset( g_pools, 0, sizeof( g_pools ));
}

// A body lies still at pos: a pool under it (alien: yellow-green)
void UBlood_BodyRest( const Vector &pos, bool alien )
{
	if( !cl_bloodpools || cl_bloodpools->value <= 0 )
		return;
	// the floor under the body
	pmtrace_t tr;
	Vector start = pos, end = pos - Vector( 0, 0, 72 );
	gEngfuncs.pEventAPI->EV_SetUpPlayerPrediction( false, true );
	gEngfuncs.pEventAPI->EV_PushPMStates();
	gEngfuncs.pEventAPI->EV_SetSolidPlayers( -1 );
	gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
	gEngfuncs.pEventAPI->EV_PlayerTrace( (float *)&start, (float *)&end, PM_WORLD_ONLY, -1, &tr );
	gEngfuncs.pEventAPI->EV_PopPMStates();
	if( tr.fraction >= 1.0f || tr.startsolid || tr.plane.normal[2] < 0.7f )
		return;	// in the air, in a wall, or on a steep slope: no pool
	const float t = gEngfuncs.GetClientTime();
	int slot = -1;
	float oldest = 1e9f;
	for( int i = 0; i < MAX_POOLS; i++ )
	{
		if( !g_pools[i].used ) { slot = i; break; }
		if( g_pools[i].next < oldest ) { oldest = g_pools[i].next; slot = i; }
	}
	BloodPool &p = g_pools[slot];
	p.used = true;
	p.pos = tr.endpos;
	p.normal = tr.plane.normal;
	p.entindex = gEngfuncs.pEventAPI->EV_IndexFromTrace( &tr );
	snprintf( p.tex, sizeof( p.tex ), "%c%d", alien ? 'y' : 'r', gEngfuncs.pfnRandomLong( 1, 6 ));
	p.stage = 0;
	p.next = t + 0.3f;
}

void UBlood_Frame()
{
	const float t = gEngfuncs.GetClientTime();
	for( int i = 0; i < MAX_POOLS; i++ )
	{
		BloodPool &p = g_pools[i];
		if( !p.used || p.stage >= POOL_STAGES || t < p.next )
			continue;
		if( t > p.next + 5.0f )	// a level change / a long pause: just finish it
			p.stage = POOL_STAGES - 1;
		p.stage++;
		p.next = t + POOL_STEP * ( 0.7f + 0.15f * p.stage );	// slows down as it spreads
		char name[32];
		snprintf( name, sizeof( name ), "ultpool_%s_%d", p.tex, p.stage );
		PXT_DecalShoot( name, p.pos, p.normal, p.entindex );
		if( p.stage >= POOL_STAGES )
			p.used = false;
	}
}
