// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_combat.cpp - REBIRTH's extra shooting code (REBIRTH combat.cpp): bullets that go
through thin walls, the infrared gun's bullets (both with REBIRTH's particle impacts)
and REBIRTH's monster melee trace.
*/
#include "rb_compat.h"
#include "player.h"
#include "weapons.h"
#include "soundent.h"
#include "decals.h"
#include "func_break.h"
#include "gamerules.h"

namespace rb {

CBaseEntity* CRBMonsterShooter::CheckTraceHullAttack( float flDist, int iDamage, int iDmgType )
{
	TraceResult tr;

	if (IsPlayer())
		UTIL_MakeVectors( pev->angles );
	else
		UTIL_MakeAimVectors( pev->angles );

	Vector vecStart = pev->origin;
	vecStart.z += pev->size.z * 0.5;
	Vector vecEnd = vecStart + (gpGlobals->v_forward * flDist );

	UTIL_TraceHull( vecStart, vecEnd, dont_ignore_monsters, head_hull, ENT(pev), &tr );
	
	if ( tr.pHit )
	{
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

		if ( iDamage > 0 )
		{
			pEntity->TakeDamage( pev, pev, DamageInfo( iDamage, iDmgType ) );
		}

		return pEntity;
	}

	return NULL;
}

Vector CRBShooter::FireBulletsThroughWalls ( unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq, int iDamage, entvars_t *pevAttacker, int shared_rand )
{
// Variables que necesitaremos mas tarde
static int tracerCount;
TraceResult tr,beam_tr;
Vector vecRight = gpGlobals->v_right;
Vector vecUp = gpGlobals->v_up;
float x, y, z;

if ( pevAttacker == NULL )
 pevAttacker = pev;  // Si el atacante es nulo, pasa a ser esta entidad

ClearMultiDamage();


for ( unsigned int iShot = 1; iShot <= cShots; iShot++ ) // Repetimos el siguiente bucle de instrucciones para cada bala
{
 // AÃ±adimos el vector gaussiano para desviar las balas
 x = UTIL_SharedRandomFloat( shared_rand + iShot, -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + ( 1 + iShot ) , -0.5, 0.5 );
 y = UTIL_SharedRandomFloat( shared_rand + ( 2 + iShot ), -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + ( 3 + iShot ), -0.5, 0.5 );
 z = x * x + y * y;

 Vector vecDir = vecDirShooting +
     x * vecSpread.x * vecRight +
     y * vecSpread.y * vecUp;
 Vector vecEnd;

 vecEnd = vecSrc + vecDir * flDistance;
 // Se interpone algo entre el origen y el destino del disparo?
 UTIL_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, ENT(pev), &tr);
 
 if (tr.flFraction != 1.0) // Hemos tocado algo
 {
  CBaseEntity *pEntity = CBaseEntity::Instance(tr.pHit);

//////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////
		bool b_CanMakeParticles = TRUE;

		if ( pEntity->IsBSPModel() )
		{
			char chTextureType;
			char szbuffer[64];//64
			const char *pTextureName;
			float rgfl1[3];
			float rgfl2[3];
			float fattn = ATTN_NORM;

			chTextureType = 0;

			if (pEntity && pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE)
				// hit body
				chTextureType = CHAR_TEX_FLESH;
			else
			{
				vecSrc.CopyToArray(rgfl1);
				vecEnd.CopyToArray(rgfl2);

				if (pEntity)
					pTextureName = TRACE_TEXTURE( ENT(pEntity->pev), rgfl1, rgfl2 );
				else
					pTextureName = TRACE_TEXTURE( ENT(0), rgfl1, rgfl2 );
					
				if ( pTextureName )
				{
					if (*pTextureName == '-' || *pTextureName == '+')
						pTextureName += 2;

					if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ')
						pTextureName++;
					strcpy(szbuffer, pTextureName);
					szbuffer[CBTEXTURENAMEMAX - 1] = 0;
					chTextureType = TEXTURETYPE_Find(szbuffer);	
				
					if (*pTextureName == 'null')
					{
						b_CanMakeParticles = FALSE;
					}
				}
			}

			if ( FClassnameIs(pEntity->pev, "func_collision"))
			{
				b_CanMakeParticles = FALSE;
			}

			float flVolume = RANDOM_FLOAT ( 0.7 , 1.0 );//random volume range

			if ( CVAR_GET_FLOAT( "r_paintball" ) == 0 )
			if ( CVAR_GET_FLOAT( "cl_wallpuff" ) >= 1 )
			{			
				if ( !FNullEnt(tr.pHit) && VARS(tr.pHit)->rendermode != 0)
				{
					//the decal it's going to put in a solid. We only can see the decal only on
					//glass brushes because the decals cant be placed at a transparent texture
					//UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
					//EDIT: there is some problems, so put it down

					if (VARS(tr.pHit)->playerclass == 1)
					{//this is a really really glass, so make sounds
						UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
				
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
					}
				}
				else
				{
					if (chTextureType == CHAR_TEX_METAL)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
					
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_VENT)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
					
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_COMPUTER)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
	
						UTIL_Sparks( tr.vecEndPos );

						switch ( RANDOM_LONG(0,1) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "buttons/spark5.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "buttons/spark6.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
										
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_WOOD)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_WOOD1 + RANDOM_LONG(0,2));						
					}
					else if (chTextureType == CHAR_TEX_BLUE)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_RED)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_YELLOW)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}				
					else if (chTextureType == CHAR_TEX_BLACK)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_SNOW)
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));							
					}
					else if (chTextureType == CHAR_TEX_DIRT)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_WOOD1 + RANDOM_LONG(0,2));
					}
									
					else if (chTextureType == CHAR_TEX_TILE)		
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}	
					
					if (b_CanMakeParticles)
					{
						MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
							WRITE_SHORT(0);
							WRITE_BYTE(0);
							WRITE_COORD( tr.vecEndPos.x );
							WRITE_COORD( tr.vecEndPos.y );
							WRITE_COORD( tr.vecEndPos.z );
							WRITE_COORD( 0 );
							WRITE_COORD( 0 );
							WRITE_COORD( 0 );
							if (chTextureType == CHAR_TEX_BLUE)		
							WRITE_SHORT(iDefaultHitBlue);
							else if (chTextureType == CHAR_TEX_RED)		
							WRITE_SHORT(iDefaultHitRed);
							else if (chTextureType == CHAR_TEX_YELLOW)		
							WRITE_SHORT(iDefaultHitYellow);
							else if (chTextureType == CHAR_TEX_BLACK)		
							WRITE_SHORT(iDefaultHitBlack);
							else if (chTextureType == CHAR_TEX_DIRT)		
							WRITE_SHORT(iDefaultHitGreen);
							else if (chTextureType == CHAR_TEX_WOOD)
							WRITE_SHORT(iDefaultHitWood1);
							else
							{	
								if ( RANDOM_LONG(0,99) < 40 )// 39.6 % of chance
								WRITE_SHORT(iDefaultWallSmokeLong);
								else
								WRITE_SHORT(iDefaultWallSmoke);
							}
						MESSAGE_END();
					}
				}//eo cvar check
			}//eo bsp check
		}//eo tr.fraction
//////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////
  if ( iDamage )
  {
   // Si el daÃ±o a realizar es mayor que 0, hacemos daÃ±o a la entidad disparada
   pEntity->TraceAttack( pev, pevAttacker, DamageInfo( iDamage, DMG_BULLET | DMG_NEVERGIB ), vecDir, &tr );
   
   RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
   RB_DecalGunshot( &tr, iBulletType );
  } 
  // Pintamos los agujeros de bala para cada tipo de bala disponible
  else switch(iBulletType)
  {
  default:

case BULLET_PLAYER_MP5:		
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgMP5, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_M16:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM16, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_AK74:
	
	/*
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, tr.vecEndPos );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( tr.vecEndPos.x );
	WRITE_COORD( tr.vecEndPos.y );
	WRITE_COORD( tr.vecEndPos.z );
	WRITE_SHORT( g_sModelIndexFireball );
	WRITE_BYTE( 5 ); // scale
	WRITE_BYTE( 15 ); // framerate
	WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	::RadiusDamage( tr.vecEndPos, pev, pev, 50, 128, CLASS_NONE, DMG_BLAST );
	
	UTIL_DecalTrace( &tr, DECAL_SMALLSCORCH1 + RANDOM_LONG(0,2) );
	*/

pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgAK74, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_DEAGLE:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgDeagle, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_SNIPER:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgSniper, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_M82:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM82, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_SCOUT:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgScout, DMG_BULLET ), vecDir, &tr ); break;

case BULLET_PLAYER_FAMAS:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgFamas, DMG_BULLET ), vecDir, &tr );  break;

case BULLET_PLAYER_M249:
pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM249, DMG_BULLET ), vecDir, &tr ); break;
		
  case BULLET_PLAYER_9MM:  
   pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmg9MM, DMG_BULLET ), vecDir, &tr ); 
   break;

  case BULLET_PLAYER_BUCKSHOT:
   pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgBuckshot, DMG_BULLET | DMG_SHOTGUN ), vecDir, &tr ); 
   break;
  
  case BULLET_PLAYER_357: 
   pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmg357, DMG_BULLET ), vecDir, &tr ); 
   break;

  case BULLET_NONE: // Golpe de Crowbar
   pEntity->TraceAttack( pev, pevAttacker, DamageInfo( 50, DMG_CLUB ), vecDir, &tr );
   RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);

   if ( !FNullEnt(tr.pHit) && VARS(tr.pHit)->rendermode != 0)
   {
    UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
   }

   break;
  }
 }
 // Hacemos otra comprobacion, en este caso 8 unidades hacia delante; la distancia maxima de pared que atraviesan los disparos
 UTIL_TraceLine( tr.vecEndPos + gpGlobals->v_forward * 8, vecEnd, dont_ignore_monsters, ENT(pev), &beam_tr);
 if (!beam_tr.fAllSolid)
 {
  // Otra comprobacion hacia atras, para pintar el agujero de salida de la bala
  UTIL_TraceLine( beam_tr.vecEndPos, tr.vecEndPos, dont_ignore_monsters, ENT(pev), &beam_tr);
  switch(iBulletType)
   {
   default:
	   //mp5 m16 ak uxi p90 ber92 glock usas deagle sniper famas m249
	case BULLET_PLAYER_MP5:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_MP5 );
    break;
	case BULLET_PLAYER_M16:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M16 );
    break;
	case BULLET_PLAYER_AK74:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_AK74 );
    break;
	case BULLET_PLAYER_DEAGLE:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_DEAGLE );
    break;
	case BULLET_PLAYER_SNIPER:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_SNIPER );
    break;
	case BULLET_PLAYER_M82:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M82 );
    break;
	case BULLET_PLAYER_SCOUT:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_SCOUT );
    break;

	case BULLET_PLAYER_FAMAS:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_FAMAS );
    break;
	case BULLET_PLAYER_M249:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M249 );
    break;

   case BULLET_PLAYER_9MM:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_9MM );
    break;

   case BULLET_PLAYER_BUCKSHOT: 
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_BUCKSHOT );
    break;
   
   case BULLET_PLAYER_357: 
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_357);
    break;
    
   case BULLET_NONE: // Golpe de Crowbar
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_CROWBAR );
    break;
   }
  // Ahora si, esta es la trayectoria final del disparo tras atravesar la pared
  UTIL_TraceLine( beam_tr.vecEndPos, vecEnd, dont_ignore_monsters, ENT(pev), &beam_tr);
  switch(iBulletType)
   // Volvemos a pintar el agujero de la bala
   {
   default:
	case BULLET_PLAYER_MP5:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_MP5 );
    break;
	case BULLET_PLAYER_M16:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M16 );
    break;
	case BULLET_PLAYER_AK74:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_AK74 );
    break;
	case BULLET_PLAYER_DEAGLE:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_DEAGLE );
    break;
	case BULLET_PLAYER_SNIPER:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_SNIPER );
    break;
	case BULLET_PLAYER_M82:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M82 );
    break;
		case BULLET_PLAYER_SCOUT:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_SCOUT );
    break;

	case BULLET_PLAYER_FAMAS:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_FAMAS );
    break;
	case BULLET_PLAYER_M249:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_M249 );
    break;

   case BULLET_PLAYER_9MM:  
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_9MM );
    break;

   case BULLET_PLAYER_BUCKSHOT: 
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_BUCKSHOT );
    break;
   
   case BULLET_PLAYER_357: 
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_357);
    break;
    
   case BULLET_NONE: // Golpe de Crowbar
    RB_DecalGunshot( &beam_tr, BULLET_PLAYER_CROWBAR );
    break;
   }

  CBaseEntity *pEnt = CBaseEntity::Instance(beam_tr.pHit);
  
//////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////
		if ( pEnt->IsBSPModel() )
		{
			char chTextureType;
			char szbuffer[64];
			const char *pTextureName;
			float rgfl1[3];
			float rgfl2[3];
			float fattn = ATTN_NORM;

			chTextureType = 0;

			if (pEnt && pEnt->Classify() != CLASS_NONE && pEnt->Classify() != CLASS_MACHINE)
				// hit body
				chTextureType = CHAR_TEX_FLESH;
			else
			{
				vecSrc.CopyToArray(rgfl1);
				vecEnd.CopyToArray(rgfl2);

				if (pEnt)
					pTextureName = TRACE_TEXTURE( ENT(pEnt->pev), rgfl1, rgfl2 );
				else
					pTextureName = TRACE_TEXTURE( ENT(0), rgfl1, rgfl2 );
					
				if ( pTextureName )
				{
					if (*pTextureName == '-' || *pTextureName == '+')
						pTextureName += 2;

					if (*pTextureName == '{' || *pTextureName == '!' || *pTextureName == '~' || *pTextureName == ' ')
						pTextureName++;
					strcpy(szbuffer, pTextureName);
					szbuffer[CBTEXTURENAMEMAX - 1] = 0;
					chTextureType = TEXTURETYPE_Find(szbuffer);	
				}
			//	ALERT ( at_console, "texture hit: %s\n", szbuffer);
			}

			
			float flVolume = RANDOM_FLOAT ( 0.7 , 1.0 );//random volume range
			bool	b_CanMakeParticles = TRUE;

			if ( CVAR_GET_FLOAT( "r_paintball" ) == 0 )
			if ( CVAR_GET_FLOAT( "cl_wallpuff" ) >= 1 )
			{			
				if ( !FNullEnt(tr.pHit) && VARS(tr.pHit)->rendermode != 0)
				{
					//the decal it's going to put in a solid. We only can see the decal only on
					//glass brushes because the decals cant be placed at a transparent texture
					//UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
					//EDIT: there is some problems, so put it down

					if (VARS(tr.pHit)->playerclass == 1)
					{//this is a really really glass, so make sounds
						UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
				
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/glass3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
					}
				}
				else
				{
					if (chTextureType == CHAR_TEX_METAL)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
					
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_VENT)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
					
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_COMPUTER)		
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_METAL1 + RANDOM_LONG(0,2));
								
						UTIL_Ricochet( tr.vecEndPos, 0.5 );

						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/metal3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						if (RANDOM_LONG( 0, 99 ) < 40)
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 500 );//chispas

						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 9, 5, 5, 100 );//puntos
						UTIL_WhiteSparks( tr.vecEndPos, tr.vecPlaneNormal, 0, 5, 500, 20 );//chispas
	
						UTIL_Sparks( tr.vecEndPos );

						switch ( RANDOM_LONG(0,1) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "buttons/spark5.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "buttons/spark6.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
										
						b_CanMakeParticles = FALSE;
					}
					else if (chTextureType == CHAR_TEX_WOOD)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/wood3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_WOOD1 + RANDOM_LONG(0,2));						
					}
					else if (chTextureType == CHAR_TEX_BLUE)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_RED)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_YELLOW)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}				
					else if (chTextureType == CHAR_TEX_BLACK)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}
					else if (chTextureType == CHAR_TEX_SNOW)
					{
						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));							
					}
					else if (chTextureType == CHAR_TEX_DIRT)
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_WOOD1 + RANDOM_LONG(0,2));
					}
									
					else if (chTextureType == CHAR_TEX_TILE)		
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/tile3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}

					else if (chTextureType == CHAR_TEX_SLIME)		
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/water1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/water2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/water3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}
					}

					else
					{
						switch ( RANDOM_LONG(0,2) )
						{
							case 0: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete1.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 1: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete2.wav", flVolume, ATTN_NORM, 0, 100); break;
							case 2: UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/bulletimpact/concrete3.wav", flVolume, ATTN_NORM, 0, 100); break;
						}

						UTIL_DecalTrace( &tr, DECAL_HOLE_CONC1 + RANDOM_LONG(0,2));
					}	
					
					if (b_CanMakeParticles)
					{
						if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
						{
							MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
								WRITE_SHORT(0);
								WRITE_BYTE(0);
								WRITE_COORD( tr.vecEndPos.x );
								WRITE_COORD( tr.vecEndPos.y );
								WRITE_COORD( tr.vecEndPos.z );
								WRITE_COORD( 0 );
								WRITE_COORD( 0 );
								WRITE_COORD( 0 );
								if (chTextureType == CHAR_TEX_BLUE)		
								WRITE_SHORT(iDefaultHitBlue);
								else if (chTextureType == CHAR_TEX_RED)		
								WRITE_SHORT(iDefaultHitRed);
								else if (chTextureType == CHAR_TEX_YELLOW)		
								WRITE_SHORT(iDefaultHitYellow);
								else if (chTextureType == CHAR_TEX_BLACK)		
								WRITE_SHORT(iDefaultHitBlack);
								else if (chTextureType == CHAR_TEX_DIRT)		
								WRITE_SHORT(iDefaultHitGreen);
								else if (chTextureType == CHAR_TEX_WOOD)
								WRITE_SHORT(iDefaultHitWood1);
								else if (chTextureType == CHAR_TEX_SLIME)
								WRITE_SHORT(iDefaultHitSlime);
								else
								{	
									if ( RANDOM_LONG(0,99) < 40 )// 39.6 % of chance
									WRITE_SHORT(iDefaultWallSmokeLong);
									else
									WRITE_SHORT(iDefaultWallSmoke);
								}
							MESSAGE_END();
						}
					}
				}//eo cvar check
			}//eo bsp check
		}//eo tr.fraction
//////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////
  if ( iDamage )
  {
   // Si el daÃ±o a realizar es mayor que 0, hacemos daÃ±o a la entidad disparada
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( iDamage, DMG_BULLET | DMG_NEVERGIB ), vecDir, &beam_tr );
   
   RB_TexturePlaySound( &beam_tr, vecSrc, vecEnd, iBulletType);
   RB_DecalGunshot( &beam_tr, iBulletType );
  } 
  // Pintamos los agujeros de bala para cada tipo de bala disponible
  else switch(iBulletType)
  {
  default:
	  case BULLET_PLAYER_MP5:		
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgMP5, DMG_BULLET ), vecDir, &beam_tr ); break;

case BULLET_PLAYER_M16:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM16, DMG_BULLET ), vecDir, &beam_tr ); break;

case BULLET_PLAYER_AK74:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgAK74, DMG_BULLET ), vecDir, &beam_tr ); break;

case BULLET_PLAYER_DEAGLE:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgDeagle, DMG_BULLET ), vecDir, &beam_tr ); break;

case BULLET_PLAYER_SNIPER:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgSniper, DMG_BULLET ), vecDir, &beam_tr ); break;
case BULLET_PLAYER_M82:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM82, DMG_BULLET ), vecDir, &beam_tr ); break;

   case BULLET_PLAYER_SCOUT:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgScout, DMG_BULLET ), vecDir, &beam_tr ); break;

case BULLET_PLAYER_FAMAS:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgFamas, DMG_BULLET ), vecDir, &beam_tr );  break;

case BULLET_PLAYER_M249:
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgM249, DMG_BULLET ), vecDir, &beam_tr ); break;

  case BULLET_PLAYER_9MM:  
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmg9MM, DMG_BULLET ), vecDir, &beam_tr ); 
   break;

  case BULLET_PLAYER_BUCKSHOT://buckshot?
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgBuckshot, DMG_BULLET | DMG_SHOTGUN ), vecDir, &beam_tr ); 
   break;
  
  case BULLET_PLAYER_357: 
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmg357, DMG_BULLET ), vecDir, &beam_tr ); 
   break;

  case BULLET_NONE: // Golpe de Crowbar
   pEnt->TraceAttack( pev, pevAttacker, DamageInfo( 50, DMG_CLUB ), vecDir, &beam_tr );
   RB_TexturePlaySound( &beam_tr, vecSrc, vecEnd, iBulletType);

   if ( !FNullEnt(beam_tr.pHit) && VARS(beam_tr.pHit)->rendermode != 0)
   {
    UTIL_DecalTrace( &beam_tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
   }
   break;
  }
 }
 // Si estamos bajo el agua, hacer una estela de burbujas
 UTIL_BubbleTrail( vecSrc, tr.vecEndPos, (flDistance * tr.flFraction) / 64.0 );
}
// Resolvemos el daÃ±o final
ApplyMultiDamage(pev, pevAttacker);

// Devolvemos el vector trayectoria de la bala
return Vector( x * vecSpread.x, y * vecSpread.y, 0.0 );
}

void CRBShooter::FireIRGUNBullets(unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq, int iDamage, entvars_t *pevAttacker )
{
	static int tracerCount;
	int tracer;
	TraceResult tr;
	Vector vecRight = gpGlobals->v_right;
	Vector vecUp = gpGlobals->v_up;

	if ( pevAttacker == NULL )
		pevAttacker = pev;  // the default attacker is ourselves

	ClearMultiDamage();


	for (unsigned int iShot = 1; iShot <= cShots; iShot++)
	{
		// get circular gaussian spread
		float x, y, z;
		do {
			x = RANDOM_FLOAT(-0.5,0.5) + RANDOM_FLOAT(-0.5,0.5);
			y = RANDOM_FLOAT(-0.5,0.5) + RANDOM_FLOAT(-0.5,0.5);
			z = x*x+y*y;
		} while (z > 1);

		Vector vecDir = vecDirShooting +
						x * vecSpread.x * vecRight +
						y * vecSpread.y * vecUp;
		Vector vecEnd;

		vecEnd = vecSrc + vecDir * flDistance;
		UTIL_TraceLine(vecSrc, vecEnd, dont_ignore_monsters, ENT(pev)/*pentIgnore*/, &tr);

		tracer = 0;
		if (iTracerFreq != 0 && (tracerCount++ % iTracerFreq) == 0)
		{
			Vector vecTracerSrc;

			if ( IsPlayer() )
			{// adjust tracer position for player
				vecTracerSrc = vecSrc + Vector ( 0 , 0 , -4 ) + gpGlobals->v_right * 2 + gpGlobals->v_forward * 16;
			}
			else
			{
				vecTracerSrc = vecSrc;
			}
			
			if ( iTracerFreq != 1 )		// guns that always trace also always decal
				tracer = 1;
			switch( iBulletType )
			{
			case BULLET_MONSTER_MP5:
			case BULLET_MONSTER_9MM:
			case BULLET_MONSTER_12MM:
			default:
				MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecTracerSrc );
					WRITE_BYTE( TE_TRACER );
					WRITE_COORD( vecTracerSrc.x );
					WRITE_COORD( vecTracerSrc.y );
					WRITE_COORD( vecTracerSrc.z );
					WRITE_COORD( tr.vecEndPos.x );
					WRITE_COORD( tr.vecEndPos.y );
					WRITE_COORD( tr.vecEndPos.z );
				MESSAGE_END();
				break;
			}
		}
		// do damage, paint decals
		if (tr.flFraction != 1.0)
		{
			CBaseEntity *pEntity = CBaseEntity::Instance(tr.pHit);

			Vector vecForward = gpGlobals->v_forward;	
			Vector vecBlood = (tr.vecEndPos - vecSrc).Normalize( );

			Vector vecOrigen;

			vecOrigen = tr.vecEndPos + vecForward * -2;
			CSprite *pSprite0 = RB_SpriteCreate( "sprites/iRifle_hit.spr", vecOrigen, FALSE );	
			pSprite0->SetTransparency( kRenderTransAdd, 200, 200, 200, 200, kRenderFxNone );
			pSprite0->AnimateAndDie( 10 );
			pSprite0->SetScale( 0.05 );
			pSprite0->Expand( 0.1  , 150  );
		//	pSprite0->InpandScaled( 0.3 );

			//pSprite0->pev->velocity = Vector ( RANDOM_FLOAT( 2, 8 ), RANDOM_FLOAT( 2, 8 ), RANDOM_FLOAT( 2, 8 ) );
			
			if ( iDamage )
			{
				pEntity->TraceAttack( pev, pevAttacker, DamageInfo( iDamage, DMG_BULLET | ((iDamage > 16) ? DMG_ALWAYSGIB : DMG_NEVERGIB) ), vecDir, &tr );
				
			//	RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
				RB_DecalGunshot( &tr, iBulletType );
			} 
			else switch(iBulletType)
			{
			default:
			case BULLET_MONSTER_9MM:
				pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.monDmg9MM, DMG_BULLET ), vecDir, &tr );
				
			//	RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
				RB_DecalGunshot( &tr, iBulletType );

				break;

			case BULLET_MONSTER_MP5:
				pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.monDmgMP5, DMG_BULLET ), vecDir, &tr );
				
			//	RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
				RB_DecalGunshot( &tr, iBulletType );
				break;

			case BULLET_PLAYER_IRGUN:
			  pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.plrDmgIRGUN, DMG_BULLET ), vecDir, &tr );
			  break;

			case BULLET_MONSTER_12MM:		
				pEntity->TraceAttack( pev, pevAttacker, DamageInfo( rbSkill.monDmg12MM, DMG_BULLET ), vecDir, &tr ); 
				if ( !tracer )
				{
				//	RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
					RB_DecalGunshot( &tr, iBulletType );
				}
				break;
			
			case BULLET_NONE: // FIX 
				pEntity->TraceAttack( pev, pevAttacker, DamageInfo( 50, DMG_CLUB ), vecDir, &tr );
				//RB_TexturePlaySound( &tr, vecSrc, vecEnd, iBulletType);
				// only decal glass
				if ( !FNullEnt(tr.pHit) && VARS(tr.pHit)->rendermode != 0)
				{
					UTIL_DecalTrace( &tr, DECAL_GLASSBREAK1 + RANDOM_LONG(0,2) );
				}

				break;
			}													
		}
		// make bullet trails
		UTIL_BubbleTrail( vecSrc, tr.vecEndPos, (flDistance * tr.flFraction) / 64.0 );
	}
	ApplyMultiDamage(pev, pevAttacker);
		
	if (RANDOM_LONG(0,1))
	{
		switch (RANDOM_LONG(0,4))
		{
			case 0:UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/irgun/nearmiss.wav", 1.5, ATTN_NORM, 0, 96 + RANDOM_LONG(0,0xf));break;
			case 1:UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/irgun/nearmiss.wav", 1.5, ATTN_NORM, 0, 96 + RANDOM_LONG(0,0xf));break;
			case 2:UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/irgun/nearmiss.wav", 1.5, ATTN_NORM, 0, 96 + RANDOM_LONG(0,0xf));break;
			case 3:UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/irgun/nearmiss.wav", 1.5, ATTN_NORM, 0, 96 + RANDOM_LONG(0,0xf));break;
			case 4:UTIL_EmitAmbientSound(ENT(0), tr.vecEndPos, "weapons/irgun/nearmiss.wav", 1.5, ATTN_NORM, 0, 96 + RANDOM_LONG(0,0xf));break;
		}
	}
}
} // namespace rb

#include "rb_weapon.h"
namespace rb {
// old SDK CBaseEntity::FireBulletsPlayer: spread from the shared random seed (so the client
// event shows the same spread), damage from REBIRTH's bullet type or iDamage
Vector RB_FireBulletsPlayer( CBaseEntity *pShooter, unsigned int cShots, Vector vecSrc, Vector vecDirShooting, Vector vecSpread, float flDistance, int iBulletType, int iTracerFreq, int iDamage, entvars_t *pevAttacker, int shared_rand )
{
	float x = 0, y = 0;
	const float damage = iDamage ? (float)iDamage : RB_BulletDamage( iBulletType );
	UTIL_MakeVectors( pShooter->pev->v_angle + pShooter->pev->punchangle );
	for( unsigned int iShot = 1; iShot <= cShots; iShot++ )
	{
		x = UTIL_SharedRandomFloat( shared_rand + iShot, -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + ( 1 + iShot ), -0.5, 0.5 );
		y = UTIL_SharedRandomFloat( shared_rand + ( 2 + iShot ), -0.5, 0.5 ) + UTIL_SharedRandomFloat( shared_rand + ( 3 + iShot ), -0.5, 0.5 );
		const Vector vecDir = vecDirShooting + x * vecSpread.x * gpGlobals->v_right + y * vecSpread.y * gpGlobals->v_up;
		pShooter->FireBullets( 1, vecSrc, vecDir, g_vecZero, flDistance, damage, iTracerFreq, pevAttacker ? pevAttacker : pShooter->pev );
	}
	return Vector( x * vecSpread.x, y * vecSpread.y, 0.0 );
}
}
