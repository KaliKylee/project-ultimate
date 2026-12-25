/*
bigboned_food.cpp - snack food and vending items in the style of
"The Big Boned and The Curious" (Hazard Team: FreeSlave, Paincake).

The Big Boned demo ships its game code compiled only, so these entities are
re-implemented here from the demo's maps, models, sounds and skill settings:

  item_food              - generic food pickup (default: doughnut)
  item_candybar          - candy bar pickup (kosobar), bounces when dispensed
  env_candybar_dispenser - snack machine dispenser (like env_beverage)

For the Half-Life campaign the stock soda machines (env_beverage) also drop
a snack every now and then: see "vending_snack_chance" in skill.cfg.
*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "items.h"
#include "skill.h"
#include "game.h"

//=========================================================
// item_food
//=========================================================
class CFoodItem : public CItem
{
public:
	void Spawn() override;
	void Precache() override;
	const char *DefaultModel() override { return "models/doughnut.mdl"; }
	virtual const char *DefaultEatSound() { return "items/food.wav"; }
	virtual float DefaultHeal() { return GetSkillValue( "food" ); }
	bool MyTouch( CBasePlayer *pPlayer ) override;
	int ObjectCaps() override { return ( CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_IMPULSE_USE; }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override
	{
		if( !( pev->effects & EF_NODRAW ) && pCaller && pCaller->IsPlayer() )
			TouchOrUse( pCaller );
	}
	void EXPORT FoodTouch( CBaseEntity *pOther )
	{
		if( pOther && pOther->IsPlayer() && !( pev->effects & EF_NODRAW ) )
			TouchOrUse( pOther );
	}

	const char *EatSound() { return FStringNull( pev->noise ) ? DefaultEatSound() : STRING( pev->noise ); }
};

LINK_ENTITY_TO_CLASS( item_food, CFoodItem )

void CFoodItem::Precache()
{
	PrecacheMyModel();
	PRECACHE_SOUND( EatSound() );
}

void CFoodItem::Spawn()
{
	Precache();
	SetMyModel();
	// eat by walking over it or by pressing USE on it (Big Boned style)
	pev->spawnflags &= ~( SF_ITEM_TOUCH_ONLY | SF_ITEM_USE_ONLY );
	CItem::Spawn();
	SetTouch( &CFoodItem::FoodTouch );
}

bool CFoodItem::MyTouch( CBasePlayer *pPlayer )
{
	if( pPlayer->pev->deadflag != DEAD_NO )
		return false;

	// Snacks are always eaten, even at full health (like Big Boned).
	const float flHeal = pev->health > 0 ? pev->health : DefaultHeal();
	pPlayer->TakeHealth( this, flHeal, HEAL_GENERIC );

	EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, EatSound(), 1.0f, ATTN_NORM );
	ALERT( at_aiconsole, "ate %s (%s)\n", STRING( pev->classname ), STRING( pev->model ) );
	{ extern void Ach_Event( const char * ); Ach_Event( "food" ); }
	return true;
}

//=========================================================
// item_candybar
//=========================================================
class CCandybarItem : public CFoodItem
{
public:
	void Spawn() override;
	const char *DefaultModel() override { return "models/kosobar.mdl"; }
	const char *DefaultEatSound() override { return "items/candybar.wav"; }
	float DefaultHeal() override { return GetSkillValue( "candybar" ); }
	void EXPORT BounceGibTouch( CBaseEntity *pOther );
	void EXPORT SettleThink();
};

LINK_ENTITY_TO_CLASS( item_candybar, CCandybarItem )

void CCandybarItem::Spawn()
{
	CFoodItem::Spawn();

	if( pev->velocity != g_vecZero )
	{
		// launched out of a dispenser: bounce around like a gib, then become a pickup
		pev->movetype = MOVETYPE_BOUNCE;
		pev->friction = 0.55f;
		pev->solid = SOLID_TRIGGER;
		UTIL_SetSize( pev, Vector( -4, -4, 0 ), Vector( 4, 4, 4 ) );
		pev->avelocity = Vector( RANDOM_FLOAT( -200, 200 ), RANDOM_FLOAT( -300, 300 ), 0 );
		SetTouch( &CCandybarItem::BounceGibTouch );
		SetThink( &CCandybarItem::SettleThink );
		pev->nextthink = gpGlobals->time + 0.1f;
	}
}

void CCandybarItem::BounceGibTouch( CBaseEntity *pOther )
{
	if( pOther && pOther->IsPlayer() )
		return; // still falling out of the machine: let the player see it land first

	if( pev->flags & FL_ONGROUND )
	{
		pev->velocity = pev->velocity * 0.7f;
		pev->avelocity = pev->avelocity * 0.5f;
	}
	else if( pev->velocity.Length() > 50 )
	{
		EMIT_SOUND_DYN( edict(), CHAN_BODY, "debris/flesh2.wav", 0.4f, ATTN_NORM, 0, 110 + RANDOM_LONG( 0, 20 ) );
	}
}

void CCandybarItem::SettleThink()
{
	if( ( pev->flags & FL_ONGROUND ) && pev->velocity.Length() < 10 )
	{
		pev->velocity = g_vecZero;
		pev->avelocity = g_vecZero;
		pev->angles.x = 0;
		pev->angles.z = 0;
		pev->movetype = MOVETYPE_TOSS;
		UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 16 ) );
		SetTouch( &CFoodItem::FoodTouch );
		SetThink( NULL );
		return;
	}
	pev->nextthink = gpGlobals->time + 0.1f;
}

//=========================================================
// env_candybar_dispenser - snack machine
//=========================================================
class CEnvCandybarDispenser : public CPointEntity
{
public:
	void Spawn() override;
	void Precache() override;
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
};

LINK_ENTITY_TO_CLASS( env_candybar_dispenser, CEnvCandybarDispenser )

void CEnvCandybarDispenser::Precache()
{
	UTIL_PrecacheOther( "item_candybar" );
	PRECACHE_SOUND( "debris/flesh2.wav" );
}

void CEnvCandybarDispenser::Spawn()
{
	Precache();
	pev->solid = SOLID_NOT;
	pev->effects = EF_NODRAW;
	if( pev->health <= 0 )
		pev->health = 5;
}

void CEnvCandybarDispenser::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( pev->health <= 0 )
		return;

	Vector vecForward;
	UTIL_MakeVectorsPrivate( pev->angles, vecForward, NULL, NULL );

	CBaseEntity *pBar = CBaseEntity::CreateNoSpawn( "item_candybar", pev->origin, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), edict() );
	if( pBar )
	{
		pBar->pev->velocity = vecForward * RANDOM_FLOAT( 80, 140 ) + Vector( RANDOM_FLOAT( -20, 20 ), RANDOM_FLOAT( -20, 20 ), RANDOM_FLOAT( 40, 90 ) );
		DispatchSpawn( pBar->edict() );
	}

	pev->health--;
}

//=========================================================
// Helpers for HL1 soda machines (env_beverage)
//=========================================================
cvar_t vending_snack_chance = { "vending_snack_chance", "0", FCVAR_SERVER };

// Returns true if this machine press should give a snack instead of a can
bool BigBoned_ShouldDispenseSnack()
{
	return RANDOM_FLOAT( 0.0f, 1.0f ) < vending_snack_chance.value;
}

// Drop a snack out of a soda machine at vecPos
CBaseEntity *BigBoned_DispenseSnack( CBaseEntity *pMachine, const Vector &vecPos )
{
	static const char *s_pSnacks[] = { "item_candybar", "item_candybar", "item_food" };
	const char *pszClass = s_pSnacks[RANDOM_LONG( 0, 2 )];

	CBaseEntity *pSnack = CBaseEntity::CreateNoSpawn( pszClass, vecPos, pMachine->pev->angles, pMachine->edict() );
	if( !pSnack )
		return NULL;

	if( FClassnameIs( pSnack->pev, "item_candybar" ) )
	{
		Vector vecForward;
		UTIL_MakeVectorsPrivate( pMachine->pev->angles, vecForward, NULL, NULL );
		pSnack->pev->velocity = vecForward * RANDOM_FLOAT( 40, 80 ) + Vector( 0, 0, 30 );
	}

	DispatchSpawn( pSnack->edict() );
	return pSnack;
}

//=========================================================
// Snack drops: dead Black Mesa staff / soldiers and broken crates
//=========================================================
cvar_t food_drop_chance  = { "food_drop_chance", "0.25", FCVAR_SERVER };
cvar_t food_crate_chance = { "food_crate_chance", "0.2", FCVAR_SERVER };

void Food_RegisterCvars()
{
	CVAR_REGISTER( &vending_snack_chance );
	CVAR_REGISTER( &food_drop_chance );
	CVAR_REGISTER( &food_crate_chance );
}

static const struct { const char *model; const char *sound; int heal; } s_Snacks[] =
{
	{ "models/doughnut.mdl", "items/food.wav", 10 },
	{ "models/banana.mdl",   "items/food.wav", 8 },
	{ "models/pepper.mdl",   "items/food.wav", 5 },
	{ "models/qmeal.mdl",    "items/food.wav", 20 },
	{ "models/mug.mdl",      "items/sodacan.wav", 8 },
};

void Food_Precache()
{
	for( size_t i = 0; i < sizeof( s_Snacks ) / sizeof( s_Snacks[0] ); i++ )
	{
		PRECACHE_MODEL( s_Snacks[i].model );
		PRECACHE_SOUND( s_Snacks[i].sound );
	}
	UTIL_PrecacheOther( "item_candybar" );
	UTIL_PrecacheOther( "item_food" );
	PRECACHE_SOUND( "items/sodacan.wav" );
}

CBaseEntity *Food_SpawnRandom( const Vector &vecPos, edict_t *pOwner )
{
	CBaseEntity *pFood;
	const int n = sizeof( s_Snacks ) / sizeof( s_Snacks[0] );
	const int pick = RANDOM_LONG( 0, n );
	if( pick == n )
	{
		pFood = CBaseEntity::CreateNoSpawn( "item_candybar", vecPos, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), pOwner );
		if( !pFood ) return NULL;
	}
	else
	{
		pFood = CBaseEntity::CreateNoSpawn( "item_food", vecPos, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), pOwner );
		if( !pFood ) return NULL;
		pFood->pev->model = MAKE_STRING( s_Snacks[pick].model );
		pFood->pev->noise = MAKE_STRING( s_Snacks[pick].sound );
		pFood->pev->health = s_Snacks[pick].heal;
	}
	pFood->pev->velocity = Vector( RANDOM_FLOAT( -60, 60 ), RANDOM_FLOAT( -60, 60 ), RANDOM_FLOAT( 80, 140 ) );
	DispatchSpawn( pFood->edict() );
	if( pFood->pev->movetype != MOVETYPE_BOUNCE )
	{
		pFood->pev->movetype = MOVETYPE_TOSS;
		pFood->pev->velocity = Vector( RANDOM_FLOAT( -60, 60 ), RANDOM_FLOAT( -60, 60 ), RANDOM_FLOAT( 80, 140 ) );
	}
	return pFood;
}

void Food_MonsterDrop( CBaseEntity *pMonster )
{
	if( RANDOM_FLOAT( 0, 1 ) >= food_drop_chance.value )
		return;
	static const char *s_Classes[] = { "monster_scientist", "monster_barney", "monster_human_grunt", "monster_sitting_scientist", "monster_otis", "monster_construction", "monster_scientist_female", "monster_sitting_scientist_female" };
	for( size_t i = 0; i < sizeof( s_Classes ) / sizeof( s_Classes[0] ); i++ )
	{
		if( FClassnameIs( pMonster->pev, s_Classes[i] ) )
		{
			Food_SpawnRandom( pMonster->Center() + Vector( 0, 0, 8 ), NULL );
			return;
		}
	}
}

void Food_CrateDrop( CBaseEntity *pCrate, bool bWooden )
{
	if( !bWooden )
		return;
	const Vector size = pCrate->pev->size;
	if( size.x < 24 || size.y < 24 || size.z < 24 )
		return;
	if( RANDOM_FLOAT( 0, 1 ) >= food_crate_chance.value )
		return;
	Food_SpawnRandom( pCrate->Center(), NULL );
}

//=========================================================
// env_snack_machine - makes Half-Life's snack machines (texture generic89a)
// work: press USE on the machine while its light is green and a candy bar
// drops out of the delivery slot. The machines' positions come from
// features/snack_machines.cfg (generated from the original maps).
//=========================================================
#include "effects.h"
#include <vector>
#include <string>

struct SnackMachineSpot { Vector light, tray, normal; };
static std::vector<SnackMachineSpot> g_SnackSpots;

class CSnackMachine : public CPointEntity
{
public:
	void Spawn() override;
	void Precache() override;
	int ObjectCaps() override { return ( CPointEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_IMPULSE_USE; }
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value ) override;
	void EXPORT DropThink();
	void UpdateLight();

	int Save( CSave &save ) override;
	int Restore( CRestore &restore ) override;
	static TYPEDESCRIPTION m_SaveData[];

	int m_iStock;
	Vector m_vecTray;
	Vector m_vecNormal;
	Vector m_vecLight;
	float m_flNextUse;
	EHANDLE m_hLight;
};
LINK_ENTITY_TO_CLASS( env_snack_machine, CSnackMachine )

TYPEDESCRIPTION CSnackMachine::m_SaveData[] =
{
	DEFINE_FIELD( CSnackMachine, m_iStock, FIELD_INTEGER ),
	DEFINE_FIELD( CSnackMachine, m_vecTray, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( CSnackMachine, m_vecNormal, FIELD_VECTOR ),
	DEFINE_FIELD( CSnackMachine, m_vecLight, FIELD_POSITION_VECTOR ),
	DEFINE_FIELD( CSnackMachine, m_flNextUse, FIELD_TIME ),
	DEFINE_FIELD( CSnackMachine, m_hLight, FIELD_EHANDLE ),
};
IMPLEMENT_SAVERESTORE( CSnackMachine, CPointEntity )

void CSnackMachine::Precache()
{
	UTIL_PrecacheOther( "item_candybar" );
	PRECACHE_MODEL( "sprites/glow01.spr" );
	PRECACHE_SOUND( "buttons/blip1.wav" );
	PRECACHE_SOUND( "buttons/button10.wav" );
	PRECACHE_SOUND( "items/coin_use1.wav" );
}

void CSnackMachine::Spawn()
{
	Precache();
	// a thin invisible solid slab over the machine's front, so looking at the
	// machine and pressing USE hits it directly
	pev->solid = SOLID_BBOX;
	pev->movetype = MOVETYPE_NONE;
	pev->effects = EF_NODRAW;
	const bool alongX = fabs( m_vecNormal.x ) > fabs( m_vecNormal.y );
	const float bottom = m_vecTray.z - 14.0f - pev->origin.z;
	const float top = m_vecLight.z + 26.0f - pev->origin.z;
	if( alongX )
		UTIL_SetSize( pev, Vector( -1, -22, bottom ), Vector( 1, 22, top ) );
	else
		UTIL_SetSize( pev, Vector( -22, -1, bottom ), Vector( 22, 1, top ) );
	UTIL_SetOrigin( pev, pev->origin );
	if( m_iStock <= 0 )
		m_iStock = 5;
	UpdateLight();
}

void CSnackMachine::UpdateLight()
{
	CBaseEntity *pLight = m_hLight;
	if( !pLight )
	{
		CSprite *pSprite = CSprite::SpriteCreate( "sprites/glow01.spr", m_vecLight );
		if( !pSprite )
			return;
		pSprite->SetTransparency( kRenderGlow, 0, 255, 0, 255, kRenderFxNoDissipation );
		pSprite->SetScale( 0.12f );
		m_hLight = pSprite;
		pLight = pSprite;
	}
	// green while there's candy in it, red when it's empty
	pLight->pev->rendercolor = m_iStock > 0 ? Vector( 0, 255, 0 ) : Vector( 255, 0, 0 );
}

void CSnackMachine::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if( gpGlobals->time < m_flNextUse )
		return;
	m_flNextUse = gpGlobals->time + 1.0f;

	if( m_iStock <= 0 )
	{
		EMIT_SOUND( edict(), CHAN_ITEM, "buttons/button10.wav", 1.0f, ATTN_NORM );
		return;
	}

	EMIT_SOUND( edict(), CHAN_ITEM, "buttons/blip1.wav", 1.0f, ATTN_NORM );
	ALERT( at_aiconsole, "snack machine used, stock %d\n", m_iStock );
	m_iStock--;
	UpdateLight();
	SetThink( &CSnackMachine::DropThink );
	pev->nextthink = gpGlobals->time + 0.6f;
}

void CSnackMachine::DropThink()
{
	SetThink( NULL );
	EMIT_SOUND( edict(), CHAN_BODY, "items/coin_use1.wav", 0.8f, ATTN_NORM );
	CBaseEntity *pBar = CBaseEntity::CreateNoSpawn( "item_candybar", m_vecTray, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), NULL );
	if( pBar )
	{
		// drops out of the delivery slot onto the floor right in front of it
		pBar->pev->velocity = m_vecNormal * RANDOM_FLOAT( 35, 55 ) + Vector( 0, 0, 15 );
		DispatchSpawn( pBar->edict() );
		ALERT( at_aiconsole, "candy at %.0f %.0f %.0f\n", pBar->pev->origin.x, pBar->pev->origin.y, pBar->pev->origin.z );
	}
}

static void LoadSnackSpots()
{
	g_SnackSpots.clear();
	int length = 0;
	char *pFile = (char *)LOAD_FILE_FOR_ME( "features/snack_machines.cfg", &length );
	if( !pFile )
		return;
	std::string text( pFile, length );
	FREE_FILE( pFile );
	const char *map = STRING( gpGlobals->mapname );
	size_t pos = 0;
	while( pos < text.size() )
	{
		size_t end = text.find( '\n', pos );
		if( end == std::string::npos ) end = text.size();
		std::string line = text.substr( pos, end - pos );
		pos = end + 1;
		char name[64];
		SnackMachineSpot s;
		if( sscanf( line.c_str(), "%63s %f %f %f %f %f %f %f %f %f", name,
			&s.light.x, &s.light.y, &s.light.z, &s.tray.x, &s.tray.y, &s.tray.z, &s.normal.x, &s.normal.y, &s.normal.z ) == 10
			&& !stricmp( name, map ) )
			g_SnackSpots.push_back( s );
	}
}

// world precache: remember this map's machines and precache what they need
void SnackMachines_Precache()
{
	LoadSnackSpots();
	if( !g_SnackSpots.empty() )
		UTIL_PrecacheOther( "env_snack_machine" );
}

// server activate: create the machines unless a save game already has them
void SnackMachines_Create()
{
	ALERT( at_aiconsole, "snack machines for %s: %d\n", STRING( gpGlobals->mapname ), (int)g_SnackSpots.size() );
	if( g_SnackSpots.empty() || UTIL_FindEntityByClassname( NULL, "env_snack_machine" ) )
		return;
	for( size_t i = 0; i < g_SnackSpots.size(); i++ )
	{
		const SnackMachineSpot &s = g_SnackSpots[i];
		Vector use = s.tray + s.normal * 1.5f; // just in front of the machine's face
		CSnackMachine *pMachine = (CSnackMachine *)CBaseEntity::CreateNoSpawn( "env_snack_machine", use, g_vecZero, NULL );
		if( !pMachine )
			continue;
		pMachine->m_vecTray = s.tray + s.normal * 8;
		pMachine->m_vecNormal = s.normal;
		pMachine->m_vecLight = s.light;
		DispatchSpawn( pMachine->edict() );
	}
}
