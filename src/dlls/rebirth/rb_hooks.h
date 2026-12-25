// rb_hooks.h - where this SDK's player/client code calls the ported ArrangeMode: REBIRTH code.
// Each hook does nothing unless a REBIRTH entity or command is in use.
#pragma once
class CBasePlayer;
namespace rb {
bool RB_PlayerUse( CBasePlayer *pPlayer );          // get into a REBIRTH car
bool RB_PlayerPostThink( CBasePlayer *pPlayer );    // radar, rain, driving; true while driving
bool RB_PlayerInCar( CBasePlayer *pPlayer );
void RB_PlayerSpawn( CBasePlayer *pPlayer );
bool RB_ClientCommand( CBasePlayer *pPlayer, const char *pcmd );
}
