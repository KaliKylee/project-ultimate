// rb_grenade.h - REBIRTH's grenade additions (REBIRTH added these to CGrenade in weapons.h):
// cluster, flashbang, smoke, C4/semtex, Czech/Combine grenades, "sfera" energy ball.
#pragma once
#include "ggrenade.h"

namespace rb {

class CRBGrenade : public CGrenade
{
public:
	static CRBGrenade *ShootTimedCluster( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	static CRBGrenade *ShootFragment( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	void EXPORT ClusterTumbleThink();
	void EXPORT ClusterDetonate( CBaseEntity *pOther );

	static CRBGrenade *FlashShootTimed( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	void EXPORT FlashTumbleThink();

	static CRBGrenade *ShootTimedPlayer( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, CBasePlayer *pPlayer );
	void RestoreVol();

	static CRBGrenade *ShootTimedSmoke( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	static CRBGrenade *ShootSmokeFragment( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	void EXPORT SmokeTumbleThink();
	void EXPORT SmokeDetonate();
	void SmokeGren( TraceResult *pTrace );
	static CRBGrenade *ShootFlashbang( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	static CRBGrenade *ShootTimedCz( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	static CRBGrenade *ShootTimedCombine( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );

	void Flash( TraceResult *pTrace );
	static CRBGrenade *ShootC4( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );

	static CRBGrenade *ShootSfera( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time );
	void SferaExplode( TraceResult *pTrace );
	void SferaBounceSound();

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	bool m_bIsFlashbang;
	bool m_bIsSfera;
	bool m_bIsSmoke;
	bool m_bIsCombineGrenade;
	bool m_bIsSemtex;
	bool m_bSemtexInWorld;
	int b_iNextPipSound;
};

}
