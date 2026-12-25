// rb_client.h - ArrangeMode: REBIRTH client entry points (rb_client.cpp), called from hud.cpp
// and tri.cpp.
#pragma once
void RB_HudInit();          // CHud::Init
void RB_HudVidInit();       // CHud::VidInit (map start)
void RB_HudReset();         // CHud::MsgFunc_ResetHUD / InitHUD
void RB_HudShutdown();      // CHud::~CHud
void RB_DrawNormal();       // HUD_DrawNormalTriangles
void RB_DrawTransparent();  // HUD_DrawTransparentTriangles
