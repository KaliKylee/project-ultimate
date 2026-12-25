/*
drawshafts_fp.glsl - render sun shafts
Copyright (C) 2014 Uncle Mike

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "const.h"
#include "mathlib.h"

uniform sampler2D		u_ScreenMap;
uniform sampler2D		u_ColorMap;
uniform vec3		u_LightOrigin;
uniform vec3		u_LightDiffuse;

varying vec2       		var_TexCoord;

vec3 BlendSoftLight(const vec3 a, const vec3 b)
{
	vec3 c = 2.0 * a * b * ( 1.0 + a * ( 1.0 - b ) );
	vec3 a_sqrt = sqrt( max(a, 0.0001) );
	vec3 d = ( a + b * ( a_sqrt - a )) * 2.0 - a_sqrt;
	return( length( b ) < 0.5 ) ? c : d;
}

void main( void )
{
	// Project: Ultimate: god rays (Half-Life FX style). Light from the bright sky (the
	// genshafts mask: sky brightness, nothing for near geometry) is marched from each
	// pixel towards the sun with an even, decaying weight, so it streams past the edges
	// of buildings and cliffs. PrimeXT's 1/distance weights kept only the pixel itself:
	// no rays showed.
	vec2 tc = var_TexCoord;
	vec3 sunColor = u_LightDiffuse;	// sun colour * gl_sunshafts_strength
	vec2 sunVec = saturate( u_LightOrigin.xy ) - tc;
	float sunDist = saturate( u_LightOrigin.z ) * saturate( 1.0 - length( sunVec ) * 0.6 );

	vec4 colorMapSample = texture( u_ColorMap, tc );
	float fShaftsMask = saturate( 1.0001 - colorMapSample.w );

	const float NUM = 48.0;
	vec2 stepVec = sunVec * ( 0.9 / NUM );
	vec3 accum = vec3( 0.0 );
	float illum = 1.0, wsum = 0.0;
	for( float i = 0.0; i < NUM; i++ )
	{
		accum += texture( u_ColorMap, tc + stepVec * i ).rgb * illum;
		wsum += illum;
		illum *= 0.96;
	}
	accum /= wsum;
	accum *= sunDist;

	vec3 cScreen = texture( u_ScreenMap, tc ).rgb;
	// over geometry the full ray, over the sky itself a softer glow
	float fBlend = mix( 0.35, 1.0, colorMapSample.w ) * 0.5;
	// the HDR screen can be brighter than 1 at the sun: (1.0 - cScreen) clamped
	vec3 outColor = cScreen + accum * fBlend * sunColor * saturate( 1.0 - cScreen * 0.6 );
	outColor = max( outColor, vec3( 0.0 ));
	if( any( isnan( outColor ))) outColor = cScreen;
	gl_FragColor = vec4( outColor, 1.0 );
}
