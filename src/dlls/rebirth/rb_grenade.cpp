// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_grenade.cpp - REBIRTH's grenade additions (REBIRTH ggrenade.cpp): cluster grenades
and fragments, flashbang, smoke grenade, C4/semtex, Czech and Combine grenades and the
"sfera" energy ball.
*/
#include "rb_compat.h"
#include "player.h"
#include "weapons.h"
#include "soundent.h"
#include "decals.h"
#include "shake.h"
#include "monsters.h"
#include "gamerules.h"
#include "rb_grenade.h"

namespace rb {

TYPEDESCRIPTION CRBGrenade::m_SaveData[] =
{
	DEFINE_FIELD( CRBGrenade, m_bIsFlashbang, FIELD_BOOLEAN ),
	DEFINE_FIELD( CRBGrenade, m_bIsSfera, FIELD_BOOLEAN ),
	DEFINE_FIELD( CRBGrenade, m_bIsSmoke, FIELD_BOOLEAN ),
	DEFINE_FIELD( CRBGrenade, m_bIsCombineGrenade, FIELD_BOOLEAN ),
	DEFINE_FIELD( CRBGrenade, m_bIsSemtex, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CRBGrenade, CGrenade )
LINK_ENTITY_TO_CLASS( rb_grenade, CRBGrenade )

void CRBGrenade:: SferaBounceSound()
{
	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/energy_bounce1.wav", 0.85, ATTN_NORM);	break;
	case 1:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/energy_bounce2.wav", 0.85, ATTN_NORM);	break;
//	case 2:	EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/energy_bounce3.wav", 0.85, ATTN_NORM);	break;
	}
}

CRBGrenade *CRBGrenade:: FlashShootTimed( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
	pGrenade->SetTouch( &CRBGrenade::BounceTouch );	// Bounce if touched
	
	// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
	// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
	// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::FlashTumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	if (time < 0.1)
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
		
	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	// pGrenade->pev->avelocity.x = -400;

	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	SET_MODEL(ENT(pGrenade->pev), "models/grenade.mdl");
//	pGrenade->pev->dmg = 100;
	pGrenade->pev->dmg = 0;
	pGrenade->pev->classname = MAKE_STRING("flash_grenade"); // UGLY HACK!

	return pGrenade;
}

void CRBGrenade:: FlashTumbleThink()
{
	if (!IsInWorld())
	{
		UTIL_Remove( this );
		return;
	}

	StudioFrameAdvance( );
	pev->nextthink = gpGlobals->time + 0.1;

	if (pev->dmgtime - 1 < gpGlobals->time)
	{
		CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * (pev->dmgtime - gpGlobals->time), 400, 0.1 );
	}

	if (pev->dmgtime <= gpGlobals->time)
	{
		SetThink( &CRBGrenade::SmokeDetonate );//Detonate
	}

	if (pev->waterlevel != 0)
	{
		pev->velocity = pev->velocity * 0.5;
		pev->framerate = 0.2;
	}
	//sys test
	//ejejjeeem...... very funny...
	
	pev->effects |= EF_LIGHT;

//	pev->velocity = pev->velocity.Normalize() * 1000;
	pev->effects = EF_LIGHT;

	// Teh_Freak: World Lighting! TE_DLIGHT
		 MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			  WRITE_BYTE( TE_DLIGHT );
			  WRITE_COORD( pev->origin.x ); // origin
			  WRITE_COORD( pev->origin.y );
			  WRITE_COORD( pev->origin.z );
			  WRITE_BYTE( 20 );     // radius
			  WRITE_BYTE( 255 );     // R
			  WRITE_BYTE( 255 );     // G
			  WRITE_BYTE( 128 );     // B
			  WRITE_BYTE( 0 );     // life * 10
			  WRITE_BYTE( 0 ); // decay
		 MESSAGE_END();
		// Teh_Freak: World Lighting!

		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			WRITE_BYTE( TE_ELIGHT );
			WRITE_SHORT( entindex( ) + 0x3000 );		// entity, attachment
			WRITE_COORD( pev->origin.x );		// origin
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 256 );	// radius
			WRITE_BYTE( 128 );	// R
			WRITE_BYTE( 128 );	// G
			WRITE_BYTE( 255 );	// B
			WRITE_BYTE( 0 );	// life * 10
			WRITE_COORD( 128 ); // decay
		MESSAGE_END();

		//asdasd
		
		if (m_flNextAttack < gpGlobals->time && pev->flags & FL_ONGROUND)
		{		
			if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
			{
				MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
					WRITE_SHORT(0);
					WRITE_BYTE(0);
					WRITE_COORD( pev->origin.x );
					WRITE_COORD( pev->origin.y );
					WRITE_COORD( pev->origin.z );
					WRITE_COORD( 0 );
					WRITE_COORD( 0 );
					WRITE_COORD( 0 );
					WRITE_SHORT(iDefaultBangalorSmoke);//iDefaultBangalorSmoke
				MESSAGE_END();
			}

			m_flNextAttack = gpGlobals->time + 0.1; // debounce //1.0
	}

}

CRBGrenade *CRBGrenade:: ShootTimedCluster( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
pGrenade->Spawn();
UTIL_SetOrigin( pGrenade->pev, vecStart );
pGrenade->pev->velocity = vecVelocity;
pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
pGrenade->pev->owner = ENT(pevOwner);

//pGrenade->SetTouch( ExplodeTouch );
//pGrenade->SetTouch( BounceTouch ); // Bounce if touched
	
// Explode on contact
pGrenade->SetTouch( &CRBGrenade::ClusterDetonate );

// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

pGrenade->pev->dmgtime = gpGlobals->time + time;
pGrenade->SetThink( &CRBGrenade::DangerSoundThink );

pGrenade->pev->nextthink = gpGlobals->time + 0.1;
if (time < 0.1)
{
pGrenade->pev->nextthink = gpGlobals->time;
pGrenade->pev->velocity = Vector( 0, 0, 0 );
}

pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
pGrenade->pev->framerate = 1.0;

// Tumble through the air
// pGrenade->pev->avelocity.x = -400;

pGrenade->pev->gravity = 0.5;
pGrenade->pev->friction = 0.8;

SET_MODEL(ENT(pGrenade->pev), "models/weapons/w_cluster.mdl");
//pGrenade->pev->dmg = 100;
	pGrenade->pev->dmg = rbSkill.plrDmgHandGrenade;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(pGrenade->entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 5 ); // life
		WRITE_BYTE( 7 );  // width
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 111 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

return pGrenade;
}

void CRBGrenade:: ClusterTumbleThink()
{
	/*
if (!IsInWorld())
{
UTIL_Remove( this );
return;
}

StudioFrameAdvance( );
pev->nextthink = gpGlobals->time + 0.1;

if (pev->dmgtime - 1 < gpGlobals->time)
{
CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * (pev->dmgtime - gpGlobals->time), 400, 0.1 );
}

if (pev->dmgtime <= gpGlobals->time)
{
SetThink( ClusterDetonate );
}
if (pev->waterlevel != 0)
{
pev->velocity = pev->velocity * 0.5;
pev->framerate = 0.2;
}
*/
}

CRBGrenade *CRBGrenade:: ShootFragment( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
	pGrenade->SetTouch( &CRBGrenade::BounceTouch );	// Bounce if touched
	
	//pGrenade->FragGibs ();
	// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
	// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
	// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	if (time < 0.1)
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
		
	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	// pGrenade->pev->avelocity.x = -400;

	pGrenade->pev->gravity = 0.6;
	pGrenade->pev->friction = 0.9;

	SET_MODEL(ENT(pGrenade->pev), "models/weapons/w_frag.mdl");
	pGrenade->pev->dmg = 100;
	//pGrenade->pev->dmg = rbSkill.plrDmgHandGrenade;
	return pGrenade;
}

void CRBGrenade::ClusterDetonate( CBaseEntity *pOther )
{
TraceResult tr;
Vector vecSpot;// trace starts here!
//pGrenade->pev->owner = ENT(pevOwner);

vecSpot = pev->origin + Vector ( 0 , 0 , 8 );
UTIL_TraceLine ( vecSpot, vecSpot + Vector ( 0, 0, -40 ), ignore_monsters, ENT(pev), & tr);


Explode( &tr );

//Launch 6 grenades at random angles
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
CRBGrenade::ShootFragment( pev, pev->origin, Vector(RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200), RANDOM_LONG( -200, 200))*RANDOM_LONG( 5, 10), RANDOM_FLOAT( 1.00, 5.00));
}

CRBGrenade *CRBGrenade::ShootFlashbang( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time ) 
{
//  ALERT( at_console, "#Creando granada FlashBang... \n");
  CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
  pGrenade->Spawn();
  UTIL_SetOrigin( pGrenade->pev, vecStart );
  pGrenade->pev->velocity = vecVelocity;
  pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
  pGrenade->pev->owner = ENT(pevOwner);
  // we'll use the handgrenade's bouncetouch
  pGrenade->SetTouch( &CRBGrenade::BounceTouch );
  // this is when our flashbang is going to explode
  pGrenade->pev->dmgtime = gpGlobals->time + time;
  pGrenade->SetThink( &CRBGrenade::TumbleThink );
  // just some cosmetic stuff here
  pGrenade->pev->avelocity.y = RANDOM_FLOAT ( -5, -20 );
  pGrenade->pev->nextthink = gpGlobals->time + 0.1;
  if (time < 0.1) {
    pGrenade->pev->nextthink = gpGlobals->time;
    pGrenade->pev->velocity = Vector( 0, 0, 0 );
  }
  // sets the model - PLEASE don't email me asking "where's w_flashbang.mdl?"
//     ALERT( at_console, "> Seteando Model -models/weapons/w_flashbang-... \n");
  SET_MODEL(ENT(pGrenade->pev), "models/weapons/w_flashbang.mdl");
  if ( RANDOM_LONG( 1, 2 ) == 1 ) {
    pGrenade->pev->sequence = 2;
  } else {
    pGrenade->pev->sequence = 3;
  }
  pGrenade->pev->animtime = gpGlobals->time;
  pGrenade->pev->framerate = 1.0;
  pGrenade->pev->gravity = 0.55;
  pGrenade->pev->friction = 0.6;
  // important - if this is false, the flashbang explodes like a normal grenade.
  pGrenade->m_bIsFlashbang = TRUE;
  pGrenade->pev->dmg = 0;
  return pGrenade;
}

void CRBGrenade::Flash( TraceResult *pTrace ) 
{
//  ALERT( at_console, "#Iniciando Flash... \n");

  pev->model = iStringNull;
  pev->solid = SOLID_NOT;
  pev->takedamage = DAMAGE_NO;
  if ( pTrace->flFraction != 1.0 ) 
  {
    pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * 100 * 0.1);
  }
  // flash, apparently, doesn't work underwater.
  int iContents = UTIL_PointContents ( pev->origin );
  if (iContents != CONTENTS_WATER) 
  {
//	 ALERT( at_console, "> No esta en agua... \n");
    // replace this with YOUR flash-sound. you'll also want to precache the sound in weapons.cpp.
//    	 ALERT( at_console, "> Creando sonidos y decals... \n");
	 EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/bang.wav", 0.9, ATTN_NORM);
    // cool decal
    UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );
    CBaseEntity *pEntity = NULL;
    // we'll loop thru all entities 2000 units or less away from us
    while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 2000 )) != NULL) 
	{
      // only affect players, duh
      if ( pEntity->IsPlayer() ) 
	  {
        // get the distance between the flash & the player
        float flDist = (pEntity->Center() - pev->origin).Length();
        // we'll only fade the player's view if he saw the flash
        if ( FVisible( pEntity ) ) 
		{
          // you can mess with these values if you're not happy with the original durations
          float flFadeTime = 150000 / powf(flDist, 2);
          // we'll use 30 as the maximum limit - else the player's view won't fade back in hours if he stares at the grenade from short distances.
          // even 30 is kind of high, you'll probably want to lower this.
          if (flFadeTime > 20) 
		  { 
			  flFadeTime = 20; 
			 // SERVER_COMMAND("volume 0 \n");
		  }
          else if (flFadeTime <= 2.0) 
		  { 
			  flFadeTime = 2.0; 
			//  SERVER_COMMAND("volume 0.1 \n");
			//  ALERT( at_console, "> Sonido Desactivado \n");
		  }
//		  ALERT( at_console, "> Disparando UTIL_ScreenFade... \n");
          UTIL_ScreenFade( pEntity, Vector(255,255,255), flFadeTime, (flFadeTime / 4), 255, FFADE_IN );
          
		  if ( g_pGameRules->IsMultiplayer() )
		  {
			  //hola
		  }
		  else
		  {
			 if (flFadeTime < 3) { SERVER_COMMAND("volume 0.4 \n"); }
			 else if (flFadeTime >= 3 && flFadeTime < 4) { SERVER_COMMAND("volume 0.3 \n"); }
			 else if (flFadeTime >= 4 && flFadeTime < 5.5) { SERVER_COMMAND("volume 0.2 \n"); }
			 else if (flFadeTime >= 5.5 && flFadeTime < 12) { SERVER_COMMAND("volume 0.1 \n"); }
			 else if (flFadeTime >= 12) { SERVER_COMMAND("volume 0 \n"); }
		  }

		  // now the fun part - concussion!
          // they didn't have this in CS ;D - but I think it really adds to the effect.
         /*
		  extern int gmsgConcussion;//SION

          MESSAGE_BEGIN( MSG_ONE, gmsgConcussion, NULL, pEntity->pev );
          if (flFadeTime < 3) { WRITE_BYTE( 20 ); }
          else if (flFadeTime >= 3 && flFadeTime < 4) { WRITE_BYTE( 34 ); }
          else if (flFadeTime >= 4 && flFadeTime < 5.5) { WRITE_BYTE( 50 ); }
          else if (flFadeTime >= 5.5 && flFadeTime < 12) { WRITE_BYTE( 72 ); }
          else if (flFadeTime >= 12) { WRITE_BYTE( 80 ); }
          MESSAGE_END();
		  */
        }
     }//si es player
    }

    // heavy sparkage!
//    ALERT( at_console, "> Creando -spark_shower-.. \n");
    int sparks = RANDOM_LONG(1,6);
    for ( int i = 0; i < sparks; i++ )
      Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
  }
  
		// Teh_Freak: World Lighting!
		 MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
			  WRITE_BYTE( TE_DLIGHT );
			  WRITE_COORD( pev->origin.x ); // origin
			  WRITE_COORD( pev->origin.y );
			  WRITE_COORD( pev->origin.z );
			  WRITE_BYTE( 60 );     // radius
			  WRITE_BYTE( 255 );     // R
			  WRITE_BYTE( 255 );     // G
			  WRITE_BYTE( 255 );     // B
			  WRITE_BYTE( 2 );     // life * 10
			  WRITE_BYTE( 5 ); // decay
		 MESSAGE_END();
		// Teh_Freak: World Lighting!
		 ALERT( at_console, "> Luz creada \n");

  // don't draw the model after it has exploded.
  pev->effects |= EF_NODRAW;
  // emit some smoke, & remove self.
//  ALERT( at_console, "> Iniciando Humo... \n");
  SetThink( &CRBGrenade::Smoke );
  pev->velocity = g_vecZero;
  pev->nextthink = gpGlobals->time + 0.3;

  SetThink( &CRBGrenade::RestoreVol );
  pev->nextthink = gpGlobals->time + 5;
//  ALERT( at_console, "> Restaurando Sonido en 5 segs \n");

//  ALERT( at_console, "# Explosion de Flash con suceso! \n");
}

CRBGrenade *CRBGrenade:: ShootTimedCz( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
	pGrenade->SetTouch( &CRBGrenade::BounceTouch );	// Bounce if touched
	
	// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
	// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
	// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	if (time < 0.1)
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
		
	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	// pGrenade->pev->avelocity.x = -400;

	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	SET_MODEL(ENT(pGrenade->pev), "models/weapons/w_czgrenade.mdl");
//	pGrenade->pev->dmg = 100;
	pGrenade->pev->dmg = rbSkill.plrDmgHandGrenade;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(pGrenade->entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 5 ); // life
		WRITE_BYTE( 7 );  // width
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 111 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

	return pGrenade;
}

CRBGrenade *CRBGrenade:: ShootTimedCombine( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
	pGrenade->SetTouch( &CRBGrenade::BounceTouch );	// Bounce if touched
	
	// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
	// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
	// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	if (time < 0.1)
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
	  if ( RANDOM_LONG( 1, 2 ) == 1 ) {
    pGrenade->pev->sequence = 2;
  } else {
    pGrenade->pev->sequence = 3;
  }	
//	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	pGrenade->pev->avelocity.x = -400;

	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	pGrenade->m_bIsCombineGrenade = TRUE;//??????????????

	SET_MODEL(ENT(pGrenade->pev), "models/weapons/w_combine_he.mdl");
	pGrenade->pev->dmg = rbSkill.plrDmgHandGrenade;
		
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(pGrenade->entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 4 ); // life
		WRITE_BYTE( 2 );  // width
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 0 );   // r, g, b
		WRITE_BYTE( 0 );   // r, g, b
		WRITE_BYTE( 111 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

	return pGrenade;
}

CRBGrenade *CRBGrenade:: ShootTimedPlayer( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time, CBasePlayer *pPlayer )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
	pGrenade->SetTouch( &CRBGrenade::BounceTouch );	// Bounce if touched
	
	// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
	// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
	// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::TumbleThink );
	RB_Nextthink( pGrenade,  0.1 );
	if (time < 0.1)
	{
		RB_Nextthink( pGrenade,  0.0 );
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
		
	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	//******************
	 pGrenade->pev->avelocity.x = -400;

	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	SET_MODEL(ENT(pGrenade->pev), "models/weapons/handgrenade/w_grenade.mdl");
	pGrenade->pev->dmg = rbSkill.plrDmgHandGrenade;

	
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(pGrenade->entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 5 ); // life
		WRITE_BYTE( 7 );  // width
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 150 );   // r, g, b
		WRITE_BYTE( 111 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

//pev->dmg = rbSkill.plrDmgHandGrenade;
	return pGrenade;
}

void CRBGrenade::RestoreVol()
{
 	  SERVER_COMMAND("volume 0.8\n");
//	  ALERT( at_console, "# Volume Restore \n");
}

CRBGrenade *CRBGrenade:: ShootC4( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
	CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
	//new
	pGrenade->pev->movetype = MOVETYPE_NONE;//MOVETYPE_BOUNCE
	pGrenade->pev->solid = SOLID_NOT;//SOLID_BBOX

	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->pev->velocity = vecVelocity;
	pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
	pGrenade->pev->owner = ENT(pevOwner);
	
//	pGrenade->SetTouch( BounceTouch );	// Bounce if touched
	pGrenade->SetTouch( &CRBGrenade::SlideTouch );

	pGrenade->pev->dmgtime = gpGlobals->time + time;
	pGrenade->SetThink( &CRBGrenade::TumbleThink );
	pGrenade->pev->nextthink = gpGlobals->time + 0.1;
	if (time < 0.1)
	{
		pGrenade->pev->nextthink = gpGlobals->time;
		pGrenade->pev->velocity = Vector( 0, 0, 0 );
	}
		
//	pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
//	pGrenade->pev->framerate = 1.0;

	// Tumble through the air
	// pGrenade->pev->avelocity.x = -400;

//	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->gravity = 0.5;
	pGrenade->pev->friction = 0.8;

	SET_MODEL(ENT(pGrenade->pev), "models/weapons/semtex/w_c4.mdl");
//	pGrenade->pev->dmg = 100;
//	pGrenade->pev->dmg = 200;
	pGrenade->pev->dmg = 60;

	pGrenade->m_bIsSemtex = TRUE;
	pGrenade->m_bSemtexInWorld = TRUE;

//	FireTargets( "semtex_obj", pGrenade, pGrenade, USE_TOGGLE, 0 );

	return pGrenade;
}

CRBGrenade *CRBGrenade:: ShootTimedSmoke( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time )
{
CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
pGrenade->Spawn();
UTIL_SetOrigin( pGrenade->pev, vecStart );
pGrenade->pev->velocity = vecVelocity;
pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
pGrenade->pev->owner = ENT(pevOwner);

//pGrenade->SetTouch( ExplodeTouch );
pGrenade->SetTouch( &CRBGrenade::BounceTouch ); // Bounce if touched

// Take one second off of the desired detonation time and set the think to PreDetonate. PreDetonate
// will insert a DANGER sound into the world sound list and delay detonation for one second so that 
// the grenade explodes after the exact amount of time specified in the call to ShootTimed(). 

pGrenade->pev->dmgtime = gpGlobals->time + time;
pGrenade->SetThink( &CRBGrenade::SmokeTumbleThink );

pGrenade->pev->nextthink = gpGlobals->time + 0.1;
if (time < 0.1)
{
pGrenade->pev->nextthink = gpGlobals->time;
pGrenade->pev->velocity = Vector( 0, 0, 0 );
}

pGrenade->pev->sequence = RANDOM_LONG( 3, 6 );
pGrenade->pev->framerate = 1.0;

// Tumble through the air
// pGrenade->pev->avelocity.x = -400;

pGrenade->pev->gravity = 0.5;
pGrenade->pev->friction = 0.8;

pGrenade->pev->classname = MAKE_STRING("smoke_grenade"); // UGLY HACK!

pGrenade->m_bIsSmoke = TRUE;//??????????????

SET_MODEL(ENT(pGrenade->pev), "models/weapons/handgrenade/w_grenade.mdl");
pGrenade->pev->dmg = 0;

MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT(pGrenade->entindex());	// entity
	WRITE_SHORT(g_sModelIndexLaser );	// model
	WRITE_BYTE( 5 ); // life
	WRITE_BYTE( 7 );  // width
	WRITE_BYTE( 150 );   // r, g, b
	WRITE_BYTE( 150 );   // r, g, b
	WRITE_BYTE( 150 );   // r, g, b
	WRITE_BYTE( 111 );	// brightness
MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)

return pGrenade;
}

void CRBGrenade:: SmokeTumbleThink()
{
if (!IsInWorld())
{
UTIL_Remove( this );
return;
}

StudioFrameAdvance( );
pev->nextthink = gpGlobals->time + 0.1;

if (pev->dmgtime - 1 < gpGlobals->time)
{
CSoundEnt::InsertSound ( bits_SOUND_DANGER, pev->origin + pev->velocity * (pev->dmgtime - gpGlobals->time), 400, 0.1 );
}
//NO EXPLOTAR

if (pev->dmgtime <= gpGlobals->time)
{
SetThink( &CRBGrenade::SmokeDetonate );
}

if (pev->waterlevel != 0)
{
pev->velocity = pev->velocity * 0.5;
pev->framerate = 0.2;
}
//test
	UTIL_MakeAimVectors( pev->angles );

	Vector vecForward = gpGlobals->v_forward;	
	Vector vecRight = gpGlobals->v_right;
	Vector vecUp = gpGlobals->v_up;

	Vector vecSrc;

	if (m_flNextAttack < gpGlobals->time && pev->flags & FL_ONGROUND)
	{
//		vecSrc = pev->origin + vecForward * -64 + vecRight * -100 + vecUp * -96;

//		vecSrc = pev->origin + vecForward * RANDOM_FLOAT( -64, 64 ) + vecRight * RANDOM_FLOAT( -64, 64 ) + vecUp * RANDOM_FLOAT( 32, 64 );//!!-32??
	/*
		vecSrc = pev->origin;
		CSprite *pSprite = RB_SpriteCreate( "sprites/exp_end.spr", vecSrc, TRUE );
			
		pSprite->SetTransparency( kRenderTransAlpha, 200, 200, 200, 255, kRenderFxNone );
		pSprite->SetScale( 7.0 );//5.0
		pSprite->Expand( 4 , RANDOM_FLOAT( 25.0, 35.0 )  );//5
		pSprite->pev->frame = 0;

		pSprite->pev->avelocity.x = RANDOM_FLOAT( -50, 50 );//rotar?
		pSprite->pev->avelocity.y = RANDOM_FLOAT( -50, 50 );
		pSprite->pev->avelocity.z = RANDOM_FLOAT( -50, 50 );

		pSprite->pev->velocity.z = RANDOM_FLOAT( 10, 20 );
		pSprite->pev->velocity.x = RANDOM_FLOAT( -50, 50 );
		pSprite->pev->velocity.y = RANDOM_FLOAT( -50, 50 );
*/
		EMIT_SOUND(ENT(pev), CHAN_STATIC, "weapons/smoke_bang.wav", 0.5, ATTN_NORM);
		
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);
			WRITE_SHORT(0);
			WRITE_BYTE(0);
			WRITE_COORD( pev->origin.x );
			WRITE_COORD( pev->origin.y );
			WRITE_COORD( pev->origin.z );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_COORD( 0 );
			WRITE_SHORT(iDefaultSmoke);
		MESSAGE_END();

		m_flNextAttack = gpGlobals->time + 0.3; // debounce //1.0
	}
//asdasd
	
//	TraceResult *pTrace;

 // if ( pTrace->flFraction != 1.0 ) 
//  {
 //   pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * 100 * 0.1);
 // }

    CBaseEntity *pEntity = NULL;
    // we'll loop thru all entities 2000 units or less away from us
    while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 2000 )) != NULL) 
	{
	 // only affect players, duh
      if ( pEntity->IsPlayer() ) 
	  {
        // get the distance between the flash & the player
        float flDist = (pEntity->Center() - pev->origin).Length();
        // we'll only fade the player's view if he saw the flash
        if ( FVisible( pEntity ) ) 
		{
			// get the distance between the flash & the player
			float flDist = (pEntity->Center() - pev->origin).Length();

			ALERT( at_console, "flDist %f\n", flDist);

			if (pev->flags & FL_ONGROUND)
			{
				float FadeAlpha;

				if (flDist >= 300)//mÃ¡s rapido
					FadeAlpha = 0;

				else if (flDist >= 195)
						FadeAlpha = 10;
				else if (flDist >= 190)
						FadeAlpha = 20;
				else if (flDist >= 185)
						FadeAlpha = 30;
				else if (flDist >= 180)
						FadeAlpha = 40;
				else if (flDist >= 275)
						FadeAlpha = 50;
				else if (flDist >= 170)
						FadeAlpha = 60;
				else if (flDist >= 165)
						FadeAlpha = 70;
				else if (flDist >= 160)
						FadeAlpha = 80;
				else if (flDist >= 155)
						FadeAlpha = 90;
				else if (flDist >= 150)
						FadeAlpha = 100;
				else if (flDist >= 145)
						FadeAlpha = 110;
				else if (flDist >= 140)
						FadeAlpha = 120;
				else if (flDist >= 235)
						FadeAlpha = 130;
				else if (flDist >= 130)
						FadeAlpha = 140;
				else if (flDist >= 125)
						FadeAlpha = 150;
				else if (flDist >= 120)
						FadeAlpha = 160;
				else if (flDist >= 115)
						FadeAlpha = 170;
				else if (flDist >= 110)
						FadeAlpha = 180;
				else if (flDist >= 100)
						FadeAlpha = 190;
				else if (flDist >= 95)
						FadeAlpha = 200;
				else if (flDist >= 90)
						FadeAlpha = 210;
				else if (flDist >= 85)
						FadeAlpha = 220;
				else if (flDist >= 80)
						FadeAlpha = 230;
				else if (flDist >= 75)
						FadeAlpha = 240;
				else
						FadeAlpha = 255;

				if (flDist <= 150)
				{
					UTIL_ScreenFade( pEntity, Vector(200,200,200), 0.2, 0.2, FadeAlpha, FFADE_IN );
				}
			}
		}
     }//si es player
    }
}

void CRBGrenade::SmokeDetonate()
{
	TraceResult tr;
	Vector vecSpot = pev->origin + Vector ( 0 , 0 , 8 );
	UTIL_TraceLine ( vecSpot, vecSpot + Vector ( 0, 0, -40 ),  ignore_monsters, ENT(pev), & tr);

	SmokeGren( &tr );
}

void CRBGrenade::SmokeGren( TraceResult *pTrace ) 
{
  pev->model = iStringNull;
  pev->solid = SOLID_NOT;
  pev->takedamage = DAMAGE_NO;

  if ( pTrace->flFraction != 1.0 ) 
  {
    pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * 100 * 0.1);
  }

  int iContents = UTIL_PointContents ( pev->origin );

  if (iContents != CONTENTS_WATER) 
  {
  }
  pev->effects |= EF_NODRAW;

  pev->velocity = g_vecZero;
}

CRBGrenade *CRBGrenade::ShootSfera( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float time ) 
{
  CRBGrenade *pGrenade = GetClassPtr( (CRBGrenade *)NULL );
  pGrenade->Spawn();

  UTIL_SetOrigin( pGrenade->pev, vecStart );
  pGrenade->pev->velocity = vecVelocity;
  pGrenade->pev->angles = UTIL_VecToAngles(pGrenade->pev->velocity);
  pGrenade->pev->owner = ENT(pevOwner);

  pGrenade->SetTouch( &CRBGrenade::BounceTouch );

  pGrenade->pev->dmgtime = gpGlobals->time + time;
  pGrenade->SetThink( &CRBGrenade::TumbleThink );

  pGrenade->pev->avelocity.y = RANDOM_FLOAT ( -5, -20 );
  pGrenade->pev->nextthink = gpGlobals->time + 0.1;
  if (time < 0.1) {
    pGrenade->pev->nextthink = gpGlobals->time;
    pGrenade->pev->velocity = Vector( 0, 0, 0 );
  }

    SET_MODEL(ENT(pGrenade->pev), "models/combine_ball.mdl");//ugly hack

  //pGrenade->pev->animtime = gpGlobals->time;
  //pGrenade->pev->framerate = 1.0;

  pGrenade->pev->gravity = 0.1;//jeje
  pGrenade->pev->friction = 0.1;

  //pGrenade->pev->gravity = 0.2;//jeje
  //pGrenade->pev->friction = 0.1;

  pGrenade->m_bIsSfera = TRUE;
	pGrenade->pev->classname = MAKE_STRING("combine_ball"); // UGLY HACK!
	
  pGrenade->pev->dmg = 80;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT(pGrenade->entindex());	// entity
		WRITE_SHORT(g_sModelIndexLaser );	// model
		WRITE_BYTE( 4 ); // life
		WRITE_BYTE( 8 );  // width
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 222 );   // r, g, b
		WRITE_BYTE( 255 );   // r, g, b
		WRITE_BYTE( 111 );	// brightness
	MESSAGE_END();  // move PHS/PVS data sending into here (SEND_ALL, SEND_PVS, SEND_PHS)
		/*
	CSprite *pSprite = RB_SpriteCreate( "sprites/alt_fire.spr", pGrenade->pev->origin, FALSE );

	pSprite->SetTransparency( kRenderTransAdd, 255, 255, 255, 155, kRenderFxNone );
	pSprite->SetScale( 0.2 );		
	pSprite->SetAttachment( pGrenade->edict(), 0 );
	pSprite->pev->frame = 0;
	pSprite->pev->framerate = 0;
	*/
  return pGrenade;
}

void CRBGrenade::SferaExplode( TraceResult *pTrace ) 
{
  pev->model = iStringNull;

  	CSprite *pSprite = RB_SpriteCreate( "sprites/null.spr", pev->origin, FALSE );

	pSprite->SetTransparency( kRenderTransAdd, 255, 255, 255, 155, kRenderFxNone );
	pSprite->SetScale( 0.2 );		
	pSprite->SetAttachment( edict(), 0 );
	pSprite->pev->frame = 0;
	pSprite->pev->framerate = 0;

  pev->solid = SOLID_NOT;
  pev->takedamage = DAMAGE_NO;
  	
  pev->effects |= EF_LIGHT;

  if ( pTrace->flFraction != 1.0 ) 
  {
    pev->origin = pTrace->vecEndPos + (pTrace->vecPlaneNormal * 100 * 0.1);
  }
  // flash, apparently, doesn't work underwater.
  int iContents = UTIL_PointContents ( pev->origin );
  if (iContents != CONTENTS_WATER) 
  {
//	 ALERT( at_console, "> No esta en agua... \n");
    // replace this with YOUR flash-sound. you'll also want to precache the sound in weapons.cpp.
//    	 ALERT( at_console, "> Creando sonidos y decals... \n");
	 EMIT_SOUND(ENT(pev), CHAN_VOICE, "weapons/energy_explode.wav", 0.9, ATTN_NORM);
    // cool decal
    UTIL_DecalTrace( pTrace, DECAL_SCORCH1 );

    // heavy sparkage!
//    ALERT( at_console, "> Creando -spark_shower-.. \n");
    int sparks = RANDOM_LONG(1,6);
    for ( int i = 0; i < sparks; i++ )
      Create( "spark_shower", pev->origin, pTrace->vecPlaneNormal, NULL );
  }
  // don't draw the model after it has exploded.
  pev->effects |= EF_NODRAW;

 pev->velocity = g_vecZero;
		
	UTIL_ScreenShake( pev->origin, 12.0, 50.0, 2.0, 1000 );

 UTIL_Remove( this );
}

} // namespace rb
