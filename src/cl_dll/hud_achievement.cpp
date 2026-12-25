// Project: Ultimate - the achievement pop-up (the server unlocks them: dlls/ultimate_achievements.cpp).
// A box slides in at the bottom right with the achievement's icon (gfx/achievements/<id>.tga /
// .png / .bmp, else default.tga), "ACHIEVEMENT UNLOCKED", its name and description, and a chime;
// several in a row queue up. Names and descriptions come from achievements.txt.
#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "../primext_bridge/pxt_bridge.h"
#include <string.h>
#include <stdio.h>

DECLARE_MESSAGE( m_Achievement, UltAch )

#define ACH_SHOW	6.0f	// seconds on screen
#define ACH_SLIDE	0.35f	// sliding in / out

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

int CHudAchievement::Init()
{
	HOOK_MESSAGE( UltAch );
	m_iFlags = 0;
	m_count = 0;
	m_head = 0;
	m_start = -1;
	gHUD.AddHudElem( this );
	return 1;
}

int CHudAchievement::VidInit()
{
	// textures are gone after a video restart: load them again
	for( int i = 0; i < m_count; i++ ) m_queue[i].tex = -1;
	return 1;
}

void CHudAchievement::Reset()
{
}

// name and description of an achievement from achievements.txt
void CHudAchievement::Lookup( Item &it )
{
	snprintf( it.name, sizeof( it.name ), "%s", it.id );
	it.desc[0] = 0;
	int len = 0;
	char *f = (char *)gEngfuncs.COM_LoadFile( "achievements.txt", 5, &len );
	if( !f ) return;
	char *buf = new char[len + 1];
	memcpy( buf, f, len ); buf[len] = 0;
	gEngfuncs.COM_FreeFile( f );
	for( const char *line = buf; *line; )
	{
		const char *end = strchr( line, '\n' );
		char tmp[1024]; size_t ln = end ? (size_t)( end - line ) : strlen( line );
		if( ln >= sizeof( tmp )) ln = sizeof( tmp ) - 1;
		memcpy( tmp, line, ln ); tmp[ln] = 0;
		line = end ? end + 1 : line + strlen( line );
		char id[64], skip[16];
		const char *p = Tok( tmp, id, sizeof( id ));
		if( strcmp( id, it.id )) continue;
		p = Tok( p, skip, sizeof( skip ));	// goal
		p = Tok( p, skip, sizeof( skip ));	// hidden
		p = Tok( p, it.name, sizeof( it.name ));
		Tok( p, it.desc, sizeof( it.desc ));
		break;
	}
	delete[] buf;
}

static bool FileThere( const char *path )
{
	int len = 0;
	byte *f = gEngfuncs.COM_LoadFile( path, 5, &len );
	if( !f ) return false;
	gEngfuncs.COM_FreeFile( f );
	return true;
}

static int LoadIcon( const char *id )
{
	static const char *ext[] = { "tga", "png", "bmp" };
	char path[128];
	for( const char *e : ext )
	{
		snprintf( path, sizeof( path ), "gfx/achievements/%s.%s", id, e );
		if( FileThere( path )) return PXT_LoadPic( path );
	}
	return FileThere( "gfx/achievements/default.tga" ) ? PXT_LoadPic( "gfx/achievements/default.tga" ) : 0;
}

int CHudAchievement::MsgFunc_UltAch( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const char *id = READ_STRING();
	if( m_count >= MAX_QUEUE ) return 1;
	Item &it = m_queue[( m_head + m_count ) % MAX_QUEUE];
	snprintf( it.id, sizeof( it.id ), "%s", id );
	Lookup( it );
	it.tex = -1;
	m_count++;
	m_iFlags |= HUD_ACTIVE;
	return 1;
}

int CHudAchievement::Draw( float flTime )
{
	if( !m_count )
	{
		m_iFlags &= ~HUD_ACTIVE;
		return 1;
	}
	Item &it = m_queue[m_head];
	if( m_start < 0 || flTime < m_start )
	{
		m_start = flTime;
		PlaySound( "ultimate/achievement.wav", 1.0f );
	}
	const float t = flTime - m_start;
	if( t > ACH_SHOW )
	{
		m_head = ( m_head + 1 ) % MAX_QUEUE;
		m_count--;
		m_start = -1;
		return 1;
	}
	if( it.tex < 0 ) it.tex = LoadIcon( it.id );

	// size from the screen height (designed at 768)
	const float k = ScreenHeight / 768.0f;
	const int w = (int)( 380 * k ), h = (int)( 92 * k ), pad = (int)( 12 * k ), icon = h - pad * 2;
	float slide = 1.0f;
	if( t < ACH_SLIDE ) slide = t / ACH_SLIDE;
	else if( t > ACH_SHOW - ACH_SLIDE ) slide = ( ACH_SHOW - t ) / ACH_SLIDE;
	slide = slide * slide * ( 3.0f - 2.0f * slide );
	const int x = ScreenWidth - w - pad;
	const int y = ScreenHeight - (int)( ( h + pad * 6 ) * slide );

	CHud::Renderer().FillRGBA( x, y, w, h, 18, 20, 26, 225 );
	CHud::Renderer().FillRGBA( x, y, w, Q_max( 2, (int)( 3 * k )), 255, 160, 0, 255 );	// orange top line
	if( it.tex > 0 )
		PXT_DrawPic( it.tex, x + pad, y + pad, icon, icon, 1, 1, 1, 1 );
	else
		CHud::Renderer().FillRGBA( x + pad, y + pad, icon, icon, 255, 160, 0, 160 );

	const int tx = x + pad * 2 + icon;
	int lw = 0, lh = 0;
	GetConsoleStringSize( "X", &lw, &lh );
	int ty = y + pad;
	gEngfuncs.pfnDrawSetTextColor( 1.0f, 0.63f, 0.0f );
	DrawConsoleString( tx, ty, "ACHIEVEMENT UNLOCKED" );
	ty += lh + (int)( 4 * k );
	gEngfuncs.pfnDrawSetTextColor( 1.0f, 1.0f, 1.0f );
	DrawConsoleString( tx, ty, it.name );
	ty += lh + (int)( 2 * k );
	// the description, wrapped to the box
	char line[160]; int n = 0;
	const int maxw = x + w - pad - tx;
	const char *d = it.desc;
	while( *d && ty + lh <= y + h )
	{
		n = 0;
		const char *lastSpace = NULL; int lastN = 0;
		while( d[n] && n < (int)sizeof( line ) - 1 )
		{
			line[n] = d[n]; line[n + 1] = 0;
			int sw = 0, sh = 0;
			GetConsoleStringSize( line, &sw, &sh );
			if( sw > maxw ) break;
			if( d[n] == ' ' ) { lastSpace = d + n; lastN = n; }
			n++;
		}
		if( d[n] && lastSpace ) n = lastN;
		line[n] = 0;
		gEngfuncs.pfnDrawSetTextColor( 0.72f, 0.74f, 0.78f );
		DrawConsoleString( tx, ty, line );
		ty += lh;
		d += n;
		while( *d == ' ' ) d++;
		if( !n ) break;
	}
	return 1;
}
