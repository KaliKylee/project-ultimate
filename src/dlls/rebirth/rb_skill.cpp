// rb_skill.cpp - fills rbSkill at map start. A value this mod already defines in its skill data
// (same name without "sk_") wins; otherwise REBIRTH's own skill.cfg value for the level is used.
#include "rb_compat.h"
#include "skill.h"
#include "skilldata.h"
#include "rb_skill.h"

RBSkillData rbSkill;

static float RB_SkillValue( const char *name, float easy, float medium, float hard )
{
	const SkillVariable *v = g_SkillData.GetSkillVariable( name );
	if( v ) return GetSkillValue( name );
	return g_iSkillLevel == SKILL_EASY ? easy : ( g_iSkillLevel == SKILL_HARD ? hard : medium );
}

void RB_RefreshSkillData()
{
	rbSkill.agruntHealth = RB_SkillValue( "agrunt_health", 500, 500, 1000 );
	rbSkill.agruntDmgPunch = RB_SkillValue( "agrunt_dmg_punch", 10, 20, 20 );
	rbSkill.apacheHealth = RB_SkillValue( "apache_health", 1500, 2500, 4000 );
	rbSkill.barneyHealth = RB_SkillValue( "barney_health", 100, 100, 100 );
	rbSkill.zombiepoisonHealth = RB_SkillValue( "zombie_poison_health", 350, 380, 410 );
	rbSkill.zombiepoisonMelee = RB_SkillValue( "zombie_poison_melee", 25, 32, 39 );
	rbSkill.bigmommaHealthFactor = RB_SkillValue( "bigmomma_health_factor", 3, 3.5, 4 );
	rbSkill.bigmommaDmgSlash = RB_SkillValue( "bigmomma_dmg_slash", 50, 60, 70 );
	rbSkill.bigmommaDmgBlast = RB_SkillValue( "bigmomma_dmg_blast", 100, 120, 160 );
	rbSkill.bigmommaRadiusBlast = RB_SkillValue( "bigmomma_radius_blast", 250, 250, 275 );
	rbSkill.bullsquidHealth = RB_SkillValue( "bullsquid_health", 200, 300, 400 );
	rbSkill.bullsquidDmgBite = RB_SkillValue( "bullsquid_dmg_bite", 15, 25, 40 );
	rbSkill.bullsquidDmgWhip = RB_SkillValue( "bullsquid_dmg_whip", 25, 35, 35 );
	rbSkill.bullsquidDmgSpit = RB_SkillValue( "bullsquid_dmg_spit", 10, 10, 20 );
	rbSkill.gargantuaHealth = RB_SkillValue( "gargantua_health", 800, 800, 1000 );
	rbSkill.gargantuaDmgSlash = RB_SkillValue( "gargantua_dmg_slash", 10, 30, 30 );
	rbSkill.gargantuaDmgFire = RB_SkillValue( "gargantua_dmg_fire", 3, 5, 5 );
	rbSkill.gargantuaDmgStomp = RB_SkillValue( "gargantua_dmg_stomp", 50, 100, 100 );
	rbSkill.hassassinHealth = RB_SkillValue( "hassassin_health", 100, 100, 100 );
	rbSkill.headcrabHealth = RB_SkillValue( "headcrab_health", 20, 50, 50 );
	rbSkill.headcrabDmgBite = RB_SkillValue( "headcrab_dmg_bite", 5, 10, 10 );
	rbSkill.hgruntHealth = RB_SkillValue( "hgrunt_health", 100, 100, 100 );
	rbSkill.hgruntDmgKick = RB_SkillValue( "hgrunt_kick", 30, 30, 30 );
	rbSkill.hgruntShotgunPellets = RB_SkillValue( "hgrunt_pellets", 6, 8, 8 );
	rbSkill.hgruntGrenadeSpeed = RB_SkillValue( "hgrunt_gspeed", 400, 600, 700 );
	rbSkill.hGrunt_akHealth = RB_SkillValue( "hgrunt_ak_health", 0, 0, 0 );
	rbSkill.hGrunt_akDmgKick = RB_SkillValue( "hgrunt_ak_kick", 0, 0, 0 );
	rbSkill.hGrunt_akShotgunPellets = RB_SkillValue( "hgrunt_ak_pellets", 0, 0, 0 );
	rbSkill.hGrunt_akGrenadeSpeed = RB_SkillValue( "hgrunt_ak_gspeed", 0, 0, 0 );
	rbSkill.HgruntPiHealth = RB_SkillValue( "otis_health", 100, 100, 100 );
	rbSkill.houndeyeHealth = RB_SkillValue( "houndeye_health", 50, 50, 50 );
	rbSkill.houndeyeDmgBlast = RB_SkillValue( "houndeye_dmg_blast", 50, 55, 66 );
	rbSkill.slaveHealth = RB_SkillValue( "islave_health", 100, 100, 200 );
	rbSkill.slaveDmgClaw = RB_SkillValue( "islave_dmg_claw", 8, 10, 30 );
	rbSkill.slaveDmgClawrake = RB_SkillValue( "islave_dmg_clawrake", 25, 25, 50 );
	rbSkill.slaveDmgZap = RB_SkillValue( "islave_dmg_zap", 30, 30, 30 );
	rbSkill.ichthyosaurHealth = RB_SkillValue( "ichthyosaur_health", 200, 200, 400 );
	rbSkill.ichthyosaurDmgShake = RB_SkillValue( "ichthyosaur_shake", 20, 35, 50 );
	rbSkill.leechHealth = RB_SkillValue( "leech_health", 2, 2, 2 );
	rbSkill.leechDmgBite = RB_SkillValue( "leech_dmg_bite", 2, 2, 2 );
	rbSkill.controllerHealth = RB_SkillValue( "controller_health", 100, 100, 200 );
	rbSkill.controllerDmgZap = RB_SkillValue( "controller_dmgzap", 15, 25, 35 );
	rbSkill.controllerSpeedBall = RB_SkillValue( "controller_speedball", 650, 800, 1000 );
	rbSkill.controllerDmgBall = RB_SkillValue( "controller_dmgball", 3, 4, 5 );
	rbSkill.nihilanthHealth = RB_SkillValue( "nihilanth_health", 2000, 2000, 4000 );
	rbSkill.nihilanthZap = RB_SkillValue( "nihilanth_zap", 30, 30, 50 );
	rbSkill.scientistHealth = RB_SkillValue( "scientist_health", 90, 90, 100 );
	rbSkill.snarkHealth = RB_SkillValue( "snark_health", 2, 2, 2 );
	rbSkill.snarkDmgBite = RB_SkillValue( "snark_dmg_bite", 10, 10, 10 );
	rbSkill.snarkDmgPop = RB_SkillValue( "snark_dmg_pop", 5, 5, 5 );
	rbSkill.zombieHealth = RB_SkillValue( "zombie_health", 200, 300, 400 );
	rbSkill.zombieDmgOneSlash = RB_SkillValue( "zombie_dmg_one_slash", 10, 20, 40 );
	rbSkill.zombieDmgBothSlash = RB_SkillValue( "zombie_dmg_both_slash", 25, 40, 70 );
	rbSkill.pitdroneHealth = RB_SkillValue( "pit_drone_health", 400, 400, 400 );
	rbSkill.roboHealth = RB_SkillValue( "robot_health", 500, 500, 500 );
	rbSkill.strooperHealth = RB_SkillValue( "strooper_health", 600, 600, 600 );
	rbSkill.sciHit = RB_SkillValue( "scientist_crowbar_hit", 90, 100, 100 );
	rbSkill.gonomeHealth = RB_SkillValue( "gonome_health", 400, 400, 600 );
	rbSkill.gonomeDmgOneSlash = RB_SkillValue( "gonome_dmg_one_slash", 50, 50, 50 );
	rbSkill.gonomeDmgBothSlash = RB_SkillValue( "gonome_dmg_both_slash", 100, 100, 100 );
	rbSkill.turretHealth = RB_SkillValue( "turret_health", 400, 400, 400 );
	rbSkill.miniturretHealth = RB_SkillValue( "miniturret_health", 200, 200, 400 );
	rbSkill.sentryHealth = RB_SkillValue( "sentry_health", 100, 100, 200 );
	rbSkill.plrDmgCrowbar = RB_SkillValue( "plr_crowbar", 50, 50, 50 );
	rbSkill.plrDmgKnife = RB_SkillValue( "plr_knife", 25, 25, 25 );
	rbSkill.plrDmgKnifeStab = RB_SkillValue( "plr_knife_stab", 75, 75, 75 );
	rbSkill.plrDmg9MM = RB_SkillValue( "plr_9mm_bullet", 24, 24, 24 );
	rbSkill.plrDmg357 = RB_SkillValue( "plr_357_bullet", 55, 55, 55 );
	rbSkill.plrDmgMP5 = RB_SkillValue( "plr_9mmAR_bullet", 8, 8, 8 );
	rbSkill.plrDmgM16 = RB_SkillValue( "plr_M16_bullet", 18, 18, 18 );
	rbSkill.plrDmgAK74 = RB_SkillValue( "plr_AK74_bullet", 23, 23, 23 );
	rbSkill.plrDmgUZI = RB_SkillValue( "plr_UZI_bullet", 6, 6, 6 );
	rbSkill.plrDmgP90 = RB_SkillValue( "plr_p90_bullet", 6, 6, 6 );
	rbSkill.plrDmgBer92F = RB_SkillValue( "plr_ber92F_bullet", 10, 10, 10 );
	rbSkill.plrDmgGlock18 = RB_SkillValue( "plr_glock18_bullet", 7, 7, 7 );
	rbSkill.plrDmgM249 = RB_SkillValue( "plr_M249_bullet", 20, 20, 20 );
	rbSkill.plrDmgDeagle = RB_SkillValue( "plr_deagle_bullet", 35, 35, 35 );
	rbSkill.plrDmgSniper = RB_SkillValue( "plr_sniper_bullet", 65, 65, 65 );
	rbSkill.plrDmgScout = RB_SkillValue( "plr_scout_bullet", 95, 95, 95 );
	rbSkill.plrDmgUsas = RB_SkillValue( "plr_usas_buckshot", 18, 18, 18 );
	rbSkill.plrDmgFamas = RB_SkillValue( "plr_famas_bullet", 16, 16, 16 );
	rbSkill.plrDmgM82 = RB_SkillValue( "plr_M82_bullet", 95, 95, 95 );
	rbSkill.plrDmgM203Grenade = RB_SkillValue( "plr_9mmAR_grenade", 100, 100, 100 );
	rbSkill.plrDmgBuckshot = RB_SkillValue( "plr_buckshot", 20, 20, 20 );
	rbSkill.plrDmgCrossbowClient = RB_SkillValue( "plr_xbow_bolt_client", 20, 20, 20 );
	rbSkill.plrDmgCrossbowMonster = RB_SkillValue( "plr_xbow_bolt_monster", 100, 100, 100 );
	rbSkill.plrDmgRPG = RB_SkillValue( "plr_rpg", 220, 220, 220 );
	rbSkill.plrDmgGauss = RB_SkillValue( "plr_gauss", 20, 20, 20 );
	rbSkill.plrDmgEgonNarrow = RB_SkillValue( "plr_egon_narrow", 0, 0, 0 );
	rbSkill.plrDmgEgonWide = RB_SkillValue( "plr_egon_wide", 0, 0, 0 );
	rbSkill.plrDmgHandGrenade = RB_SkillValue( "plr_hand_grenade", 120, 120, 120 );
	rbSkill.plrDmgSatchel = RB_SkillValue( "plr_satchel", 150, 150, 150 );
	rbSkill.plrDmgTripmine = RB_SkillValue( "plr_tripmine", 150, 150, 150 );
	rbSkill.monDmg12MM = RB_SkillValue( "12mm_bullet", 10, 15, 25 );
	rbSkill.monDmgMP5 = RB_SkillValue( "9mmAR_bullet", 6, 8, 9 );
	rbSkill.monDmg9MM = RB_SkillValue( "9mm_bullet", 3, 5, 7 );
	rbSkill.monDmgAK = RB_SkillValue( "ak_bullet", 15, 15, 15 );
	rbSkill.monDmgM16 = RB_SkillValue( "556_bullet", 10, 15, 20 );
	rbSkill.monDmgDEAGLE = RB_SkillValue( "deagle_bullet", 25, 25, 25 );
	rbSkill.monDmgSNIPER = RB_SkillValue( "awp_bullet", 30, 40, 50 );
	rbSkill.plrDmgIRGUN = RB_SkillValue( "plr_irgun_bullet", 15, 15, 15 );
	rbSkill.monDmgHornet = RB_SkillValue( "hornet_dmg", 5, 5, 8 );
	rbSkill.suitchargerCapacity = RB_SkillValue( "suitcharger", 75, 50, 35 );
	rbSkill.batteryCapacity = RB_SkillValue( "battery", 50, 25, 15 );
	rbSkill.healthchargerCapacity = RB_SkillValue( "healthcharger", 75, 40, 25 );
	rbSkill.healthkitCapacity = RB_SkillValue( "healthkit", 50, 25, 10 );
	rbSkill.scientistHeal = RB_SkillValue( "scientist_heal", 75, 50, 25 );
	rbSkill.monHead = RB_SkillValue( "monster_head", 10, 10, 90 );
	rbSkill.monChest = RB_SkillValue( "monster_chest", 4, 2, 80 );
	rbSkill.monStomach = RB_SkillValue( "monster_stomach", 3, 1, 40 );
	rbSkill.monLeg = RB_SkillValue( "monster_leg", 1, 1, 30 );
	rbSkill.monArm = RB_SkillValue( "monster_arm", 2, 1, 20 );
	rbSkill.plrHead = RB_SkillValue( "player_head", 2, 5, 10 );
	rbSkill.plrChest = RB_SkillValue( "player_chest", 2, 3, 5 );
	rbSkill.plrStomach = RB_SkillValue( "player_stomach", 2, 3, 5 );
	rbSkill.plrLeg = RB_SkillValue( "player_leg", 1, 3, 10 );
	rbSkill.plrArm = RB_SkillValue( "player_arm", 1, 3, 5 );
}
