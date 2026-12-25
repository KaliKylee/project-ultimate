/*
Project: Ultimate - the Achievements page of the main menu.

Reads achievements.txt (the list: id goal hidden "name" "description") and achievements.dat
(what you have: id progress unlocked when bits, written by the game: dlls/ultimate_achievements.cpp)
from the game folder. Each row: the icon (gfx/achievements/<id>.tga / .png / .bmp, else
default.tga; dimmed while locked, hidden.tga for a hidden one), the name, the description, the
date you got it or how far along you are. Mouse wheel / arrows / page keys scroll.
*/
#include "Framework.h"
#include "PicButton.h"
#include "Scissor.h"
#include "keydefs.h"
#include "Utils.h"
#include "FontManager.h"
#include <time.h>

#define ACH_ROW_H	84	// at 1024x768
#define ACH_ICON	64

struct achEntry_t
{
	char id[64];
	char name[96];
	char desc[256];
	int goal;
	int hidden;
	int progress;
	int unlocked;
	long long when;
	HIMAGE icon;
	bool iconTried;
};

static const char *AchTok( const char *p, char *out, size_t n )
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

class CMenuAchievementList : public CMenuBaseItem
{
public:
	CMenuAchievementList() : CMenuBaseItem(), count( 0 ), unlockedCount( 0 ), scroll( 0 ), maxScroll( 0 ), hDefault( 0 ), hHidden( 0 ) {}
	void Load();
	void Draw() override;
	bool KeyDown( int key ) override;
	void VidInit() override;

	int count, unlockedCount;
private:
	void Scroll( int rows );
	HIMAGE Icon( achEntry_t &e );

	achEntry_t list[256];
	int scroll, maxScroll;	// in pixels
	HIMAGE hDefault, hHidden;
};

static bool AchFileThere( const char *path )
{
	int len = 0;
	byte *f = EngFuncs::COM_LoadFile( path, &len );
	if( !f ) return false;
	EngFuncs::COM_FreeFile( f );
	return true;
}

HIMAGE CMenuAchievementList::Icon( achEntry_t &e )
{
	if( !e.iconTried )
	{
		e.iconTried = true;
		e.icon = 0;
		static const char *ext[] = { "tga", "png", "bmp" };
		char path[128];
		for( const char *x : ext )
		{
			snprintf( path, sizeof( path ), "gfx/achievements/%s.%s", e.id, x );
			if( AchFileThere( path )) { e.icon = EngFuncs::PIC_Load( path ); break; }
		}
	}
	return e.icon ? e.icon : hDefault;
}

void CMenuAchievementList::VidInit()
{
	CMenuBaseItem::VidInit();
	for( int i = 0; i < count; i++ ) list[i].iconTried = false;
	hDefault = AchFileThere( "gfx/achievements/default.tga" ) ? EngFuncs::PIC_Load( "gfx/achievements/default.tga" ) : 0;
	hHidden = AchFileThere( "gfx/achievements/hidden.tga" ) ? EngFuncs::PIC_Load( "gfx/achievements/hidden.tga" ) : 0;
}

void CMenuAchievementList::Load()
{
	count = unlockedCount = 0;
	scroll = 0;
	int len = 0;
	char *f = (char *)EngFuncs::COM_LoadFile( "achievements.txt", &len );
	if( f )
	{
		char *buf = new char[len + 1];
		memcpy( buf, f, len ); buf[len] = 0;
		EngFuncs::COM_FreeFile( f );
		for( const char *line = buf; *line && count < 256; )
		{
			const char *end = strchr( line, '\n' );
			char tmp[1024]; size_t ln = end ? (size_t)( end - line ) : strlen( line );
			if( ln >= sizeof( tmp )) ln = sizeof( tmp ) - 1;
			memcpy( tmp, line, ln ); tmp[ln] = 0;
			line = end ? end + 1 : line + strlen( line );
			const char *p = tmp;
			while( *p == ' ' || *p == '\t' ) p++;
			if( !*p || *p == '\r' || ( p[0] == '/' && p[1] == '/' )) continue;
			achEntry_t &e = list[count];
			memset( &e, 0, sizeof( e ));
			char num[16];
			p = AchTok( p, e.id, sizeof( e.id ));
			if( !e.id[0] ) continue;
			p = AchTok( p, num, sizeof( num )); e.goal = atoi( num ); if( e.goal < 1 ) e.goal = 1;
			p = AchTok( p, num, sizeof( num )); e.hidden = atoi( num );
			p = AchTok( p, e.name, sizeof( e.name ));
			AchTok( p, e.desc, sizeof( e.desc ));
			if( !e.name[0] ) Q_strncpy( e.name, e.id, sizeof( e.name ));
			count++;
		}
		delete[] buf;
	}
	f = (char *)EngFuncs::COM_LoadFile( "achievements.dat", &len );
	if( f )
	{
		char *buf = new char[len + 1];
		memcpy( buf, f, len ); buf[len] = 0;
		EngFuncs::COM_FreeFile( f );
		for( char *line = strtok( buf, "\n" ); line; line = strtok( NULL, "\n" ))
		{
			char id[64]; int progress = 0, unlocked = 0; long long when = 0;
			if( sscanf( line, "%63s %d %d %lld", id, &progress, &unlocked, &when ) < 3 ) continue;
			for( int i = 0; i < count; i++ )
				if( !strcmp( list[i].id, id ))
				{
					list[i].progress = progress; list[i].unlocked = unlocked; list[i].when = when;
					break;
				}
		}
		delete[] buf;
	}
	for( int i = 0; i < count; i++ ) if( list[i].unlocked ) unlockedCount++;
	// unlocked ones first (newest first), then the rest in the list's order
	for( int i = 1; i < count; i++ )
	{
		achEntry_t t = list[i];
		int j = i - 1;
		while( j >= 0 && ( t.unlocked && ( !list[j].unlocked || list[j].when < t.when )))
		{
			list[j + 1] = list[j];
			j--;
		}
		list[j + 1] = t;
	}
}

void CMenuAchievementList::Scroll( int rows )
{
	const int rowH = (int)( ACH_ROW_H * uiStatic.scaleY );
	scroll += rows * rowH;
	if( scroll > maxScroll ) scroll = maxScroll;
	if( scroll < 0 ) scroll = 0;
}

bool CMenuAchievementList::KeyDown( int key )
{
	if( key == K_MWHEELUP || UI::Key::IsUpArrow( key )) { Scroll( -1 ); return true; }
	if( key == K_MWHEELDOWN || UI::Key::IsDownArrow( key )) { Scroll( 1 ); return true; }
	if( UI::Key::IsPageUp( key )) { Scroll( -5 ); return true; }
	if( UI::Key::IsPageDown( key )) { Scroll( 5 ); return true; }
	if( UI::Key::IsHome( key )) { scroll = 0; return true; }
	if( UI::Key::IsEnd( key )) { scroll = maxScroll; return true; }
	return CMenuBaseItem::KeyDown( key );
}

void CMenuAchievementList::Draw()
{
	const float k = uiStatic.scaleY;
	const int rowH = (int)( ACH_ROW_H * k ), icon = (int)( ACH_ICON * k ), pad = (int)( 10 * k );
	const int chBig = (int)( 22 * k ), chSmall = (int)( 15 * k );
	const unsigned int orange = PackRGBA( 255, 160, 0, 255 );

	// the box and the summary above it
	UI_FillRect( m_scPos, m_scSize, PackRGBA( 0, 0, 0, 150 ));
	UI_DrawRectangle( m_scPos, m_scSize, uiInputFgColor );
	char summary[64];
	snprintf( summary, sizeof( summary ), "%d / %d unlocked", unlockedCount, count );
	const int barH = (int)( 8 * k );
	UI_DrawString( uiStatic.hDefaultFont, m_scPos.x, m_scPos.y - chBig - barH - pad, m_scSize.w, chBig, summary, uiPromptTextColor, chBig, QM_LEFT, ETF_SHADOW );
	UI_FillRect( m_scPos.x, m_scPos.y - barH - pad / 2, m_scSize.w, barH, PackRGBA( 60, 60, 60, 200 ));
	if( count )
		UI_FillRect( m_scPos.x, m_scPos.y - barH - pad / 2, m_scSize.w * unlockedCount / count, barH, orange );

	maxScroll = count * rowH - m_scSize.h;
	if( maxScroll < 0 ) maxScroll = 0;
	if( scroll > maxScroll ) scroll = maxScroll;

	UI::Scissor::PushScissor( m_scPos, m_scSize );
	for( int i = 0; i < count; i++ )
	{
		const int y = m_scPos.y + i * rowH - scroll;
		if( y + rowH < m_scPos.y || y > m_scPos.y + m_scSize.h ) continue;
		achEntry_t &e = list[i];
		const bool secret = e.hidden && !e.unlocked;
		if( i & 1 ) UI_FillRect( m_scPos.x, y, m_scSize.w - pad, rowH, PackRGBA( 255, 255, 255, 12 ));

		// icon
		HIMAGE h = secret ? ( hHidden ? hHidden : hDefault ) : Icon( e );
		const int ix = m_scPos.x + pad, iy = y + ( rowH - icon ) / 2;
		if( h )
		{
			const int c = e.unlocked ? 255 : 90;
			EngFuncs::PIC_Set( h, c, c, c, 255 );
			EngFuncs::PIC_DrawTrans( ix, iy, icon, icon );
		}
		else
			UI_FillRect( ix, iy, icon, icon, e.unlocked ? orange : PackRGBA( 70, 70, 70, 255 ));

		// text
		const int tx = ix + icon + pad * 2, tw = m_scPos.x + m_scSize.w - tx - pad * 3;
		const char *name = secret ? "Hidden achievement" : e.name;
		const char *desc = secret ? "Keep playing to find it." : e.desc;
		UI_DrawString( uiStatic.hDefaultFont, tx, y + pad, tw, chBig, name,
			e.unlocked ? uiColorWhite : PackRGBA( 150, 150, 150, 255 ), chBig, QM_LEFT, ETF_SHADOW | ETF_FORCECOL );
		{
			// the description, wrapped (two lines at most; the second keeps clear of the progress bar)
			const unsigned int dc = e.unlocked ? PackRGBA( 200, 200, 200, 255 ) : PackRGBA( 120, 120, 120, 255 );
			int dy = y + pad + chBig + (int)( 4 * k );
			const char *d = desc;
			for( int lineNo = 0; lineNo < 2 && *d; lineNo++ )
			{
				const int lw = lineNo ? tw - (int)( 170 * k ) : tw;
				char line[256]; int n = 0, lastSpace = -1;
				while( d[n] && n < 255 )
				{
					line[n] = d[n]; line[n + 1] = 0;
					if( g_FontMgr->GetTextWideScaled( uiStatic.hDefaultFont, line, chSmall ) > lw ) break;
					if( d[n] == ' ' ) lastSpace = n;
					n++;
				}
				if( d[n] && lastSpace > 0 && lineNo == 0 ) n = lastSpace;
				line[n] = 0;
				UI_DrawString( uiStatic.hDefaultFont, tx, dy, lw, chSmall + (int)( 4 * k ), line, dc, chSmall, QM_LEFT, ETF_FORCECOL | ETF_NO_WRAP );
				dy += chSmall + (int)( 2 * k );
				d += n;
				while( *d == ' ' ) d++;
				if( !n ) break;
			}
		}

		// right side: the date, or how far along
		char right[64] = "";
		if( e.unlocked && e.when > 0 )
		{
			time_t t = (time_t)e.when;
			struct tm *lt = localtime( &t );
			if( lt ) strftime( right, sizeof( right ), "%d %b %Y", lt );
		}
		else if( !e.unlocked && e.goal > 1 && !secret )
		{
			snprintf( right, sizeof( right ), "%d / %d", e.progress < e.goal ? e.progress : e.goal, e.goal );
			const int bw = (int)( 150 * k ), bh = (int)( 6 * k );
			const int bx = m_scPos.x + m_scSize.w - bw - pad * 3, by = y + rowH - pad - bh;
			UI_FillRect( bx, by, bw, bh, PackRGBA( 60, 60, 60, 220 ));
			UI_FillRect( bx, by, bw * ( e.progress < e.goal ? e.progress : e.goal ) / e.goal, bh, orange );
		}
		if( right[0] )
			UI_DrawString( uiStatic.hDefaultFont, tx, y + pad, tw, chSmall, right,
				e.unlocked ? orange : PackRGBA( 170, 170, 170, 255 ), chSmall, QM_RIGHT, ETF_FORCECOL );
	}
	UI::Scissor::PopScissor();

	// scroll bar
	if( maxScroll > 0 )
	{
		const int sw = (int)( 6 * k );
		const int total = count * rowH;
		const int bh = m_scSize.h * m_scSize.h / total;
		const int by = m_scPos.y + ( m_scSize.h - bh ) * scroll / maxScroll;
		UI_FillRect( m_scPos.x + m_scSize.w - sw - 2, by, sw, bh, PackRGBA( 255, 160, 0, 180 ));
	}

	if( !count )
		UI_DrawString( uiStatic.hDefaultFont, m_scPos, m_scSize, "No achievements.txt in the game folder.", uiColorWhite, chBig, QM_CENTER, 0 );
}

class CMenuAchievements : public CMenuFramework
{
public:
	CMenuAchievements() : CMenuFramework( "CMenuAchievements" ) { }
	void Show() override
	{
		achList.Load();
		CMenuFramework::Show();
	}
	// the wheel and the scroll keys always scroll the list, wherever the focus is
	bool KeyDown( int key ) override
	{
		if( key == K_MWHEELUP || key == K_MWHEELDOWN || UI::Key::IsUpArrow( key ) || UI::Key::IsDownArrow( key )
			|| UI::Key::IsPageUp( key ) || UI::Key::IsPageDown( key ) || UI::Key::IsHome( key ) || UI::Key::IsEnd( key ))
			return achList.KeyDown( key );
		return CMenuFramework::KeyDown( key );
	}
private:
	void _Init() override
	{
		banner.SetNameAndStatus( "Achievements", NULL );
		AddItem( banner );
		AddButton( L( "Done" ), nullptr, PC_DONE, VoidCb( &CMenuAchievements::Hide ));
		achList.SetRect( 340, 230, -20, 480 );
		AddItem( achList );
	}
	CMenuAchievementList achList;
};

ADD_MENU( menu_achievements, CMenuAchievements, UI_Achievements_Menu );
