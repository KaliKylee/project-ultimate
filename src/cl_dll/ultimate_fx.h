// ultimate_fx.h - Half-Life: Ultimate client effects (see ultimate_fx.cpp)
#pragma once
#ifndef ULTIMATE_FX_H
#define ULTIMATE_FX_H

#include "vector.h"
struct pmtrace_s;

void UFX_Init();
void UFX_BulletImpact( struct pmtrace_s *pTrace, char cTextureType );
void UFX_WaterSplash( const Vector &vecPos, float flScale );
void UFX_WaterSplashAlongTrace( const Vector &vecStart, const Vector &vecEnd );

#endif
