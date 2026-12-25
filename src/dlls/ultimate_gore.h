#pragma once
class CBaseEntity;
class CBaseMonster;
extern cvar_t gore_enable, gore_gib_stick;
void Gore_RegisterCvars();
void Gore_Precache();
void Gore_NoteDamage( CBaseEntity *pVictim, float flDamage, int bitsDamageType, entvars_t *pevAttacker = NULL );
bool Gore_ShouldGib( CBaseMonster *pMonster, int iGib, bool bDefault );
int Gore_GibCount( int iDefault );
float Gore_GibLife();
void Gore_Burst( CBaseMonster *pMonster );
bool Gore_HeadshotKill( CBaseMonster *pMonster );
void Gore_FixLivingHead( CBaseMonster *pMonster );
