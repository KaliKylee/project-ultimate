#include "hud.h"
#include "cl_util.h"
#include "const.h"
#include "cl_entity.h"
#include "r_efx.h"
#include "com_model.h"
#include "ref_params.h"
#include "../primext_bridge/pxt_bridge.h"

extern "C" {

int PXT_Initialize( void )
{
	return 1;
}

void PXT_InitCvars( void )
{
}

void PXT_HudInit( void )
{
}

void PXT_VidInit( void )
{
}

void PXT_Shutdown( void )
{
}

void PXT_Frame( void )
{
}

int PXT_KeyEvent( int down, int keynum, const char *pszBinding )
{
	return 1;
}

int PXT_AddEntity( int type, struct cl_entity_s *ent )
{
	return 1;
}

void PXT_SetViewParams( struct ref_params_s *pparams )
{
}

int PXT_RendererActive( void )
{
	return 0;
}

void PXT_SetLocalState( int messagenum, int viewmodel )
{
}

void PXT_DecalShoot( const char *wadName, const float *pos, const float *normal, int entindex )
{
	if( !wadName || !*wadName || !pos )
		return;

	char name[64];
	if( !strcmp( wadName, "shot" ))
		snprintf( name, sizeof( name ), "{shot%d", gEngfuncs.pfnRandomLong( 1, 5 ));
	else
		snprintf( name, sizeof( name ), "%s", wadName );

	int id = gEngfuncs.pEfxAPI->Draw_DecalIndexFromName( name );
	if( id <= 0 )
		return;

	float origin[3] = { pos[0], pos[1], pos[2] };
	gEngfuncs.pEfxAPI->R_DecalShoot( gEngfuncs.pEfxAPI->Draw_DecalIndex( id ), entindex, 0, origin, 0 );
}

void PXT_StudioDecal( const float *pos, const float *normal, const char *name, struct cl_entity_s *ent )
{
}

void PXT_ParticleEffect( const char *name, const float *origin, const float *normal )
{
}

void Ult_PxtViewFlash( int att, int type )
{
}

int PXT_LoadPic( const char *path )
{
	return 0;
}

void PXT_DrawPic( int tex, int x, int y, int w, int h, float r, float g, float b, float a )
{
}

}

bool Ult_SkyHasClouds()
{
	return true;
}
