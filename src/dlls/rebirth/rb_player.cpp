// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_player.cpp - ArrangeMode: REBIRTH player features, from REBIRTH's player.cpp and
client.cpp: driving func_car/env_car ("HL: Town" car code), rain_settings/rain_modify
rain sent to the client, the SGC radar, cinematic/menu bars and REBIRTH's console
commands (cinebars, select1-3, radar, stealth, score...). The player calls in through
RB_PlayerUse / RB_PlayerPostThink / RB_ClientCommand; with no REBIRTH entities in a map
and no REBIRTH command typed, none of this does anything.
*/
#include "rb_compat.h"
#include "player.h"
#include "weapons.h"
#include "gamerules.h"



// globals of this SDK used by the REBIRTH code
extern int gmsgShowMenu;

namespace rb {

bool RB_GetRainSettings( float &distance, float &height, int &mode );
bool RB_GetConstantRainModify( int &drips, float &windX, float &windY, float &randX, float &randY );

// REBIRTH's player members, kept in RBPlayerData (this SDK's CBasePlayer is not changed)
#define pCar				( RB_PlayerData( this ).car )
#define flCarUseTime		( RB_PlayerData( this ).flCarUseTime )
#define fl_CarViewOffset	( RB_PlayerData( this ).fl_CarViewOffset )
#define iCarFixAngle		( RB_PlayerData( this ).iCarFixAngle )
#define flCarFixUseTime		( RB_PlayerData( this ).flCarFixUseTime )
#define saved_flags			( RB_PlayerData( this ).saved_flags )
#define flCarHornTime		( RB_PlayerData( this ).flCarHornTime )
#define flCarDuckTime		( RB_PlayerData( this ).flCarDuckTime )
#define m_fCineOn			( RB_PlayerData( this ).m_fCineOn )
#define m_fRicardoOn		( RB_PlayerData( this ).m_fRicardoOn )
#define bRadarIsOn			( RB_PlayerData( this ).bRadarIsOn )
#define Rain_dripsPerSecond	( RB_PlayerData( this ).Rain_dripsPerSecond )
#define Rain_windX			( RB_PlayerData( this ).Rain_windX )
#define Rain_windY			( RB_PlayerData( this ).Rain_windY )
#define Rain_randX			( RB_PlayerData( this ).Rain_randX )
#define Rain_randY			( RB_PlayerData( this ).Rain_randY )
#define Rain_ideal_dripsPerSecond ( RB_PlayerData( this ).Rain_ideal_dripsPerSecond )
#define Rain_ideal_windX	( RB_PlayerData( this ).Rain_ideal_windX )
#define Rain_ideal_windY	( RB_PlayerData( this ).Rain_ideal_windY )
#define Rain_ideal_randX	( RB_PlayerData( this ).Rain_ideal_randX )
#define Rain_ideal_randY	( RB_PlayerData( this ).Rain_ideal_randY )
#define Rain_endFade		( RB_PlayerData( this ).Rain_endFade )
#define Rain_nextFadeUpdate	( RB_PlayerData( this ).Rain_nextFadeUpdate )
#define Rain_needsUpdate	( RB_PlayerData( this ).Rain_needsUpdate )

// REBIRTH's player functions, run on this SDK's player object
class CRBPlayer : public CBasePlayer
{
public:
	void PlayerMoveForward();
	void PlayerMoveBackward();
	void PlayerMoveLeft();
	void PlayerMoveRight();
	void PlayerCarJump();
	void PlayerCarDuck();
	void PlayerCarHorn();
	void PlayerCarUse();
	void PlayerCarAttack();
	void PlayerCarAttack2();
	void CineToggle( bool activate );
	void RicardoToggle( bool activate );

	bool CarUseTry();     // PlayerUse: get into a car the player looks at
	bool CarPostThink();  // PostThink: drive the car; true = REBIRTH skipped the rest
	void RadarPostThink();
	void RainPostThink();
};

bool CRBPlayer::CarUseTry()
{
	CBaseEntity *pObject = NULL;
	TraceResult tr;
	UTIL_MakeVectors( pev->v_angle );
		UTIL_TraceLine( pev->origin + pev->view_ofs, pev->origin + pev->view_ofs + (gpGlobals->v_forward * PLAYER_SEARCH_RADIUS), dont_ignore_monsters, ENT(pev), &tr );
		if (tr.pHit)
		{
			pObject = CBaseEntity::Instance(tr.pHit);
			if (pObject)
			{
				if (FClassnameIs( pObject->pev, "env_car") || FClassnameIs( pObject->pev, "env_car_brush") || FClassnameIs( pObject->pev, "func_car_brush") || FClassnameIs( pObject->pev, "func_car")  || FClassnameIs( pObject->pev, "car_rally") || FClassnameIs( pObject->pev, "car_fork") || FClassnameIs( pObject->pev, "vehicle_tank"))
				{
					if (flCarUseTime > gpGlobals->time)
						return true;

					//set next possible car using time to 1 seond
					flCarUseTime = gpGlobals->time + 1.0; //only use car every 1 second

					//set car information
					pCar = pObject;

					pev->effects |= EF_NODRAW;

					pev->takedamage		= NULL;
					pev->solid			= SOLID_NOT;
					pev->movetype		= MOVETYPE_NOCLIP;

					SERVER_COMMAND("cl_showplayer 0\n");

					ALERT( at_console, "using car!\n");

					if ( m_pActiveItem )
					{
						m_pActiveItem->Holster();
						pev->weaponmodel = 0;
						pev->viewmodel = 0; 
					}

					m_iHideHUD |= HIDEHUD_WEAPONS;

					EMIT_SOUND( ENT(pev), CHAN_ITEM, "motor_start1.wav", 1, ATTN_NORM );

					saved_flags = pev->flags;
					pev->flags = FL_SPECTATOR;

					Vector vecFor;
					Vector vecUp;
					UTIL_MakeVectorsPrivate(pCar->pev->angles, vecFor, NULL, vecUp);

					if (fl_CarViewOffset <= 0)
						fl_CarViewOffset = 0;
					else if (fl_CarViewOffset >= 512)
						fl_CarViewOffset = 512;

					//pev->origin = pCar->pev->origin - vecFor.Normalize()*64 + vecUp.Normalize()*32;
					//pev->view_ofs = -vecFor.Normalize()*fl_CarViewOffset*2 + vecUp.Normalize()*fl_CarViewOffset;

					pev->origin = pCar->pev->origin - vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);

					pev->angles = UTIL_VecToAngles(vecFor.Normalize()*64 - vecUp.Normalize()*32);
					pev->angles.x = -pev->angles.x;

					pev->v_angle = UTIL_VecToAngles(vecFor.Normalize()*64 - vecUp.Normalize()*32);
					pev->v_angle.x = -pev->v_angle.x;

					pev->fixangle = TRUE;

					return true;
				}
			}
		}
	return false;
}

bool CRBPlayer::CarPostThink()
{
	if( !IsAlive())
		return false;
	//HL: TOWN, handle car
	if (pCar)
	{
		if (pCar->pev->health == 1)
		{
			pCar->Use(this,this,USE_SET,6);
			pCar->pev->health = 2;

			//spawn player next to car position
			Vector vecRight;
			Vector vecCarAngles;
			Vector vecCarOrigin;

			vecCarAngles = pCar->pev->angles;
			vecCarOrigin = pCar->pev->origin;

			UTIL_MakeVectorsPrivate(vecCarAngles, NULL, vecRight, NULL);
			pev->origin = vecCarOrigin - (vecRight.Normalize()*64);
			pev->origin.z += 64; //dont stuck in floor 16???
			pev->angles = vecCarAngles;
			pev->v_angle = vecCarAngles;
			pev->fixangle = TRUE;
			pev->velocity = Vector(0,0,0);
			pev->avelocity = Vector(0,0,0);

			//delete car information
			pev->view_ofs = VEC_VIEW;
			pev->effects &= ~EF_NODRAW;

			pev->takedamage		= DAMAGE_AIM;
			pev->solid			= SOLID_SLIDEBOX;
			pev->movetype		= MOVETYPE_WALK;

			//UTIL_Remove(pCar)
			pCar = NULL;
			
			pev->flags = saved_flags;
			//Restore( CRestore &restore )
			TakeDamage( pev, pev, DamageInfo( 200, DMG_GENERIC ) );

			#if defined( CLIENT_WEAPONS )
				// HACK:	This variable is saved/restored in CBaseMonster as a time variable, but we're using it
				//			as just a counter.  Ideally, this needs its own variable that's saved as a plain float.
				//			Barring that, we clear it out here instead of using the incorrect restored time value.
				m_flNextAttack = UTIL_WeaponTimeBase();
			#endif
			return true;
		}
		pev->flags = FL_SPECTATOR;

		//pev->origin = pCar->pev->origin;
		pev->velocity = pCar->pev->velocity;
		//pev->avelocity = pCar->pev->avelocity;



		if (fl_CarViewOffset <= 0)
			fl_CarViewOffset = 0;
		else if (fl_CarViewOffset >= 512)
			fl_CarViewOffset = 512;




		float fl_viewvalue;
		fl_viewvalue = 1;

		if (pCar->pev->fuser4 < 0)
			fl_viewvalue = -1;


		if (iCarFixAngle == 1)
		{
			Vector vecFor;
			Vector vecUp;
			UTIL_MakeVectorsPrivate(pCar->pev->angles, vecFor, NULL, vecUp);

			pev->angles = UTIL_VecToAngles(fl_viewvalue*vecFor.Normalize()*64 - vecUp.Normalize()*32);
			pev->angles.x = -pev->angles.x;

			pev->v_angle = UTIL_VecToAngles(fl_viewvalue*vecFor.Normalize()*64 - vecUp.Normalize()*32);
			pev->v_angle.x = -pev->v_angle.x;

			pev->fixangle = TRUE;

			pev->origin = pCar->pev->origin - fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
		}
		else if (iCarFixAngle == 2)
		{
			pev->v_angle.x = pev->angles.x = 90;
			pev->v_angle.y = pev->angles.y = pCar->pev->angles.y;
			pev->v_angle.z = pev->angles.z = 0;

			pev->fixangle = TRUE;

			pev->origin = pCar->pev->origin + Vector(0,0,1)*(96+3*fl_CarViewOffset);
		}
		else
		{
			Vector vecViewFor;
			UTIL_MakeVectorsPrivate(pev->v_angle,vecViewFor,NULL,NULL);

			Vector vecLookAt = pCar->pev->origin;
			//vecLookAt.z += 32;

			pev->origin = vecLookAt - vecViewFor.Normalize()*(96+fl_CarViewOffset*1.5);//fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
			if (pev->origin.z < vecLookAt.z)
				pev->origin.z = vecLookAt.z;
		}

		TraceResult tr;

		UTIL_TraceLine(pCar->pev->origin,pev->origin+(pev->origin-pCar->pev->origin).Normalize()*4,ignore_monsters,dont_ignore_glass,ENT(pCar->pev),&tr);

		if (tr.flFraction != 1.0)
		{
			float value;
			value = 1;
			if ((pCar->pev->origin-pev->origin).Length() >= 64)
			{
				value = 32;
			}
			if (tr.vecPlaneNormal)
				pev->origin = tr.vecEndPos + tr.vecPlaneNormal.Normalize()*value;
			else
				pev->origin = tr.vecEndPos + (pCar->pev->origin-pev->origin).Normalize()*value;
		}

		//handle car commands
		PlayerMoveForward(); //movement
		PlayerMoveBackward();
		PlayerMoveLeft();
		PlayerMoveRight();

		PlayerCarJump(); //break
		PlayerCarDuck(); //horn
		PlayerCarHorn(); //horn

		PlayerCarAttack(); //zoom camera in
		PlayerCarAttack2(); //zoom camera out

		if (/*(pev->button & IN_DUCK) ||*/ FBitSet(pev->flags,FL_DUCKING) /*|| (m_afPhysicsFlags & PFLAG_DUCKING)*/ )
		{
			pev->origin.z += 8;
		}


		PlayerCarUse(); //exit

		return true;
	}
//hl rown
	return false;
}

void CRBPlayer::RadarPostThink()
{
	// REBIRTH sent this every frame; here only while the radar is on or just turned off
	static bool s_wasOn[MAX_CLIENTS + 1];
	const int idx = entindex();
	if( !bRadarIsOn && !s_wasOn[idx] )
		return;
	s_wasOn[idx] = bRadarIsOn;
#define RADAR_MAX_X 900
#define RADAR_MAX_Y 900
#define RADAR_MAX_Z 100 // just in case the monsters are just above/below the player
#define RADAR_MAX_ENTITIES 15 

	// SGC Radar stuff
	// Stick radar code in here for now
	// Basically a copy of the barnacles code to check if it's licking people
	Vector vTarget;
	Vector2D vTarget2D;

	// Get the player origin, and create the max/min search area for the radar.
	// any entity within this box will get added to the radar display
	Vector delta = Vector( RADAR_MAX_X, RADAR_MAX_Y, RADAR_MAX_Z );
	Vector mins = pev->origin - delta;
	Vector maxs = pev->origin + delta; 

	// Create entity + coordinate lists for the first x entities
	CBaseEntity *pRadarList[RADAR_MAX_ENTITIES];
	byte iTargetForward[RADAR_MAX_ENTITIES];
	byte iTargetRight[RADAR_MAX_ENTITIES]; 

	byte iTargetNumber = 0; 

// This returns an array of all entities within the box. You could use the entitiesinsphere command too.
// FL_MONSTER just tells it to return all the monsters. You could send FL_CLIENT too - which would 
// return all the players on a multiplayer game.
	int count = UTIL_EntitiesInBox( pRadarList, RADAR_MAX_ENTITIES, mins, maxs, (FL_MONSTER) );

// If count > 0, then there's something to display.
	if ( count )
	{
		for ( int i = 0; i < count; i++ )
		{
			// Run through the pRadarList array, checking that the entity isnt dead, or the current
			// player. If it's something that we really want, translate it's coordinates to the x,y screen
			// coordinates that we want to display. We do this by calculating the vector dot product
			// between the players line of sight and the vector to the entity.
				
			//if( pRadarList[i] != this && pRadarList[i]->pev->deadflag != DEAD_DEAD) // ignore this player and the dead
		//	if (!FClassnameIs( pRadarList[i]->pev, "monster_scientist" ))	
		
//			if ( (pRadarList[i]->Classify() == CLASS_PLAYER_ALLY) || (pRadarList[i]->Classify() == CLASS_HUMAN_PASSIVE))
		//		
			if ( (FClassnameIs( pRadarList[i]->pev, "monster_hevsci" )) || (FClassnameIs( pRadarList[i]->pev, "monster_barney_hev")) )
			{
				if( pRadarList[i] != this && pRadarList[i]->pev->deadflag != DEAD_DYING) // ignore this player and the dead
				if( pRadarList[i] != this && pRadarList[i]->pev->deadflag != DEAD_DEAD) // ignore this player and the dead
				{
					// Found target possibly in range
					// Get Target vector + flatten (x, y only - ignoring height)
					vTarget = pRadarList[i]->pev->origin - (pev->origin + pev->view_ofs);
					vTarget2D = vTarget.Make2D(); 

					// set v_right/v_forward vectors to the current line of sight
					UTIL_MakeVectors( pev->angles ); 

					// DotProduct gives us the target vector in relation to the line of sight (go and look at a maths book...)
					// Divide it by the maximum range, so that altering the radar range doesnt start doing wierd things
					// to the display
					float fTargetRight = (DotProduct( vTarget2D, gpGlobals->v_right.Make2D() ) / RADAR_MAX_X);
					float fTargetForward = (DotProduct( vTarget2D, gpGlobals->v_forward.Make2D() ) / RADAR_MAX_Y);


					// Convert to bytes for sending to the HUD (i.e. convert it to an integer from 0->256, where
					// 128 means the centre of the display).
					// Check that the target isnt out of range too, since when
					// you bring line-of-sight into the equation, we can pick up entities
					// that are outside the screen coordinates
					if (fTargetRight > -1 && fTargetRight < 1 && fTargetForward > -1 && fTargetForward < 1)
					{
						// In range, so add it to array
						iTargetRight[iTargetNumber] = 128 * (1 + fTargetRight);
						iTargetForward[iTargetNumber] = 128 * (1 + fTargetForward);
						iTargetNumber ++;

						//si el jugador estÃ¡ vivo y tiene el radar encendido, hacer sonido de alerta
						//EDIT: now is client side sounds
						/*
						if ( IsAlive() && bRadarIsOn)
						{
							if ( m_flRadarNextSoundTime < gpGlobals->time )
							{
								EMIT_SOUND( ENT(pev), CHAN_VOICE, "player/radar_warning.wav", 1.0, ATTN_NORM );
								m_flRadarNextSoundTime = gpGlobals->time + 1;
							}
						}*/
						
						if (count >= 10)
						{
							SetSuitUpdate( "!HEV_BIOREAD", 10 );
						}
					//	SetSuitUpdate("!HEV_BIOREAD", FALSE, 15);
					//	ALERT(at_console, "count is :%i\n",count );
					} 
				}//cierre classname
			}//cierre classname
		}
	}


//ALERT( at_console, "Sending Target Info\n"); 

// Send coordinates to CHudRadar to draw
	MESSAGE_BEGIN( MSG_ONE, gmsgHudRadar, NULL, pev ); // Set the message parameters - what type of msg + where to send 
	
	WRITE_BYTE( bRadarIsOn );
	
	WRITE_BYTE( iTargetNumber ); // total number of targets on the radar 
	for( int j = 0; j < iTargetNumber; j++)
	{ 
		// send x, y coordinates
		// we could also send the target class type etc., if we wanted so that we could draw things in diff colours
		WRITE_BYTE( iTargetRight[j] );
		WRITE_BYTE( iTargetForward[j] );
	}
	MESSAGE_END();
}

void CRBPlayer::RainPostThink()
{
	// calculate and update rain fading
	if (Rain_endFade > 0)
	{
		if (gpGlobals->time < Rain_endFade)
		{ // we're in fading process
			if (Rain_nextFadeUpdate <= gpGlobals->time)
			{
				int secondsLeft = Rain_endFade - gpGlobals->time + 1;

				Rain_dripsPerSecond += (Rain_ideal_dripsPerSecond - Rain_dripsPerSecond) / secondsLeft;
				Rain_windX += (Rain_ideal_windX - Rain_windX) / (float)secondsLeft;
				Rain_windY += (Rain_ideal_windY - Rain_windY) / (float)secondsLeft;
				Rain_randX += (Rain_ideal_randX - Rain_randX) / (float)secondsLeft;
				Rain_randY += (Rain_ideal_randY - Rain_randY) / (float)secondsLeft;

				Rain_nextFadeUpdate = gpGlobals->time + 1; // update once per second
				Rain_needsUpdate = 1;

				ALERT(at_aiconsole, "Rain fading: curdrips: %i, idealdrips %i\n", Rain_dripsPerSecond, Rain_ideal_dripsPerSecond);
			}
		}
		else
		{ // finish fading process
			Rain_nextFadeUpdate = 0;
			Rain_endFade = 0;

			Rain_dripsPerSecond = Rain_ideal_dripsPerSecond;
			Rain_windX = Rain_ideal_windX;
			Rain_windY = Rain_ideal_windY;
			Rain_randX = Rain_ideal_randX;
			Rain_randY = Rain_ideal_randY;
			Rain_needsUpdate = 1;

			ALERT(at_aiconsole, "Rain fading finished at %i drips\n", Rain_dripsPerSecond);
		}		
	}

	// send rain message
	if (Rain_needsUpdate)
	{
	//search for rain_settings entity
		float raindistance, rainheight;
		int rainmode;
		if( RB_GetRainSettings( raindistance, rainheight, rainmode ))
		{
			// rain allowed on this map; constant rain_modify settings override the fade
			int drips; float wx, wy, rx, ry;
			if( RB_GetConstantRainModify( drips, wx, wy, rx, ry ))
			{
				Rain_dripsPerSecond = drips;
				Rain_windX = wx;
				Rain_windY = wy;
				Rain_randX = rx;
				Rain_randY = ry;
				Rain_endFade = 0;
			}

			MESSAGE_BEGIN(MSG_ONE, gmsgRainData, NULL, pev);
				WRITE_SHORT(Rain_dripsPerSecond);
				WRITE_COORD(raindistance);
				WRITE_COORD(Rain_windX);
				WRITE_COORD(Rain_windY);
				WRITE_COORD(Rain_randX);
				WRITE_COORD(Rain_randY);
				WRITE_SHORT(rainmode);
				WRITE_COORD(rainheight);
			MESSAGE_END();

			if (Rain_dripsPerSecond)
				ALERT(at_aiconsole, "Sending enabling rain message\n");
			else
				ALERT(at_aiconsole, "Sending disabling rain message\n");
		}
		else
		{ // no rain on this map
			Rain_dripsPerSecond = 0;
			Rain_windX = 0;
			Rain_windY = 0;
			Rain_randX = 0;
			Rain_randY = 0;
			Rain_ideal_dripsPerSecond = 0;
			Rain_ideal_windX = 0;
			Rain_ideal_windY = 0;
			Rain_ideal_randX = 0;
			Rain_ideal_randY = 0;
			Rain_endFade = 0;
			Rain_nextFadeUpdate = 0;

			ALERT(at_aiconsole, "Clearing rain data\n");
		}

		Rain_needsUpdate = 0;
	}
}

void CRBPlayer::PlayerMoveForward ()
{
	if (!(pev->button & IN_FORWARD) || !pCar)
		return;

	pCar->Use(this, this, USE_SET, 0);
}

void CRBPlayer::PlayerMoveBackward ()
{
	if (!(pev->button & IN_BACK) || !pCar)
		return;

	pCar->Use(this, this, USE_SET, 1);
}

void CRBPlayer::PlayerMoveLeft ()
{
	if (!pCar)
		return;

	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_MOVELEFT))
	{
		if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_MOVERIGHT))
		{
			pCar->Use(this, this, USE_SET, 7);
		}
		return;
	}

	pCar->Use(this, this, USE_SET, 2);
}

void CRBPlayer::PlayerMoveRight ()
{
	if (!pCar)
		return;

	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_MOVERIGHT))
	{
		if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_MOVELEFT))
		{
			pCar->Use(this, this, USE_SET, 8);
		}
		return;
	}

	pCar->Use(this, this, USE_SET, 3);
}

void CRBPlayer::PlayerCarJump ()
{
	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_JUMP) || !pCar)
		return;

	pCar->Use(this, this, USE_SET, 4);
}

void CRBPlayer::PlayerCarHorn ()
{
	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_RELOAD) || !pCar)
		return;

	if (flCarHornTime > gpGlobals->time)
		return;

	flCarHornTime = gpGlobals->time + 1.0;

	pCar->Use(this, this, USE_SET, 5);
}

void CRBPlayer::PlayerCarDuck ()
{
	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_DUCK) || !pCar)
		return;

	if (flCarDuckTime > gpGlobals->time)
		return;

	flCarDuckTime = gpGlobals->time + 0.5;

	switch (iCarFixAngle)
	{
	case 0:
		iCarFixAngle = 1;
		break;
	case 1:
		iCarFixAngle = 2;
		break;
	case 2:
	default:
		iCarFixAngle = 0;
		break;
	}
}

void CRBPlayer::PlayerCarAttack ()
{
	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_ATTACK) || !pCar)
		return;

	if (iCarFixAngle == 1)
		fl_CarViewOffset += 1;
	else
		fl_CarViewOffset += 3;

	if (fl_CarViewOffset <= 0)
		fl_CarViewOffset = 0;
	else if (fl_CarViewOffset >= 512)
		fl_CarViewOffset = 512;


	Vector vecFor;
	Vector vecUp;
	UTIL_MakeVectorsPrivate(pCar->pev->angles, vecFor, NULL, vecUp);

	float fl_viewvalue;
	fl_viewvalue = 1;

	if (pCar->pev->fuser4 < 0)
		fl_viewvalue = -1;

	if (iCarFixAngle == 1)
	{
		pev->origin = pCar->pev->origin - fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
	}
	else if (iCarFixAngle == 2)
	{
		pev->v_angle.x = pev->angles.x = 90;
		pev->v_angle.y = pev->angles.y = pCar->pev->angles.y;
		pev->v_angle.z = pev->angles.z = 0;

		pev->fixangle = TRUE;

		pev->origin = pCar->pev->origin + Vector(0,0,1)*(96+3*fl_CarViewOffset);
	}
	else
	{
		Vector vecViewFor;
		UTIL_MakeVectorsPrivate(pev->v_angle,vecViewFor,NULL,NULL);

		Vector vecLookAt = pCar->pev->origin;

		pev->origin = vecLookAt - vecViewFor.Normalize()*(96+fl_CarViewOffset*1.5);//fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
		if (pev->origin.z < vecLookAt.z)
			pev->origin.z = vecLookAt.z;
	}

		TraceResult tr;

		UTIL_TraceLine(pCar->pev->origin,pev->origin,ignore_monsters,dont_ignore_glass,ENT(pCar->pev),&tr);

		if (tr.flFraction != 1.0)
		{
			float value;
			value = 1;
			if ((pCar->pev->origin-pev->origin).Length() >= 64)
			{
				value = 32;
			}
			if (tr.vecPlaneNormal)
				pev->origin = tr.vecEndPos + tr.vecPlaneNormal.Normalize()*value;
			else
				pev->origin = tr.vecEndPos + (pCar->pev->origin-pev->origin).Normalize()*value;
		}
}

void CRBPlayer::PlayerCarAttack2 ()
{
	if ( !((pev->button | m_afButtonPressed | m_afButtonReleased) & IN_ATTACK2) || !pCar)
		return;

	if (iCarFixAngle == 1)
		fl_CarViewOffset -= 1;
	else
		fl_CarViewOffset -= 3;


	if (fl_CarViewOffset <= 0)
		fl_CarViewOffset = 0;
	else if (fl_CarViewOffset >= 512)
		fl_CarViewOffset = 512;

	Vector vecFor;
	Vector vecUp;
	UTIL_MakeVectorsPrivate(pCar->pev->angles, vecFor, NULL, vecUp);

	float fl_viewvalue;
	fl_viewvalue = 1;

	if (pCar->pev->fuser4 < 0)
		fl_viewvalue = -1;

	if (iCarFixAngle == 1)
	{
		pev->origin = pCar->pev->origin - fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
	}
	else if (iCarFixAngle == 2)
	{
		pev->v_angle.x = pev->angles.x = 90;
		pev->v_angle.y = pev->angles.y = pCar->pev->angles.y;
		pev->v_angle.z = pev->angles.z = 0;

		pev->fixangle = TRUE;

		pev->origin = pCar->pev->origin + Vector(0,0,1)*(96+3*fl_CarViewOffset);
	}
	else
	{
		Vector vecViewFor;
		UTIL_MakeVectorsPrivate(pev->v_angle,vecViewFor,NULL,NULL);

		Vector vecLookAt = pCar->pev->origin;

		pev->origin = vecLookAt - vecViewFor.Normalize()*(96+fl_CarViewOffset*1.5);//fl_viewvalue*vecFor.Normalize()*(64+2*fl_CarViewOffset) + vecUp.Normalize()*(32+fl_CarViewOffset);
		if (pev->origin.z < vecLookAt.z)
			pev->origin.z = vecLookAt.z;
	}

		TraceResult tr;

		UTIL_TraceLine(pCar->pev->origin,pev->origin,ignore_monsters,dont_ignore_glass,ENT(pCar->pev),&tr);

		if (tr.flFraction != 1.0)
		{
			float value;
			value = 1;
			if ((pCar->pev->origin-pev->origin).Length() >= 64)
			{
				value = 32;
			}
			if (tr.vecPlaneNormal)
				pev->origin = tr.vecEndPos + tr.vecPlaneNormal.Normalize()*value;
			else
				pev->origin = tr.vecEndPos + (pCar->pev->origin-pev->origin).Normalize()*value;
		}
}

void CRBPlayer::PlayerCarUse ()
{
	// a new press of USE gets out (REBIRTH checked "held", so holding the key a moment
	// longer when getting in threw the player straight back out)
	if ( !(m_afButtonPressed & IN_USE) || !pCar)
		return;

		if (flCarUseTime > gpGlobals->time)
			return;

		//set next possible car using time to 1 seond
		flCarUseTime = gpGlobals->time + 1.0; //only use car every 1 second

		pCar->Use(this,this,USE_SET,6);

		//spawn player next to car position
		Vector vecRight;
		Vector vecCarAngles;
		Vector vecCarOrigin;

		vecCarAngles = pCar->pev->angles;
		vecCarOrigin = pCar->pev->origin;

		UTIL_MakeVectorsPrivate(vecCarAngles, NULL, vecRight, NULL);
		pev->origin = vecCarOrigin - (vecRight.Normalize()*64);

		pev->origin.z += 64; //dont stuck in floor
		DROP_TO_FLOOR ( ENT(pev) );

		pev->angles = vecCarAngles;
		pev->v_angle = vecCarAngles;
		pev->fixangle = TRUE;
		pev->velocity = Vector(0,0,0);
		pev->avelocity = Vector(0,0,0);

		//delete car information
		pev->view_ofs = VEC_VIEW;
		pev->effects &= ~EF_NODRAW;

		pev->takedamage		= DAMAGE_AIM;
		pev->solid			= SOLID_SLIDEBOX;
		pev->movetype		= MOVETYPE_WALK;

		pCar = NULL;

		if ( m_pActiveItem )
			m_pActiveItem->Deploy();

		ALERT( at_console, "stopped using car!\n");

		SERVER_COMMAND("cl_showplayer 1\n");	

		m_iHideHUD &= ~HIDEHUD_WEAPONS;

		EMIT_SOUND( ENT(pev), CHAN_ITEM, "motor_shut_off1.wav", 1, ATTN_NORM );

		pev->flags = saved_flags;
}

void CRBPlayer::CineToggle(bool activate)
{
	if (activate && !m_fCineOn) 
	{
		m_fCineOn = TRUE; // activate the NVG

		// inform the client about the change
		MESSAGE_BEGIN(MSG_ONE, gmsgCine, NULL, pev);
			WRITE_BYTE( 1 );
		MESSAGE_END( );
	} 
	else if (!activate && m_fCineOn) 
	{	
		m_fCineOn = FALSE; // deactivate the NVG

		// inform the client about the change
		MESSAGE_BEGIN(MSG_ONE, gmsgCine, NULL, pev);
			WRITE_BYTE( 0 );
		MESSAGE_END( );
	}
}

void CRBPlayer::RicardoToggle(bool activate)
{
	if (activate && !m_fRicardoOn) 
	{
		m_fRicardoOn = TRUE; // activate the NVG

		// inform the client about the change
		MESSAGE_BEGIN(MSG_ONE, gmsgRicardo, NULL, pev);
			WRITE_BYTE( 1 );
		MESSAGE_END( );
	} 
	else if (!activate && m_fRicardoOn) 
	{	
		m_fRicardoOn = FALSE; // deactivate the NVG

		// inform the client about the change
		MESSAGE_BEGIN(MSG_ONE, gmsgRicardo, NULL, pev);
			WRITE_BYTE( 0 );
		MESSAGE_END( );
	}
}

} // namespace rb

#undef pCar
#undef flCarUseTime
#undef fl_CarViewOffset
#undef iCarFixAngle
#undef flCarFixUseTime
#undef saved_flags
#undef flCarHornTime
#undef flCarDuckTime
#undef m_fCineOn
#undef m_fRicardoOn
#undef bRadarIsOn
#undef Rain_dripsPerSecond
#undef Rain_windX
#undef Rain_windY
#undef Rain_randX
#undef Rain_randY
#undef Rain_ideal_dripsPerSecond
#undef Rain_ideal_windX
#undef Rain_ideal_windY
#undef Rain_ideal_randX
#undef Rain_ideal_randY
#undef Rain_endFade
#undef Rain_nextFadeUpdate
#undef Rain_needsUpdate

// ---- this SDK's player calls in here (player.cpp / client.cpp) ----
namespace rb {

static CRBPlayer *RBP( CBasePlayer *p ) { return static_cast<CRBPlayer *>( p ); }

// REBIRTH PlayerUse: get into a car the player is looking at
bool RB_PlayerUse( CBasePlayer *pPlayer )
{
	if( !( pPlayer->pev->button & IN_USE ) && !( pPlayer->m_afButtonPressed & IN_USE ))
		return false;
	return RBP( pPlayer )->CarUseTry();
}

// REBIRTH PostThink additions. Returns true while driving (REBIRTH skipped the rest).
extern cvar_t rb_hevnoise;

// REBIRTH player.cpp: the XP points on the HUD (once there are any - trigger_xppoints,
// xp_point_*) and the broken-HEV noise (rb_hevnoise)
static void RB_HudPostThink( CBasePlayer *pPlayer )
{
	RBPlayerData &d = RB_PlayerData( pPlayer );
	const bool suit = pPlayer->IsAlive() && pPlayer->HasSuit();

	const int xp = (int)CVAR_GET_FLOAT( "xp_points" );
	if( suit && xp > 0 && xp != d.money )
	{
		d.money = xp;
		MESSAGE_BEGIN( MSG_ONE, gmsgMoney, NULL, pPlayer->pev );
			WRITE_SHORT( xp );
		MESSAGE_END();
	}

	const bool noise = suit && rb_hevnoise.value != 0 && pPlayer->pev->armorvalue <= 0;
	if( noise != d.nightVision )
	{
		d.nightVision = noise;
		MESSAGE_BEGIN( MSG_ONE, gmsgNVGActivate, NULL, pPlayer->pev );
			WRITE_BYTE( noise ? 1 : 0 );
		MESSAGE_END();
	}
}

bool RB_PlayerPostThink( CBasePlayer *pPlayer )
{
	CRBPlayer *p = RBP( pPlayer );
	RB_HudPostThink( pPlayer );
	p->RadarPostThink();
	p->RainPostThink();
	pPlayer->b_InFuncSemtexZone = FALSE; // func_semtex_zone sets it again while touched
	if( RB_PlayerData( pPlayer ).car )
		return p->CarPostThink();
	return false;
}

bool RB_PlayerInCar( CBasePlayer *pPlayer )
{
	return RB_PlayerData( pPlayer ).car != 0;
}

void RB_PlayerSpawn( CBasePlayer *pPlayer )
{
	RBPlayerData &d = RB_PlayerData( pPlayer );
	EHANDLE none;
	d.car = none;
	d.m_fCineOn = d.m_fRicardoOn = false;
	d.Rain_needsUpdate = 1; // REBIRTH sent the rain state on spawn
}

// REBIRTH client commands (REBIRTH client.cpp). Only names this SDK doesn't use.
bool RB_ClientCommand( CBasePlayer *pPlayer, const char *pcmd )
{
	entvars_t *pev = pPlayer->pev;
	RBPlayerData &d = RB_PlayerData( pPlayer );
	CRBPlayer *p = RBP( pPlayer );
	if( FStrEq( pcmd, "cinebars" ))
		p->CineToggle( !d.m_fCineOn );
	else if( FStrEq( pcmd, "menubackground" ))
		p->RicardoToggle( !d.m_fRicardoOn );
	else if( FStrEq( pcmd, "radar" ))
	{
		d.bRadarIsOn = !d.bRadarIsOn;
		ClientPrint( pev, HUD_PRINTCENTER, d.bRadarIsOn ? "#RadarOn" : "#RadarOff" );
	}
	else if( FStrEq( pcmd, "stealth" ))
	{
		d.m_fStealth = !d.m_fStealth;
		ClientPrint( pev, HUD_PRINTCENTER, d.m_fStealth ? "#StealthOn" : "#StealthOff" );
	}
	else if( FStrEq( pcmd, "hev_voice" ))
	{
		d.m_bHEVPlayVoice = !d.m_bHEVPlayVoice;
		ClientPrint( pev, HUD_PRINTCENTER, d.m_bHEVPlayVoice ? "#VoiceOn" : "#VoiceOff" );
	}
	else if( FStrEq( pcmd, "firemode" ))
	{
		d.m_fFireMode = ( d.m_fFireMode + 1 ) % 3;
		static const char *modes[] = { "#OICW_RifleMode", "#OICW_GlMode", "#OICW_AutoMode" };
		ClientPrint( pev, HUD_PRINTCENTER, modes[d.m_fFireMode] );
	}
	else if( FStrEq( pcmd, "select1" ) || FStrEq( pcmd, "select2" ) || FStrEq( pcmd, "select3" ))
	{
		// answers for trigger_dialogue
		CVAR_SET_STRING( "selection", pcmd + 6 );
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM );
	}
	else if( FStrEq( pcmd, "score" ))
	{
		char szText[201];
		hudtextparms_t hText = {};
		snprintf( szText, sizeof( szText ), "Monsters Killed: %i\nHeadshots: %i\nKnifed: %i\n",
			(int)CVAR_GET_FLOAT( "score_killed" ), (int)CVAR_GET_FLOAT( "score_head" ), (int)CVAR_GET_FLOAT( "score_knifed" ));
		hText.channel = 3; hText.x = -1; hText.y = 0.65f; hText.effect = 0;
		hText.r1 = hText.g1 = hText.b1 = 255; hText.a1 = 255;
		hText.fadeinTime = 0.05f; hText.fadeoutTime = 0.5f; hText.holdTime = 5; hText.fxTime = 0.25f;
		UTIL_HudMessage( pPlayer, hText, szText );
	}
	else if( FStrEq( pcmd, "clear_score" ))
	{
		CVAR_SET_FLOAT( "score_killed", 0 );
		CVAR_SET_FLOAT( "score_head", 0 );
		CVAR_SET_FLOAT( "score_knifed", 0 );
	}
	else if( FStrEq( pcmd, "showmap" ))
		SERVER_COMMAND( "camera camera_map\n" );
	else if( FStrEq( pcmd, "playaudio" ))
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgRBPlayMP3, NULL, ENT( pev ));
			WRITE_STRING( CMD_ARGV( 1 ));
		MESSAGE_END();
	}
	else if( FStrEq( pcmd, "reinit_particles" ))
		RB_ClientInit( pPlayer->edict() );
	else
		return false;
	return true;
}

} // namespace rb

bool RB_ClientCommandEntry( CBasePlayer *pPlayer, const char *pcmd )
{
	return rb::RB_ClientCommand( pPlayer, pcmd );
}
