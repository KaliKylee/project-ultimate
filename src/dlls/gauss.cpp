/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
*	
*	This product contains software technology licensed from Id 
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc. 
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "weapons.h"
#include "player.h"
#include "shake.h"
#if !CLIENT_DLL
#include "common_soundscripts.h"
#include "game.h"
#include "gamerules.h"
#include "soundent.h"
#endif

#define	GAUSS_PRIMARY_CHARGE_VOLUME	256// how loud gauss is while charging
#define GAUSS_PRIMARY_FIRE_VOLUME	450// how loud gauss is when discharged

class CGauss : public CConfigurableWeapon
{
public:
#if !CLIENT_DLL
	int		Save( CSave &save ) override;
	int		Restore( CRestore &restore ) override;
	static	TYPEDESCRIPTION m_SaveData[];
#endif
	void Precache() override;
	int WeaponId() const override { return WEAPON_GAUSS; }
	bool GetItemInfo(ItemInfo *p) override;
	WeaponParameters GetDefaultParameters() const override;

	bool Deploy() override;
	void Holster() override;

	void PrimaryAttack() override;
	void SecondaryAttack() override;
	void WeaponIdle() override;

	void StartFire();
	void Fire( Vector vecOrigSrc, Vector vecDirShooting, float flDamage );
	float GetFullChargeTime();
	int m_iBalls;
	int m_iGlow;
	int m_iBeam;
	int m_iSoundState; // don't save this

	// was this weapon just fired primary or secondary?
	// we need to know so we can pick the right set of effects.
	bool m_fPrimaryFire;

	void GetWeaponData(weapon_data_t& data) override;
	void SetWeaponData(const weapon_data_t& data) override;

private:
	void SendStopEvent(bool sendToHost);

	unsigned short m_usGaussFire;
	unsigned short m_usGaussSpin;
};

LINK_WEAPON_TO_CLASS( weapon_gauss, CGauss )

#if !CLIENT_DLL
TYPEDESCRIPTION	CGauss::m_SaveData[] =
{
	DEFINE_FIELD( CGauss, m_fInAttack, FIELD_INTEGER ),
	//DEFINE_FIELD( CGauss, m_flStartCharge, FIELD_TIME ),
	//DEFINE_FIELD( CGauss, m_flPlayAftershock, FIELD_TIME ),
	//DEFINE_FIELD( CGauss, m_flNextAmmoBurn, FIELD_TIME ),
	DEFINE_FIELD( CGauss, m_fPrimaryFire, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CGauss, CConfigurableWeapon )
#endif

float CGauss::GetFullChargeTime()
{
	if( bIsMultiplayer() )
	{
		return 1.5f;
	}

	return 4.0f;
}

#if CLIENT_DLL
extern int g_irunninggausspred;
#endif

void CGauss::Precache()
{
	CConfigurableWeapon::Precache();

	PRECACHE_SOUND( "weapons/gauss2.wav" );
	PRECACHE_SOUND( "weapons/lightgun_ray1.wav" );
	PRECACHE_SOUND( "weapons/lightgun_charge.wav" );
	PRECACHE_SOUND( "weapons/common_hand1.wav" );
	PRECACHE_SOUND( "items/deploy_lightgun.wav" );
	PRECACHE_MODEL( "sprites/lightbeam.spr" );
	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "weapons/electro5.wav" );
	PRECACHE_SOUND( "weapons/electro6.wav" );
	PRECACHE_SOUND( "ambience/pulsemachine.wav" );

	m_iGlow = PRECACHE_MODEL( "sprites/hotglow.spr" );
	m_iBalls = PRECACHE_MODEL( "sprites/hotglow.spr" );
	m_iBeam = PRECACHE_MODEL( "sprites/smoke.spr" );

	m_usGaussFire = PRECACHE_EVENT( 1, "events/gauss.sc" );
	m_usGaussSpin = PRECACHE_EVENT( 1, "events/gaussspin.sc" );
}

bool CGauss::GetItemInfo( ItemInfo *p )
{
	p->iSlot = 3;
	p->iPosition = 1;

	return true;
}

WeaponParameters CGauss::GetDefaultParameters() const
{
	// Delta Particles "light gun": one charge in the gun, a single powerful
	// ray that pierces through enemies, recharge (reload) after every shot.
	WeaponParameters params;

	params.initialAmmoAmount = 5;
	params.maxClip = 1;
	params.ammoName = "uranium";

	params.worldModel = "models/w_gauss.mdl";
	params.viewModel = "models/v_gauss.mdl";
	params.playerModel = "models/p_gauss.mdl";
	params.playerAnimExt = "gauss";
	params.priority = 20;

	params.deploy.animIndex = GAUSS_DRAW;

	params.idleAnims.main = WeaponParameters::IdleAnimArray{
		WeaponParameters::IdleAnim{GAUSS_IDLE, 0.66f, FloatRange(10.0f, 15.0f)},
		WeaponParameters::IdleAnim{GAUSS_IDLE2, 0.34f, FloatRange(10.0f, 15.0f)},
	};

	params.reload.animIndex = WeaponParameters::ReloadAnimArray{ WeaponParameters::ReloadAnim(GAUSS_SPIN) };
	params.reload.duration = 1.5f;

	params.fire.anims = {GAUSS_FIRE};
	params.fire.cycleTime = 1.0f;
	params.fire.allowUnderwater = false;
	params.fire.ammoPerFire = 1;

	params.fire.weaponVolume = GAUSS_PRIMARY_FIRE_VOLUME;
	params.fire.clientPunchPitch = -3;

	params.secondaryFireType = SecondaryFireType::DISABLED;

	params.dropAmmo.classname = "ammo_gaussclip";

	return std::move(params);
}

bool CGauss::Deploy()
{
	m_pPlayer->m_flPlayAftershock = 0.0;
	return PerformDeploy();
}

void CGauss::Holster()
{
	SendStopEvent(true);

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5f;

	SendWeaponAnim( GAUSS_HOLSTER );
	m_fInAttack = 0;
}

void CGauss::PrimaryAttack()
{
	const WeaponParameters& params = MyParameters();

	// don't fire underwater
	if (!params.fire.allowUnderwater.Get(false) && m_pPlayer->pev->waterlevel == WL_Eyes)
	{
		PlayEmptySound(false);
		m_flNextSecondaryAttack = m_flNextPrimaryAttack = GetNextAttackDelay( 0.15f );
		return;
	}

	if( m_iClip <= 0 )
	{
		PlayEmptySound(false);
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.5f );
		return;
	}

	m_iClip--;
	m_fPrimaryFire = true;
	m_fInAttack = 0;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	const Vector vecAiming = gpGlobals->v_forward;
	const Vector vecSrc = m_pPlayer->GetGunPosition();

	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

#if CLIENT_DLL
	const float flDamage = 200.0f;
#else
	const float flDamage = GetSkillValue("plr_gauss");
#endif
	m_pPlayer->m_iWeaponVolume = GAUSS_PRIMARY_FIRE_VOLUME;

	PLAYBACK_EVENT_FULL( FEV_NOTHOST, m_pPlayer->edict(), m_usGaussFire, 0.0f, m_pPlayer->pev->origin, m_pPlayer->pev->angles, flDamage, 0.0, 0, 0, 1, 0 );

#if !CLIENT_DLL
	// the ray pierces through up to 10 bodies, stops at the world
	Vector vecStart = vecSrc;
	const Vector vecEnd = vecSrc + vecAiming * 8192.0f;
	edict_t *pentIgnore = m_pPlayer->edict();
	TraceResult tr;
	for( int hits = 0; hits < 10; hits++ )
	{
		UTIL_TraceLine( vecStart, vecEnd, dont_ignore_monsters, pentIgnore, &tr );
		if( tr.fAllSolid || tr.flFraction >= 1.0f )
			break;
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		if( !pEntity || !pEntity->pev->takedamage )
			break;
		ClearMultiDamage();
		pEntity->ApplyTraceAttack( m_pPlayer->pev, m_pPlayer->pev, DamageInfo{flDamage, DMG_ENERGYBEAM}, vecAiming, &tr );
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
		if( pEntity->IsBSPModel() )
			break; // breakables / doors stop the ray
		pentIgnore = pEntity->edict();
		vecStart = tr.vecEndPos + vecAiming;
	}
#endif

	m_flNextPrimaryAttack = GetNextAttackDelay( params.fire.cycleTime.Get(false) );
	m_flNextSecondaryAttack = m_flNextPrimaryAttack;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 1.1f;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0f;

	if( m_iClip <= 0 && m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] <= 0 )
		{
#if !CLIENT_DLL
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", 0 );
#endif
	}
}

void CGauss::SecondaryAttack()
{
	// Delta Particles' light gun has no alternate fire
}

//=========================================================
// StartFire- since all of this code has to run and then 
// call Fire(), it was easier at this point to rip it out 
// of weaponidle() and make its own function then to try to
// merge this into Fire(), which has some identical variable names 
//=========================================================
void CGauss::StartFire()
{
	float flDamage;

	if( m_pPlayer->m_flStartCharge > gpGlobals->time )
		m_pPlayer->m_flStartCharge = gpGlobals->time;
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecAiming = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition(); // + gpGlobals->v_up * -8 + gpGlobals->v_right * 8;



	if( m_fPrimaryFire )
	{
		// fixed damage on primary attack
#if CLIENT_DLL
		flDamage = 20.0f;
#else
		flDamage = GetSkillValue("plr_gauss");
#endif
	}
	else
	{
#if CLIENT_DLL
		const float maxDamage = 200.0f;
#else
		const float maxDamage = GetSkillValue("plr_gauss_maxspin");
#endif
		if( gpGlobals->time - m_pPlayer->m_flStartCharge > GetFullChargeTime() )
		{
			flDamage = maxDamage;
		}
		else
		{
			flDamage = maxDamage * ( ( gpGlobals->time - m_pPlayer->m_flStartCharge ) / GetFullChargeTime() );
		}
	}

	if( m_fInAttack != 3 )
	{
		//ALERT( at_console, "Time:%f Damage:%f\n", gpGlobals->time - m_pPlayer->m_flStartCharge, flDamage );
#if !CLIENT_DLL
		float flZVel = m_pPlayer->pev->velocity.z;

		if( !m_fPrimaryFire )
		{
			m_pPlayer->pev->velocity = m_pPlayer->pev->velocity - gpGlobals->v_forward * flDamage * 5.0f;
		}

		if( !g_pGameRules->IsMultiplayer() )
		{
			// in deathmatch, gauss can pop you up into the air. Not in single play.
			m_pPlayer->pev->velocity.z = flZVel;
		}
#endif
		// player "shoot" animation
		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	}

	// time until aftershock 'static discharge' sound
	m_pPlayer->m_flPlayAftershock = gpGlobals->time + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0.3f, 0.8f );

	Fire( vecSrc, vecAiming, flDamage );
}

void CGauss::Fire( Vector vecOrigSrc, Vector vecDir, float flDamage )
{
	const WeaponParameters& params = MyParameters();

	m_pPlayer->m_iWeaponVolume = params.fire.weaponVolume.Get(false);
	TraceResult tr, beam_tr;
#if !CLIENT_DLL
	Vector vecSrc = vecOrigSrc;
	Vector vecDest = vecSrc + vecDir * 8192.0f;
	edict_t	*pentIgnore;
	float flMaxFrac = 1.0f;
	int nTotal = 0;
	int fHasPunched = 0;
	int fFirstBeam = 1;
	int nMaxHits = 10;

	pentIgnore = ENT( m_pPlayer->pev );
#else
	if( m_fPrimaryFire == false )
		 g_irunninggausspred = true;
#endif	
	// The main firing event is sent unreliably so it won't be delayed.
	PLAYBACK_EVENT_FULL( FEV_NOTHOST, m_pPlayer->edict(), m_usGaussFire, 0.0f, m_pPlayer->pev->origin, m_pPlayer->pev->angles, flDamage, 0.0, 0, 0, m_fPrimaryFire ? 1 : 0, 0 );

	SendStopEvent(false);

	/*ALERT( at_console, "%f %f %f\n%f %f %f\n", 
		vecSrc.x, vecSrc.y, vecSrc.z, 
		vecDest.x, vecDest.y, vecDest.z );*/

	//ALERT( at_console, "%f %f\n", tr.flFraction, flMaxFrac );

#if !CLIENT_DLL
	while( flDamage > 10 && nMaxHits > 0 )
	{
		nMaxHits--;

		// ALERT( at_console, "." );
		UTIL_TraceLine( vecSrc, vecDest, dont_ignore_monsters, pentIgnore, &tr );

		if( tr.fAllSolid )
			break;

		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

		if( pEntity == NULL )
			break;

		if( fFirstBeam )
		{
			m_pPlayer->pev->effects |= EF_MUZZLEFLASH;
			fFirstBeam = 0;

			nTotal += 26;
		}

		if( pEntity->pev->takedamage )
		{
			if( pEntity->pev == m_pPlayer->pev )
				tr.iHitgroup = 0;

			pEntity->ApplyTraceAttack( m_pPlayer->pev, m_pPlayer->pev, DamageInfo{flDamage, DMG_BULLET}, vecDir, &tr );
		}

		if( pEntity->ReflectGauss() )
		{
			float n;

			pentIgnore = NULL;

			n = -DotProduct( tr.vecPlaneNormal, vecDir );

			if( n < 0.5f ) // 60 degrees
			{
				// ALERT( at_console, "reflect %f\n", n );
				// reflect
				Vector r;

				r = 2.0 * tr.vecPlaneNormal * n + vecDir;
				flMaxFrac = flMaxFrac - tr.flFraction;
				vecDir = r;
				vecSrc = tr.vecEndPos + vecDir * 8.0f;
				vecDest = vecSrc + vecDir * 8192.0f;

				// explode a bit
				RadiusDamage( tr.vecEndPos, pev, m_pPlayer->pev, RadiusDamageInfo(DamageInfo{flDamage * n, DMG_BLAST}) );

				nTotal += 34;

				// lose energy
				if( n == 0.0f ) n = 0.1f;
				flDamage = flDamage * ( 1.0f - n );
			}
			else
			{
				nTotal += 13;

				// limit it to one hole punch
				if( fHasPunched )
					break;
				fHasPunched = 1;

				// try punching through wall if secondary attack (primary is incapable of breaking through)
				if( !m_fPrimaryFire )
				{
					UTIL_TraceLine( tr.vecEndPos + vecDir * 8, vecDest, dont_ignore_monsters, pentIgnore, &beam_tr );
					if( !beam_tr.fAllSolid )
					{
						// trace backwards to find exit point
						UTIL_TraceLine( beam_tr.vecEndPos, tr.vecEndPos, dont_ignore_monsters, pentIgnore, &beam_tr );

						n = ( beam_tr.vecEndPos - tr.vecEndPos ).Length();

						if( n < flDamage )
						{
							if( n == 0.0f )
								n = 1.0f;
							flDamage -= n;

							// ALERT( at_console, "punch %f\n", n );
							nTotal += 21;

							// exit blast damage
							//m_pPlayer->RadiusDamage( beam_tr.vecEndPos + vecDir * 8, pev, m_pPlayer->pev, flDamage, CLASS_NONE, DMG_BLAST );
							const float damage_radius = flDamage * GetSkillValue("plr_gauss_radius_factor");

							::RadiusDamage( beam_tr.vecEndPos + vecDir * 8, pev, m_pPlayer->pev, RadiusDamageInfo(DamageInfo{flDamage, DMG_BLAST}, damage_radius) );

							InsertAISound( bits_SOUND_COMBAT, pev->origin, NORMAL_EXPLOSION_VOLUME, 3.0f );

							nTotal += 53;

							vecSrc = beam_tr.vecEndPos + vecDir;
						}
						else if( !selfgauss.value )
						{
							flDamage = 0;
						}
					}
					else
					{
						 //ALERT( at_console, "blocked %f\n", n );
						flDamage = 0;
					}
				}
				else
				{
					//ALERT( at_console, "blocked solid\n" );

					flDamage = 0;
				}

			}
		}
		else
		{
			vecSrc = tr.vecEndPos + vecDir;
			pentIgnore = ENT( pEntity->pev );
		}
	}
#endif
	// ALERT( at_console, "%d bytes\n", nTotal );
}

void CGauss::WeaponIdle()
{
	ResetEmptySound();

	// play aftershock static discharge
	if( m_pPlayer->m_flPlayAftershock && m_pPlayer->m_flPlayAftershock < gpGlobals->time )
	{
		switch( RANDOM_LONG( 0, 3 ) )
		{
		case 0:
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/electro4.wav", RANDOM_FLOAT( 0.7f, 0.8f ), ATTN_NORM );
			break;
		case 1:
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/electro5.wav", RANDOM_FLOAT( 0.7f, 0.8f ), ATTN_NORM );
			break;
		case 2:
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/electro6.wav", RANDOM_FLOAT( 0.7f, 0.8f ), ATTN_NORM );
			break;
		case 3:
			break; // no sound
		}
		m_pPlayer->m_flPlayAftershock = 0.0f;
	}

	if( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if( m_fInAttack != 0 )
	{
		StartFire();
		m_fInAttack = 0;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 2.0f;
	}
	else
	{
		SendIdleAnimation();
	}
}

void CGauss::GetWeaponData(weapon_data_t& data)
{
	data.iuser2 = m_fInAttack;
}

void CGauss::SetWeaponData(const weapon_data_t& data)
{
	m_fInAttack = data.iuser2;
}

void CGauss::SendStopEvent(bool sendToHost)
{
	// This reliable event is used to stop the spinning sound
	// It's delayed by a fraction of second to make sure it is delayed by 1 frame on the client
	// It's sent reliably anyway, which could lead to other delays

	int flags = FEV_RELIABLE | FEV_GLOBAL;

	if (!sendToHost)
	{
		flags |= FEV_NOTHOST;
	}

	PLAYBACK_EVENT_FULL(flags, m_pPlayer->edict(), m_usGaussFire, 0.01f, m_pPlayer->pev->origin, m_pPlayer->pev->angles, 0.0, 0.0, 0, 0, 0, 1);
}
