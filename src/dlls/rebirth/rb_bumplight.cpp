// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_bumplight.cpp - ArrangeMode: REBIRTH bump-map light (light_bump) (ported from REBIRTH bumplight.cpp).
*/
#include "rb_compat.h"
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "animation.h"
#include "squadmonster.h"
#include "talkmonster.h"
#include "weapons.h"
#include "soundent.h"
#include "effects.h"
#include "customentity.h"
#include "decals.h"
#include "player.h"
#include "skill.h"
#include "gamerules.h"
#include "scripted.h"
#include "defaultai.h"
#include "basemonster.h"
#include "game.h"
#include "saverestore.h"
#include "explode.h"
#include "func_break.h"
#include "ggrenade.h"
#include "combat.h"
#include "rb_gibs.h"
#include "rb_grenade.h"
#include "rb_bullet.h"

// globals of this SDK used by the REBIRTH code
extern int gmsgBumpLight;

namespace rb {




// ---- inlined REBIRTH header bumplight.h ----
#ifndef _INC_BUMPLIGHT_H
#define _INC_BUMPLIGHT_H

#define BUMPLIGHT_SPAWNFLAG_START_OFF (1<<0)

class CBumpLight : public CPointEntity
{
public:
	CBumpLight();

	virtual void	KeyValue( KeyValueData* pkvd ); 
	virtual void	Spawn();
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	void EXPORT CreateOnClient();

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	
	static	TYPEDESCRIPTION m_SaveData[];

private:
	float m_fStrength, m_fRadius;
	Vector m_vColour;
	bool m_bEnabled;
	char m_szMovewithEnt[64];
	bool m_bMovewith;
	int m_iStyle;
};

#endif



LINK_ENTITY_TO_CLASS( light_bump, CBumpLight );

TYPEDESCRIPTION	CBumpLight::m_SaveData[] = 
{
	DEFINE_FIELD( CBumpLight, m_fStrength, FIELD_FLOAT ),
	DEFINE_FIELD( CBumpLight, m_fRadius, FIELD_FLOAT ),
	DEFINE_FIELD( CBumpLight, m_vColour, FIELD_VECTOR ),
	DEFINE_FIELD( CBumpLight, m_bEnabled, FIELD_BOOLEAN ),
	DEFINE_ARRAY( CBumpLight, m_szMovewithEnt, FIELD_CHARACTER, 64 ),
	DEFINE_FIELD( CBumpLight, m_bMovewith, FIELD_BOOLEAN ),
	DEFINE_FIELD( CBumpLight, m_iStyle, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE(CBumpLight, CPointEntity);

CBumpLight::CBumpLight() : CPointEntity()
{
	m_bMovewith = false;
	memset(m_szMovewithEnt, 0, 64);
	m_bEnabled = true;
	m_iStyle = 0;
}

//
// Cache user-entity-field values until spawn is called.
//
void CBumpLight :: KeyValue( KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "radius"))
	{
		m_fRadius = (float)atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "strength"))
	{
		m_fStrength = (float)atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "movewith"))
	{
		memcpy(m_szMovewithEnt, pkvd->szValue, strlen(pkvd->szValue));
		m_bMovewith = true;
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "appearance"))
	{
		m_iStyle = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
	{
		CPointEntity::KeyValue( pkvd );
	}
}

void CBumpLight :: Spawn()
{	
	if (pev->spawnflags & BUMPLIGHT_SPAWNFLAG_START_OFF)
		m_bEnabled = false;
}

void CBumpLight :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	m_bEnabled = !m_bEnabled;

	MESSAGE_BEGIN(MSG_ALL, gmsgBumpLight);

	WRITE_BYTE(1);
	WRITE_STRING(STRING(pev->targetname));
	WRITE_BYTE(m_bEnabled ? 1 : 0);

	MESSAGE_END();
}

void CBumpLight::CreateOnClient()
{
	MESSAGE_BEGIN(MSG_ALL, gmsgBumpLight);

	WRITE_BYTE(0);

	WRITE_STRING(STRING(pev->targetname));

	WRITE_COORD(pev->origin.x);
	WRITE_COORD(pev->origin.y);
	WRITE_COORD(pev->origin.z);

	WRITE_COORD(m_fRadius);
	WRITE_COORD(m_fStrength);

	WRITE_BYTE((unsigned char)pev->rendercolor.x);
	WRITE_BYTE((unsigned char)pev->rendercolor.y);
	WRITE_BYTE((unsigned char)pev->rendercolor.z);

	WRITE_BYTE(m_iStyle);

	WRITE_BYTE(m_bEnabled ? 1 : 0);

	if (m_bMovewith)
	{
		edict_t *pFind; 
		pFind = FIND_ENTITY_BY_TARGETNAME( NULL, m_szMovewithEnt );

		if (!FNullEnt(pFind))
		{
			WRITE_SHORT(ENTINDEX(pFind));

			WRITE_BYTE(1);

			WRITE_COORD(VARS(pFind)->origin.x);
			WRITE_COORD(VARS(pFind)->origin.y);
			WRITE_COORD(VARS(pFind)->origin.z);

			WRITE_ANGLE(VARS(pFind)->angles.x);
			WRITE_ANGLE(VARS(pFind)->angles.y);
			WRITE_ANGLE(VARS(pFind)->angles.z);
		}
		else
		{
			WRITE_SHORT(-1);
		}
	}
	else
	{
		WRITE_SHORT(-1);
	}

	MESSAGE_END();

	SetThink(NULL);
}
} // namespace rb
