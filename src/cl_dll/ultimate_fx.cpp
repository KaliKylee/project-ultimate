/*
ultimate_fx.cpp - client effects for Half-Life: Ultimate.

* Material impact particles: Trinity/Spirinity particle clusters chosen by the
  surface material of a bullet hit (concrete dust, wood splinters, glass...).
* Water splashes in the style of Half-Life: MMod - when a bullet crosses a
  water surface a splash column, a ring and droplets are spawned. MMod ships
  its code compiled only; this re-creates the effect with MMod's sprites
  (sprites/water_splash_upright.spr, sprites/water_splash_ring.spr) and the
  Trinity water particle scripts.
*/

#include "../primext_bridge/pxt_bridge.h"
#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "com_model.h"
#include "r_efx.h"
#include "event_api.h"
#include "pm_defs.h"
#include "pmtrace.h"
#include "pm_materials.h"
#include "particle_engine.h"
#include "ultimate_fx.h"
#include "parsemsg.h"

static cvar_t *cl_watersplash = NULL;
static cvar_t *cl_impactparticles = NULL;

static int __MsgFunc_WaterSplash( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	Vector pos;
	pos.x = READ_COORD();
	pos.y = READ_COORD();
	pos.z = READ_COORD();
	float flScale = READ_BYTE() / 10.0f;
	UFX_WaterSplash( pos, flScale );
	return 1;
}

static void UFX_SplashCmd()
{
	// ult_splash x y z [scale] - test the water splash effect
	// ult_splash               - splash where the player looks (traced into water)
	if( gEngfuncs.Cmd_Argc() < 4 )
	{
		Vector org, ang, fwd;
		gEngfuncs.GetViewAngles( (float *)&ang );
		cl_entity_t *pl = gEngfuncs.GetLocalPlayer();
		if( !pl ) return;
		org = pl->origin + Vector( 0, 0, 28 );
		AngleVectors( ang, fwd, NULL, NULL );
		UFX_WaterSplashAlongTrace( org, org + fwd * 1024 );
		return;
	}
	Vector pos( atof( gEngfuncs.Cmd_Argv( 1 ) ), atof( gEngfuncs.Cmd_Argv( 2 ) ), atof( gEngfuncs.Cmd_Argv( 3 ) ) );
	float scale = gEngfuncs.Cmd_Argc() > 4 ? atof( gEngfuncs.Cmd_Argv( 4 ) ) : 1.0f;
	UFX_WaterSplash( pos, scale );
	gEngfuncs.Con_Printf( "splash at %.0f %.0f %.0f\n", pos.x, pos.y, pos.z );
}

static void UFX_DlightsCmd()
{
	extern int g_iFlashLight;
	dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0 );
	cl_entity_t *pl = gEngfuncs.GetLocalPlayer();
	gEngfuncs.Con_Printf( "flashlight flag %d, player effects %x, time %.2f, free dlight %p\n", g_iFlashLight, pl ? pl->curstate.effects : -1, gEngfuncs.GetClientTime(), dl );
	if( dl ) dl->die = 0;
}

static void UFX_WaterDbgCmd()
{
	extern class CWaterShader gWaterShader;
	Vector org; gEngfuncs.GetViewAngles( (float *)&org );
	cl_entity_t *pl = gEngfuncs.GetLocalPlayer();
	Vector ofs; gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( ofs );
	Vector eye = pl->origin + ofs;
	gEngfuncs.Con_Printf( "eye %.0f %.0f %.0f contents %d waterent %d\n", eye.x, eye.y, eye.z, gEngfuncs.PM_PointContents( (float *)&eye, NULL ), gEngfuncs.PM_WaterEntity( (float *)&eye ) );
}

void UFX_Init()
{
	gEngfuncs.pfnAddCommand( "ult_waterdbg", UFX_WaterDbgCmd );
	gEngfuncs.pfnAddCommand( "ult_dlights", UFX_DlightsCmd );
	gEngfuncs.pfnAddCommand( "ult_splash", UFX_SplashCmd );
	gEngfuncs.pfnHookUserMsg( "WaterSplash", __MsgFunc_WaterSplash );
	cl_watersplash = gEngfuncs.pfnRegisterVariable( "cl_watersplash", "1", FCVAR_ARCHIVE );
	cl_impactparticles = gEngfuncs.pfnRegisterVariable( "cl_impactparticles", "1", FCVAR_ARCHIVE );
	extern void UFX_RegisterDebug();
	UFX_RegisterDebug();
}

static bool ParticlesEnabled()
{
	return PXT_RendererActive() != 0;
}

static void CreateCluster( const char *szName, const Vector &origin, const Vector &dir )
{
	// "wood_impact_cluster.txt" -> PrimeXT effect "wood_impact" (gfx/particles/effects.txt)
	char szName2[64];
	strncpy( szName2, szName, sizeof(szName2) - 1 );
	szName2[sizeof(szName2) - 1] = 0;
	char *p = strstr( szName2, "_cluster" );
	if( p ) *p = 0;
	PXT_ParticleEffect( szName2, origin, dir );
}

//=========================================================
// Material impact particles
//=========================================================
void UFX_BulletImpact( pmtrace_t *pTrace, char cTextureType )
{
	if( !cl_impactparticles || cl_impactparticles->value <= 0 || !ParticlesEnabled() )
		return;

	const char *pszCluster = NULL;
	switch( cTextureType )
	{
	case CHAR_TEX_CONCRETE:
	case CHAR_TEX_TILE:
		pszCluster = "concrete_impact_cluster.txt";
		break;
	case CHAR_TEX_DIRT:
		pszCluster = "dirt_impact_cluster.txt";
		break;
	case CHAR_TEX_WOOD:
		pszCluster = "wood_impact_cluster.txt";
		break;
	case CHAR_TEX_GLASS:
	case CHAR_TEX_COMPUTER:
		pszCluster = "glass_impact_cluster.txt";
		break;
	case CHAR_TEX_SNOW:
	case CHAR_TEX_SNOW_OPFOR:
		pszCluster = "snow_impact_cluster.txt";
		break;
	case CHAR_TEX_SLOSH:
		pszCluster = "water_impact_cluster.txt";
		break;
	default:
		// metal, vents, grates: the engine sparks/streaks are enough
		break;
	}

	if( pszCluster )
		CreateCluster( pszCluster, pTrace->endpos, pTrace->plane.normal );
}

//=========================================================
// MMod-style water splashes
//=========================================================
static bool IsLiquid( int contents )
{
	return contents == CONTENTS_WATER || contents == CONTENTS_SLIME || contents == CONTENTS_LAVA;
}

static struct model_s *UFX_LoadSprite( const char *pszName )
{
	// Xash3D only hands out models the server precached (see MMod_Precache)
	int index = gEngfuncs.pEventAPI->EV_FindModelIndex( pszName );
	if( index > 0 )
	{
		struct model_s *pModel = gEngfuncs.pfnGetModelByIndex( index );
		if( pModel )
			return pModel;
	}
	index = 0;
	return gEngfuncs.CL_LoadModel( pszName, &index );
}

void UFX_WaterSplash( const Vector &vecPos, float flScale )
{
	if( cl_watersplash && cl_watersplash->value <= 0 )
		return;

	// splash column (drawn in the translucent pass, i.e. after the Trinity
	// water surface, otherwise the shader water hides it)
	struct model_s *pUpright = UFX_LoadSprite( "sprites/water_splash_upright.spr" );
	if( cl_watersplash && cl_watersplash->value > 1 )
		gEngfuncs.Con_Printf( "UFX_WaterSplash %.0f %.0f %.0f model %p\n", vecPos.x, vecPos.y, vecPos.z, pUpright );
	if( pUpright )
	{
		// MMod's column is drawn in the lower half of a 128x128 frame with its
		// base at the frame centre: centre it on the surface and scale it up
		const float scale = 2.6f * flScale;
		Vector vecColumn = vecPos + Vector( 0, 0, 1.0f );
		TEMPENTITY *te = gEngfuncs.pEfxAPI->CL_TempEntAlloc( (float *)&vecColumn, pUpright );
		if( te )
		{
			// the packaging turns this index-alpha sprite into an additive one
			// (tools/spr_indexalpha_to_additive.py): PrimeXT ignores index alpha
			te->entity.curstate.rendermode = kRenderTransAdd;
			te->entity.curstate.renderamt = 200;
			te->entity.curstate.rendercolor.r = te->entity.curstate.rendercolor.g = te->entity.curstate.rendercolor.b = 255;
			te->entity.curstate.scale = scale;
			te->entity.curstate.framerate = 28.0f;
			te->frameMax = 19;
			te->flags |= FTENT_SPRANIMATE;
			te->die = gEngfuncs.GetClientTime() + 19.0f / 28.0f;
		}
	}

	// ring flat on the surface
	struct model_s *pRing = UFX_LoadSprite( "sprites/water_splash_ring.spr" );
	if( pRing )
	{
		Vector vecRingPos = vecPos + Vector( 0, 0, 1.0f );
		TEMPENTITY *te = gEngfuncs.pEfxAPI->CL_TempEntAlloc( (float *)&vecRingPos, pRing );
		if( te )
		{
			te->entity.curstate.rendermode = kRenderTransAdd;
			te->entity.curstate.renderamt = 110;
			te->entity.curstate.rendercolor.r = te->entity.curstate.rendercolor.g = te->entity.curstate.rendercolor.b = 255;
			te->entity.curstate.scale = 1.0f * flScale;
			te->entity.angles = Vector( -90.0f, gEngfuncs.pfnRandomFloat( 0, 360 ), 0 ); // oriented sprite facing up
			te->entity.curstate.angles = te->entity.angles;
			te->entity.curstate.framerate = 12.0f;
			te->frameMax = 9;
			te->flags |= FTENT_SPRANIMATE;
			te->die = gEngfuncs.GetClientTime() + 9.0f / 12.0f;
		}
	}

	// realistic splash (PrimeXT particles): a tall jet of stretched droplets,
	// a wide low crown, a puff of mist and foam spreading on the surface
	if( ParticlesEnabled() )
	{
		const int iRepeat = flScale >= 1.5f ? 3 : 1;
		// just above the surface: the droplets die when they enter water
		const Vector vecAir = vecPos + Vector( 0, 0, 4 );
		for( int i = 0; i < iRepeat; i++ )
		{
			PXT_ParticleEffect( "water_impact", vecAir, Vector( 0, 0, 1 ) );
			PXT_ParticleEffect( "water_splash_crown", vecAir, Vector( 0, 0, 1 ) );
		}
		PXT_ParticleEffect( "water_splash_mist", vecPos + Vector( 0, 0, 4 ), Vector( 0, 0, 1 ) );
		PXT_ParticleEffect( "water_splash_foam", vecPos + Vector( 0, 0, 2 ), Vector( 0, 0, 1 ) );
		PXT_ParticleEffect( "water_splash_plume", vecPos, Vector( 0, 0, 1 ) );
	}

	// Half-Life: MMod splash sounds
	char szSound[48];
	if( flScale >= 1.5f )
	{
		sprintf( szSound, "weapons/explode_water%d.wav", gEngfuncs.pfnRandomLong( 1, 2 ) );
		gEngfuncs.pEventAPI->EV_PlaySound( -1, (float *)&vecPos, CHAN_AUTO, szSound, 1.0f, ATTN_NORM, 0, gEngfuncs.pfnRandomLong( 95, 105 ) );
	}
	else
	{
		sprintf( szSound, "weapons/impactfx/impact_water%d.wav", gEngfuncs.pfnRandomLong( 1, 6 ) );
		gEngfuncs.pEventAPI->EV_PlaySound( -1, (float *)&vecPos, CHAN_AUTO, szSound, 0.8f, ATTN_NORM, 0, gEngfuncs.pfnRandomLong( 95, 110 ) );
	}
}

// func_water brushes compiled without clip hulls aren't in the client's
// physics list, so PM_PointContents can't see them: also check the water
// entities the client knows about (by their bounds)
struct ufxWaterBox_t { Vector mins, maxs; };
static int UFX_CollectWaterBoxes( ufxWaterBox_t *boxes, int max )
{
	int n = 0;
	cl_entity_t *pl = gEngfuncs.GetLocalPlayer();
	const int msg = pl ? pl->curstate.messagenum : 0;
	for( int i = 1; i < 2048 && n < max; i++ )
	{
		cl_entity_t *e = gEngfuncs.GetEntityByIndex( i );
		if( !e || !e->model || e->model->type != mod_brush )
			continue;
		if( e->curstate.messagenum != msg )
			continue;	// not in the current frame
		const int c = e->curstate.skin;
		if( c != CONTENTS_WATER && c != CONTENTS_SLIME && c != CONTENTS_LAVA )
			continue;
		boxes[n].mins = e->origin + e->model->mins;
		boxes[n].maxs = e->origin + e->model->maxs;
		n++;
	}
	return n;
}

static bool UFX_LiquidAt( const Vector &p, const ufxWaterBox_t *boxes, int numBoxes, int *pContents = NULL )
{
	const int c = gEngfuncs.PM_PointContents( (float *)&p, NULL );
	if( pContents ) *pContents = c;
	if( IsLiquid( c ))
		return true;
	for( int i = 0; i < numBoxes; i++ )
	{
		if( p.x >= boxes[i].mins.x && p.x <= boxes[i].maxs.x && p.y >= boxes[i].mins.y && p.y <= boxes[i].maxs.y
			&& p.z >= boxes[i].mins.z && p.z <= boxes[i].maxs.z )
			return true;
	}
	return false;
}

void UFX_WaterSplashAlongTrace( const Vector &vecStart, const Vector &vecEnd )
{
	if( cl_watersplash && cl_watersplash->value <= 0 )
		return;

	ufxWaterBox_t boxes[64];
	const int numBoxes = UFX_CollectWaterBoxes( boxes, 64 );

	if( cl_watersplash && cl_watersplash->value > 1 )
		gEngfuncs.Con_Printf( "splash trace %.0f %.0f %.0f -> %.0f %.0f %.0f (%d water ents)\n", vecStart.x, vecStart.y, vecStart.z, vecEnd.x, vecEnd.y, vecEnd.z, numBoxes );

	if( UFX_LiquidAt( vecStart, boxes, numBoxes ))
		return; // fired from under water

	// walk along the shot until it enters liquid (bullets travel through
	// water and stop on the bottom, so the end point may well be solid)
	Vector dir = vecEnd - vecStart;
	const float len = dir.Length();
	if( len < 1.0f )
		return;
	dir = dir * ( 1.0f / len );
	Vector a = vecStart, b;
	bool found = false;
	for( float d = 4.0f; d <= len + 4.0f; d += 4.0f )
	{
		b = vecStart + dir * Q_min( d, len );
		int c;
		if( UFX_LiquidAt( b, boxes, numBoxes, &c )) { found = true; break; }
		if( c == CONTENTS_SOLID ) return; // hit a wall first
		a = b;
	}
	if( !found )
		return;

	// binary search for the surface
	for( int i = 0; i < 12; i++ )
	{
		Vector mid = ( a + b ) * 0.5f;
		if( UFX_LiquidAt( mid, boxes, numBoxes ))
			b = mid;
		else
			a = mid;
	}

	if( cl_watersplash && cl_watersplash->value > 1 )
		gEngfuncs.Con_Printf( "splash at %.0f %.0f %.0f\n", b.x, b.y, b.z );
	UFX_WaterSplash( b, 1.0f );
}

// dev: HUD / view model state (merge debugging)
#include "../primext_bridge/pxt_bridge.h"
static void UFX_HudDbgCmd()
{
	cl_entity_t *vm = gEngfuncs.GetViewModel();
	gEngfuncs.Con_Printf( "hud: draw %.0f hide %x weaponbits %llx viewmodel %s renderer %d\n",
		gHUD.m_pCvarDraw ? gHUD.m_pCvarDraw->value : -1.0f, gHUD.m_iHideHUDDisplay, (unsigned long long)gHUD.m_iWeaponBits,
		vm && vm->model ? vm->model->name : "(none)", PXT_RendererActive() );
}
void UFX_RegisterDebug()
{
	gEngfuncs.pfnAddCommand( "ult_huddbg", UFX_HudDbgCmd );
}
