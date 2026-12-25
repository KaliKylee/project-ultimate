/*
underwater_fp.glsl - Project: Ultimate underwater look

Everything stays visible: a gentle wobble of the image, a clear blue-green
colour grade, distance haze that never goes past ~50%, light rays coming
down from the surface (stronger when looking up), soft caustic shimmer and
a vignette.
*/

#include "const.h"
#include "mathlib.h"

uniform sampler2D	u_ScreenMap;
uniform sampler2D	u_DepthMap;
uniform float		u_RealTime;
uniform float		u_zFar;
uniform vec2		u_BlurFactor;	// x = how much the view looks up (-1..1), y = effect strength

varying vec2		var_TexCoord;

float hash12( vec2 p )
{
	vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
	p3 += dot( p3, p3.yzx + 33.33 );
	return fract(( p3.x + p3.y ) * p3.z );
}

float noise2( vec2 p )
{
	vec2 i = floor( p ), f = fract( p );
	f = f * f * ( 3.0 - 2.0 * f );
	float a = hash12( i ), b = hash12( i + vec2( 1.0, 0.0 ));
	float c = hash12( i + vec2( 0.0, 1.0 )), d = hash12( i + vec2( 1.0, 1.0 ));
	return mix( mix( a, b, f.x ), mix( c, d, f.x ), f.y );
}

// cheap animated caustic net
float caustic( vec2 p, float t )
{
	float c = 0.0;
	vec2 q = p;
	for( int i = 0; i < 3; i++ )
	{
		q += vec2( sin( q.y * 1.7 + t * 0.9 ), cos( q.x * 1.5 - t * 0.7 )) * 0.45;
		c += abs( sin( q.x + q.y ));
	}
	return pow( 1.0 - c / 3.0, 6.0 );
}

void main( void )
{
	float t = u_RealTime;
	float strength = u_BlurFactor.y;
	float lookUp = u_BlurFactor.x;
	vec2 uv = var_TexCoord;

	// slow, layered refraction wobble
	vec2 wob = vec2(
		sin( uv.y * 22.0 + t * 1.6 ) + 0.5 * sin( uv.y * 47.0 - t * 2.3 + uv.x * 9.0 ),
		cos( uv.x * 18.0 + t * 1.3 ) + 0.5 * cos( uv.x * 41.0 + t * 2.1 - uv.y * 7.0 ));
	vec2 suv = clamp( uv + wob * 0.0024 * strength, vec2( 0.001 ), vec2( 0.999 ));

	// a hint of chromatic split, like light through water
	vec3 col;
	col.r = texture2D( u_ScreenMap, suv + vec2( 0.0009, 0.0 ) * strength ).r;
	col.g = texture2D( u_ScreenMap, suv ).g;
	col.b = texture2D( u_ScreenMap, suv - vec2( 0.0009, 0.0 ) * strength ).b;

	float dist = linearizeDepth( u_zFar, texture2D( u_DepthMap, suv ).r );

	// colour grade: warm light is absorbed first
	vec3 grade = vec3( 0.62, 0.90, 1.0 );
	col *= mix( vec3( 1.0 ), grade, strength );

	// distance haze, capped so far things stay readable
	vec3 hazeColor = vec3( 0.13, 0.33, 0.38 ) + vec3( 0.05, 0.10, 0.10 ) * max( lookUp, 0.0 );
	float haze = ( 1.0 - exp2( -dist / 650.0 )) * 0.55 * strength;
	col = mix( col, hazeColor, haze );

	// light rays from above, slowly drifting
	float rx = uv.x * 9.0 + uv.y * 2.2 * ( 1.0 - max( lookUp, 0.0 ));
	float rays = noise2( vec2( rx, t * 0.25 )) * noise2( vec2( rx * 2.3 + 5.0, t * 0.4 ));
	rays = smoothstep( 0.18, 0.75, rays );
	float rayFade = mix( smoothstep( 0.05, 1.0, uv.y ), 0.8, max( lookUp, 0.0 ));	// from the top of the screen
	col += vec3( 0.55, 0.85, 0.85 ) * rays * rayFade * 0.22 * strength * clamp( 0.35 + lookUp, 0.0, 1.0 );

	// caustic shimmer on nearby surfaces
	float near = 1.0 - smoothstep( 120.0, 900.0, dist );
	float cs = caustic( suv * vec2( 16.0, 10.0 ) + vec2( t * 0.05, 0.0 ), t * 1.3 );
	col += vec3( 0.45, 0.75, 0.75 ) * cs * near * 0.16 * strength;

	// soft teal vignette
	vec2 vc = uv - 0.5;
	float vig = smoothstep( 0.35, 0.85, length( vc * vec2( 1.2, 1.0 )));
	col = mix( col, col * vec3( 0.30, 0.50, 0.58 ), vig * 0.65 * strength );

	gl_FragColor = vec4( col, 1.0 );
}
