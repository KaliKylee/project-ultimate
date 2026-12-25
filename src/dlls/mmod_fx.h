// mmod_fx.h - MMod-style explosion effects (see mmod_fx.cpp)
#pragma once
#ifndef MMOD_FX_H
#define MMOD_FX_H

void MMod_Precache();
void MMod_LinkUserMessages();
int MMod_MainFireball();
int MMod_SmokeSprite();
void MMod_WaterSplash( const Vector &vecPos, float flScale );
void MMod_Explosion( const Vector &vecOrigin, const Vector &vecNormal, float flDamage, bool bInWater );

#endif

void MMod_SplashAlongTrace( const Vector &vecStart, const Vector &vecEnd, float flScale );
void MMod_WaterEntryFrame();
