/*
skybox_fp.glsl - draw sun & skycolor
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
#include "texfetch.h"

uniform sampler2D		u_ColorMap;

uniform vec3		u_LightDir;
uniform vec3		u_LightDiffuse;
uniform vec3		u_ViewOrigin;
uniform vec4		u_FogParams;
uniform sampler2D	u_DetailMap;	// Project: Ultimate: cloud layer texture
uniform float		u_Smoothness;	// cloud layer on (1) / off (0)
uniform float		u_RealTime;

varying vec4		var_Vertex;
varying vec2		var_TexCoord;

// Project: Ultimate: time-of-day sky (ult_tod_day/evening/night/sunrise)
float ult_hash( vec3 p )
{
	p = fract( p * vec3( 0.1031, 0.1030, 0.0973 ));
	p += dot( p, p.yxz + 33.33 );
	return fract(( p.x + p.y ) * p.z );
}

vec3 ult_TimeOfDaySky( vec3 dir, int mode, vec3 mapSun )
{
	// colours: zenith, horizon, sun/moon light, sun elevation (degrees), stars
	vec3 zen, hor, light; float elev; float stars; float glowSize;
	vec3 cloudLit, cloudDark;
	float t = u_RealTime;
	if( mode == 1 )		// day
	{
		zen = vec3( 0.20, 0.40, 0.82 ); hor = vec3( 0.72, 0.83, 0.95 );
		light = vec3( 1.6, 1.5, 1.3 ); elev = 55.0; stars = 0.0; glowSize = 1.0;
		cloudLit = vec3( 1.05, 1.05, 1.05 ); cloudDark = vec3( 0.62, 0.67, 0.76 );
	}
	else if( mode == 2 )	// evening: the sun sinks slowly
	{
		zen = vec3( 0.16, 0.18, 0.40 ); hor = vec3( 1.00, 0.52, 0.30 );
		light = vec3( 1.7, 0.85, 0.40 ); elev = 7.0 - min( t / 60.0, 6.0 ); stars = 0.25; glowSize = 2.2;
		cloudLit = vec3( 1.15, 0.62, 0.42 ); cloudDark = vec3( 0.32, 0.25, 0.36 );
	}
	else if( mode == 4 )	// sunrise: the sun rises slowly
	{
		zen = vec3( 0.24, 0.28, 0.55 ); hor = vec3( 1.00, 0.60, 0.58 );
		light = vec3( 1.7, 1.05, 0.75 ); elev = 1.0 + min( t / 60.0, 8.0 ); stars = 0.15; glowSize = 2.0;
		cloudLit = vec3( 1.15, 0.78, 0.72 ); cloudDark = vec3( 0.45, 0.38, 0.52 );
	}
	else			// night: moon
	{
		zen = vec3( 0.008, 0.012, 0.035 ); hor = vec3( 0.045, 0.06, 0.12 );
		light = vec3( 1.25, 1.25, 1.15 ); elev = 38.0; stars = 1.0; glowSize = 0.6;
		cloudLit = vec3( 0.22, 0.24, 0.32 ); cloudDark = vec3( 0.04, 0.05, 0.08 );
	}

	// the sun (or moon) keeps the map's light_environment direction around
	vec2 az = mapSun.xy;
	az = ( length( az ) > 0.01 ) ? normalize( az ) : vec2( 0.7, 0.7 );
	float e = radians( elev );
	vec3 sunDir = normalize( vec3( az * cos( e ), sin( e )));
	float d = dot( dir, sunDir );

	float up = max( dir.z, 0.0 );
	vec3 col = mix( hor, zen, pow( up, 0.55 ));
	// glow around the sun, wide and warm when it is low
	float glow = pow( max( d, 0.0 ), 6.0 / glowSize ) * 0.35 + pow( max( d, 0.0 ), 48.0 / glowSize ) * 0.55;
	col += light * glow * ( mode == 3 ? 0.10 : 0.55 );
	// below the horizon: distant haze getting darker
	if( dir.z < 0.0 )
		col = mix( hor * 0.55, hor * 0.18, saturate( -dir.z * 3.0 ));
	else
		col = mix( hor * 0.8, col, smoothstep( 0.0, 0.04, dir.z ));	// haze line at the horizon

	// stars
	if( stars > 0.0 && dir.z > 0.0 )
	{
		vec3 cell = floor( dir * 260.0 );
		float h = ult_hash( cell );
		if( h > 0.9965 )
		{
			vec3 c = ( cell + 0.5 ) / 260.0;
			float s = smoothstep( 0.0035, 0.0, length( dir - normalize( c )));
			float tw = 0.65 + 0.35 * sin( t * ( 2.0 + h * 5.0 ) + h * 100.0 );
			col += vec3( 0.95, 0.97, 1.0 ) * s * tw * stars * smoothstep( 0.0, 0.25, dir.z );
		}
	}

	// the sun disc, or the moon with its dark side
	if( mode == 3 )
	{
		float r = 0.9993;
		if( d > r )
		{
			vec3 side = normalize( cross( sunDir, vec3( 0.0, 0.0, 1.0 )) + vec3( 0.0, 0.0, 0.3 ));
			vec3 shadowC = normalize( sunDir + side * 0.022 );
			float lit = 1.0 - smoothstep( r - 0.0002, r + 0.0001, dot( dir, shadowC ));
			float mottle = 0.85 + 0.15 * ult_hash( floor( dir * 2400.0 ));
			col = mix( col, light * mottle, smoothstep( r, r + 0.00012, d ) * lit );
		}
		col += light * pow( max( d, 0.0 ), 900.0 ) * 0.35;
	}
	else
	{
		col += light * smoothstep( 0.99955, 0.99975, d ) * 1.2;
	}

	// puffy clouds drifting across, lit from the sun side
	if( dir.z > 0.0 )
	{
		vec2 p = dir.xy / ( dir.z + 0.06 );
		vec2 wind = vec2( 0.0060, 0.0022 ) * t;
		float n = texture2D( u_DetailMap, p * 0.55 + wind ).r * 0.65 + texture2D( u_DetailMap, p * 1.30 + wind * 1.6 + vec2( 0.31, 0.17 )).r * 0.35;
		float cover = smoothstep( mode == 3 ? 0.52 : 0.44, 0.72, n ) * smoothstep( 0.0, 0.08, dir.z );
		float toLight = saturate( dot( normalize( vec3( dir.xy, 0.0 ) + vec3( 0.0001 )), normalize( vec3( sunDir.xy, 0.0 ))) * 0.5 + 0.5 );
		vec3 cloud = mix( cloudDark, cloudLit, saturate( 0.35 + 0.65 * toLight * smoothstep( 0.5, 0.95, n )));
		cloud += light * glow * 0.25;
		col = mix( col, cloud, cover * 0.92 );
	}
	// dither: no banding in the smooth gradient
	col += ( ult_hash( vec3( gl_FragCoord.xy, fract( t ) * 17.0 )) - 0.5 ) / 255.0;
	return col;
}

void main()
{
	vec3 sky_color = colormap2D( u_ColorMap, var_TexCoord ).rgb;
	vec3 eye = normalize( u_ViewOrigin - var_Vertex.xyz );
	vec3 sun = normalize( -u_LightDir );
		
	float day_factor = max( sun.z, 0.0 ) + 0.1;
	float dotv = max( -dot( eye, sun ), 0.0 );
	vec3 sun_color = vec3( u_LightDiffuse * 3.0);

	float pow_factor = day_factor * 512.0;
	// Project: Ultimate: a visible sun disc with a soft halo (PrimeXT's was a
	// tiny point), its colour normalised so it never overflows the HDR buffer
	float sun_factor = smoothstep( 0.99955, 0.99975, dotv ) + 0.25 * pow( dotv, 600.0 );
	float sunMax = max( max( sun_color.r, sun_color.g ), sun_color.b );
	sun_color = ( sunMax > 0.001 ) ? sun_color / sunMax * 1.4 : vec3( 1.4, 1.35, 1.2 );

	// under horizon line
	if( sun.z < -0.5 ) sun_factor = 0.0;
#ifdef SKYBOX_DAYTIME
	sky_color *= day_factor;
#endif
	// Project: Ultimate: a moving cloud layer above the world, seen in
	// perspective (a plane overhead), two drifting octaves; it fades into the
	// skybox haze towards the horizon. Clouds hide the sun.
	int todMode = int( floor( u_Smoothness / 10.0 ));
	if( todMode > 0 )
	{
		vec3 dir = normalize( var_Vertex.xyz - u_ViewOrigin );
		sky_color = ult_TimeOfDaySky( dir, todMode, normalize( -u_LightDir ));
		sun_factor = 0.0;
	}
	else if( u_Smoothness > 0.0 )
	{
		vec3 dir = normalize( var_Vertex.xyz - u_ViewOrigin );
		if( dir.z > 0.0 )
		{
			vec2 p = dir.xy / ( dir.z + 0.15 );
			vec2 wind = vec2( 0.0100, 0.0035 ) * u_RealTime;
			vec3 c1 = texture2D( u_DetailMap, p * 0.20 + wind ).rgb;
			vec3 c2 = texture2D( u_DetailMap, p * 0.43 + wind * 1.8 + vec2( 0.37, 0.11 )).rgb;
			vec3 clouds = c1 * 0.62 + c2 * 0.38;
			clouds = max(( clouds - 0.45 ) * 1.6 + 0.45, 0.0 ) * 0.72;	// darker, more contrast: DP's storm sky
			float vis = smoothstep( 0.02, 0.45, dir.z ) * min( u_Smoothness, 1.0 );
			sky_color = mix( sky_color, clouds, vis );
		}
		// lightning: the clouds light up from inside, the bright parts most
		float flash = max( u_Smoothness - 1.0, 0.0 );
		if( flash > 0.0 )
		{
			float lum = dot( sky_color, vec3( 0.3, 0.59, 0.11 ));
			sky_color += vec3( 0.85, 0.9, 1.0 ) * flash * ( 0.35 + lum * 1.4 );
		}
		sun_factor = 0.0;
	}
	vec3 diffuse = sky_color + sun_color * sun_factor;

	if( u_FogParams.w < 0.0 )
		diffuse.rgb = mix( u_FogParams.xyz, diffuse.rgb, 0.3 );	// seen from under water (see fog.h)
	else if( bool( u_FogParams.w != 0.0 ))
	{
		// Project: Ultimate: the sky stays visible through map fog as a haze
		// (Delta Particles' overcast skies), it isn't erased to the fog colour
		float fogFactor = max( saturate( exp2(( -u_FogParams.w * 0.5 ) * ( gl_FragCoord.z / gl_FragCoord.w ))), 0.75 );
		diffuse.rgb = mix( u_FogParams.xyz, diffuse.rgb, fogFactor );
	}

	// Project: Ultimate: GoldSrc light_environment values made the sun so bright
	// that the HDR buffer overflowed (inf/NaN) and the sun came out as a black
	// disc with a screen-wide glare. Keep it a bright white sun.
	if( any( isnan( diffuse )) || any( isinf( diffuse )))
		diffuse = vec3( 1.0 );
	diffuse = clamp( diffuse, vec3( 0.0 ), vec3( 1.6 ));
	gl_FragColor = vec4(diffuse, 1.0);
}