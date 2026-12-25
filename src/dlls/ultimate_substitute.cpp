/*
ultimate_substitute.cpp - map entity substitution for Half-Life: Ultimate.

The Half-Life campaign maps only place the original weapons. Delta Particles
adds guns of its own (.44 Desert Eagle, SMG, Barrett M82A1, pipe wrench) and
those can't be placed without editing every map. Instead, while a map's
entities are being spawned, entities listed in
features/ultimate_substitutions.cfg may be swapped for another classname:

    // classname           replacement          chance (0..1)
    weapon_9mmhandgun      weapon_eagle         0.25

Only map-placed entities are affected (not weapons given by code, dropped by
monsters, or restored from a save game).
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

#include <string>
#include <vector>

struct SubstitutionRule
{
	std::string from;
	std::string to;
	float chance;
	std::string map; // empty: every map
};

static std::vector<SubstitutionRule> g_substitutionRules;
static bool g_bLoadingMapEntities = false;
static bool g_bSubstituting = false;

static void LoadSubstitutionRules()
{
	g_substitutionRules.clear();

	int length = 0;
	char *pFile = (char *)LOAD_FILE_FOR_ME( "features/ultimate_substitutions.cfg", &length );
	if( !pFile )
		return;

	std::string text( pFile, length );
	FREE_FILE( pFile );

	size_t pos = 0;
	while( pos < text.size() )
	{
		size_t end = text.find( '\n', pos );
		if( end == std::string::npos )
			end = text.size();
		std::string line = text.substr( pos, end - pos );
		pos = end + 1;

		size_t comment = line.find( "//" );
		if( comment != std::string::npos )
			line.erase( comment );

		char from[64], to[64], map[64] = "";
		float chance = 1.0f;
		const int n = sscanf( line.c_str(), "%63s %63s %f %63s", from, to, &chance, map );
		if( n >= 2 )
		{
			SubstitutionRule rule;
			rule.from = from;
			rule.to = to;
			rule.chance = n >= 3 ? chance : 1.0f;
			rule.map = n >= 4 ? map : "";
			g_substitutionRules.push_back( rule );
		}
	}

	ALERT( at_aiconsole, "Loaded %d entity substitution rules\n", (int)g_substitutionRules.size() );
}

// Called when the world entity spawns (start of map entity loading)
void Ultimate_BeginMapEntities()
{
	LoadSubstitutionRules();
	extern void SnackMachines_Precache(); SnackMachines_Precache();
	g_bLoadingMapEntities = true;
}

// Called from ServerActivate (all map entities have been spawned)
void Ultimate_EndMapEntities()
{
	g_bLoadingMapEntities = false;
	extern void SnackMachines_Create(); SnackMachines_Create();
}

// Returns true if the entity was replaced (caller must delete the original)
bool Ultimate_TrySubstitute( CBaseEntity *pEntity )
{
	if( !g_bLoadingMapEntities || g_bSubstituting || !pEntity || g_substitutionRules.empty() )
		return false;

	// only free-standing, map placed entities
	if( !FNullEnt( pEntity->pev->owner ) )
		return false;

	const char *pszClassname = STRING( pEntity->pev->classname );
	for( size_t i = 0; i < g_substitutionRules.size(); i++ )
	{
		const SubstitutionRule &rule = g_substitutionRules[i];
		if( rule.from != pszClassname )
			continue;
		if( !rule.map.empty() && stricmp( rule.map.c_str(), STRING( gpGlobals->mapname ) ) )
			continue;

		if( RANDOM_FLOAT( 0.0f, 1.0f ) >= rule.chance )
			continue;
		if( rule.to == "keep" ) // "keep": this map keeps the original (later rules skipped)
			return false;

		g_bSubstituting = true;
		CBaseEntity *pNew = CBaseEntity::CreateNoSpawn( rule.to.c_str(), pEntity->pev->origin, pEntity->pev->angles, NULL );
		if( pNew )
		{
			pNew->pev->targetname = pEntity->pev->targetname;
			pNew->pev->target = pEntity->pev->target;
			pNew->pev->spawnflags = pEntity->pev->spawnflags;
			pNew->pev->globalname = pEntity->pev->globalname;
			if( DispatchSpawn( pNew->edict() ) == -1 )
			{
				REMOVE_ENTITY( pNew->edict() );
				pNew = NULL;
			}
		}
		g_bSubstituting = false;

		if( pNew )
		{
			ALERT( at_aiconsole, "Substituted %s with %s\n", pszClassname, rule.to.c_str() );
			return true;
		}
		return false; // replacement failed (e.g. disabled in featureful_weapons.cfg): keep the original
	}
	return false;
}
