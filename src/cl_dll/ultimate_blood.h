// ultimate_blood.h - blood pools under bodies (ultimate_blood.cpp)
#pragma once
void UBlood_Init();									// HUD_Init
void UBlood_Reset();									// map start
void UBlood_BodyRest( const Vector &pos, bool alien );	// ragdoll came to rest (ultimate_ragdoll.cpp)
void UBlood_Frame();									// every frame
