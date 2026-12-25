// Project: Ultimate <-> PrimeXT renderer bridge (included by our client code).
// Only plain C types cross between the two halves of the client.
#pragma once
struct cl_entity_s;
struct ref_params_s;

extern "C" {
int  PXT_Initialize( void );
void PXT_InitCvars( void );			// V_Init: PrimeXT renderer cvars			// Initialize(): PrimeXT file system
void PXT_HudInit( void );			// HUD_Init
void PXT_VidInit( void );			// HUD_VidInit
void PXT_Shutdown( void );			// HUD_Shutdown
void PXT_Frame( void );				// HUD_Frame
int  PXT_KeyEvent( int down, int keynum, const char *pszBinding );	// 1 = eaten by the PrimeXT UI
int  PXT_AddEntity( int type, struct cl_entity_s *ent );		// 1 = let the engine add it
void PXT_SetViewParams( struct ref_params_s *pparams );		// start of V_CalcRefdef
int  PXT_RendererActive( void );
void PXT_SetLocalState( int messagenum, int viewmodel );	// HUD_TxferLocalOverrides

// world decal by decals.wad name ("{shot3", "{blood1", "{yblood2"...)
void PXT_DecalShoot( const char *wadName, const float *pos, const float *normal, int entindex );
// decal on a studio model (gore)
void PXT_StudioDecal( const float *pos, const float *normal, const char *name, struct cl_entity_s *ent );
// particle effect from gfx/particles/effects.txt
void PXT_ParticleEffect( const char *name, const float *origin, const float *normal );
// a picture (gfx/..., tga/png/bmp) as a texture for the HUD (0: none), and drawing it on the HUD
int  PXT_LoadPic( const char *path );
void PXT_DrawPic( int tex, int x, int y, int w, int h, float r, float g, float b, float a );
}

// our V_CalcRefdef, for PrimeXT's mirrors/monitors (defined in view.cpp)
extern "C" void Ult_CalcRefdef( struct ref_params_s *pparams );
