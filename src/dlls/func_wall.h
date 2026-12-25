// func_wall.h - CFuncWall, moved out of bmodels.cpp so the ArrangeMode: REBIRTH
// brush entities (rebirth/rb_entities.cpp) can derive from it.
#pragma once
#ifndef FUNC_WALL_H
#define FUNC_WALL_H

class CFuncWall : public CBaseEntity
{
public:
	void Spawn() override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;

	// Bmodels don't go across transitions
	int ObjectCaps() override { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

#endif
