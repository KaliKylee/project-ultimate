//========= Copyright (c) 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

// Triangle rendering, if any

#include "windows_lean.h"
#include "gl_dynamic.h"

#include "hud.h"
#include "rebirth/rb_client.h"
#include "cl_util.h"

// Triangle rendering apis are in gEngfuncs.pTriAPI

#include "entity_state.h"
#include "cl_entity.h"
#include "triangleapi.h"

int g_iWaterLevel;

extern "C"
{
	void DLLEXPORT HUD_DrawNormalTriangles();
	void DLLEXPORT HUD_DrawTransparentTriangles();
}

void CacheFullbrightModels();
bool m_bCacheFullbrightModels = true;

void UpdateBlowTorchEffect();

#include "com_model.h"
#include "particleman.h"
#include "environment.h"

//RENDERERS START (Trinity)
#include "rendererdefs.h"
extern void R_DrawNormalTriangles();
extern void R_DrawTransparentTriangles();
//RENDERERS END

//#define TEST_IT	1
#if TEST_IT

/*
=================
Draw_Triangles

Example routine.  Draws a sprite offset from the player origin.
=================
*/
void Draw_Triangles()
{
	cl_entity_t *player;
	vec3_t org;

	// Load it up with some bogus data
	player = gEngfuncs.GetLocalPlayer();
	if( !player )
		return;

	org = player->origin;

	org.x += 50;
	org.y += 50;

	if( gHUD.m_hsprCursor == 0 )
	{
		gHUD.m_hsprCursor = SPR_Load( "sprites/cursor.spr" );
	}

	if( !gEngfuncs.pTriAPI->SpriteTexture( (struct model_s *)gEngfuncs.GetSpritePointer( gHUD.m_hsprCursor ), 0 ) )
	{
		return;
	}

	// Create a triangle, sigh
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->Begin( TRI_QUADS );
	// Overload p->color with index into tracer palette, p->packedColor with brightness
	gEngfuncs.pTriAPI->Color4f( 1.0, 1.0, 1.0, 1.0 );
	// UNDONE: This gouraud shading causes tracers to disappear on some cards (permedia2)
	gEngfuncs.pTriAPI->Brightness( 1 );
	gEngfuncs.pTriAPI->TexCoord2f( 0, 0 );
	gEngfuncs.pTriAPI->Vertex3f( org.x, org.y, org.z );

	gEngfuncs.pTriAPI->Brightness( 1 );
	gEngfuncs.pTriAPI->TexCoord2f( 0, 1 );
	gEngfuncs.pTriAPI->Vertex3f( org.x, org.y + 50, org.z );

	gEngfuncs.pTriAPI->Brightness( 1 );
	gEngfuncs.pTriAPI->TexCoord2f( 1, 1 );
	gEngfuncs.pTriAPI->Vertex3f( org.x + 50, org.y + 50, org.z );

	gEngfuncs.pTriAPI->Brightness( 1 );
	gEngfuncs.pTriAPI->TexCoord2f( 1, 0 );
	gEngfuncs.pTriAPI->Vertex3f( org.x + 50, org.y, org.z );

	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}
#endif

static void RenderFogImpl(short r, short g, short b, float startDist, float endDist, bool skyboxFog, float density, short type)
{
	// Some default values for different fog modes, in case they're not provided
	if (endDist == 0 && density > 0)
	{
		endDist = 1500;
	}
	else if (endDist > 0 && density == 0)
	{
		density = 0.001f;
	}

	if (gEngfuncs.pTriAPI->FogParams != NULL)
	{
		gEngfuncs.pTriAPI->FogParams(density, skyboxFog);
	}

	float fogColor[] = {(float)r, (float)g, (float)b};
	gEngfuncs.pTriAPI->Fog ( fogColor, startDist, endDist, 1 );

#if OPENGL_AVAILABLE
	int glFogType = 0;

	switch (type) {
	case 1:
		glFogType = GL_EXP;
		break;
	case 2:
		glFogType = GL_EXP2;
		break;
	case 3:
		glFogType = GL_LINEAR;
		break;
	default:
		break;
	}

	if (glFogType != 0 && GL_glFogi != NULL && gHUD.m_iHardwareMode == 1)
	{
		GL_glFogi(GL_FOG_MODE, glFogType);
	}
#endif
}

void RenderFogFeatureful ()
{
	const FogProperties& fog = gHUD.fog;
	bool bFog = g_iWaterLevel < WL_Eyes && (fog.endDist > 0 || fog.density > 0);
	if (bFog)
	{
		RenderFogImpl(fog.r,fog.g,fog.b, fog.startDist, fog.endDist, fog.affectSkybox, fog.density, fog.type);
	}
	else
	{
		float fogColor[] = {127.0f, 127.0f, 127.0f};
		gEngfuncs.pTriAPI->Fog ( fogColor, 0.0f, 0.0f, 0 );
	}
}

/*
=================
HUD_DrawNormalTriangles

Non-transparent triangles-- add them here
=================
*/
void DLLEXPORT HUD_DrawNormalTriangles()
{

	gHUD.m_Spectator.DrawOverview();
	RB_DrawNormal(); // REBIRTH ropes
#if TEST_IT
//	Draw_Triangles();
#endif
}

/*
=================
HUD_DrawTransparentTriangles

Render any triangles with transparent rendermode needs here
=================
*/
void DLLEXPORT HUD_DrawTransparentTriangles()
{

#if TEST_IT
//	Draw_Triangles();
#endif


	if ( g_pParticleMan )
	{
		g_pParticleMan->Update();
		g_Environment.Update();
	}

	UpdateBlowTorchEffect();
	RB_DrawTransparent(); // REBIRTH particles, grass, shine, rain/snow/dust
}

// Project: Ultimate: the map's env_fog for the PrimeXT renderer (gl_rmisc.cpp).
// rgb 0..1, w = the renderer's exp2 density
bool Ult_GetMapFog( float *rgb, float *w, bool *sky )
{
	const FogProperties& fog = gHUD.fog;
	if( !( fog.endDist > 0 || fog.density > 0 ))
		return false;
	rgb[0] = fog.r / 255.0f;
	rgb[1] = fog.g / 255.0f;
	rgb[2] = fog.b / 255.0f;
	const float end = ( fog.fadeDuration > 0 && fog.finalEndDist > 0 ) ? fog.finalEndDist : fog.endDist;
	if( fog.density > 0 )
		*w = fog.density * 1.4427f;			// exp(-d*x) == exp2(-1.4427*d*x)
	else
		*w = 4.32f / ( end > 1.0f ? end : 1.0f );	// 95% fogged at the end distance
	*sky = fog.affectSkybox;
	return true;
}
