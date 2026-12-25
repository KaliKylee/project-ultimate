// trinity.h - server side of the Trinity renderer (ported from Spirinity /
// halflife-planckepoch into Featureful).
#pragma once
#ifndef SERVER_TRINITY_H
#define SERVER_TRINITY_H

#include "trinity_defs.h"

class CBasePlayer;
class CBaseEntity;

extern int gmsgTrFog;
extern int gmsgLightStyle;
extern int gmsgCreateDecal;
extern int gmsgStudioDecal;
extern int gmsgSkyMark_Sky;
extern int gmsgSkyMark_World;
extern int gmsgCreateDLight;
extern int gmsgFreeEnt;
extern int gmsgTrParticle;
extern int gmsgPPGray;
extern int gmsgViewmodelSkin;

void Trinity_LinkUserMessages();

// Decals / particles rendered by the Trinity client
void UTIL_CustomDecal( const TraceResult *pTrace, const char *name, int persistent = 0 );
void UTIL_CustomDecalAt( const Vector &pos, const Vector &normal, const char *name, int persistent = 0, edict_t *pTo = nullptr );
void UTIL_StudioDecal( const Vector &normal, const Vector &position, const char *name, int entindex );
void UTIL_Particle( const char *szName, const Vector &vecOrigin, const Vector &vDirection, int iType );

// Light styles: the Trinity client draws its own lightmaps, so every style
// change made on the server is mirrored to it.
void Trinity_LightStyle( int style, const char *pattern );
void Trinity_ResetLightStyles();

// Tell the client about entity removal (water/mirror caches keyed by entity)
void Trinity_FreeEntity( CBaseEntity *pEntity );

// Called from CBasePlayer::UpdateClientData when the HUD is (re)initialised:
// resends fog, light styles, static decals, particle systems...
void Trinity_SendInitMessages( CBasePlayer *pPlayer );

#endif // SERVER_TRINITY_H
