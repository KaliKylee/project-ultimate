// Ported from ArrangeMode: REBIRTH (see rebirth/README.md)
/*
rb_triggers.cpp - ArrangeMode: REBIRTH triggers (dialogue, points, cvar check, on-sight,
semtex/secret zones, sunflare, FMOD music, menus, xp) and the Battle Grounds
particle/grass emitters (from REBIRTH triggers.cpp, func_grass.cpp, particle_emitter.cpp).
*/
#include "rb_compat.h"
#include "player.h"
#include "saverestore.h"
#include "gamerules.h"
#include "shake.h"
#include "weapons.h"

#ifndef SF_TRIGGER_PUSH_START_OFF
#define SF_TRIGGER_PUSH_START_OFF	2
#endif
#ifndef SF_TRIGGER_HURT_TARGETONCE
#define SF_TRIGGER_HURT_TARGETONCE	1
#endif
#ifndef SF_TRIGGER_HURT_START_OFF
#define SF_TRIGGER_HURT_START_OFF	2
#endif
#ifndef SF_TRIGGER_HURT_NO_CLIENTS
#define SF_TRIGGER_HURT_NO_CLIENTS	8
#endif
#ifndef SF_TRIGGER_HURT_CLIENTONLYFIRE
#define SF_TRIGGER_HURT_CLIENTONLYFIRE	16
#endif
#ifndef SF_TRIGGER_HURT_CLIENTONLYTOUCH
#define SF_TRIGGER_HURT_CLIENTONLYTOUCH 32
#endif
#ifndef SF_AUTO_FIREONCE
#define SF_AUTO_FIREONCE		0x0001
#endif
#ifndef SF_RELAY_FIREONCE
#define SF_RELAY_FIREONCE		0x0001
#endif
#ifndef SF_DONT_SEND_CINEBARS
#define SF_DONT_SEND_CINEBARS  	0x0002
#endif
#ifndef SF_MULTIMAN_CLONE
#define SF_MULTIMAN_CLONE		0x80000000
#endif
#ifndef SF_MULTIMAN_THREAD
#define SF_MULTIMAN_THREAD		0x00000001
#endif
#ifndef SF_RENDER_MASKFX
#define SF_RENDER_MASKFX	(1<<0)
#endif
#ifndef SF_RENDER_MASKAMT
#define SF_RENDER_MASKAMT	(1<<1)
#endif
#ifndef SF_RENDER_MASKMODE
#define SF_RENDER_MASKMODE	(1<<2)
#endif
#ifndef SF_RENDER_MASKCOLOR
#define SF_RENDER_MASKCOLOR	(1<<3)
#endif
#ifndef SF_REMOVE_ON_FIRE
#define SF_REMOVE_ON_FIRE 1
#endif
#ifndef SF_CHANGELEVEL_USEONLY
#define SF_CHANGELEVEL_USEONLY		0x0002
#endif
#ifndef MAX_ENTITY
#define MAX_ENTITY 512
#endif
#ifndef SF_ENDSECTION_USEONLY
#define SF_ENDSECTION_USEONLY		0x0001
#endif
#ifndef SF_CAMERA_PLAYER_POSITION
#define SF_CAMERA_PLAYER_POSITION	1
#endif
#ifndef SF_CAMERA_PLAYER_TARGET
#define SF_CAMERA_PLAYER_TARGET		2
#endif
#ifndef SF_CAMERA_PLAYER_TAKECONTROL
#define SF_CAMERA_PLAYER_TAKECONTROL 4
#endif
#ifndef SF_ONSIGHT_NOLOS
#define SF_ONSIGHT_NOLOS		0x00001
#endif
#ifndef SF_ONSIGHT_NOGLASS
#define SF_ONSIGHT_NOGLASS		0x00002
#endif
#ifndef SF_ONSIGHT_STATECHECK
#define SF_ONSIGHT_STATECHECK	0x00004
#endif
#ifndef SF_ONSIGHT_ACTIVE
#define SF_ONSIGHT_ACTIVE		0x08000
#endif
#ifndef SF_ONSIGHT_DEMAND
#define SF_ONSIGHT_DEMAND		0x10000
#endif
#ifndef SF_FADESCREEN
#define SF_FADESCREEN		8
#endif
#ifndef SF_CHANGECOLORS
#define SF_CHANGECOLORS		16
#endif
#ifndef SF_CHEAPSUNFLARE
#define SF_CHEAPSUNFLARE	32
#endif
#ifndef SF_DONTUSELOD
#define SF_DONTUSELOD			8
#endif
#ifndef SF_USELOD_HIGH
#define SF_USELOD_HIGH			16
#endif
#ifndef SF_USELOD_LOW
#define SF_USELOD_LOW			32
#endif
#ifndef SF_LOWLIGHT
#define SF_LOWLIGHT			128
#endif
#ifndef SF_SNOW
#define SF_SNOW				256
#endif
#ifndef SF_DEBUG_MODE
#define SF_DEBUG_MODE		1024
#endif
#ifndef FUNC_GRASS
#define FUNC_GRASS
#endif
#ifndef SF_GRASS_ACTIVE
#define SF_GRASS_ACTIVE 1
#endif
#ifndef PATICLE_EMITTER
#define PATICLE_EMITTER
#endif

#ifndef SF_REMOVE_ON_FIRE
#define SF_REMOVE_ON_FIRE		1
#endif
#ifndef SF_GRASS_ACTIVE
#define SF_GRASS_ACTIVE 1
#endif

// REBIRTH zones: brush triggers (InitTrigger from REBIRTH's CBaseTrigger)
static void RB_InitTrigger( CBaseEntity *e )
{
	if( e->pev->angles != g_vecZero )
		SetMovedir( e->pev );
	e->pev->solid = SOLID_TRIGGER;
	e->pev->movetype = MOVETYPE_NONE;
	SET_MODEL( e->edict(), STRING( e->pev->model ));
	if( CVAR_GET_FLOAT( "showtriggers" ) == 0 )
		SetBits( e->pev->effects, EF_NODRAW );
}

namespace rb {

const unsigned int SF_START_ON = 1;

//==================== from REBIRTH triggers.cpp ====================
class CTriggerDialog : public CBaseDelay
{
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	void EXPORT ButtonsThink();
	void EXPORT ResponsesList();

	void EXPORT HisResponse1();
	void EXPORT HisResponse2();
	void EXPORT HisResponse3();

	void EXPORT FireAfterResponse();

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	//string_t fh_InitialQuestion;//usando pev noise

	string_t fh_HisResponseOne;
	string_t fh_HisResponseTwo;
	string_t fh_HisResponseThird;

	float fh_DelayTheirResponse;

	float fh_MyRespOnePoints;
	float fh_MyRespTwoPoints;
	float fh_MyRespThirdPoints;

	string_t fh_FireRespOne;
	string_t fh_FireRespTwo;
	string_t fh_FireRespThird;

	string_t fh_FireAfter;
	float fh_FireAfterDelay;

	bool ResponseSended;
};

LINK_ENTITY_TO_CLASS( trigger_dialogue, CTriggerDialog );

TYPEDESCRIPTION CTriggerDialog::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerDialog, fh_HisResponseOne, FIELD_STRING ),
	DEFINE_FIELD( CTriggerDialog, fh_HisResponseTwo, FIELD_STRING ),
	DEFINE_FIELD( CTriggerDialog, fh_HisResponseThird, FIELD_STRING ),

	DEFINE_FIELD( CTriggerDialog, fh_DelayTheirResponse, FIELD_FLOAT ),

	DEFINE_FIELD( CTriggerDialog, fh_MyRespOnePoints, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerDialog, fh_MyRespTwoPoints, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerDialog, fh_MyRespThirdPoints, FIELD_FLOAT ),

	DEFINE_FIELD( CTriggerDialog, fh_FireRespOne, FIELD_STRING ),
	DEFINE_FIELD( CTriggerDialog, fh_FireRespTwo, FIELD_STRING ),
	DEFINE_FIELD( CTriggerDialog, fh_FireRespThird, FIELD_STRING ),

	DEFINE_FIELD( CTriggerDialog, fh_FireAfter, FIELD_STRING ),
	DEFINE_FIELD( CTriggerDialog, fh_FireAfterDelay, FIELD_FLOAT ),

	DEFINE_FIELD( CTriggerDialog, ResponseSended, FIELD_BOOLEAN ),
};

IMPLEMENT_SAVERESTORE( CTriggerDialog, CBaseDelay );

void CTriggerDialog::KeyValue( KeyValueData *pkvd )
{	
	//DELAY ANTES DE SU RESPUESTA
	if (FStrEq(pkvd->szKeyName, "delay_their_response"))//
	{
		fh_DelayTheirResponse = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	//PUNTOS POR RESPUESTA
	else if (FStrEq(pkvd->szKeyName, "response_one_points"))//
	{
		fh_MyRespOnePoints = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "response_two_points"))//
	{
		fh_MyRespTwoPoints = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "response_third_points"))//
	{
		fh_MyRespThirdPoints = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	//ACTIVAR DESPUES DE MI X RESPUESTA
	else if (FStrEq(pkvd->szKeyName, "response_one_fire"))//
	{
		fh_FireRespOne = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "response_two_fire"))//
	{
		fh_FireRespTwo = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "response_third_fire"))//
	{
		fh_FireRespThird = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "fire_after"))//
	{
		fh_FireAfter = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "fire_after_delay"))//
	{
		fh_FireAfterDelay =  atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}

	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerDialog::Spawn()
{
	/*
	UTIL_SetSize( pev, Vector(-10, -10, -10), Vector(10, 10, 10));
	//bsp?
	pev->solid		= SOLID_BBOX;//solid not
	pev->movetype	= MOVETYPE_NOCLIP; //MOVETYPE_NOCLIP; 

	UTIL_SetOrigin( pev, pev->origin );
	*/
}

void CTriggerDialog::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	CBaseEntity *pPlayer = CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );

//	if (!pActivator->IsPlayer()) // activator should be a player
//		return;

	//borrar cualquier numero disponible
	CVAR_SET_STRING( "selection", "0" );
	ResponseSended = FALSE;//resetear checkeo de envio de respuesta
	
	if ( !( pev->spawnflags & SF_DONT_SEND_CINEBARS ) )
	SERVER_COMMAND( "cinebars\n" );//started dialogue

	ALERT ( at_console, "CTriggerDialog::Use\n"); 

//	if ( pev->spawnflags & SF_RELAY_FIREONCE )
//		UTIL_Remove( this );
	
	if (pev->noise)//una pregunta
	{
		//UTIL_ShowMessageAll( STRING(pev->noise) );//enviar lista de respuestas ahora			
		UTIL_ShowMessage( STRING(pev->noise), pPlayer );
		EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM); 

		SetThink ( &CTriggerDialog::ResponsesList );//enviar la lista de respuestas en 5 segundos
		pev->nextthink = gpGlobals->time + 2.5;//EDIT: 5 no es demasiado?? Hagamos la mitad
	}
}

void CTriggerDialog::ResponsesList()
{		
	CBaseEntity *pPlayer = CBaseEntity::Instance( g_engfuncs.pfnPEntityOfEntIndex( 1 ) );

	ALERT ( at_console, "CTriggerDialog::ResponsesList\n"); 

	UTIL_ShowMessage( STRING(pev->message), pPlayer );
	EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM); 

	SetThink ( &CTriggerDialog::ButtonsThink );//pasar al think para comprobar cada boton
	pev->nextthink = gpGlobals->time + 2.5;//pasar a responder en 5 segundos
}

void CTriggerDialog::ButtonsThink()
{	
	ALERT ( at_console, "CTriggerDialog::ButtonsThink, Points: %f\n", CVAR_GET_FLOAT( "totaldialogpoints" )); 
	CBasePlayer *pPlayer = GetClassPtr((CBasePlayer *)pev);

	//en Clientcommand se comprueba si se presionan y se vuelven verdaderos
	//este think comprueba si es verdadero algun valor, envia la funcion
	//e inmediatamnente resetea el valor a 0, para ser usado despues
		
	int iTotalDialogPoints = CVAR_GET_FLOAT( "totaldialogpoints" );

	if(ResponseSended == FALSE)//Si no fue enviado
	{
		UTIL_ShowMessageAll( STRING(ALLOC_STRING("CONV_HELP")));

		if ( CVAR_GET_FLOAT( "selection" ) == 1 )
		{		
			//pPlayer->iDialogueTotalPoints += fh_MyRespOnePoints;
			CVAR_SET_FLOAT( "totaldialogpoints", ( iTotalDialogPoints += fh_MyRespOnePoints ) );

			FireTargets( STRING(fh_FireRespOne), this, this, USE_TOGGLE, 0 );//use on?

			SetThink ( &CTriggerDialog::HisResponse1 );//pasar al think de la respuesta del otro
//			pev->nextthink = gpGlobals->time + fh_DelayTheirResponse;//pasar a responder en X segundos
			pev->nextthink = gpGlobals->time + 2.5;//pasar a responder en X segundos
				
			//UTIL_ShowMessageAll( STRING(ALLOC_STRING("")));//mmm esto no sobreescribe nada...
			ResponseSended = TRUE;
		}
			
		if ( CVAR_GET_FLOAT( "selection" ) == 2 )
		{
			//pPlayer->iDialogueTotalPoints += fh_MyRespTwoPoints;
			CVAR_SET_FLOAT( "totaldialogpoints", ( iTotalDialogPoints += fh_MyRespTwoPoints ) );

			FireTargets( STRING(fh_FireRespTwo), this, this, USE_TOGGLE, 0 );

			SetThink ( &CTriggerDialog::HisResponse2 );//pasar al think de la respuesta del otro
//			pev->nextthink = gpGlobals->time + fh_DelayTheirResponse;//pasar a responder en X segundos
			pev->nextthink = gpGlobals->time + 2.5;//pasar a responder en X segundos
						
			ResponseSended = TRUE;
		}

		if ( CVAR_GET_FLOAT( "selection" ) == 3 )
		{
			//pPlayer->iDialogueTotalPoints += fh_MyRespThirdPoints;
			CVAR_SET_FLOAT( "totaldialogpoints", ( iTotalDialogPoints += fh_MyRespThirdPoints ) );

			FireTargets( STRING(fh_FireRespThird), this, this, USE_TOGGLE, 0 );

			SetThink ( &CTriggerDialog::HisResponse3 );//pasar al think de la respuesta del otro
//			pev->nextthink = gpGlobals->time + fh_DelayTheirResponse;//pasar a responder en X segundos
			pev->nextthink = gpGlobals->time + 2.5;//pasar a responder en X segundos
			
			//UTIL_ShowMessageAll( STRING(ALLOC_STRING("")));
			ResponseSended = TRUE;
		}		
	}
	pev->nextthink = gpGlobals->time + 0.1;
}

void CTriggerDialog::HisResponse1()
{		
	ALERT ( at_console, "CTriggerDialog::HisResponse1\n"); 

	UTIL_ShowMessageAll( STRING(pev->noise1) );		
	EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM); 

	SetThink ( &CTriggerDialog::FireAfterResponse );
	pev->nextthink = gpGlobals->time + fh_FireAfterDelay;
}

void CTriggerDialog::HisResponse2()
{	
	ALERT ( at_console, "CTriggerDialog::HisResponse2\n"); 

	UTIL_ShowMessageAll( STRING(pev->noise2) );		
	EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM); 

	SetThink ( &CTriggerDialog::FireAfterResponse );
	pev->nextthink = gpGlobals->time + fh_FireAfterDelay;
}

void CTriggerDialog::HisResponse3()
{	
	ALERT ( at_console, "CTriggerDialog::HisResponse3\n"); 

	UTIL_ShowMessageAll( STRING(pev->noise3) );		
	EMIT_SOUND(ENT(pev), CHAN_ITEM, "player/menu_on.wav", 0.9, ATTN_NORM); 

	SetThink ( &CTriggerDialog::FireAfterResponse );
	pev->nextthink = gpGlobals->time + fh_FireAfterDelay;
}

void CTriggerDialog::FireAfterResponse()
{	
	FireTargets( STRING(fh_FireAfter), this, this, USE_TOGGLE, 0 );

	SetThink ( NULL );
	
	if ( !( pev->spawnflags & SF_DONT_SEND_CINEBARS ) )
	SERVER_COMMAND( "cinebars\n" );//finished dialogue

	if (pev->spawnflags & SF_RELAY_FIREONCE)
	UTIL_Remove( this );
}

class CTriggerCkeckPoints : public CBaseDelay
{
public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn();
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	int ObjectCaps() { return CBaseDelay::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void EXPORT PointsCheck();

	int fh_PointsNeeded;
	int fh_ResetTotalPoints;

	string_t fh_FirePointsGood;
	string_t fh_FirePointsBad;
};

LINK_ENTITY_TO_CLASS( trigger_ckecktotalpoints, CTriggerCkeckPoints );

LINK_ENTITY_TO_CLASS( trigger_dialogcheck, CTriggerCkeckPoints );

TYPEDESCRIPTION CTriggerCkeckPoints::m_SaveData[] =
{
	DEFINE_FIELD( CTriggerCkeckPoints, fh_PointsNeeded, FIELD_INTEGER ),

	DEFINE_FIELD( CTriggerCkeckPoints, fh_FirePointsGood, FIELD_STRING ),
	DEFINE_FIELD( CTriggerCkeckPoints, fh_FirePointsBad, FIELD_STRING ),

	DEFINE_FIELD( CTriggerCkeckPoints, fh_ResetTotalPoints, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CTriggerCkeckPoints, CBaseDelay );

void CTriggerCkeckPoints::KeyValue( KeyValueData *pkvd )
{	
	if (FStrEq(pkvd->szKeyName, "points_needed"))//
	{
		fh_PointsNeeded = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "fire_points_good"))//
	{
		fh_FirePointsGood = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "fire_points_bad"))//
	{
		fh_FirePointsBad = ALLOC_STRING(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "reset_total_points"))//
	{
		fh_ResetTotalPoints = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else
		CBaseDelay::KeyValue( pkvd );
}

void CTriggerCkeckPoints::Spawn()
{

}

void CTriggerCkeckPoints::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	ALERT ( at_console, "Total Points Acumulated: %f\n", CVAR_GET_FLOAT( "totaldialogpoints" )); 

	SetThink ( &CTriggerCkeckPoints::PointsCheck );//pasar al think del check...
	pev->nextthink = gpGlobals->time + 5;//... en 5 segundos
}

void CTriggerCkeckPoints::PointsCheck()
{		
	CBasePlayer *pPlayer = GetClassPtr((CBasePlayer *)pev);

	if ( CVAR_GET_FLOAT( "totaldialogpoints" ) >= fh_PointsNeeded)
	{
		FireTargets( STRING(fh_FirePointsGood), this, this, USE_TOGGLE, 0 );
	}
	else
	{
		FireTargets( STRING(fh_FirePointsBad), this, this, USE_TOGGLE, 0 );
	}

	if(fh_ResetTotalPoints = 1)
	{
		CVAR_SET_FLOAT( "totaldialogpoints", 0 );
	}

	SetThink ( NULL );
}

class CTargetFMODAudio : public CPointEntity
{
public:
     void Spawn();

     void Use( CBaseEntity *pActivator, CBaseEntity *pCaller,
          USE_TYPE useType, float value );

     bool m_bPlaying;
};


LINK_ENTITY_TO_CLASS( ambient_fmodstream, CTargetFMODAudio );

// (this SDK already has trigger_mp3audio) LINK_ENTITY_TO_CLASS( trigger_mp3audio, CTargetFMODAudio );

void CTargetFMODAudio :: Spawn()
{
     pev->solid = SOLID_NOT;
     pev->movetype = MOVETYPE_NONE;

     m_bPlaying = FALSE; // start out not playing
}

void CTargetFMODAudio::Use( CBaseEntity *pActivator, CBaseEntity *pCaller,
     USE_TYPE useType, float value )
{
     char command[64];

 //    if (!pActivator->IsPlayer()) // activator should be a player
 //       return;
//sys: just remove. this cause some crashes when the player is hidden in dark or smoke

     if (!m_bPlaying) // if we're not playing, start playing!
          m_bPlaying = TRUE;
     else
     {     // if we're already playing, stop the mp3
          m_bPlaying = FALSE;
          CLIENT_COMMAND(pActivator->edict(), "stopaudio\n");
          return;
     }

     // issue the play/loop command
     sprintf(command, "playaudio %s\n", STRING(pev->message));

     CLIENT_COMMAND(pActivator->edict(), command);

     // remove if set
     if (FBitSet(pev->spawnflags, SF_REMOVE_ON_FIRE))
          UTIL_Remove(this);
}

class CTriggerCommandBrief : public CBaseEntity
{
public:
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
};

LINK_ENTITY_TO_CLASS( trigger_changebrief_info, CTriggerCommandBrief );

void CTriggerCommandBrief::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	char szCommand[256];

	if (pev->netname)
	{
		sprintf( szCommand, "%s\n", STRING(pev->netname) );
		SERVER_COMMAND( szCommand );
		
		//fix: para no activarlo despues con algo. Se cambia el txt y se envia el cuadro al instante
		SERVER_COMMAND("brief\n");
		//error: despues de activar algun comando de consola se envia el mensaje "reporte de mision ..." 
		//crear nueva clase
	}
}

class CTargetMenu : public CPointEntity
{
public:
     void Spawn();

     void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

LINK_ENTITY_TO_CLASS( trigger_weapon_menu, CTargetMenu );

LINK_ENTITY_TO_CLASS( trigger_displaymenu, CTargetMenu );

void CTargetMenu :: Spawn()
{
 //    pev->solid = SOLID_NOT;
 //    pev->movetype = MOVETYPE_NONE;
}

void CTargetMenu::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
     if (!pActivator->IsPlayer()) // activator should be a player
          return;

     CLIENT_COMMAND(pActivator->edict(), "wepselect\n");
}

class CXPPoits : public CPointEntity
{
public:
     void Spawn();

     void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

LINK_ENTITY_TO_CLASS( trigger_xppoints, CXPPoits );

void CXPPoits :: Spawn()
{
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
}

void CXPPoits::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
//	if (!pActivator->IsPlayer()) // activator should be a player
//		return;
		
	int iXPPoints = CVAR_GET_FLOAT( "xp_points" );

	int iResult = iXPPoints += pev->frags;

//iXPPoints 5410 + -1700 = 3712
	if (iResult > 0)//if we have xp points for that
	{
		UTIL_ShowMessageAll( STRING(pev->noise1) );	//have points
		FireTargets( STRING(pev->target), this, this, USE_TOGGLE, 0 );
		
		//take out XP points
		if (iXPPoints <= 0)//just in case
		CVAR_SET_FLOAT( "xp_points", 0);
		else	
		CVAR_SET_FLOAT( "xp_points", ( iXPPoints += pev->frags) );
	}
	else
	{
		UTIL_ShowMessageAll( STRING(pev->noise2) );	//dont have points
	}

}

class CCvarCheck : public CPointEntity
{
public:
     void Spawn();

     void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
};

LINK_ENTITY_TO_CLASS( trigger_check_cvar, CCvarCheck );

void CCvarCheck :: Spawn()
{
    pev->solid = SOLID_NOT;
    pev->movetype = MOVETYPE_NONE;
}

void CCvarCheck::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
//	if (!pActivator->IsPlayer()) // activator should be a player
//		return;

	char szFragsCommand[256];
//	char szNoiseNewCommand[256];
	int iValueToCheck;
	int iCvar;

	sprintf( szFragsCommand, "%s\n", STRING(pev->netname) );

//	sprintf( szNoiseNewCommand, "%i\n", pev->frags );

//	if ( pev->frags )
//	SERVER_COMMAND(szNoiseNewCommand);//listo :)

	iCvar = CVAR_GET_FLOAT( STRING(pev->netname) );//esto buscarÃ¡ el valor de "ricardo"
	iValueToCheck = pev->speed;

	if ( iValueToCheck == iCvar)
	{	
		UTIL_ShowMessageAll( STRING(pev->noise1) );//mostrar el mensaje de correcto
		FireTargets( STRING(pev->target), this, this, USE_TOGGLE, 0 );//activar subtargets
		ALERT ( at_aiconsole, "Command: %s, Value to check: %i, Actual Value: %i,Result: TRUE, Forr0 is Gay: TRUE\n", STRING(pev->netname),iValueToCheck,iCvar);
	}
	else
	{	
		UTIL_ShowMessageAll( STRING(pev->noise2) );//mostrar el mensaje de error
		FireTargets( STRING(pev->message), this, this, USE_TOGGLE, 0 );//activar subtargets
		ALERT ( at_aiconsole, "Command: %s, Value to check: %i, Actual Value: %i,Result: FALSE, SysOp is Gay: FALSE\n", STRING(pev->netname),iValueToCheck,iCvar);
	}
}

class CTriggerOnSight : public CBaseDelay
{
public:
	void Spawn();
	void Think();
	bool VisionCheck();
	bool CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen);
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	STATE GetState();
};


LINK_ENTITY_TO_CLASS( trigger_onsight, CTriggerOnSight );

void CTriggerOnSight :: Spawn()
{
	if (pev->target || pev->noise)
		// if we're going to have to trigger stuff, start thinking
		pev->nextthink = 1;
	else
		// otherwise, just check whenever someone asks about our state.
		pev->spawnflags |= SF_ONSIGHT_DEMAND;

	if (pev->max_health > 0)
	{
		pev->health = cos(pev->max_health/2 * M_PI/180.0);
//		ALERT(at_debug, "Cosine is %f\n", pev->health);
	}
}

STATE CTriggerOnSight :: GetState()
{
	if (pev->spawnflags & SF_ONSIGHT_DEMAND)
		return VisionCheck()?STATE_ON:STATE_OFF;
	else
		return (pev->spawnflags & SF_ONSIGHT_ACTIVE)?STATE_ON:STATE_OFF;
}

void CTriggerOnSight :: Think()
{
	// is this a sensible rate?
	pev->nextthink = 0.1;
//	if (!UTIL_IsMasterTriggered(m_sMaster, NULL))
//	{
//		pev->spawnflags &= ~SF_ONSIGHT_ACTIVE;
//		return;
//	}

	if (VisionCheck())
	{
		if (!FBitSet(pev->spawnflags, SF_ONSIGHT_ACTIVE))
		{
			FireTargets(STRING(pev->target), this, this, USE_TOGGLE, 0);
			FireTargets(STRING(pev->noise1), this, this, USE_ON, 0);
			pev->spawnflags |= SF_ONSIGHT_ACTIVE;
		}
	}
	else
	{
		if (pev->spawnflags & SF_ONSIGHT_ACTIVE)
		{
			FireTargets(STRING(pev->noise), this, this, USE_TOGGLE, 0);
			FireTargets(STRING(pev->noise1), this, this, USE_OFF, 0);
			pev->spawnflags &= ~SF_ONSIGHT_ACTIVE;
		}
	}
}

bool CTriggerOnSight :: VisionCheck()			//AJH modifed to check if multiple entities can see
{													// and GetState check (stops dead monsters seeing)
	CBaseEntity *pLooker;
	if (pev->netname)
	{
		pLooker = UTIL_FindEntityByTargetname(NULL, STRING(pev->netname));
		while (pLooker!=NULL)
		{
			if (!(pev->spawnflags & SF_ONSIGHT_STATECHECK) || (pev->spawnflags & SF_ONSIGHT_STATECHECK && pLooker->RB_State()!=STATE_OFF)){

				CBaseEntity *pSeen;
				if (pev->message)
				{
					pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
					if (!pSeen)
					{
						// must be a classname.
						pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));

						while (pSeen != NULL)
						{
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
						}
					}
					else
					{
						while (pSeen != NULL){
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
						}
					}
				}
				else{
					if (CanSee(pLooker, this))
						return TRUE;
				}
			}
			pLooker = UTIL_FindEntityByTargetname(pLooker, STRING(pev->netname));
		}
		return FALSE;
	}
	else
	{
		pLooker = UTIL_FindEntityByClassname(NULL, "player");
		if (!pLooker)
		{
			ALERT(at_error, "trigger_onsight can't find player!?\n");
			return FALSE;
		}
		CBaseEntity *pSeen;
		if (pev->message)
			pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
		else
			return CanSee(pLooker, this);

		if (!pSeen){
		// must be a classname.
			pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
		else{
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
	}
}

bool CTriggerOnSight :: CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen)
{
	// out of range?
	if (pev->frags && (pLooker->pev->origin - pSeen->pev->origin).Length() > pev->frags)
		return FALSE;

	// check FOV if appropriate
	if (pev->max_health < 360)
	{
		// copied from CBaseMonster's FInViewCone function
		Vector2D	vec2LOS;
		float	flDot;
		float flComp = pev->health;
		UTIL_MakeVectors ( pLooker->pev->angles );
		vec2LOS = ( pSeen->pev->origin - pLooker->pev->origin ).Make2D();
		vec2LOS = vec2LOS.Normalize();
		flDot = DotProduct (vec2LOS , gpGlobals->v_forward.Make2D() );

//		ALERT(at_debug, "flDot is %f\n", flDot);

		if ( pev->max_health == -1 )
		{
			CBaseMonster *pMonst = pLooker->MyMonsterPointer();
			if (pMonst)
				flComp = pMonst->m_flFieldOfView;
			else
				return FALSE; // not a monster, can't use M-M-M-MonsterVision
		}

		// outside field of view
		if (flDot <= flComp)
			return FALSE;
	}

	// check LOS if appropriate
	if (!FBitSet(pev->spawnflags, SF_ONSIGHT_NOLOS))
	{
		TraceResult tr;
		if (SF_ONSIGHT_NOGLASS)
			UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, ignore_glass, pLooker->edict(), &tr );
		else
			UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
		if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
			return FALSE;
	}

	return TRUE;
}

class CFuncWhatever : public CBaseToggle
{
public:
void Spawn();
void EXPORT Touch( CBaseEntity *pOther );
};


LINK_ENTITY_TO_CLASS( func_semtex_zone, CFuncWhatever );

void CFuncWhatever :: Spawn()
{
	RB_InitTrigger( this );
	SetTouch(&CFuncWhatever::Touch );
}

void CFuncWhatever :: Touch (CBaseEntity *pOther)
{
	ALERT (at_console, "Touching func_semtex_zone!!\n");

	if ( !pOther->IsPlayer() )
	{
		return;
	}

	// spoit sound here

	pOther->b_InFuncSemtexZone = TRUE;	
}

class CFuncSecretZone : public CBaseToggle
{
public:
void Spawn();
void EXPORT Touch( CBaseEntity *pOther );
};


LINK_ENTITY_TO_CLASS( func_secret_zone, CFuncSecretZone );

void CFuncSecretZone :: Spawn()
{
	RB_InitTrigger( this );
	SetTouch(&CFuncSecretZone::Touch );
}

void CFuncSecretZone :: Touch (CBaseEntity *pOther)
{	
	if (!pOther->IsPlayer()) // activator should be a player
	return;

	ClientPrint(pOther->pev, HUD_PRINTCENTER, "#SecretPlace" );

	EMIT_SOUND(ENT(pev), CHAN_VOICE, "fvox/cheater2.wav", 1, ATTN_NORM);

	return;//message sended!
}

class CTriggerSunflare : public CBaseDelay
{
public:
	void Spawn();
	void Think();
	bool VisionCheck();
	bool CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen);

	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];

	void Precache();

	CSprite *pSprite1;
	CSprite *pSprite2;
	CSprite *pSprite3;
	CSprite *pSprite4;
	CSprite *pSprite5;

	float LightVariation;

	float RedValue;
	float GreenValue;
	float BlueValue;
};


LINK_ENTITY_TO_CLASS( trigger_sunflare, CTriggerSunflare );

LINK_ENTITY_TO_CLASS( env_sunflare, CTriggerSunflare );

TYPEDESCRIPTION	CTriggerSunflare::m_SaveData[] = 
{
	DEFINE_FIELD( CTriggerSunflare, LightVariation, FIELD_FLOAT ),

	DEFINE_FIELD( CTriggerSunflare, RedValue, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerSunflare, GreenValue, FIELD_FLOAT ),
	DEFINE_FIELD( CTriggerSunflare, BlueValue, FIELD_FLOAT )
};


IMPLEMENT_SAVERESTORE( CTriggerSunflare, CBaseDelay );

void CTriggerSunflare :: Spawn()
{
	pev->solid			= SOLID_NOT;
	pev->movetype		= MOVETYPE_NONE;

	Precache();

	//this is needed
	SET_MODEL(ENT(pev), "sprites/null.spr");
		
	LightVariation = pev->renderamt;
	
	if ( FStringNull( pev->renderamt ))
	LightVariation = 150;

	RedValue = pev->rendercolor.x;//R
	GreenValue = pev->rendercolor.y;//G
	BlueValue = pev->rendercolor.z;//B //its must be 200
	
	pev->nextthink = gpGlobals->time + 0.1;
}

void CTriggerSunflare::Precache()
{
	PRECACHE_MODEL( "sprites/sunflare.spr" );
	PRECACHE_MODEL( "sprites/null.spr" );
	
	//spawn here
	
	if ( !(pev->spawnflags & SF_CHEAPSUNFLARE) )
	{
		pSprite1 = RB_SpriteCreate( "sprites/sunflare.spr", pev->origin, FALSE );				
		pSprite2 = RB_SpriteCreate( "sprites/sunflare.spr", pev->origin, FALSE );				
		pSprite3 = RB_SpriteCreate( "sprites/sunflare.spr", pev->origin, FALSE );	
	}

	pSprite4 = RB_SpriteCreate( "sprites/sunflare.spr", pev->origin, FALSE );				
	pSprite5 = RB_SpriteCreate( "sprites/sunflare.spr", pev->origin, FALSE );	

	ALERT ( at_console, "Creating Sprites...\n");
}

void CTriggerSunflare :: Think()
{
	if (VisionCheck())
	{
		if ( !(pev->spawnflags & SF_CHEAPSUNFLARE) )
		{
			if (pSprite1->pev->scale <= (10.0 + pev->scale) )//scale fgd entry
				pSprite1->pev->scale += 0.1;

			if (pSprite2->pev->scale <= (8.0 + pev->scale) )
				pSprite2->pev->scale += 0.1;

			if (pSprite3->pev->scale <= (6.0 + pev->scale) )
				pSprite3->pev->scale += 0.1;
		}
		if (pSprite4->pev->scale <= (4.0 + pev->scale) )
			pSprite4->pev->scale += 0.1;

		if (pSprite5->pev->scale <= (2.0 + pev->scale) )
			pSprite5->pev->scale += 0.1;
		
		if (pev->spawnflags & SF_FADESCREEN)
		{
			CBaseEntity *pEntity = NULL;
			while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 9999 )) != NULL) 
			{
			  if ( pEntity->IsPlayer() ) 
			  {
				UTIL_ScreenFade( pEntity, Vector(155,155,155), 0.5, 1, 111, FFADE_IN );
			  }
			}
		}
	}
	else
	{
		if ( !(pev->spawnflags & SF_CHEAPSUNFLARE) )
		{
			if (pSprite1->pev->scale >= (0.6 + pev->scale) )
				pSprite1->pev->scale -= 0.1;
				
			if (pSprite2->pev->scale >= (0.5 + pev->scale) )
				pSprite2->pev->scale -= 0.1;

			if (pSprite3->pev->scale >= (0.4 + pev->scale) )
				pSprite3->pev->scale -= 0.1;
		}

		if (pSprite4->pev->scale >= (0.3 + pev->scale) )
			pSprite4->pev->scale -= 0.1;

		if (pSprite5->pev->scale >= (0.2 + pev->scale) )// 0.1 - 0.1 ?
			pSprite5->pev->scale -= 0.1;
	}

	//Sys: change those values only by 1 or -1 per time
	if (pev->spawnflags & SF_CHANGECOLORS)
	BlueValue += RANDOM_FLOAT( -1, 1 );

	LightVariation += RANDOM_FLOAT( -1, 1 );

	//Color FIX
	if (BlueValue >= 255)
		BlueValue = 255;

	if (BlueValue <= 0)
		BlueValue = 1;

	//Light FIX
	if (LightVariation >= 255)
		LightVariation = 255;
	
	if (LightVariation <= 0)
		LightVariation = 1;
	
	if ( !(pev->spawnflags & SF_CHEAPSUNFLARE) )
	{
		pSprite1->SetTransparency( kRenderGlow, RedValue, GreenValue, BlueValue, LightVariation, kRenderFxNoDissipation );
		pSprite2->SetTransparency( kRenderGlow, RedValue, GreenValue, BlueValue, LightVariation, kRenderFxNoDissipation );
		pSprite3->SetTransparency( kRenderGlow, RedValue, GreenValue, BlueValue, LightVariation, kRenderFxNoDissipation );
	}

	pSprite4->SetTransparency( kRenderGlow, RedValue, GreenValue, BlueValue, LightVariation, kRenderFxNoDissipation );
	pSprite5->SetTransparency( kRenderGlow, RedValue, GreenValue, BlueValue, LightVariation, kRenderFxNoDissipation );

	pev->nextthink = 0.3;
}

bool CTriggerSunflare :: VisionCheck()			//AJH modifed to check if multiple entities can see
{													// and GetState check (stops dead monsters seeing)
	CBaseEntity *pLooker;
	if (pev->netname)
	{
		pLooker = UTIL_FindEntityByTargetname(NULL, STRING(pev->netname));
		while (pLooker!=NULL)
		{
			if (!(pev->spawnflags & SF_ONSIGHT_STATECHECK) || (pev->spawnflags & SF_ONSIGHT_STATECHECK && pLooker->RB_State()!=STATE_OFF)){

				CBaseEntity *pSeen;
				if (pev->message)
				{
					pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
					if (!pSeen)
					{
						// must be a classname.
						pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));

						while (pSeen != NULL)
						{
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
						}
					}
					else
					{
						while (pSeen != NULL){
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
						}
					}
				}
				else{
					if (CanSee(pLooker, this))
						return TRUE;
				}
			}
			pLooker = UTIL_FindEntityByTargetname(pLooker, STRING(pev->netname));
		}
		return FALSE;
	}
	else
	{
		pLooker = UTIL_FindEntityByClassname(NULL, "player");
		if (!pLooker)
		{
			ALERT(at_error, "trigger_onsight can't find player!?\n");
			return FALSE;
		}
		CBaseEntity *pSeen;
		if (pev->message)
			pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
		else
			return CanSee(pLooker, this);

		if (!pSeen){
		// must be a classname.
			pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
		else{
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
	}
}

bool CTriggerSunflare :: CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen)
{
	// out of range?
	if (pev->frags && (pLooker->pev->origin - pSeen->pev->origin).Length() > pev->frags)
		return FALSE;

	// check FOV if appropriate
	if (pev->max_health < 360)
	{
		// copied from CBaseMonster's FInViewCone function
		Vector2D	vec2LOS;
		float	flDot;
		float flComp = pev->health;
		UTIL_MakeVectors ( pLooker->pev->angles );
		vec2LOS = ( pSeen->pev->origin - pLooker->pev->origin ).Make2D();
		vec2LOS = vec2LOS.Normalize();
		flDot = DotProduct (vec2LOS , gpGlobals->v_forward.Make2D() );

//		ALERT(at_debug, "flDot is %f\n", flDot);

		if ( pev->max_health == -1 )
		{
			CBaseMonster *pMonst = pLooker->MyMonsterPointer();
			if (pMonst)
				flComp = pMonst->m_flFieldOfView;
			else
				return FALSE; // not a monster, can't use M-M-M-MonsterVision
		}

		// outside field of view
		if (flDot <= flComp)
			return FALSE;
	}
/*
	// check LOS if appropriate
	if (!FBitSet(pev->spawnflags, SF_ONSIGHT_NOLOS))
	{
		TraceResult tr;
		if (SF_ONSIGHT_NOGLASS)
			UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, ignore_glass, pLooker->edict(), &tr );
		else
			UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
	
		if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
			return FALSE;
	}
*/
	TraceResult tr;

	UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
	
	if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
		return FALSE;

	return TRUE;
}

class CEnvGrass : public CBaseDelay
{
public:
	void Spawn();
	void Think();
	bool VisionCheck();
	bool CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen);
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	void Precache();
};


LINK_ENTITY_TO_CLASS( env_sprite_grass, CEnvGrass );

void CEnvGrass :: Spawn()
{
	pev->solid			= SOLID_NOT;
	pev->movetype		= MOVETYPE_NONE;
	//this is needed?
	if (pev->max_health > 0)
	{
		pev->health = cos(pev->max_health/2 * M_PI/180.0);
	}

	Precache();

	switch (RANDOM_LONG(0,3))
	{
		case 0:	pev->scale			= 0.5; pev->origin.z += 25; break;
		case 1:	pev->scale			= 0.4; pev->origin.z += 20;break;
		case 2:	pev->scale			= 0.3; pev->origin.z += 10;break;
		case 3:	pev->scale			= 0.2; pev->origin.z += 5;break;
	}

	UTIL_SetOrigin(pev, pev->origin);
/*
	if ( FBitSet ( pev->spawnflags, SF_LOWLIGHT ))
	SET_MODEL(ENT(pev), "sprites/grass_black.spr");
	else if ( FBitSet ( pev->spawnflags, SF_SNOW ))
	SET_MODEL(ENT(pev), "sprites/grass_snow.spr");
	else
	SET_MODEL(ENT(pev), "sprites/grass_normal.spr");
*/
	if (pev->model)
	SET_MODEL(ENT(pev), STRING(pev->model)); //LRC
	else
	SET_MODEL(ENT(pev), "sprites/grass_normal.spr");

/*		
	if ( RANDOM_FLOAT ( 0, 1 ) < 0.75 )
	pev->angles.y += RANDOM_FLOAT( 0, 180 );
	else
	pev->angles.y -= RANDOM_FLOAT( 0, 180 );
*/
	/*
	if ( FStringNull( pev->frags ))
	{
		switch (RANDOM_LONG(0,4))
		{
			case 0:	SET_MODEL(ENT(pev), "sprites/ikgrass1.spr"); break;
			case 1:	SET_MODEL(ENT(pev), "sprites/ikgrass2.spr"); break;
			case 2:	SET_MODEL(ENT(pev), "sprites/ikgrass3.spr"); break;
			case 3:	SET_MODEL(ENT(pev), "sprites/ikgrass4.spr"); break;
			case 4:	SET_MODEL(ENT(pev), "sprites/ikgrass5.spr"); break;
		}
	}
	*/

	pev->effects &= ~EF_NODRAW;//hide it by default (unless the player is near)

	pev->rendermode = kRenderTransTexture;//this is needed?
	pev->renderamt = 0;//dont draw

	pev->nextthink = 1;
}

void CEnvGrass::Precache()
{
/*
	PRECACHE_MODEL( "sprites/grass_black.spr" );
	PRECACHE_MODEL( "sprites/grass_snow.spr" );
//	PRECACHE_MODEL( "models/grass_normal.mdl" );
*/
	if (pev->model)
	PRECACHE_MODEL((char*)STRING(pev->model)); //LRC
	else
	PRECACHE_MODEL( "sprites/grass_normal.spr" );
}

void CEnvGrass :: Think()
{
	CBaseEntity *pEntity = NULL;
		
	if (VisionCheck())
	{
		pev->effects &= ~EF_NODRAW;

//		if ( FBitSet ( pev->spawnflags, SF_DEBUG_MODE ))
//		ALERT ( at_console, "VisionCheck OK, pev->effects &= ~EF_NODRAW\n" );
	}
	else
	{
		pev->effects |= EF_NODRAW;

//		if ( FBitSet ( pev->spawnflags, SF_DEBUG_MODE ))
//		ALERT ( at_console, "VisionCheck FAILED, pev->effects |= EF_NODRAW\n" );
	}

//PERFORMANCE FIX: This func it's too slow! Let's check only if we can see the player
//	while ((pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 9999 )) != NULL) 
	while ((pEntity = UTIL_FindEntityByClassname(pEntity, "player")) != NULL) 
	{
		if ( pEntity->IsPlayer() ) 
		{
			float flDist = (pEntity->Center() - pev->origin).Length();

			if ( flDist >= 900)
			{
				if ( FBitSet ( pev->spawnflags, SF_DEBUG_MODE ))
				ALERT ( at_console, "Entity is too far!, pev->effects |= EF_NODRAW\n" );

				pev->effects |= EF_NODRAW;//no dibujar si estÃ¡ lejos
			}

			if (!(pev->spawnflags & SF_DONTUSELOD))//si no tiene NO usar lod = Usa LOD
			{
				if (pev->spawnflags & SF_USELOD_HIGH)//demasiado LOD
				{
					if ( flDist >= 300)
					pev->effects |= EF_NODRAW;
				
					if (flDist >= 300)//mÃ¡s rapido
						pev->renderamt = 0;

					else if (flDist >= 295)
							pev->renderamt = 10;
					else if (flDist >= 290)
							pev->renderamt = 20;
					else if (flDist >= 285)
							pev->renderamt = 30;
					else if (flDist >= 280)
							pev->renderamt = 40;
					else if (flDist >= 275)
							pev->renderamt = 50;
					else if (flDist >= 270)
							pev->renderamt = 60;
					else if (flDist >= 265)
							pev->renderamt = 70;
					else if (flDist >= 260)
							pev->renderamt = 80;
					else if (flDist >= 255)
							pev->renderamt = 90;
					else if (flDist >= 250)
							pev->renderamt = 100;
					else if (flDist >= 245)
							pev->renderamt = 110;
					else if (flDist >= 240)
							pev->renderamt = 120;
					else if (flDist >= 235)
							pev->renderamt = 130;
					else if (flDist >= 230)
							pev->renderamt = 140;
					else if (flDist >= 225)
							pev->renderamt = 150;
					else if (flDist >= 220)
							pev->renderamt = 160;
					else if (flDist >= 215)
							pev->renderamt = 170;
					else if (flDist >= 210)
							pev->renderamt = 180;
					else if (flDist >= 200)
							pev->renderamt = 190;
					else if (flDist >= 195)
							pev->renderamt = 200;
					else if (flDist >= 190)
							pev->renderamt = 210;
					else if (flDist >= 185)
							pev->renderamt = 220;
					else if (flDist >= 180)
							pev->renderamt = 230;
					else if (flDist >= 175)
							pev->renderamt = 240;
					else
							pev->renderamt = 255;
				}
				else if (pev->spawnflags & SF_USELOD_LOW)//poco LOD
				{
					if ( flDist >= 900)
					pev->effects |= EF_NODRAW;
				
					if (flDist >= 900)
						pev->renderamt = 0;

					else if (flDist >= 890)
							pev->renderamt = 10;
					else if (flDist >= 880)
							pev->renderamt = 20;
					else if (flDist >= 870)
							pev->renderamt = 30;
					else if (flDist >= 860)
							pev->renderamt = 40;
					else if (flDist >= 850)
							pev->renderamt = 50;
					else if (flDist >= 840)
							pev->renderamt = 60;
					else if (flDist >= 830)
							pev->renderamt = 70;
					else if (flDist >= 820)
							pev->renderamt = 80;
					else if (flDist >= 810)
							pev->renderamt = 90;
					else if (flDist >= 800)
							pev->renderamt = 100;
					else if (flDist >= 790)
							pev->renderamt = 110;
					else if (flDist >= 780)
							pev->renderamt = 120;
					else if (flDist >= 770)
							pev->renderamt = 130;
					else if (flDist >= 760)
							pev->renderamt = 140;
					else if (flDist >= 750)
							pev->renderamt = 150;
					else if (flDist >= 740)
							pev->renderamt = 160;
					else if (flDist >= 730)
							pev->renderamt = 170;
					else if (flDist >= 720)
							pev->renderamt = 180;
					else if (flDist >= 710)
							pev->renderamt = 190;
					else if (flDist >= 700)
							pev->renderamt = 200;
					else if (flDist >= 690)
							pev->renderamt = 210;
					else if (flDist >= 680)
							pev->renderamt = 220;
					else if (flDist >= 670)
							pev->renderamt = 230;
					else if (flDist >= 660)
							pev->renderamt = 240;
					else
							pev->renderamt = 255;
				}
				else//normal LOD
				{
					if ( flDist >= 500)//900 it's too larger... using 500
					pev->effects |= EF_NODRAW;
				
					if (flDist >= 500)
						pev->renderamt = 0;

					else if (flDist >= 490)
							pev->renderamt = 10;
					else if (flDist >= 480)
							pev->renderamt = 20;
					else if (flDist >= 470)
							pev->renderamt = 30;
					else if (flDist >= 460)
							pev->renderamt = 40;
					else if (flDist >= 450)
							pev->renderamt = 50;
					else if (flDist >= 440)
							pev->renderamt = 60;
					else if (flDist >= 430)
							pev->renderamt = 70;
					else if (flDist >= 420)
							pev->renderamt = 80;
					else if (flDist >= 410)
							pev->renderamt = 90;
					else if (flDist >= 400)
							pev->renderamt = 100;
					else if (flDist >= 390)
							pev->renderamt = 110;
					else if (flDist >= 380)
							pev->renderamt = 120;
					else if (flDist >= 370)
							pev->renderamt = 130;
					else if (flDist >= 360)
							pev->renderamt = 140;
					else if (flDist >= 350)
							pev->renderamt = 150;
					else if (flDist >= 340)
							pev->renderamt = 160;
					else if (flDist >= 330)
							pev->renderamt = 170;
					else if (flDist >= 320)
							pev->renderamt = 180;
					else if (flDist >= 310)
							pev->renderamt = 190;
					else if (flDist >= 300)
							pev->renderamt = 200;
					else if (flDist >= 290)
							pev->renderamt = 210;
					else if (flDist >= 280)
							pev->renderamt = 220;
					else if (flDist >= 270)
							pev->renderamt = 230;
					else if (flDist >= 260)
							pev->renderamt = 240;
					else
							pev->renderamt = 255;
				}

			}

			if ( FBitSet ( pev->spawnflags, SF_DEBUG_MODE ))
			{			
				ALERT(at_console, "renderamt is %f\n", pev->renderamt);

				if ( flDist >= 900)
				ALERT(at_console, "Entity: env_grass Is now HIDDEN\n");
				else
				ALERT(at_console, "Entity: env_grass Is now VISIBLE\n");
			}
		}
	}

	pev->nextthink = gpGlobals->time + 0.1;
}

bool CEnvGrass :: VisionCheck()
{											
	CBaseEntity *pLooker;
	if (pev->netname)
	{
		pLooker = UTIL_FindEntityByTargetname(NULL, STRING(pev->netname));
		while (pLooker!=NULL)
		{
			if (!(pev->spawnflags & SF_ONSIGHT_STATECHECK) || (pev->spawnflags & SF_ONSIGHT_STATECHECK && pLooker->RB_State()!=STATE_OFF)){

				CBaseEntity *pSeen;
				if (pev->message)
				{
					pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
					if (!pSeen)
					{
						// must be a classname.
						pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));

						while (pSeen != NULL)
						{
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
						}
					}
					else
					{
						while (pSeen != NULL){
							if (CanSee(pLooker, pSeen))
								return TRUE;
							pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
						}
					}
				}
				else{
					if (CanSee(pLooker, this))
						return TRUE;
				}
			}
			pLooker = UTIL_FindEntityByTargetname(pLooker, STRING(pev->netname));
		}
		return FALSE;
	}
	else
	{
		pLooker = UTIL_FindEntityByClassname(NULL, "player");
		if (!pLooker)
		{
			return FALSE;
		}
		CBaseEntity *pSeen;
		if (pev->message)
			pSeen = UTIL_FindEntityByTargetname(NULL, STRING(pev->message));
		else
			return CanSee(pLooker, this);

		if (!pSeen){
		// must be a classname.
			pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByClassname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
		else{
			while (pSeen != NULL){
				if (CanSee(pLooker, pSeen))
					return TRUE;
				pSeen = UTIL_FindEntityByTargetname(pSeen, STRING(pev->message));
			}
			return FALSE;
		}
	}
}

bool CEnvGrass :: CanSee(CBaseEntity *pLooker, CBaseEntity *pSeen)
{
	if (pev->frags && (pLooker->pev->origin - pSeen->pev->origin).Length() > pev->frags)
		return FALSE;

	if (pev->max_health < 360)
	{
		Vector2D	vec2LOS;
		float	flDot;
		float flComp = pev->health;
		UTIL_MakeVectors ( pLooker->pev->angles );
		vec2LOS = ( pSeen->pev->origin - pLooker->pev->origin ).Make2D();
		vec2LOS = vec2LOS.Normalize();
		flDot = DotProduct (vec2LOS , gpGlobals->v_forward.Make2D() );
		if ( pev->max_health == -1 )
		{
			CBaseMonster *pMonst = pLooker->MyMonsterPointer();
			if (pMonst)
				flComp = pMonst->m_flFieldOfView;
			else
				return FALSE; // not a monster, can't use M-M-M-MonsterVision
		}
		if (flDot <= flComp)
			return FALSE;
	}

	/*
	TraceResult tr;
	UTIL_TraceLine( pLooker->EyePosition(), pSeen->pev->origin, ignore_monsters, dont_ignore_glass, pLooker->edict(), &tr );
	
	if (tr.flFraction < 1.0 && tr.pHit != pSeen->edict())
		return FALSE;
*/
	return TRUE;
}


//==================== from REBIRTH func_grass.h ====================
class CGrass : public CBaseEntity
{
	char sParticleDefintionFile[MAX_PARTICLE_PATH];
	unsigned int iID;
public:
	void Spawn();
	void KeyValue( KeyValueData* pKeyValueData );
	void Precache();
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	void EXPORT ResumeThink();
	void EXPORT TurnOn();
	void EXPORT TurnOff();

//	void SendData();
    void MakeAware( CBaseEntity* pEnt );

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	STATE GetState();
		
	bool bIsOn;
};


//==================== from REBIRTH func_grass.cpp ====================
void CGrass :: Spawn ()
{
	pev->spawnflags |= SF_GRASS_ACTIVE;

	pev->solid = SOLID_NOT;// always solid_not 
	SET_MODEL( ENT(pev), STRING(pev->model) );
	pev->effects |= EF_NODRAW;

	if ( FStringNull( pev->targetname ))
	{
		pev->spawnflags |= SF_GRASS_ACTIVE;
		ALERT(at_console, "WARNING: CGrass :: Spawn, Can't find targetname.\n");
	}

	if (pev->spawnflags & SF_GRASS_ACTIVE)
	{
		ALERT (at_console, "CGrass Spawn in <ON> Mode\nNextthink in 0.5 Seconds\n");

		bIsOn = true;
		iID = RB_NextParticleID();

		// sent by RB_ClientInit
	}
}

void CGrass :: Precache ()
{
	if (pev->spawnflags & SF_GRASS_ACTIVE)
	{
		// sent by RB_ClientInit
	}
}

void CGrass::KeyValue( KeyValueData* pkvd )
{
	if ( FStrEq(pkvd->szKeyName, "definition_file") )
	{
		strncat(sParticleDefintionFile, pkvd->szValue, strlen(pkvd->szValue));
		pkvd->fHandled = true;
	} else {
		CBaseEntity::KeyValue( pkvd );
	}
}

void CGrass :: TurnOn ()
{
	ALERT(at_console, "CGrass :: TurnOn, Current Time: %f\n", gpGlobals->time);

	pev->spawnflags |= SF_GRASS_ACTIVE;

	//the first time the particle spawns

	//	MakeAware( this);

	// increment the count just in case
	iID = RB_NextParticleID();

	// tell everyone about our new grass
	if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
	{
		MESSAGE_BEGIN(MSG_ALL, gmsgGrassParticles);
			WRITE_SHORT(iID);
			WRITE_BYTE(0);
			WRITE_COORD(pev->absmax.x);
			WRITE_COORD(pev->absmax.y);
			WRITE_COORD(pev->absmax.z);
			WRITE_COORD(pev->absmin.x);
			WRITE_COORD(pev->absmin.y);
			WRITE_COORD(pev->absmin.z);
	//		WRITE_STRING(sParticleDefintionFile);
			WRITE_STRING(STRING(pev->message));
		MESSAGE_END();
	}
}

void CGrass :: TurnOff ()
{
//	ALERT(at_console, "CGrass :: TurnOff\n");
	ALERT(at_console, "CGrass :: TurnOff Call Treated as MakeAware\n");

	// increment the count just in case
	iID = RB_NextParticleID();

	// tell everyone about our new grass
	if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
	{
		MESSAGE_BEGIN(MSG_ALL, gmsgGrassParticles);
			WRITE_SHORT(iID);
			WRITE_BYTE(0);
			WRITE_COORD(pev->absmax.x);
			WRITE_COORD(pev->absmax.y);
			WRITE_COORD(pev->absmax.z);
			WRITE_COORD(pev->absmin.x);
			WRITE_COORD(pev->absmin.y);
			WRITE_COORD(pev->absmin.z);
	//		WRITE_STRING(sParticleDefintionFile);
			WRITE_STRING(STRING(pev->message));
		MESSAGE_END();
	}

//	MakeAware( this );
	ALERT(at_console, "CGrass :: RB_DontThink( this );\n");
	RB_DontThink( this );
}

void CGrass :: ResumeThink ()
{
	ALERT(at_console, "CGrass :: ResumeThink, Current Time: %f\n", gpGlobals->time);
	SetThink(&CGrass ::TurnOff);

	pev->nextthink = 0.1;
}

void CGrass :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (RB_ShouldToggle( useType, GetState() ))
	{
		if (pev->spawnflags & SF_GRASS_ACTIVE)
			TurnOff();
		else
			TurnOn();
	}
}

void CGrass::MakeAware( CBaseEntity *pEnt )
{
	/*
	ALERT(at_console, "CGrass :: MakeAware\n");
	
	bool bTurnOn = true;

	// increment the count just in case
	iID = RB_NextParticleID();

	// tell everyone about our new grass
	MESSAGE_BEGIN(MSG_ALL, gmsgGrassParticles);
		WRITE_SHORT(iID);
		WRITE_BYTE(0);
		WRITE_COORD(pev->absmax.x);
		WRITE_COORD(pev->absmax.y);
		WRITE_COORD(pev->absmax.z);
		WRITE_COORD(pev->absmin.x);
		WRITE_COORD(pev->absmin.y);
		WRITE_COORD(pev->absmin.z);
//		WRITE_STRING(STRING(pev->message));//if you use this -> crash
		WRITE_STRING(sParticleDefintionFile);
	MESSAGE_END();*/
}

STATE CGrass::GetState()
{
	if (pev->spawnflags & SF_GRASS_ACTIVE)
	{
		return STATE_ON;
	}
	else
	{
		return STATE_OFF;
	}
}


LINK_ENTITY_TO_CLASS( func_grass, CGrass );


//==================== from REBIRTH particle_emitter.h ====================
class CParticleEmitter : public CPointEntity 
{
	char sParticleDefintionFile[MAX_PARTICLE_PATH];
	unsigned int iID;
	float flTimeTurnedOn;
public:
    void Spawn();
	void Precache();
	virtual int	ObjectCaps() { return CBaseEntity :: ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

    void KeyValue( KeyValueData* pKeyValueData );
    void MakeAware( CBaseEntity* pEnt );

	bool IsTriggered( CBaseEntity *pActivator );
	
	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );
	static	TYPEDESCRIPTION m_SaveData[];
		
	void EXPORT ResumeThink();
	void EXPORT TurnOn();
	void EXPORT TurnOff();

	void EXPORT Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	STATE GetState();
		
	bool bIsOn;
};


//==================== from REBIRTH particle_emitter.cpp ====================
void CParticleEmitter::Spawn()
{
	// maps name the particle file in "message" (REBIRTH only read "definition_file" here,
	// so its file check always failed with "Bad Mapped Particle definition file")
	if( !sParticleDefintionFile[0] && !FStringNull( pev->message ))
		strncpy( sParticleDefintionFile, STRING( pev->message ), sizeof( sParticleDefintionFile ) - 1 );
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL (ENT(pev), STRING(pev->model));
	pev->effects |= EF_NODRAW;
	
	UTIL_SetOrigin( pev, pev->origin ); 		
	UTIL_SetSize( pev, pev->absmin, pev->absmax );

    SetUse ( &CParticleEmitter::Use );

	if (pev->spawnflags & SF_START_ON)
	{
		ALERT (at_console, "CParticleEmitter Spawn in <ON> Mode\nNextthink in 0.5 Seconds\n");

		bIsOn = true;
		iID = RB_NextParticleID();

		// sent by RB_ClientInit
	}
	else
	{
		bIsOn = false;
	}

	IsTriggered(NULL);
	iID = RB_NextParticleID();
	flTimeTurnedOn = 0.0;
}

void CParticleEmitter::KeyValue( KeyValueData* pkvd )
{
	if ( FStrEq(pkvd->szKeyName, "definition_file") )
	{
		strncat(sParticleDefintionFile, pkvd->szValue, strlen(pkvd->szValue));
		pkvd->fHandled = true;
	} else {
		CBaseEntity::KeyValue( pkvd );
	}
}

void CParticleEmitter :: Precache ()
{
	if (pev->spawnflags & SF_START_ON)
	{
		// sent by RB_ClientInit
	}
}

void CParticleEmitter :: TurnOn ()
{
	ALERT(at_console, "CParticleEmitter :: TurnOn, Current Time: %f\n", gpGlobals->time);

	pev->spawnflags |= SF_START_ON;

	//the first time the particle spawns

	// increment the count just in case
	iID = RB_NextParticleID();

	// lets give them everything
	if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
	{
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);//enviar a todos... quÃ© importa??
			WRITE_SHORT(iID);
			WRITE_BYTE(0);
			WRITE_COORD(pev->origin.x);
			WRITE_COORD(pev->origin.y);
			WRITE_COORD(pev->origin.z);
			WRITE_COORD(pev->angles.x);
			WRITE_COORD(pev->angles.y);
			WRITE_COORD(pev->angles.z);
			WRITE_SHORT(0);
			WRITE_STRING(STRING(pev->message));
	//		WRITE_STRING(sParticleDefintionFile);
		MESSAGE_END();
	}
}

void CParticleEmitter :: TurnOff ()
{
//	ALERT(at_console, "CParticleEmitter :: TurnOff\n");
	ALERT(at_console, "CParticleEmitter :: TurnOff Call Treated as MakeAware\n");

	// increment the count just in case
	iID = RB_NextParticleID();

	// lets give them everything
	if ( CVAR_GET_FLOAT("r_particles" ) != 0 )			
	{
		MESSAGE_BEGIN(MSG_ALL, gmsgParticles);//enviar a todos... quÃ© importa??
			WRITE_SHORT(iID);
			WRITE_BYTE(0);
			WRITE_COORD(pev->origin.x);
			WRITE_COORD(pev->origin.y);
			WRITE_COORD(pev->origin.z);
			WRITE_COORD(pev->angles.x);
			WRITE_COORD(pev->angles.y);
			WRITE_COORD(pev->angles.z);
			WRITE_SHORT(0);
			WRITE_STRING(STRING(pev->message));
	//		WRITE_STRING(sParticleDefintionFile);
		MESSAGE_END();
	}

//	MakeAware( this );
	ALERT(at_console, "CParticleEmitter :: RB_DontThink( this );\n");
	RB_DontThink( this );
}

void CParticleEmitter :: ResumeThink ()
{
	ALERT(at_console, "CParticleEmitter :: ResumeThink, Current Time: %f\n", gpGlobals->time);
	SetThink(&CParticleEmitter ::TurnOff);

	pev->nextthink = 0.1;
}

void CParticleEmitter :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (RB_ShouldToggle( useType, GetState() ))
	{
		if (pev->spawnflags & SF_START_ON)
		{
			TurnOff();
		}
		else
			TurnOn();
	}
}

void CParticleEmitter::MakeAware( CBaseEntity *pEnt )
{/*
	ALERT(at_console, "CParticleEmitter :: MakeAware\n");
	
	bool bTurnOn = true;

	// lets give them everything
	MESSAGE_BEGIN(MSG_ONE, gmsgParticles, NULL, pEnt->pev);
		WRITE_SHORT(iID);
		WRITE_BYTE(0);
		WRITE_COORD(pev->origin.x);
		WRITE_COORD(pev->origin.y);
		WRITE_COORD(pev->origin.z);
		WRITE_COORD(pev->angles.x);
		WRITE_COORD(pev->angles.y);
		WRITE_COORD(pev->angles.z);
		WRITE_SHORT(0);
//		WRITE_STRING(STRING(pev->message));//test
		WRITE_STRING(sParticleDefintionFile);
	MESSAGE_END();*/
}

STATE CParticleEmitter::GetState()
{
	if (pev->spawnflags & SF_START_ON)
	{
		return STATE_ON;
	}
	else
	{
		return STATE_OFF;
	}
}

bool CParticleEmitter::IsTriggered( CBaseEntity* ) 
{
	// not on so it isn't triggered
	if(bIsOn == false)
		return false;

	int iFileSize = 0; int iPos = 0;
	byte *pFile = g_engfuncs.pfnLoadFileForMe(sParticleDefintionFile, &iFileSize);

	if(!pFile) 
	{
		ALERT(at_console, "Bad Mapped Particle definition file specified %s\n", sParticleDefintionFile);
		return false;
	}

	char sBuffer[512]; char sSetting[64]; char sValue[64]; bool bFound = false;
	memset(sBuffer, 0, 512); memset(sSetting, 0, 64); memset(sValue, 0, 64);

	// loop through each line
	int i = 0; int j = 0;
	while( memfgets(pFile, iFileSize, iPos, sBuffer, sizeof(sBuffer) - 1) != NULL) {
		i = 0; j = 0;
		// trim leading white spaces
		while(sBuffer[i] && isspace(sBuffer[i]))
			i++;

		// comment so next line
		if(sBuffer[i] == '/' && sBuffer[i+1] == '/')
			continue;

		// read the setting
		while(i < 63 && sBuffer[i] && !isspace(sBuffer[i])) {
			sSetting[i] = sBuffer[i++];
		}
		sSetting[i] = '\0';

		// if the setting isn't the system_life move onto the next line
		if(strcmp(sSetting, "system_life"))
			continue;

		// remove the spaces between setting and value
		while(sBuffer[i] && isspace(sBuffer[i]))
			i++;

		// read the value
		while(j < 63 && sBuffer[i] && !isspace(sBuffer[i])) {
			sValue[j++] = sBuffer[i++];
		}
		sValue[j] = '\0';
		bFound = true;

		// have the value, run for the hills
		break;
	}

	g_engfuncs.pfnFreeFile(pFile);

	// defaults to -1
	if(bFound == false)
		return true;

	// infinite so it must be on
	if(atof(sValue) == -1.0)
		return true;

	// the time the system life + the time it was turned on is in the future
	if(atof(sValue) + flTimeTurnedOn + 0.1 > gpGlobals->time)
		return true;

	// not in the future so its dead
	return false;
}

TYPEDESCRIPTION	CParticleEmitter::m_SaveData[] = 
{
	DEFINE_FIELD( CParticleEmitter, bIsOn, FIELD_BOOLEAN )
};


IMPLEMENT_SAVERESTORE( CParticleEmitter, CPointEntity );


LINK_ENTITY_TO_CLASS( env_particleemitter, CParticleEmitter );


} // namespace rb

// ---- RB_ClientInit: (re)send the active particle systems and grass to a client ----
void RB_ClientInit( edict_t *pClient )
{
	CBaseEntity *pEnt = NULL;
	while(( pEnt = UTIL_FindEntityByClassname( pEnt, "env_particleemitter" )) != NULL )
		if( pEnt->pev->spawnflags & rb::SF_START_ON )
			static_cast<rb::CParticleEmitter *>( pEnt )->TurnOn();
	pEnt = NULL;
	while(( pEnt = UTIL_FindEntityByClassname( pEnt, "func_grass" )) != NULL )
		if( pEnt->pev->spawnflags & SF_GRASS_ACTIVE )
			static_cast<rb::CGrass *>( pEnt )->TurnOn();
}
