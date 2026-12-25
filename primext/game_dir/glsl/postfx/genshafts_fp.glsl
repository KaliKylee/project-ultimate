/*
genshafts_fp.glsl - generate sun shafts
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
uniform sampler2D		u_DepthMap;
uniform float		u_zFar;

varying vec2       		var_TexCoord;

void main( void )
{
	// Project: Ultimate: the light that makes god rays is what is very bright on screen
	// (the sky around the sun, light coming through windows). PrimeXT used the scene depth
	// (sky = far), but the depth copy holds no sky distance here: nothing let light through.
	vec4 sceneColor = texture( u_ScreenMap, var_TexCoord );
	float lum = GetLuminance( sceneColor.rgb );
	float fShaftsMask = smoothstep( 0.72, 1.0, lum );
	gl_FragColor = vec4( vec3( fShaftsMask * min( lum, 1.5 )), 1.0 - fShaftsMask );
}
