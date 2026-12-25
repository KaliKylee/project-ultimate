/*
rb_weapon.h - adapter that lets REBIRTH's (old SDK) weapons run on this SDK's weapon system.

REBIRTH weapons fill an old-style ItemInfo (ammo names, max ammo, clip size, weight) and do
their own PrimaryAttack/Reload/Deploy. CRBWeapon turns that into this SDK's ItemInfo,
WeaponParameters and weapon id, and maps REBIRTH's ammo names to this mod's ammo types
(this mod already uses 29 of the 31 ammo slots, and REBIRTH's calibres exist here).
REBIRTH weapons run on the server only (no client prediction), so their events go to the
local player too. A REBIRTH weapon is only enabled when its model is installed.
*/
#pragma once
#include "weapons.h"
#include "player.h"
#include "weapon_ids.h"
#include "ammunition.h"

namespace rb {

struct RBItemInfo
{
	int iSlot;
	int iPosition;
	const char *pszAmmo1;
	int iMaxAmmo1;
	const char *pszAmmo2;
	int iMaxAmmo2;
	const char *pszName;
	int iMaxClip;
	int iId;
	int iFlags;
	int iWeight;
	const char *weaponName;
};

// REBIRTH ammo name -> this mod's ammo type
const char *RB_AmmoName( const char *rebirthAmmo );
// true when the file exists in the game (REBIRTH content installed)
bool RB_FileExists( const char *path );

class CRBWeapon : public CBasePlayerWeapon
{
public:
	virtual int RBGetItemInfo( RBItemInfo *p ) = 0;
	// a model the weapon can't work without (checked once per map)
	virtual const char *RBRequiredModel() const = 0;

	bool GetItemInfo( ItemInfo *p ) override
	{
		RBItemInfo r = {};
		RBGetItemInfo( &r );
		p->iSlot = r.iSlot;
		p->iPosition = r.iPosition;
		p->pszAmmo1 = RB_AmmoName( r.pszAmmo1 );
		p->pszAmmo2 = RB_AmmoName( r.pszAmmo2 );
		p->pszName = pev ? STRING( pev->classname ) : NULL;
		p->iId = WeaponId();
		p->iFlags = r.iFlags;
		return true;
	}
	WeaponParameters GetDefaultParameters() const override
	{
		RBItemInfo r = {};
		const_cast<CRBWeapon *>( this )->RBGetItemInfo( &r );
		WeaponParameters params;
		params.maxClip = r.iMaxClip;
		if( const char *a = RB_AmmoName( r.pszAmmo1 )) params.ammoName = a;
		if( const char *a = RB_AmmoName( r.pszAmmo2 )) params.secondaryAmmoName = a;
		params.priority = r.iWeight;
		params.fire.fireType = WeaponParameters::Fire::NATIVE;
		return params;
	}
	bool IsEnabledInMod() override
	{
		return RB_FileExists( RBRequiredModel() );
	}
	bool UseDecrement() override { return false; }

	// REBIRTH's additions to CBasePlayerWeapon
	int m_iPlayEmptySound;
	int m_iClientWeaponState;
	int m_fDefaultAnim;
	int m_fFireMode;
	int m_fCrosshairOff;
	int m_fCanUseFlashlight;
	float m_flTimeUpdate;
	int m_iChargeLevel;
	int m_iOverloadLevel;
	float m_flStartThrow;
	float m_flReleaseThrow;
	float m_flPumpTime;
	CBaseEntity *m_pSpot_unused;
};
typedef CLaserSpot CLaserSpotTEST; // REBIRTH's test laser spot = this SDK's laser spot
#define WEAPON_SVD WEAPON_RB_M82
#define PLAYER_RELOAD PLAYER_ATTACK1 // REBIRTH's reload body animation; this SDK's player has none

// REBIRTH ammo pickups give their ammo in AddAmmo themselves
class CRBAmmo : public CBasePlayerAmmo
{
public:
	int DefaultAmount() override { return 0; }
	const char *AmmoName() override { return NULL; }
};

// old SDK FireBulletsPlayer( cShots, src, dir, spread, dist, iBulletType, iTracerFreq, iDamage, pevAttacker, shared_rand )
Vector RB_FireBulletsPlayer( CBaseEntity *pShooter, unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq = 4, int iDamage = 0, entvars_t *pevAttacker = NULL, int shared_rand = 0 );

}
