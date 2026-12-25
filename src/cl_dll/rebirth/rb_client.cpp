/*
rb_client.cpp - ArrangeMode: REBIRTH's client side, merged into Project: Ultimate's client.

From REBIRTH's cl_dll (LGPL 2.1, AR Software / SysOp, see third_party/rebirth): its HUD
elements (nvg.cpp, cine.cpp, ricardo.cpp, hudradar.cpp, SlowMotionBar.cpp, money.cpp,
tbutton.cpp, ammo_secondary.cpp), the message handlers from its hud.cpp / hud_msg.cpp /
vgui_TeamFortressViewport.cpp, the Spirit shiny surfaces and the rain/snow/dust drawing from
its tri.cpp, and the glue that drives the Battle Grounds particles (rb_bg_*), the weather
(rb_rain.cpp) and the ropes (rb_rope.cpp).

Differences from REBIRTH:
* Cinematic / menu bars: REBIRTH showed full-screen VGUI images (<width>_cine.tga,
  <width>_menu.tga); here they are drawn as black letterbox bars.
* Bump lights (light_bump): REBIRTH's own bump mapping renderer is not used (PrimeXT is the
  renderer); each enabled light_bump is a dynamic light every frame instead.
* env_sky: REBIRTH drew its own 3D sky; the server marks env_sky as PrimeXT's sky camera.
* MP3 (ambient_fmodstream / trigger_mp3audio): played with the engine's music player instead
  of FMOD.
* REBIRTH's light bar (luzbar.cpp) replaced the flashlight HUD; this mod keeps its own.

Nothing here does anything until the server sends a REBIRTH message (REBIRTH entities in a
map) - the HL campaign is unchanged.
*/
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "const.h"
#include "cl_entity.h"
#include "triangleapi.h"
#include "r_efx.h"
#include "dlight.h"
#include "event_api.h"
#include "com_model.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "rb_bg_particle_header.h"
#include "rb_rain.h"
#include "rb_rope.h"
#include "rb_gl.h"
#include "rb_client.h"

extern Vector v_origin;
extern Vector v_angles;

namespace rb {

vec3_t flPlayerOrigin;		// REBIRTH's pm_shared.c kept the player origin here for the particles
cvar_t *g_rbRainInfo;		// cl_raininfo
cvar_t *g_rbProcessWeather;	// cl_weather
static cvar_t *cl_nvghires;
static cvar_t *cl_playhudsounds;
static cvar_t *cl_hud_x;
static cvar_t *cl_hud_y;
static cvar_t *r_particles;

static bool HasSuit() { return gHUD.HasSuit(); }

//======================================================================
// NVGActivate: the HEV "broken suit" noise overlay (REBIRTH nvg.cpp)
//======================================================================
class CHudNVG : public CHudBase
{
public:
	int Init();
	int VidInit();
	int Draw( float flTime );
	void Reset() { m_iOn = 0; }
	int MsgFunc_NVGActivate( const char *pszName, int iSize, void *pbuf );
private:
	HSPRITE m_hFlicker = 0, m_hFlicker2 = 0;
	int m_iOn = 0;
};

//======================================================================
// CineBars / RicardoBars: cinematic and menu bars (REBIRTH cine.cpp, ricardo.cpp)
//======================================================================
class CHudBars : public CHudBase
{
public:
	int Init();
	int VidInit() { return 1; }
	int Draw( float flTime );
	void Reset() { m_iCine = m_iMenu = 0; m_iFlags &= ~HUD_ACTIVE; }
	int MsgFunc_CineBars( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_RicardoBars( const char *pszName, int iSize, void *pbuf );
private:
	void Update() { if( m_iCine || m_iMenu ) m_iFlags |= HUD_ACTIVE; else m_iFlags &= ~HUD_ACTIVE; }
	int m_iCine = 0, m_iMenu = 0;
	float m_flCine = 0;	// 0..1 slide-in
};

//======================================================================
// HudRadar: the radar (REBIRTH hudradar.cpp)
//======================================================================
class CHudRadar : public CHudBase
{
public:
	int Init();
	int VidInit() { m_hRadarSpr = 0; return 1; }
	int Draw( float flTime );
	void Reset() {}
	int MsgFunc_HudRadar( const char *pszName, int iSize, void *pbuf );
private:
	int Red = 255, Green = 160, Blue = 0;
	byte m_iPosx[256], m_iPosy[256];
	int m_iNumTargets = 0;
	HSPRITE m_hRadarSpr = 0;
	int cl_bRadarIsOn = 0;
};

//======================================================================
// FlashBar: the slow-motion bar (REBIRTH SlowMotionBar.cpp; REBIRTH itself never drew it -
// its Draw returned at once - so only the values are kept)
//======================================================================
class CHudFlashBar : public CHudBase
{
public:
	int Init();
	int VidInit() { return 1; }
	int Draw( float flTime ) { return 1; }
	void Reset() { m_fOn = 0; }
	int MsgFunc_FlashBar( const char *pszName, int iSize, void *pbuf );
	int m_fOn = 0;
	float m_flBat = 0;
};

//======================================================================
// Money: the XP points (REBIRTH money.cpp)
//======================================================================
class CHudMoney : public CHudBase
{
public:
	int Init();
	int VidInit() { m_hSprite1 = 0; return 1; }
	int Draw( float flTime );
	void Reset() {}
	int MsgFunc_Money( const char *pszName, int iSize, void *pbuf );
private:
	int Money = 0;
	HSPRITE m_hSprite1 = 0;
};

//======================================================================
// Tbutton: func_tbutton's progress bar ("Over Ground" by Tigerknee, REBIRTH tbutton.cpp)
//======================================================================
class CHudTbutton : public CHudBase
{
public:
	int Init();
	int VidInit() { return 1; }
	int Draw( float flTime );
	void Reset() { f_starttime = f_endtime = 0; m_iFlags &= ~HUD_ACTIVE; }
	int MsgFunc_Tbutton( const char *pszName, int iSize, void *pbuf );
private:
	void DrawProgressBar( int width, int height, int x, int y, int bwidth, int bheight, float var );
	float f_starttime = 0, f_endtime = 0;
};

//======================================================================
// SecAmmoVal / SecAmmoIcon: secondary ammo counters (REBIRTH ammo_secondary.cpp)
//======================================================================
#define RB_MAX_SEC_AMMO_VALUES 4
class CHudAmmoSecondary : public CHudBase
{
public:
	int Init();
	int VidInit() { return 1; }
	int Draw( float flTime );
	void Reset() { m_fFade = 0; }
	int MsgFunc_SecAmmoVal( const char *pszName, int iSize, void *pbuf );
	int MsgFunc_SecAmmoIcon( const char *pszName, int iSize, void *pbuf );
private:
	int m_HUD_ammoicon = 0;
	int m_iAmmoAmounts[RB_MAX_SEC_AMMO_VALUES];
	float m_fFade = 0;
};

static CHudNVG g_NVG;
static CHudBars g_Bars;
static CHudRadar g_Radar;
static CHudFlashBar g_FlashBar;
static CHudMoney g_Money;
static CHudTbutton g_Tbutton;
static CHudAmmoSecondary g_AmmoSecondary;

#define RB_MESSAGE( obj, x ) static int __MsgFunc_##x( const char *pszName, int iSize, void *pbuf ) { return obj.MsgFunc_##x( pszName, iSize, pbuf ); }
RB_MESSAGE( g_NVG, NVGActivate )
RB_MESSAGE( g_Bars, CineBars )
RB_MESSAGE( g_Bars, RicardoBars )
RB_MESSAGE( g_Radar, HudRadar )
RB_MESSAGE( g_FlashBar, FlashBar )
RB_MESSAGE( g_Money, Money )
RB_MESSAGE( g_Tbutton, Tbutton )
RB_MESSAGE( g_AmmoSecondary, SecAmmoVal )
RB_MESSAGE( g_AmmoSecondary, SecAmmoIcon )

// --- NVG ---
int CHudNVG::Init()
{
	HOOK_MESSAGE( NVGActivate );
	m_iOn = 0;
	m_iFlags = 0;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudNVG::VidInit()
{
	m_hFlicker = LoadSprite( "sprites/nvg.spr" );
	m_hFlicker2 = LoadSprite( "sprites/nvg_noise.spr" );
	return 1;
}

static void RB_TileSprite( HSPRITE spr, int r, int g, int b, float fps, float flTime )
{
	if( !spr )
		return;
	const int frames = SPR_Frames( spr );
	const int w = SPR_Width( spr, 0 ), h = SPR_Height( spr, 0 );
	if( frames <= 0 || w <= 0 || h <= 0 )
		return;
	SPR_Set( spr, r, g, b );
	const int frame = (int)( flTime * fps ) % frames;
	for( int y = -( rand() % h ); y < ScreenHeight; y += h )
		for( int x = -( rand() % w ); x < ScreenWidth; x += w )
			SPR_DrawAdditive( frame, x, y, NULL );
}

int CHudNVG::Draw( float flTime )
{
	if( !HasSuit() || !m_iOn )
		return 1;
	RB_TileSprite( m_hFlicker, 50, 50, 50, 15, flTime );
	if( cl_nvghires && cl_nvghires->value != 0 )
		RB_TileSprite( m_hFlicker2, 100, 100, 100, 5, flTime );
	return 1;
}

int CHudNVG::MsgFunc_NVGActivate( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iOn = READ_BYTE();
	if( m_iOn == 1 )
		m_iFlags |= HUD_ACTIVE;
	else
		m_iFlags &= ~HUD_ACTIVE;
	return 1;
}

// --- cinematic / menu bars ---
int CHudBars::Init()
{
	HOOK_MESSAGE( CineBars );
	HOOK_MESSAGE( RicardoBars );
	m_iFlags = 0;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudBars::MsgFunc_CineBars( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iCine = READ_BYTE() == 1;
	Update();
	return 1;
}

int CHudBars::MsgFunc_RicardoBars( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_iMenu = READ_BYTE() == 1;
	Update();
	return 1;
}

int CHudBars::Draw( float flTime )
{
	const float target = ( m_iCine || m_iMenu ) ? 1.0f : 0.0f;
	const float step = (float)gHUD.m_flTimeDelta * 3.0f;
	m_flCine = m_flCine < target ? Q_min( target, m_flCine + step ) : Q_max( target, m_flCine - step );
	const int bar = (int)( ScreenHeight * ( m_iMenu ? 0.16f : 0.12f ) * m_flCine );
	if( bar > 0 )
	{
		FillRGBA( 0, 0, ScreenWidth, bar, 0, 0, 0, 255 );
		FillRGBA( 0, ScreenHeight - bar, ScreenWidth, bar, 0, 0, 0, 255 );
	}
	return 1;
}

// --- radar ---
int CHudRadar::Init()
{
	gHUD.AddHudElem( this );
	HOOK_MESSAGE( HudRadar );
	UnpackRGB( Red, Green, Blue, RGB_YELLOWISH );
	m_iNumTargets = 0;
	cl_bRadarIsOn = 0;
	m_iFlags = 0;
	return 1;
}

int CHudRadar::MsgFunc_HudRadar( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	cl_bRadarIsOn = READ_BYTE();
	m_iNumTargets = READ_BYTE();
	for( int i = 0; i < m_iNumTargets; i++ )
	{
		m_iPosx[i] = READ_BYTE();
		m_iPosy[i] = READ_BYTE();
	}
	if( cl_bRadarIsOn == 1 )
		m_iFlags |= HUD_ACTIVE;
	else
		m_iFlags &= ~HUD_ACTIVE;
	return 1;
}

int CHudRadar::Draw( float flTime )
{
	if( !HasSuit() || cl_bRadarIsOn != 1 )
		return 1;
	if( !m_hRadarSpr )
		m_hRadarSpr = LoadSprite( "sprites/radar1.spr" );
	for( int i = 0; i < m_iNumTargets; i++ )
	{
		if( cl_playhudsounds && cl_playhudsounds->value == 1 )
			PlaySound( "player/radar_warning.wav", 0.9f );
		gHUD.DrawHudString( m_iPosx[i] / 2, 128 - ( m_iPosy[i] / 2 ), 128, "o HEV", Red, Green, Blue );
	}
	if( m_hRadarSpr )
	{
		SPR_Set( m_hRadarSpr, Red, Green, Blue );
		SPR_DrawAdditive( 0, 0, 0, NULL );
	}
	return 1;
}

// --- slow-motion bar ---
int CHudFlashBar::Init()
{
	HOOK_MESSAGE( FlashBar );
	gHUD.AddHudElem( this );
	return 1;
}

int CHudFlashBar::MsgFunc_FlashBar( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	m_fOn = READ_BYTE();
	m_flBat = READ_BYTE() / 100.0f;
	return 1;
}

// --- XP points ---
int CHudMoney::Init()
{
	HOOK_MESSAGE( Money );
	gHUD.AddHudElem( this );
	return 1;
}

int CHudMoney::MsgFunc_Money( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	Money = READ_SHORT();
	m_iFlags |= HUD_ACTIVE;
	return 1;
}

int CHudMoney::Draw( float flTime )
{
	if( !HasSuit() )
		return 1;
	const float fx = cl_hud_x && cl_hud_x->value != 0 ? cl_hud_x->value : 0;
	const float fy = cl_hud_y && cl_hud_y->value != 0 ? cl_hud_y->value : 2;
	const int x = fx != 0 ? (int)( ScreenWidth / fx ) : XRES( 10 );
	const int y = (int)( ScreenHeight / fy );
	if( !m_hSprite1 )
		m_hSprite1 = LoadSprite( "sprites/hud_xp.spr" );
	if( m_hSprite1 )
	{
		SPR_Set( m_hSprite1, 255, 255, 255 );
		SPR_DrawAdditive( 0, x, y, NULL );
	}
	Money = Q_max( 0, Q_min( 99999, Money ));
	char string[16];
	snprintf( string, sizeof( string ), "%d", Money );
	gHUD.DrawHudString( x, y, ScreenWidth, string, 255, 255, 255 );
	return 1;
}

// --- func_tbutton progress bar ---
int CHudTbutton::Init()
{
	HOOK_MESSAGE( Tbutton );
	gHUD.AddHudElem( this );
	return 1;
}

void CHudTbutton::DrawProgressBar( int width, int height, int x, int y, int bwidth, int bheight, float var )
{
	FillRGBA( x, y, width, bheight, 222, 222, 222, 150 );
	FillRGBA( x, y + bheight, bwidth, height - bheight * 2, 222, 222, 222, 150 );
	FillRGBA( x + width - bwidth, y + bheight, bwidth, height - bheight * 2, 222, 222, 222, 150 );
	FillRGBA( x, y + height - bheight, width, bheight, 222, 222, 222, 150 );
	if( var > 0 )
		FillRGBA( x + bwidth * 2, y + bheight * 2, (int)( var * ( width - 4 * bwidth )), height - 4 * bheight, 255, 255, 255, 255 );
}

int CHudTbutton::Draw( float flTime )
{
	if( gEngfuncs.IsSpectateOnly() != 0 || g_iUser1 || f_endtime <= 0 )
		return 1;
	const float currenttime = gEngfuncs.GetClientTime();
	const float var = ( currenttime - f_starttime ) / f_endtime;
	const int width = XRES( 340 ), height = YRES( 10 ), bwidth = Q_max( 1, XRES( 1 ));
	DrawProgressBar( width, height, ( ScreenWidth - width ) / 2, ( ScreenHeight - height ) / 2 + YRES( 50 ), bwidth, bwidth, var );
	if(( f_starttime + f_endtime ) <= currenttime )
		Reset();
	return 1;
}

int CHudTbutton::MsgFunc_Tbutton( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	f_endtime = READ_SHORT();
	f_starttime = gEngfuncs.GetClientTime();
	if( f_endtime > 0 )
		m_iFlags |= HUD_ACTIVE;
	else
		m_iFlags &= ~HUD_ACTIVE;
	return 1;
}

// --- secondary ammo ---
int CHudAmmoSecondary::Init()
{
	HOOK_MESSAGE( SecAmmoVal );
	HOOK_MESSAGE( SecAmmoIcon );
	gHUD.AddHudElem( this );
	m_HUD_ammoicon = 0;
	for( int i = 0; i < RB_MAX_SEC_AMMO_VALUES; i++ )
		m_iAmmoAmounts[i] = -1; // -1: don't draw this value
	Reset();
	return 1;
}

int CHudAmmoSecondary::Draw( float flTime )
{
	if( gHUD.m_iHideHUDDisplay & ( HIDEHUD_WEAPONS | HIDEHUD_ALL ))
		return 1;
	int r, g, b;
	UnpackRGB( r, g, b, RGB_YELLOWISH );
	const int a = (int)Q_max( 50.0f, m_fFade );
	if( m_fFade > 0 )
		m_fFade -= (float)( gHUD.m_flTimeDelta * 20 );
	ScaleColors( r, g, b, a );
	const wrect_t &num = gHUD.GetSpriteRect( gHUD.m_HUD_number_0 );
	const int AmmoWidth = num.right - num.left;
	int y = ScreenHeight - ( gHUD.m_iFontHeight * 4 );
	int x = ScreenWidth - AmmoWidth;
	if( m_HUD_ammoicon )
	{
		const wrect_t &rc = gHUD.GetSpriteRect( m_HUD_ammoicon );
		x -= rc.right - rc.left;
		y -= rc.top - rc.bottom;
		SPR_Set( gHUD.GetSprite( m_HUD_ammoicon ), r, g, b );
		SPR_DrawAdditive( 0, x, y, &rc );
	}
	else
	{
		x -= AmmoWidth;
		y -= num.top - num.bottom;
	}
	for( int i = RB_MAX_SEC_AMMO_VALUES - 1; i >= 0; i-- )
	{
		if( m_iAmmoAmounts[i] < 0 )
			continue;
		x -= AmmoWidth / 2;
		x -= gHUD.GetNumWidth( m_iAmmoAmounts[i], DHN_DRAWZERO ) * AmmoWidth;
		gHUD.DrawHudNumber( x, y, DHN_DRAWZERO, m_iAmmoAmounts[i], r, g, b );
		if( i != 0 )
		{
			x -= AmmoWidth / 2;
			FillRGBA( x, y, AmmoWidth / 10, gHUD.m_iFontHeight, r, g, b, a );
		}
	}
	return 1;
}

int CHudAmmoSecondary::MsgFunc_SecAmmoIcon( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int index = gHUD.GetSpriteIndex( READ_STRING());
	m_HUD_ammoicon = index > 0 ? index : 0;
	return 1;
}

int CHudAmmoSecondary::MsgFunc_SecAmmoVal( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int index = READ_BYTE();
	if( index < 0 || index >= RB_MAX_SEC_AMMO_VALUES )
		return 1;
	m_iAmmoAmounts[index] = READ_BYTE();
	m_iFlags |= HUD_ACTIVE;
	int count = 0;
	for( int i = 0; i < RB_MAX_SEC_AMMO_VALUES; i++ )
		count += Q_max( 0, m_iAmmoAmounts[i] );
	if( count == 0 )
	{
		m_iFlags &= ~HUD_ACTIVE;
		return 1;
	}
	m_fFade = 200.0f;
	return 1;
}

//======================================================================
// Spirit shiny surfaces (env_shine / func_shine: "AddShine", REBIRTH tri.cpp, LRC)
//======================================================================
struct CShinySurface
{
	float m_fScale, m_fAlpha, m_fMinX, m_fMinY, m_fMaxX, m_fMaxY, m_fZ;
	char m_szSprite[128];
	HSPRITE m_hsprSprite = 0;
	CShinySurface *m_pNext = NULL;

	void Draw( const vec3_t &org )
	{
		const float fHeight = org.z - m_fZ + 5;
		if( fHeight < 5 )
			return;
		if( !m_hsprSprite )
			m_hsprSprite = SPR_Load( m_szSprite );
		if( !m_hsprSprite || !gEngfuncs.pTriAPI->SpriteTexture( (struct model_s *)gEngfuncs.GetSpritePointer( m_hsprSprite ), 0 ))
			return;
		gEngfuncs.pTriAPI->Color4f( 1.0f, 1.0f, 1.0f, m_fAlpha );
		const float fFactor = 1.0f / ( m_fScale * fHeight );
		const float fMinTX = ( org.x - m_fMinX ) * fFactor, fMaxTX = ( org.x - m_fMaxX ) * fFactor;
		const float fMinTY = ( org.y - m_fMinY ) * fFactor, fMaxTY = ( org.y - m_fMaxY ) * fFactor;
		gEngfuncs.pTriAPI->Begin( TRI_QUADS );
		gEngfuncs.pTriAPI->TexCoord2f( fMinTX, fMinTY ); gEngfuncs.pTriAPI->Vertex3f( m_fMinX, m_fMinY, m_fZ + 0.02f );
		gEngfuncs.pTriAPI->TexCoord2f( fMinTX, fMaxTY ); gEngfuncs.pTriAPI->Vertex3f( m_fMinX, m_fMaxY, m_fZ + 0.02f );
		gEngfuncs.pTriAPI->TexCoord2f( fMaxTX, fMaxTY ); gEngfuncs.pTriAPI->Vertex3f( m_fMaxX, m_fMaxY, m_fZ + 0.02f );
		gEngfuncs.pTriAPI->TexCoord2f( fMaxTX, fMinTY ); gEngfuncs.pTriAPI->Vertex3f( m_fMaxX, m_fMinY, m_fZ + 0.02f );
		gEngfuncs.pTriAPI->End();
	}
};
static CShinySurface *g_pShinySurface = NULL;

static void RB_ClearShine()
{
	while( g_pShinySurface )
	{
		CShinySurface *next = g_pShinySurface->m_pNext;
		delete g_pShinySurface;
		g_pShinySurface = next;
	}
}

static int __MsgFunc_AddShine( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	CShinySurface *s = new CShinySurface;
	s->m_fScale = READ_BYTE();
	s->m_fAlpha = READ_BYTE() / 255.0f;
	s->m_fMinX = READ_COORD();
	s->m_fMaxX = READ_COORD();
	s->m_fMinY = READ_COORD();
	s->m_fMaxY = READ_COORD();
	s->m_fZ = READ_COORD();
	snprintf( s->m_szSprite, sizeof( s->m_szSprite ), "%s", READ_STRING());
	if( s->m_fScale <= 0 )
		s->m_fScale = 1;
	s->m_pNext = g_pShinySurface;
	g_pShinySurface = s;
	return 1;
}

//======================================================================
// Weather drawing (REBIRTH tri.cpp DrawRain / DrawFXObjects, Shambler Team / G-Cont)
//======================================================================
extern cl_drip FirstChainDrip;
extern cl_rainfx FirstChainFX;
extern rain_properties Rain;

static void RB_SetPoint( float x, float y, float z, float ( *matrix )[4] )
{
	vec3_t point( x, y, z ), result;
	VectorTransform( point, matrix, result );
	gEngfuncs.pTriAPI->Vertex3f( result[0], result[1], result[2] );
}

static void RB_DrawRain()
{
	if( FirstChainDrip.p_Next == NULL || !g_rbProcessWeather || g_rbProcessWeather->value == 0.0f )
		return;
	const float visibleHeight = Rain.globalHeight - SNOWFADEDIST;
	HSPRITE hspr;
	if( Rain.weatherMode == 0 )
		hspr = LoadSprite( "sprites/hi_rain.spr" );
	else if( Rain.weatherMode == 2 )
		hspr = LoadSprite( "sprites/fx_dust.spr" );
	else
		hspr = LoadSprite( "sprites/snowflake.spr" );
	if( !hspr || !gEngfuncs.pTriAPI->SpriteTexture( (struct model_s *)gEngfuncs.GetSpritePointer( hspr ), 0 ))
		return;
	gEngfuncs.pTriAPI->RenderMode( kRenderTransAdd );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	cl_entity_t *player = gEngfuncs.GetLocalPlayer();
	if( !player )
		return;

	if( Rain.weatherMode == 0 ) // rain: drops face the player
	{
		for( cl_drip *Drip = FirstChainDrip.p_Next; Drip; Drip = Drip->p_Next )
		{
			Vector2D toPlayer( player->origin[0] - Drip->origin[0], player->origin[1] - Drip->origin[1] );
			toPlayer = toPlayer.Normalize() * DRIP_SPRITE_HALFWIDTH;
			const float shiftX = ( Drip->xDelta / DRIPSPEED ) * DRIP_SPRITE_HALFHEIGHT;
			const float shiftY = ( Drip->yDelta / DRIPSPEED ) * DRIP_SPRITE_HALFHEIGHT;
			gEngfuncs.pTriAPI->Color4f( 1.0f, 1.0f, 1.0f, Drip->alpha );
			gEngfuncs.pTriAPI->Begin( TRI_TRIANGLES );
			gEngfuncs.pTriAPI->TexCoord2f( 0, 0 );
			gEngfuncs.pTriAPI->Vertex3f( Drip->origin[0] - toPlayer.y - shiftX, Drip->origin[1] + toPlayer.x - shiftY, Drip->origin[2] + DRIP_SPRITE_HALFHEIGHT );
			gEngfuncs.pTriAPI->TexCoord2f( 0.5f, 1 );
			gEngfuncs.pTriAPI->Vertex3f( Drip->origin[0] + shiftX, Drip->origin[1] + shiftY, Drip->origin[2] - DRIP_SPRITE_HALFHEIGHT );
			gEngfuncs.pTriAPI->TexCoord2f( 1, 0 );
			gEngfuncs.pTriAPI->Vertex3f( Drip->origin[0] + toPlayer.y - shiftX, Drip->origin[1] - toPlayer.x - shiftY, Drip->origin[2] + DRIP_SPRITE_HALFHEIGHT );
			gEngfuncs.pTriAPI->End();
		}
		return;
	}

	// snow / dust: view-facing quads
	const float half = Rain.weatherMode == 2 ? DUST_SPRITE_HALFSIZE : SNOW_SPRITE_HALFSIZE;
	vec3_t normal;
	gEngfuncs.GetViewAngles( (float *)normal );
	float matrix[3][4];
	AngleMatrix( normal, matrix );
	for( cl_drip *Drip = FirstChainDrip.p_Next; Drip; Drip = Drip->p_Next )
	{
		matrix[0][3] = Drip->origin[0];
		matrix[1][3] = Drip->origin[1];
		matrix[2][3] = Drip->origin[2];
		const float alpha = ( Drip->origin[2] <= visibleHeight ) ? Drip->alpha : (( Rain.globalHeight - Drip->origin[2] ) / (float)SNOWFADEDIST ) * Drip->alpha;
		gEngfuncs.pTriAPI->Color4f( 1.0f, 1.0f, 1.0f, alpha );
		gEngfuncs.pTriAPI->Begin( TRI_QUADS );
		gEngfuncs.pTriAPI->TexCoord2f( 0, 0 ); RB_SetPoint( 0, half, half, matrix );
		gEngfuncs.pTriAPI->TexCoord2f( 0, 1 ); RB_SetPoint( 0, half, -half, matrix );
		gEngfuncs.pTriAPI->TexCoord2f( 1, 1 ); RB_SetPoint( 0, -half, -half, matrix );
		gEngfuncs.pTriAPI->TexCoord2f( 1, 0 ); RB_SetPoint( 0, -half, half, matrix );
		gEngfuncs.pTriAPI->End();
	}
}

static void RB_DrawFXObjects()
{
	if( FirstChainFX.p_Next == NULL )
		return;
	const float curtime = gEngfuncs.GetClientTime();
	HSPRITE hspr = LoadSprite( "sprites/waterring.spr" );
	if( !hspr || !gEngfuncs.pTriAPI->SpriteTexture( (struct model_s *)gEngfuncs.GetSpritePointer( hspr ), 0 ))
		return;
	gEngfuncs.pTriAPI->RenderMode( kRenderTransAdd );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	for( cl_rainfx *fx = FirstChainFX.p_Next; fx; fx = fx->p_Next )
	{
		const float alpha = (( fx->birthTime + fx->life - curtime ) / fx->life ) * fx->alpha;
		const float size = ( curtime - fx->birthTime ) * MAXRINGHALFSIZE;
		gEngfuncs.pTriAPI->Color4f( 1.0f, 1.0f, 1.0f, alpha );
		gEngfuncs.pTriAPI->Begin( TRI_QUADS );
		gEngfuncs.pTriAPI->TexCoord2f( 0, 0 ); gEngfuncs.pTriAPI->Vertex3f( fx->origin[0] - size, fx->origin[1] - size, fx->origin[2] );
		gEngfuncs.pTriAPI->TexCoord2f( 0, 1 ); gEngfuncs.pTriAPI->Vertex3f( fx->origin[0] - size, fx->origin[1] + size, fx->origin[2] );
		gEngfuncs.pTriAPI->TexCoord2f( 1, 1 ); gEngfuncs.pTriAPI->Vertex3f( fx->origin[0] + size, fx->origin[1] + size, fx->origin[2] );
		gEngfuncs.pTriAPI->TexCoord2f( 1, 0 ); gEngfuncs.pTriAPI->Vertex3f( fx->origin[0] + size, fx->origin[1] - size, fx->origin[2] );
		gEngfuncs.pTriAPI->End();
	}
}

static int __MsgFunc_RainData( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	Rain.dripsPerSecond = READ_SHORT();
	Rain.distFromPlayer = READ_COORD();
	Rain.windX = READ_COORD();
	Rain.windY = READ_COORD();
	Rain.randX = READ_COORD();
	Rain.randY = READ_COORD();
	Rain.weatherMode = READ_SHORT();
	Rain.globalHeight = READ_COORD();
	return 1;
}

//======================================================================
// Bump lights (light_bump) as dynamic lights
//======================================================================
struct RBBumpLight
{
	char name[64];
	Vector pos;
	int r, g, b;
	float radius;
	bool enabled;
};
static RBBumpLight g_bumpLights[64];
static int g_numBumpLights;

static int __MsgFunc_BumpLight( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int type = READ_BYTE();
	if( type == 0 )
	{
		char name[64];
		snprintf( name, sizeof( name ), "%s", READ_STRING());
		Vector pos;
		pos.x = READ_COORD();
		pos.y = READ_COORD();
		pos.z = READ_COORD();
		const float rad = READ_COORD();
		const float strength = READ_COORD();
		const int r = READ_BYTE(), g = READ_BYTE(), b = READ_BYTE();
		READ_BYTE(); // style
		const bool enabled = READ_BYTE() != 0;
		if( g_numBumpLights >= (int)( sizeof( g_bumpLights ) / sizeof( g_bumpLights[0] )))
			return 1;
		RBBumpLight &l = g_bumpLights[g_numBumpLights++];
		snprintf( l.name, sizeof( l.name ), "%s", name );
		l.pos = pos;
		const float s = Q_max( 0.1f, Q_min( 1.0f, strength ));
		l.r = (int)( r * s ); l.g = (int)( g * s ); l.b = (int)( b * s );
		l.radius = rad > 0 ? rad : 200;
		l.enabled = enabled;
	}
	else if( type == 1 )
	{
		const char *name = READ_STRING();
		const bool enabled = READ_BYTE() != 0;
		for( int i = 0; i < g_numBumpLights; i++ )
			if( !strcmp( g_bumpLights[i].name, name ))
				g_bumpLights[i].enabled = enabled;
	}
	return 1;
}

static void RB_UpdateBumpLights()
{
	const float t = gEngfuncs.GetClientTime();
	for( int i = 0; i < g_numBumpLights; i++ )
	{
		const RBBumpLight &l = g_bumpLights[i];
		if( !l.enabled )
			continue;
		dlight_t *dl = gEngfuncs.pEfxAPI->CL_AllocDlight( 0x5242 + i ); // "RB" + index
		if( !dl )
			continue;
		dl->origin = l.pos;
		dl->radius = l.radius;
		dl->color.r = l.r; dl->color.g = l.g; dl->color.b = l.b;
		dl->die = t + 0.2f;
	}
}

//======================================================================
// Battle Grounds particles and grass (REBIRTH vgui_TeamFortressViewport.cpp handlers)
//======================================================================
static int __MsgFunc_Particles( const char *pszName, int iSize, void *pbuf )
{
	if( !pParticleManager || !RB_LoadGL())
		return 1;
	BEGIN_READ( pbuf, iSize );
	particle_system_management pSystem;
	memset( &pSystem, 0, sizeof( pSystem ));
	pSystem.iID = READ_SHORT();
	const bool bTurnOff = READ_BYTE() != 0;
	if( bTurnOff )
	{
		pParticleManager->RemoveSystem( pSystem.iID );
		return 1;
	}
	pSystem.vPosition.x = READ_COORD();
	pSystem.vPosition.y = READ_COORD();
	pSystem.vPosition.z = READ_COORD();
	pSystem.vDirection.x = READ_COORD();
	pSystem.vDirection.y = READ_COORD();
	pSystem.vDirection.z = READ_COORD();
	const unsigned int iPresetSystem = READ_SHORT();
	if( iPresetSystem == 9999 ) // REBIRTH: reinit the particles at run time
	{
		pParticleManager->RemoveParticles();
		pParticleManager->RemoveTextures();
		pParticleManager->RemoveSystems();
		return 1;
	}
	if( iPresetSystem == 0 )
	{
		char sDefinitionFile[256];
		snprintf( sDefinitionFile, sizeof( sDefinitionFile ), "%s", READ_STRING());
		pParticleManager->CreateMappedPS( sDefinitionFile, &pSystem );
	}
	else
		pParticleManager->CreatePresetPS( iPresetSystem, &pSystem );
	return 1;
}

static int __MsgFunc_Grass( const char *pszName, int iSize, void *pbuf )
{
	if( !pParticleManager || !RB_LoadGL())
		return 1;
	BEGIN_READ( pbuf, iSize );
	particle_system_management pSystem;
	memset( &pSystem, 0, sizeof( pSystem ));
	pSystem.iID = READ_SHORT();
	const bool bTurnOff = READ_BYTE() != 0;
	if( bTurnOff )
	{
		pParticleManager->RemoveSystem( pSystem.iID );
		return 1;
	}
	pSystem.vAbsMax.x = READ_COORD();
	pSystem.vAbsMax.y = READ_COORD();
	pSystem.vAbsMax.z = READ_COORD();
	pSystem.vAbsMin.x = READ_COORD();
	pSystem.vAbsMin.y = READ_COORD();
	pSystem.vAbsMin.z = READ_COORD();
	char sDefinitionFile[256];
	snprintf( sDefinitionFile, sizeof( sDefinitionFile ), "%s", READ_STRING());
	pParticleManager->CreateGrassPS( sDefinitionFile, &pSystem );
	return 1;
}

//======================================================================
// Small messages (REBIRTH hud_msg.cpp)
//======================================================================
static int __MsgFunc_Clcommand( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	char cmd[512];
	snprintf( cmd, sizeof( cmd ), "%s", READ_STRING());
	const int sayteamno = READ_BYTE();
	char full[600];
	if( sayteamno == 0 )
		snprintf( full, sizeof( full ), "say_team %s", cmd );
	else
		snprintf( full, sizeof( full ), "%s", cmd );
	// REBIRTH's server sends client commands ("drop", "slot1"...); never let it run
	// anything that quits, binds keys or writes files
	static const char *blocked[] = { "quit", "exit", "bind", "unbind", "alias", "writecfg", "exec", "rcon", "connect", "kill", "restart" };
	for( size_t i = 0; i < sizeof( blocked ) / sizeof( blocked[0] ); i++ )
		if( !strnicmp( full, blocked[i], strlen( blocked[i] )))
			return 1;
	if( strchr( full, ';' ) || strchr( full, '\n' ))
		return 1;
	ClientCmd( full );
	return 1;
}

static int __MsgFunc_RBPlayMP3( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	char file[256];
	snprintf( file, sizeof( file ), "%s", READ_STRING());
	if( strchr( file, ';' ) || strchr( file, '"' ) || strchr( file, '\n' ))
		return 1;
	char cmd[300];
	if( !file[0] || !stricmp( file, "stop" ))
		snprintf( cmd, sizeof( cmd ), "mp3 stop\n" );
	else
		snprintf( cmd, sizeof( cmd ), "music \"%s\"\n", file );
	ClientCmd( cmd );
	return 1;
}

static int g_rbViewBody = -1, g_rbViewSkin = -1;

static int __MsgFunc_RBSetBody( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	g_rbViewBody = READ_BYTE();
	cl_entity_t *view = gEngfuncs.GetViewModel();
	if( view )
		view->curstate.body = g_rbViewBody;
	return 1;
}

static int __MsgFunc_SetSkin( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	g_rbViewSkin = READ_BYTE();
	cl_entity_t *view = gEngfuncs.GetViewModel();
	if( view )
		view->curstate.skin = g_rbViewSkin;
	return 1;
}

static int __MsgFunc_SetSky( const char *pszName, int iSize, void *pbuf )
{
	// the server also marks env_sky as PrimeXT's sky camera (EF_SKYCAMERA), which draws it
	return 1;
}

static int __MsgFunc_RBLogo( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	READ_BYTE(); // REBIRTH's logo flag (no logo is drawn)
	return 1;
}

static int __MsgFunc_HudSprite( const char *pszName, int iSize, void *pbuf )
{
	// hud_sprite: REBIRTH registered it but its client never hooked it
	return 1;
}

static int __MsgFunc_AddRope( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int Start_ent = READ_BYTE();
	const int End_ent = READ_BYTE();
	char datafile[256];
	snprintf( datafile, sizeof( datafile ), "%s", READ_STRING());
	cl_entity_t *start_source = gEngfuncs.GetEntityByIndex( Start_ent );
	cl_entity_t *end_source = gEngfuncs.GetEntityByIndex( End_ent );
	if( start_source && end_source )
		gRopeRender.CreateRope( datafile, start_source, end_source );
	return 1;
}

static bool g_rbInited = false;

} // namespace rb

using namespace rb;

//======================================================================
// Entry points (hud.cpp / tri.cpp)
//======================================================================
void RB_HudInit()
{
	if( g_rbInited )
		return;
	g_rbInited = true;

	// REBIRTH client cvars (some are read by the REBIRTH server code)
	g_ParticleCount = gEngfuncs.pfnRegisterVariable( "cl_particlecount", "100", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
	g_ParticleDebug = gEngfuncs.pfnRegisterVariable( "cl_particledebug", "0", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
	g_ParticleSorts = gEngfuncs.pfnRegisterVariable( "cl_particlesorts", "3", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_grassamount", "100", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
	g_rbProcessWeather = gEngfuncs.pfnRegisterVariable( "cl_weather", "1", FCVAR_ARCHIVE );
	g_rbRainInfo = gEngfuncs.pfnRegisterVariable( "cl_raininfo", "0", 0 );
	cl_nvghires = gEngfuncs.pfnRegisterVariable( "cl_nvghires", "1", FCVAR_ARCHIVE );
	cl_playhudsounds = gEngfuncs.pfnRegisterVariable( "cl_playhudsounds", "1", FCVAR_ARCHIVE );
	cl_hud_x = gEngfuncs.pfnRegisterVariable( "cl_hud_x", "0", FCVAR_ARCHIVE );
	cl_hud_y = gEngfuncs.pfnRegisterVariable( "cl_hud_y", "2", FCVAR_ARCHIVE );
	r_particles = gEngfuncs.pfnRegisterVariable( "r_particles", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "value_1", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "value_2", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "value_3", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "xp_points", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "slowmo", "0", 0 );
	gEngfuncs.pfnRegisterVariable( "score_killed", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "score_head", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "score_knifed", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "commentary", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_ragdoll", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_drawprops", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_oldmodels", "0", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "cl_wallpuff", "1", FCVAR_ARCHIVE );
	gEngfuncs.pfnRegisterVariable( "r_paintball", "0", FCVAR_ARCHIVE );

	g_NVG.Init();
	g_Bars.Init();
	g_Radar.Init();
	g_FlashBar.Init();
	g_Money.Init();
	g_Tbutton.Init();
	g_AmmoSecondary.Init();

	HOOK_MESSAGE( Particles );
	HOOK_MESSAGE( Grass );
	HOOK_MESSAGE( BumpLight );
	HOOK_MESSAGE( SetSkin );
	HOOK_MESSAGE( RBSetBody );
	HOOK_MESSAGE( AddRope );
	HOOK_MESSAGE( SetSky );
	HOOK_MESSAGE( AddShine );
	HOOK_MESSAGE( Clcommand );
	HOOK_MESSAGE( RainData );
	HOOK_MESSAGE( RBPlayMP3 );
	HOOK_MESSAGE( RBLogo );
	HOOK_MESSAGE( HudSprite );

	InitRain();
}

// map start: everything from the last map goes
void RB_HudVidInit()
{
	g_NVG.VidInit();
	g_Radar.VidInit();
	g_Money.VidInit();

	RB_ClearShine();
	g_numBumpLights = 0;
	g_rbViewBody = g_rbViewSkin = -1;
	ResetRain();

	// textures load when a map's particle system first needs them (REBIRTH precached a few
	// of its own here; this mod doesn't install REBIRTH's particle textures)
	delete pParticleManager;
	pParticleManager = new CParticleSystemManager;
	RB_LoadGL(); // the particle textures are uploaded when a system is created
}

void RB_HudReset()
{
	g_NVG.Reset();
	g_Bars.Reset();
	g_Tbutton.Reset();
	g_FlashBar.Reset();
}

void RB_HudShutdown()
{
	RB_ClearShine();
	delete pParticleManager;
	pParticleManager = NULL;
}

// HUD_DrawNormalTriangles: ropes
void RB_DrawNormal()
{
	static double start = 0;
	if( fabs( start ) < 0.001 )
		start = gEngfuncs.GetClientTime();
	if( gRopeRender.num_pys_rope > 0 )
		gRopeRender.DrawRopes( (float)( gEngfuncs.GetClientTime() - start ));
}

// HUD_DrawTransparentTriangles: particles, grass, shine, weather; dynamic lights
void RB_DrawTransparent()
{
	cl_entity_t *player = gEngfuncs.GetLocalPlayer();
	if( player )
		flPlayerOrigin = player->origin;

	RB_UpdateBumpLights();

	if( g_pShinySurface )
	{
		gEngfuncs.pTriAPI->RenderMode( kRenderTransAdd );
		gEngfuncs.pTriAPI->CullFace( TRI_NONE );
		for( CShinySurface *s = g_pShinySurface; s; s = s->m_pNext )
			s->Draw( v_origin );
		gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	}

	ProcessFXObjects();
	ProcessRain();
	RB_DrawRain();
	RB_DrawFXObjects();

	// the Battle Grounds particles draw with fixed-function OpenGL
	if( pParticleManager && RB_LoadGL() && ( !r_particles || r_particles->value != 0 ) && pParticleManager->HasSystems())
	{
		RB_GLBeginFixedFunction();
		pParticleManager->UpdateSystems();
	}
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	gEngfuncs.pTriAPI->CullFace( TRI_FRONT );
}
