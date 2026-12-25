// Half-Life: Ultimate - entities needed by Half-Life: Anti-Climax (by Hezus),
// which the Ultimate campaign continues into when the G-Man's offer is refused.

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "skill.h"
#include "game.h"

// trigger_difficulty (by Admer456): fires its target only on the chosen skill.
// skill 1..3 = Easy/Medium/Hard, 4..6 = NOT Easy/Medium/Hard
class CTriggerDifficulty : public CBaseDelay
{
public:
	void KeyValue( KeyValueData *pkvd ) override
	{
		if( FStrEq( pkvd->szKeyName, "skill" ) || FStrEq( pkvd->szKeyName, "m_iSkill" ) )
		{
			m_iSkill = atoi( pkvd->szValue );
			pkvd->fHandled = true;
		}
		else
			CBaseDelay::KeyValue( pkvd );
	}
	void Spawn() override
	{
		pev->solid = SOLID_NOT;
		pev->movetype = MOVETYPE_NONE;
	}
	int ObjectCaps() override { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		const int iSkill = g_iSkillLevel;
		bool bFire;
		if( m_iSkill >= 4 && m_iSkill <= 6 )
			bFire = iSkill != m_iSkill - 3;
		else
			bFire = iSkill == m_iSkill;
		if( bFire )
			SUB_UseTargets( pActivator, USE_TOGGLE, 0 );
	}
	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int m_iSkill = 1;
};

LINK_ENTITY_TO_CLASS( trigger_difficulty, CTriggerDifficulty )

TYPEDESCRIPTION CTriggerDifficulty::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerDifficulty, m_iSkill, FIELD_INTEGER ),
};
IMPLEMENT_SAVERESTORE( CTriggerDifficulty, CBaseDelay )
