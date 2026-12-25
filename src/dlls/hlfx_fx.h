// hlfx_fx.h - explosion additions in the spirit of Half-Life FX (hlfx_fx.cpp)
#pragma once
#define HLFX_NOSHAKE		1
#define HLFX_NOPARTICLES	2
#define HLFX_NOSMOKE		4
#define HLFX_NOFIRE			8
void HLFX_RegisterCvars();
void HLFX_Precache();
// embers, smoke column, shake and fire left burning; magnitude ~ damage
void HLFX_Explosion( const Vector &vecOrigin, const Vector &vecNormal, float flMagnitude, int flags, edict_t *pOwner );
