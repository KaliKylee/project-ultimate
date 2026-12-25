// PrimeXT side of the Project: Ultimate bridge: compiled with PrimeXT headers.
#include "hud.h"
#include "utils.h"
#include "r_view.h"
#include "gl_local.h"
#include "gl_cvars.h"
#include "gl_cvars.h"
#include "entity_types.h"
#include "gl_decals.h"
#include "gl_rpart.h"
#include "gl_studio.h"
#include "meshdesc_factory.h"
#include "filesystem_utils.h"
#include "imgui_manager.h"
#include "visualizer/debug_visualizer.h"
#include "pxt_bridge.h"

// globals PrimeXT's own client glue (cdll_int.cpp, entity.cpp) used to define
render_api_t	gRenderfuncs;
int		r_currentMessageNum = 0;
int		developer_level = 0;
float		g_pxtBlurAmount = 0.0f;
int		g_pxtViewModelIndex = 0;

void CL_NewMap( void )
{
	CMeshDescFactory::Instance().ClearCache();
}

void V_CalcFirstPersonRefdef( struct ref_params_s *pparams )
{
	Ult_CalcRefdef( pparams );
}

extern "C" int PXT_Initialize( void )
{
	developer_level = (int)CVAR_GET_FLOAT( "developer" );
	if( !fs::Initialize( ))
	{
		ALERT( at_error, "PrimeXT: failed to initialize the file system interface\n" );
		return 0;
	}
	return 1;
}

static void PXT_PerfCmd( void );
extern "C" void PXT_InitCvars( void )
{
	R_InitializeConVars();
	CVAR_REGISTER( "ult_subview_debug", "0", 0 );
	CVAR_REGISTER( "ult_render_cfgver", "0", FCVAR_ARCHIVE );
	ADD_COMMAND( "ult_perf", PXT_PerfCmd );
}

// Project: Ultimate: renderer defaults changed between builds; move configs
// saved by older builds over to the new defaults once
static void PXT_MigrateConfig( void )
{
	float ver = CVAR_GET_FLOAT( "ult_render_cfgver" );
	if( ver >= 5.0f )
		return;
	// v5: see everything through water, no fog / blur under water
	gEngfuncs.Cvar_SetValue( "gl_water_vis", 2.0f );
	gEngfuncs.Cvar_SetValue( "gl_water_fog", 0.0f );
	gEngfuncs.Cvar_SetValue( "gl_waterblur", 0.0f );
	if( ver >= 4.0f )
	{
		gEngfuncs.Cvar_SetValue( "ult_render_cfgver", 5.0f );
		return;
	}
	gEngfuncs.Cvar_SetValue( "gl_clear", 1.0f );	// no hall-of-mirrors trails where nothing is drawn
	if( ver >= 3.0f )
	{
		gEngfuncs.Cvar_SetValue( "ult_render_cfgver", 5.0f );
		return;
	}
	if( ver < 2.0f )
		gEngfuncs.Cvar_SetValue( "r_tonemap", 0.0f );		// auto-exposure made GoldSrc maps dark
	gEngfuncs.Cvar_SetValue( "gl_water_reflections", 1.0f );	// realistic water everywhere
	gEngfuncs.Cvar_Set( "gl_water_fogcolor", "46 78 70" );		// clearer under water
	gEngfuncs.Cvar_SetValue( "gl_water_fogdensity", 0.0035f );
	gEngfuncs.Cvar_SetValue( "ult_render_cfgver", 5.0f );
}

extern "C" void PXT_HudInit( void )
{
	if( g_fRenderInitialized )
		GL_Init();
}

extern "C" void PXT_VidInit( void )
{
	PXT_MigrateConfig();
	R_VidInit();
	g_ImGuiManager.VidInitialize();
}

extern "C" void PXT_Shutdown( void )
{
	if( g_fRenderInitialized )
		GL_Shutdown();
}

// dev: ult_perf N - average fps over the next N seconds (performance checks)
static double s_perfStart, s_perfEnd;
static int s_perfFrames;
static void PXT_PerfCmd( void )
{
	s_perfStart = Sys_DoubleTime();
	s_perfEnd = s_perfStart + ( gEngfuncs.Cmd_Argc() > 1 ? atof( gEngfuncs.Cmd_Argv( 1 )) : 5.0 );
	s_perfFrames = 0;
}

extern "C" void PXT_Frame( void )
{
	CDebugVisualizer::GetInstance().RunFrame();
	if( s_perfEnd > 0.0 )
	{
		s_perfFrames++;
		const double now = Sys_DoubleTime();
		if( now >= s_perfEnd )
		{
			ALERT( at_console, "ult_perf: %d frames in %.2f s = %.2f fps\n", s_perfFrames, now - s_perfStart, s_perfFrames / ( now - s_perfStart ));
			s_perfEnd = 0.0;
		}
	}
}

extern "C" int PXT_KeyEvent( int down, int keynum, const char *pszBinding )
{
	return g_ImGuiManager.KeyInput( down != 0, keynum, pszBinding ) ? 1 : 0;
}

extern "C" void PXT_SetLocalState( int messagenum, int viewmodel )
{
	r_currentMessageNum = messagenum;
	g_pxtViewModelIndex = viewmodel;
}

extern "C" int PXT_RendererActive( void )
{
	return g_fRenderInitialized && cv_renderer && cv_renderer->value != 0;
}

extern "C" int PXT_AddEntity( int type, cl_entity_t *ent )
{
	if( ent->curstate.rendermode == kRenderTransAlpha && ent->model && ent->model->type == mod_brush )
		ent->curstate.renderamt = 255;	// fix invisible grates
	if( !PXT_RendererActive( ))
		return 1;
	if( type == ET_BEAM )
		return 1;	// the engine draws beams
	// Monsters (MOVETYPE_STEP) are moved by the server only every think
	// (0.1 s) and the engine doesn't interpolate them - GoldSrc's studio
	// renderer does it (HL SDK StudioSetUpTransform). PrimeXT relied on the
	// server enabling ENGINE_COMPUTE_STUDIO_LERP, which our server doesn't,
	// so NPCs moved in jerky steps. Do the SDK's interpolation here.
	if( ent->curstate.movetype == MOVETYPE_STEP && ent->model && ent->model->type == mod_studio && !ent->player )
	{
		const float clTime = gEngfuncs.GetClientTime();
		float f = 0.0f;
		if( clTime < ent->curstate.animtime + 1.0f && ent->curstate.animtime != ent->latched.prevanimtime )
			f = ( clTime - ent->curstate.animtime ) / ( ent->curstate.animtime - ent->latched.prevanimtime );
		f -= 1.0f;
		if( f > 0.0f ) f = 0.0f;	// never extrapolate past the newest position
		if( f < -1.0f ) f = -1.0f;
		for( int i = 0; i < 3; i++ )
			ent->origin[i] += ( ent->curstate.origin[i] - ent->latched.prevorigin[i] ) * f;
		for( int i = 0; i < 3; i++ )
		{
			float d = ent->curstate.angles[i] - ent->latched.prevangles[i];
			if( d > 180.0f ) d -= 360.0f;
			else if( d < -180.0f ) d += 360.0f;
			ent->angles[i] += d * f;
		}
	}

	// GoldSrc only uses gait (legs) sequences for players; the field can hold
	// junk for monsters, which made PrimeXT freeze their legs in one pose
	if( !ent->player && type != ET_PLAYER )
		ent->curstate.gaitsequence = 0;
	qboolean added = R_AddEntity( ent, type );
	if( CVAR_GET_FLOAT( "ult_subview_debug" ) > 3 )
		ALERT( at_console, "addent %d type %d model %s org %.0f %.0f %.0f rm %d amt %d fx %d eff %x -> %d\n", ent->index, type, ent->model ? ent->model->name : "-",
			ent->origin[0], ent->origin[1], ent->origin[2], ent->curstate.rendermode, ent->curstate.renderamt, ent->curstate.renderfx, ent->curstate.effects, added );
	return 0;
}

extern "C" void PXT_SetViewParams( struct ref_params_s *pparams )
{
	memcpy( &tr.viewparams, pparams, sizeof( ref_params_t ));
}

// "{shot3" -> group "shot3"; groups for every decals.wad decal are in gfx/decals/decalinfo.txt
extern "C" void PXT_DecalShoot( const char *wadName, const float *pos, const float *normal, int entindex )
{
	if( !wadName || !*wadName || !PXT_RendererActive( ))
		return;
	char group[64];
	Q_strncpy( group, wadName[0] == '{' ? wadName + 1 : wadName, sizeof( group ));
	Q_strnlwr( group, group, sizeof( group ));
	cl_entity_t *ent = GET_ENTITY( entindex );
	int modelIndex = ent ? ent->curstate.modelindex : 0;
	CreateDecal( Vector( pos ), Vector( normal ), RANDOM_FLOAT( 0.0f, 360.0f ), group, 0, entindex, modelIndex, false );
}

extern "C" void PXT_StudioDecal( const float *pos, const float *normal, const char *name, cl_entity_t *ent )
{
	if( !ent || !name || !PXT_RendererActive( ))
		return;
	char group[64];
	Q_strncpy( group, name[0] == '{' ? name + 1 : name, sizeof( group ));
	Q_strnlwr( group, group, sizeof( group ));
	g_StudioRenderer.StudioDecalShoot( Vector( normal ), Vector( pos ), group, ent, 0, NULL );
}

extern "C" void PXT_ParticleEffect( const char *name, const float *origin, const float *normal )
{
	if( !name || !PXT_RendererActive( ))
		return;
	g_pParticles.CreateEffect( name, Vector( origin ), Vector( normal ));
}

// screen size for the renderer (see primext/client/utils.h)
static SCREENINFO s_pxtScreen;
static void PXT_UpdateScreen( void )
{
	s_pxtScreen.iSize = sizeof( s_pxtScreen );
	gEngfuncs.pfnGetScreenInfo( &s_pxtScreen );
}
extern "C" int PXT_ScreenWidth( void ) { PXT_UpdateScreen(); return s_pxtScreen.iWidth > 0 ? s_pxtScreen.iWidth : 640; }
extern "C" int PXT_ScreenHeight( void ) { PXT_UpdateScreen(); return s_pxtScreen.iHeight > 0 ? s_pxtScreen.iHeight : 480; }

// Project: Ultimate achievements pop-up (cl_dll/hud_achievement.cpp): its icon
extern "C" int PXT_LoadPic( const char *path )
{
	if( !gRenderfuncs.GL_LoadTexture || !path || !path[0] )
		return 0;
	return gRenderfuncs.GL_LoadTexture( path, NULL, 0, TF_IMAGE );
}

extern "C" void PXT_DrawPic( int tex, int x, int y, int w, int h, float r, float g, float b, float a )
{
	if( !tex || !gRenderfuncs.GL_Bind )
		return;
	gRenderfuncs.GL_Bind( 0, tex );
	pglEnable( GL_TEXTURE_2D );
	pglEnable( GL_BLEND );
	pglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	pglColor4f( r, g, b, a );
	pglBegin( GL_QUADS );
		pglTexCoord2f( 0, 0 ); pglVertex2f( x, y );
		pglTexCoord2f( 1, 0 ); pglVertex2f( x + w, y );
		pglTexCoord2f( 1, 1 ); pglVertex2f( x + w, y + h );
		pglTexCoord2f( 0, 1 ); pglVertex2f( x, y + h );
	pglEnd();
	pglColor4f( 1, 1, 1, 1 );
}
