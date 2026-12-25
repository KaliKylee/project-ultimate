/*
 * Project: Ultimate - health and armor upgrades.
 *
 *   item_healthupgrade  max health +20 (20% of the normal 100), up to 200; fills your health
 *   item_armorupgrade   max armor (HEV battery capacity) +20, up to 200; fills your armor
 *                       (needs the HEV suit, like a battery)
 *
 * Five of each are placed in the campaign: on a fresh level start, the item_healthkit /
 * item_battery at the spots in g_upgradeSpots turns into an upgrade (ultimate_upgrades.cpp
 * Ult_UpgradeReplace, called from CItem::Spawn). Restored levels keep what was picked up.
 * A pulsing green / blue glow (ult_upgrade_glow) over them sets them apart from normal kits
 * and batteries.
 * Level designers can also place item_healthupgrade / item_armorupgrade directly.
 */
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "player.h"
#include "items.h"
#include "gamerules.h"

#define ULT_UPGRADE_STEP	20
#define ULT_UPGRADE_MAX		200

// a soft coloured glow that pulses over the upgrade and goes away with it
class CUltUpgradeGlow : public CBaseEntity
{
public:
	void Spawn() override
	{
		PRECACHE_MODEL( "sprites/glow01.spr" );
		SET_MODEL( ENT( pev ), "sprites/glow01.spr" );
		pev->movetype = MOVETYPE_NONE;
		pev->solid = SOLID_NOT;
		pev->rendermode = kRenderGlow;
		pev->renderfx = kRenderFxNoDissipation;
		pev->renderamt = 160;
		pev->scale = 0.6f;
		SetThink( &CUltUpgradeGlow::GlowThink );
		pev->nextthink = gpGlobals->time + 0.05f;
	}
	int ObjectCaps() override { return CBaseEntity::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void EXPORT GlowThink()
	{
		CBaseEntity *o = pev->owner ? CBaseEntity::Instance( pev->owner ) : NULL;
		if( !o || FBitSet( o->pev->effects, EF_NODRAW ))
		{
			UTIL_Remove( this );
			return;
		}
		UTIL_SetOrigin( pev, o->pev->origin + Vector( 0, 0, 10 ));
		pev->renderamt = 190 + 60 * sinf( gpGlobals->time * 3.0f );
		pev->nextthink = gpGlobals->time + 0.05f;
	}
};
LINK_ENTITY_TO_CLASS( ult_upgrade_glow, CUltUpgradeGlow )

static void UpgradeLook( CBaseEntity *item, int r, int g, int b )
{
	CBaseEntity *glow = CBaseEntity::Create( "ult_upgrade_glow", item->pev->origin + Vector( 0, 0, 10 ), g_vecZero, item->edict() );
	if( glow )
		glow->pev->rendercolor = Vector( r, g, b );
}

class CItemHealthUpgrade : public CItem
{
public:
	void Spawn() override
	{
		Precache();
		SET_MODEL( ENT( pev ), "models/w_medkit.mdl" );
		CItem::Spawn();
		UpgradeLook( this, 40, 255, 60 );
	}
	void Precache() override
	{
		PRECACHE_MODEL( "models/w_medkit.mdl" );
		PRECACHE_MODEL( "sprites/glow01.spr" );
		PRECACHE_SOUND( "items/smallmedkit1.wav" );
		PRECACHE_SOUND( "items/suitchargeok1.wav" );
	}
	bool MyTouch( CBasePlayer *pPlayer ) override
	{
		if( pPlayer->pev->max_health >= ULT_UPGRADE_MAX )
			return false;	// stays for later (no use to you now)
		const int newMax = Q_min( (int)pPlayer->pev->max_health + ULT_UPGRADE_STEP, ULT_UPGRADE_MAX );
		pPlayer->SetMaxHealth( newMax );
		pPlayer->pev->health = newMax;
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "items/smallmedkit1.wav", 1, ATTN_NORM );
		EMIT_SOUND( pPlayer->edict(), CHAN_STATIC, "items/suitchargeok1.wav", 0.8f, ATTN_NORM );
		char msg[64];
		snprintf( msg, sizeof( msg ), "HEALTH UPGRADE\nMax health %d", newMax );
		UTIL_ShowMessage( msg, pPlayer );
		NotifyPickup( pPlayer, pev->classname );
		return true;
	}
};
LINK_ENTITY_TO_CLASS( item_healthupgrade, CItemHealthUpgrade )

class CItemArmorUpgrade : public CItem
{
public:
	void Spawn() override
	{
		Precache();
		SET_MODEL( ENT( pev ), "models/w_battery.mdl" );
		CItem::Spawn();
		UpgradeLook( this, 60, 140, 255 );
	}
	void Precache() override
	{
		PRECACHE_MODEL( "models/w_battery.mdl" );
		PRECACHE_MODEL( "sprites/glow01.spr" );
		PRECACHE_SOUND( "items/gunpickup2.wav" );
		PRECACHE_SOUND( "items/suitchargeok1.wav" );
	}
	bool MyTouch( CBasePlayer *pPlayer ) override
	{
		if( !pPlayer->HasSuit() || pPlayer->MaxArmor() >= ULT_UPGRADE_MAX )
			return false;
		const int newMax = Q_min( pPlayer->MaxArmor() + ULT_UPGRADE_STEP, ULT_UPGRADE_MAX );
		pPlayer->SetMaxArmor( newMax );
		pPlayer->pev->armorvalue = newMax;
		EMIT_SOUND( pPlayer->edict(), CHAN_ITEM, "items/gunpickup2.wav", 1, ATTN_NORM );
		EMIT_SOUND( pPlayer->edict(), CHAN_STATIC, "items/suitchargeok1.wav", 0.8f, ATTN_NORM );
		char msg[64];
		snprintf( msg, sizeof( msg ), "ARMOR UPGRADE\nMax armor %d", newMax );
		UTIL_ShowMessage( msg, pPlayer );
		NotifyPickup( pPlayer, pev->classname );
		return true;
	}
};
LINK_ENTITY_TO_CLASS( item_armorupgrade, CItemArmorUpgrade )

// where the campaign's upgrades are: an item_healthkit / item_battery of the level at this
// spot becomes the upgrade (spread over the game: about one of each per two chapters)
static const struct { const char *map; const char *from; float x, y, z; const char *to; } g_upgradeSpots[] =
{
	{ "c1a1c", "item_battery",   -1205,  -267, -2712, "item_armorupgrade" },	// Unforeseen Consequences
	{ "c1a2d", "item_healthkit",   262, -2332,  -537, "item_healthupgrade" },	// Office Complex
	{ "c1a4j", "item_healthkit",   963, -1852,    59, "item_healthupgrade" },	// Blast Pit
	{ "c2a2a", "item_battery",      40, -1460,    16, "item_armorupgrade" },	// On A Rail
	{ "c2a2e", "item_healthkit",  1920,  2036,  -628, "item_healthupgrade" },	// On A Rail
	{ "c2a4e", "item_battery",   -3328,   872,    40, "item_armorupgrade" },	// Questionable Ethics
	{ "c2a5g", "item_healthkit",  1075,  1504, -1360, "item_healthupgrade" },	// Surface Tension
	{ "c3a1a", "item_battery",   -2596,   316,   228, "item_armorupgrade" },	// Forget About Freeman
	{ "c3a2a", "item_healthkit", -2428,   382,    24, "item_healthupgrade" },	// Lambda Core
	{ "c4a1b", "item_battery",    -296, -1228,   416, "item_armorupgrade" },	// Xen
};

// CItem::Spawn (a fresh level only - restored entities don't spawn again): true if this item
// was replaced by an upgrade and must be removed
bool Ult_UpgradeReplace( CBaseEntity *pItem )
{
	if( !pItem || pItem->pev->owner )	// dropped from a crate / monster: never
		return false;
	const char *map = STRING( gpGlobals->mapname );
	for( const auto &s : g_upgradeSpots )
	{
		if( stricmp( map, s.map ) || !FClassnameIs( pItem->pev, s.from ))
			continue;
		if( ( pItem->pev->origin - Vector( s.x, s.y, s.z )).Length() > 2.0f )
			continue;
		CBaseEntity *u = CBaseEntity::Create( (char *)s.to, pItem->pev->origin, pItem->pev->angles, NULL );
		if( u )
			ALERT( at_aiconsole, "upgrade: %s at %.0f %.0f %.0f\n", s.to, s.x, s.y, s.z );
		return u != NULL;
	}
	return false;
}

// dev: ult_upgrades - prints your max health / armor
void Ult_UpgradesCmd()
{
	CBaseEntity *pl = UTIL_PlayerByIndex( 1 );
	if( pl && pl->IsPlayer() )
		ALERT( at_console, "upgrades: health %.0f / %.0f, armor %.0f / %d\n", pl->pev->health, pl->pev->max_health, pl->pev->armorvalue, ( (CBasePlayer *)pl )->MaxArmor() );
}

// A level change without a landmark (c5a1 -> anticlimax, after refusing the G-Man) makes a
// new player at 100 / 100. The game DLL stays loaded across it, so the upgraded maximums are
// kept here and given back when the player spawns on that map - full, as Anti-Climax
// starts you. (Normal level changes keep the player, and the upgrades with it.)
static int s_keepHealth, s_keepArmor;
static char s_keepMap[64];

void Ult_KeepUpgrades( CBasePlayer *pPlayer, const char *nextMap )
{
	s_keepMap[0] = 0;
	if( !pPlayer || !nextMap )
		return;
	s_keepHealth = (int)pPlayer->pev->max_health;
	s_keepArmor = pPlayer->MaxArmor();
	strncpy( s_keepMap, nextMap, sizeof( s_keepMap ) - 1 );
	s_keepMap[sizeof( s_keepMap ) - 1] = 0;
}

void Ult_RestoreUpgrades( CBasePlayer *pPlayer )
{
	if( !s_keepMap[0] || stricmp( s_keepMap, STRING( gpGlobals->mapname )))
		return;
	s_keepMap[0] = 0;
	if( s_keepHealth > pPlayer->pev->max_health )
	{
		pPlayer->SetMaxHealth( Q_min( s_keepHealth, ULT_UPGRADE_MAX ));
		pPlayer->pev->health = pPlayer->pev->max_health;
	}
	if( s_keepArmor > pPlayer->MaxArmor())
	{
		pPlayer->SetMaxArmor( Q_min( s_keepArmor, ULT_UPGRADE_MAX ), false );
		pPlayer->pev->armorvalue = pPlayer->MaxArmor();
	}
	ALERT( at_aiconsole, "upgrades kept: health %.0f, max armor %d\n", pPlayer->pev->max_health, pPlayer->MaxArmor());
}
