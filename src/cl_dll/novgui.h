// novgui.h - stand-ins used when the client is built without Valve's VGUI1
// library (USE_VGUI=0), e.g. for MinGW builds. VGUI1 is a closed MSVC C++
// library, so non-MSVC Windows builds can't link to it. In singleplayer it
// only drives the scoreboard, MOTD, spectator panel and command menu, so the
// client simply runs with gViewPort == NULL and every call site is guarded.
#pragma once
#ifndef NOVGUI_H
#define NOVGUI_H

#include <stddef.h>

#define MENU_DEFAULT				1
#define MENU_TEAM					2
#define MENU_CLASS					3
#define MENU_MAPBRIEFING			4
#define MENU_INTRO					5
#define MENU_CLASSHELP				6
#define MENU_CLASSHELP2				7
#define MENU_REPEATHELP				8
#define MENU_SPECHELP				9

#define PANEL_HEIGHT 64

namespace vgui
{
	class Panel;
}

class CNoVguiImage
{
public:
	void LoadImage( const char * ) {}
};

class CNoVguiPanel
{
public:
	bool isVisible() { return false; }
	void Update() {}
	void ShowMenu( bool ) {}
	void EnableInsetView( bool ) {}
	bool m_menuVisible = false;
	CNoVguiImage *m_TopBanner = NULL;
};

typedef CNoVguiPanel ScorePanel;
typedef CNoVguiPanel SpectatorPanel;

class TeamFortressViewport
{
public:
	bool IsScoreBoardVisible() { return false; }
	int SlotInput( int ) { return 0; }
	void HideCommandMenu() {}
	void HideScoreBoard() {}
	void ShowScoreBoard() {}
	void UpdateSpectatorPanel() {}
	void HideVGUIMenu() {}
	void ShowVGUIMenu( int ) {}
	int KeyInput( int, int, const char * ) { return 1; }
	void UpdateOnPlayerInfo() {}
	bool AllowedToPrintText() { return true; }
	void UpdateCursorState() {}
	void ShowCommandMenu( void * ) {}
	void InputPlayerSpecial() {}
	void InputSignalHideCommandMenu() {}
	void ShowMOTD() {}
	int MsgFunc_ValClass( const char *, int, void * ) { return 0; }
	int MsgFunc_TeamNames( const char *, int, void * ) { return 0; }
	int MsgFunc_Feign( const char *, int, void * ) { return 0; }
	int MsgFunc_Detpack( const char *, int, void * ) { return 0; }
	int MsgFunc_VGUIMenu( const char *, int, void * ) { return 0; }
	int MsgFunc_BuildSt( const char *, int, void * ) { return 0; }
	int MsgFunc_RandomPC( const char *, int, void * ) { return 0; }
	int MsgFunc_ServerName( const char *, int, void * ) { return 0; }
	int MsgFunc_Spectator( const char *, int, void * ) { return 0; }
	int MsgFunc_SpecFade( const char *, int, void * ) { return 0; }
	int MsgFunc_ResetFade( const char *, int, void * ) { return 0; }
	int MsgFunc_AllowSpec( const char *, int, void * ) { return 0; }

	CNoVguiPanel *m_pScoreBoard = NULL;
	CNoVguiPanel *m_pSpectatorPanel = NULL;
	void *m_StandardMenu = NULL;
};

extern TeamFortressViewport *gViewPort;

#endif // NOVGUI_H
