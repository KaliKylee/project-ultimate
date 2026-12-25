// novgui.cpp - runtime stubs for builds without VGUI1 (see novgui.h)
#include "hud.h"
#include "cl_util.h"
#include "vgui_int.h"
#include "vgui_TeamFortressViewport.h"

#if !USE_VGUI
static CVoiceStatus g_NoVoiceStatus;
CVoiceStatus *GetClientVoiceMgr() { return &g_NoVoiceStatus; }

extern "C"
{
void VGui_Startup() {}
void VGui_Shutdown() {}
void VGui_ViewportPaintBackground( int extents[4] ) {}
}
#endif
