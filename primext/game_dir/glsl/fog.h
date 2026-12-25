/*
fog.h - fog implementation
Copyright (C) 2022 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#ifndef FOG_H
#define FOG_H

vec3 CalculateFog(vec3 inputColor, vec4 fogParams, float dist)
{
	// Project: Ultimate: negative density = under water. Fog is capped there,
	// so the world above the surface and the sky stay visible through it
	float fogFactor = ( fogParams.w < 0.0 ) ? max( saturate( exp2( fogParams.w * dist )), 0.3 ) : saturate(exp2(-fogParams.w * dist));
	return mix(fogParams.rgb, inputColor, fogFactor);
}

#endif // FOG_H
