// rb_gibs.h - REBIRTH's gib helpers (REBIRTH added them to CGib in monsters.h)
#pragma once
#include "monsters.h"
namespace rb {
class CRBGib : public CGib
{
public:
	static void HgruntArmGib( entvars_t *pevVictim );
	static void RobotGibs( entvars_t *pevVictim, int cGibs, int human );
	static void ShockTrooperGibs( entvars_t *pevVictim, int cGibs, int human );
	static void PitDroneGibs( entvars_t *pevVictim, int cGibs, int human );
	static void HoundeyeGibs( entvars_t *pevVictim, int cGibs, int human );
	static void ZoBodyGibs( entvars_t *pevVictim );
	static void ZoLegsGibs( entvars_t *pevVictim, int cGibs, int human );
	static void HgruntHeadGibs( entvars_t *pevVictim );
	static void IslaveGibs( entvars_t *pevVictim );
	static void IslaveArmGibs( entvars_t *pevVictim, int cGibs, int human );
	static void IslaveLegGibs( entvars_t *pevVictim, int cGibs, int human );
	static void RobotHeadGib( entvars_t *pevVictim );
	static void RobotArmGibs( entvars_t *pevVictim, int cGibs, int human );
	static void RobotLegGibs( entvars_t *pevVictim, int cGibs, int human );
};
}
