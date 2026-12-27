/*
gl_es_compat.cpp - OpenGL ES 3.x compatibility layer for the desktop-GL renderer

The renderer was written against desktop OpenGL (fixed function matrices,
immediate mode, alpha test, user clip planes, ARB/EXT names, GLSL 1.30).
When the context is OpenGL ES 3.x the function pointers handed out by
GLES_GetProcAddress point at the emulation below instead of the driver.
Nothing here is used when the context is not OpenGL ES.
*/

#include "hud.h"
#include "utils.h"
#include "gl_local.h"
#include "gl_es_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <stddef.h>
#include <vector>
#include <unordered_map>
#include <string>

#define PX_QUADS			0x0007
#define PX_QUAD_STRIP			0x0008
#define PX_POLYGON			0x0009
#define PX_ALPHA_TEST			0x0BC0
#define PX_CLIP_PLANE0			0x3000
#define PX_TEXTURE_2D			0x0DE1
#define PX_VERTEX_ARRAY			0x8074
#define PX_NORMAL_ARRAY			0x8075
#define PX_COLOR_ARRAY			0x8076
#define PX_TEXTURE_COORD_ARRAY		0x8078
#define PX_MODELVIEW			0x1700
#define PX_PROJECTION			0x1701
#define PX_TEXTURE			0x1702
#define PX_MODELVIEW_MATRIX		0x0BA6
#define PX_PROJECTION_MATRIX		0x0BA7

#define PX_ATTR_POSITION		0
#define PX_ATTR_NORMAL			3
#define PX_ATTR_TEXCOORD0		4
#define PX_ATTR_COLOR			14

#define PX_FLOAT			0x1406
#define PX_UNSIGNED_BYTE		0x1401
#define PX_UNSIGNED_SHORT		0x1403
#define PX_UNSIGNED_INT			0x1405
#define PX_TRIANGLES			0x0004
#define PX_ARRAY_BUFFER			0x8892
#define PX_ELEMENT_ARRAY_BUFFER		0x8893
#define PX_STREAM_DRAW			0x88E0
#define PX_FRAGMENT_SHADER		0x8B30
#define PX_VERTEX_SHADER		0x8B31
#define PX_COMPILE_STATUS		0x8B81
#define PX_LINK_STATUS			0x8B82
#define PX_INFO_LOG_LENGTH		0x8B84
#define PX_CURRENT_PROGRAM		0x8B8D
#define PX_VERTEX_ARRAY_BINDING		0x85B5
#define PX_ARRAY_BUFFER_BINDING		0x8894
#define PX_ELEMENT_BUFFER_BINDING	0x8895
#define PX_FRAMEBUFFER_BINDING		0x8CA6
#define PX_FRAMEBUFFER			0x8D40
#define PX_ACTIVE_TEXTURE		0x84E0
#define PX_ATTRIB_ENABLED		0x8622
#define PX_TEXTURE0			0x84C0
#define PX_MAX_TEXTURE_UNITS		0x84E2
#define PX_MAX_TEXTURE_IMAGE_UNITS	0x8872
#define PX_MAX_VARYING_FLOATS		0x8B4B
#define PX_MAX_VARYING_VECTORS		0x8DFC
#define PX_SAMPLES_PASSED		0x8914
#define PX_ANY_SAMPLES_PASSED		0x8C2F
#define PX_QUERY_RESULT			0x8866
#define PX_BACK				0x0405
#define PX_FRONT			0x0404
#define PX_FRONT_LEFT			0x0400
#define PX_FRONT_AND_BACK		0x0408
#define PX_NONE				0
#define PX_COLOR_ATTACHMENT0		0x8CE0
#define PX_HALF_FLOAT			0x140B
#define PX_DEPTH_COMPONENT		0x1902
#define PX_DEPTH_STENCIL		0x84F9
#define PX_UNSIGNED_INT_24_8		0x84FA
#define PX_FLOAT_32_UNSIGNED_INT_24_8_REV 0x8DAD
#define PX_RGBA				0x1908
#define PX_RGB				0x1907
#define PX_RG				0x8227
#define PX_RED				0x1903
#define PX_GREEN			0x1904
#define PX_RGBA16F			0x881A
#define PX_RGB16F			0x881B
#define PX_RG16F			0x822F
#define PX_R16F				0x822D
#define PX_RGBA32F			0x8814
#define PX_RGB32F			0x8815
#define PX_RG32F			0x8230
#define PX_R32F				0x822E
#define PX_R11F_G11F_B10F		0x8C3A
#define PX_DEPTH_COMPONENT16		0x81A5
#define PX_DEPTH_COMPONENT24		0x81A6
#define PX_DEPTH_COMPONENT32F		0x8CAC
#define PX_DEPTH24_STENCIL8		0x88F0
#define PX_DEPTH32F_STENCIL8		0x8CAD
#define PX_CLAMP			0x2900
#define PX_CLAMP_TO_EDGE		0x812F
#define PX_CLAMP_TO_BORDER		0x812D
#define PX_TEXTURE_WRAP_S		0x2802
#define PX_TEXTURE_WRAP_T		0x2803
#define PX_TEXTURE_WRAP_R		0x8072
#define PX_TEXTURE_LOD_BIAS		0x8501
#define PX_TEXTURE_BORDER_COLOR		0x1004
#define PX_DEPTH_TEXTURE_MODE		0x884B
#define PX_GENERATE_MIPMAP		0x8191
#define PX_VERSION			0x1F02

typedef void ( APIENTRY *PXPROC )( void );

#define DECL( ret, name, args ) static ret ( APIENTRY *r_##name ) args = NULL;

DECL( void, glEnable, ( GLenum ))
DECL( void, glDisable, ( GLenum ))
DECL( GLboolean, glIsEnabled, ( GLenum ))
DECL( void, glGetIntegerv, ( GLenum, GLint * ))
DECL( void, glGetFloatv, ( GLenum, GLfloat * ))
DECL( void, glHint, ( GLenum, GLenum ))
DECL( void, glUseProgram, ( GLuint ))
DECL( GLuint, glCreateShader, ( GLenum ))
DECL( void, glShaderSource, ( GLuint, GLsizei, const char *const *, const GLint * ))
DECL( void, glCompileShader, ( GLuint ))
DECL( void, glGetShaderiv, ( GLuint, GLenum, GLint * ))
DECL( void, glGetShaderInfoLog, ( GLuint, GLsizei, GLsizei *, char * ))
DECL( GLuint, glCreateProgram, ( void ))
DECL( void, glAttachShader, ( GLuint, GLuint ))
DECL( void, glLinkProgram, ( GLuint ))
DECL( void, glGetProgramiv, ( GLuint, GLenum, GLint * ))
DECL( void, glGetProgramInfoLog, ( GLuint, GLsizei, GLsizei *, char * ))
DECL( void, glDeleteProgram, ( GLuint ))
DECL( void, glDeleteShader, ( GLuint ))
DECL( void, glBindAttribLocation, ( GLuint, GLuint, const char * ))
DECL( GLint, glGetUniformLocation, ( GLuint, const char * ))
DECL( void, glUniformMatrix4fv, ( GLint, GLsizei, GLboolean, const GLfloat * ))
DECL( void, glUniform1f, ( GLint, GLfloat ))
DECL( void, glUniform1i, ( GLint, GLint ))
DECL( void, glGenBuffers, ( GLsizei, GLuint * ))
DECL( void, glDeleteBuffers, ( GLsizei, const GLuint * ))
DECL( void, glBindBuffer, ( GLenum, GLuint ))
DECL( void, glBufferData, ( GLenum, ptrdiff_t, const void *, GLenum ))
DECL( void *, glMapBufferRange, ( GLenum, ptrdiff_t, ptrdiff_t, unsigned ))
DECL( void, glGetBufferParameteriv, ( GLenum, GLenum, GLint * ))
DECL( void, glGetAttachedShaders, ( GLuint, GLsizei, GLsizei *, GLuint * ))
DECL( void, glGenVertexArrays, ( GLsizei, GLuint * ))
DECL( void, glDeleteVertexArrays, ( GLsizei, const GLuint * ))
DECL( void, glBindVertexArray, ( GLuint ))
DECL( void, glEnableVertexAttribArray, ( GLuint ))
DECL( void, glDisableVertexAttribArray, ( GLuint ))
DECL( void, glVertexAttribPointer, ( GLuint, GLint, GLenum, GLboolean, GLsizei, const void * ))
DECL( void, glVertexAttrib4f, ( GLuint, GLfloat, GLfloat, GLfloat, GLfloat ))
DECL( void, glDrawArrays, ( GLenum, GLint, GLsizei ))
DECL( void, glDrawElements, ( GLenum, GLsizei, GLenum, const void * ))
DECL( void, glDrawRangeElements, ( GLenum, GLuint, GLuint, GLsizei, GLenum, const void * ))
DECL( void, glDrawBuffers, ( GLsizei, const GLenum * ))
DECL( void, glBindFramebuffer, ( GLenum, GLuint ))
DECL( void, glTexImage2D, ( GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void * ))
DECL( void, glTexImage3D, ( GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void * ))
DECL( void, glTexParameteri, ( GLenum, GLenum, GLint ))
DECL( void, glTexParameterf, ( GLenum, GLenum, GLfloat ))
DECL( void, glTexParameterfv, ( GLenum, GLenum, const GLfloat * ))
DECL( void, glReadPixels, ( GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void * ))
DECL( void, glBeginQuery, ( GLenum, GLuint ))
DECL( void, glGetQueryObjectuiv, ( GLuint, GLenum, GLuint * ))
DECL( void, glClearDepthf, ( GLfloat ))
DECL( void, glDepthRangef, ( GLfloat, GLfloat ))
DECL( void, glFramebufferTextureLayer, ( GLenum, GLenum, GLuint, GLint, GLint ))
DECL( void, glGetVertexAttribiv, ( GLuint, GLenum, GLint * ))
DECL( void, glActiveTexture, ( GLenum ))
DECL( void, glBindTexture, ( GLenum, GLuint ))
DECL( void, glGetTexParameteriv, ( GLenum, GLenum, GLint * ))
DECL( void, glReadBuffer, ( GLenum ))
DECL( void, glGetError, ( void ))

static bool	g_active = false;
static int	g_major = 0;
static int	g_minor = 0;
static bool	g_loaded = false;

static void *GLES_Real( const char *name )
{
	void *p = GL_GetProcAddress( name );

	if( p ) return p;

	static const char *suffix[] = { "ARB", "EXT", "OES", "KHR", "NV" };
	size_t len = strlen( name );
	char buf[160];

	if( len + 4 >= sizeof( buf ))
		return NULL;

	for( int i = 0; i < 5; i++ )
	{
		size_t sl = strlen( suffix[i] );

		if( len > sl && !strcmp( name + len - sl, suffix[i] ))
		{
			memcpy( buf, name, len - sl );
			buf[len - sl] = 0;
			if(( p = GL_GetProcAddress( buf )) != NULL )
				return p;
		}
	}

	for( int i = 0; i < 5; i++ )
	{
		snprintf( buf, sizeof( buf ), "%s%s", name, suffix[i] );
		if(( p = GL_GetProcAddress( buf )) != NULL )
			return p;
	}

	return NULL;
}

#define LOAD( name ) r_##name = (decltype( r_##name ))GLES_Real( #name )

static void GLES_LoadReal( void )
{
	if( g_loaded ) return;
	g_loaded = true;

	LOAD( glEnable ); LOAD( glDisable ); LOAD( glIsEnabled ); LOAD( glGetIntegerv ); LOAD( glGetFloatv );
	LOAD( glHint ); LOAD( glUseProgram ); LOAD( glCreateShader ); LOAD( glShaderSource ); LOAD( glCompileShader );
	LOAD( glGetShaderiv ); LOAD( glGetShaderInfoLog ); LOAD( glCreateProgram ); LOAD( glAttachShader );
	LOAD( glLinkProgram ); LOAD( glGetProgramiv ); LOAD( glGetProgramInfoLog ); LOAD( glDeleteProgram );
	LOAD( glDeleteShader ); LOAD( glBindAttribLocation ); LOAD( glGetUniformLocation ); LOAD( glUniformMatrix4fv );
	LOAD( glUniform1f ); LOAD( glUniform1i ); LOAD( glGenBuffers ); LOAD( glDeleteBuffers ); LOAD( glBindBuffer );
	LOAD( glBufferData ); LOAD( glMapBufferRange ); LOAD( glGetBufferParameteriv ); LOAD( glGetAttachedShaders ); LOAD( glGenVertexArrays ); LOAD( glDeleteVertexArrays ); LOAD( glBindVertexArray );
	LOAD( glEnableVertexAttribArray ); LOAD( glDisableVertexAttribArray ); LOAD( glVertexAttribPointer );
	LOAD( glVertexAttrib4f ); LOAD( glDrawArrays ); LOAD( glDrawElements ); LOAD( glDrawRangeElements );
	LOAD( glDrawBuffers ); LOAD( glBindFramebuffer ); LOAD( glTexImage2D ); LOAD( glTexImage3D );
	LOAD( glTexParameteri ); LOAD( glTexParameterf ); LOAD( glTexParameterfv ); LOAD( glReadPixels );
	LOAD( glBeginQuery ); LOAD( glGetQueryObjectuiv ); LOAD( glClearDepthf ); LOAD( glDepthRangef );
	LOAD( glFramebufferTextureLayer ); LOAD( glGetVertexAttribiv ); LOAD( glActiveTexture ); LOAD( glBindTexture );
	LOAD( glGetTexParameteriv ); LOAD( glReadBuffer ); LOAD( glGetError );
}

/*
=============================================================================

MATRICES AND EMULATED FIXED FUNCTION STATE

=============================================================================
*/
static float	g_mv[16], g_proj[16], g_tex[16];
static float	*g_curMat = g_mv;
static GLenum	g_matMode = PX_MODELVIEW;
static uint32_t	g_gen = 1;

static bool	g_alphaOn = false;
static int	g_alphaFunc = 0;
static float	g_alphaRef = 0.0f;

static bool	g_clipOn = false;
static float	g_clipEye[4];
static bool	g_tex2d = false;

static float	g_color[4] = { 1, 1, 1, 1 };
static float	g_normal[3] = { 0, 0, 1 };
static float	g_texcoord[4] = { 0, 0, 0, 1 };

static void Mat_Identity( float *m )
{
	memset( m, 0, sizeof( float ) * 16 );
	m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void Mat_Mul( const float *a, const float *b, float *out )
{
	float r[16];

	for( int c = 0; c < 4; c++ )
	{
		for( int row = 0; row < 4; row++ )
		{
			float s = 0.0f;
			for( int k = 0; k < 4; k++ )
				s += a[k * 4 + row] * b[c * 4 + k];
			r[c * 4 + row] = s;
		}
	}
	memcpy( out, r, sizeof( r ));
}

static bool Mat_Invert( const float *m, float *out )
{
	double inv[16], det;

	inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
	inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
	inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
	inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
	inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
	inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
	inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
	inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
	inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
	inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
	inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
	inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
	inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
	inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
	inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
	inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];

	det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
	if( fabs( det ) < 1e-20 ) return false;
	det = 1.0 / det;

	for( int i = 0; i < 16; i++ )
		out[i] = (float)( inv[i] * det );
	return true;
}

static void GLES_Dirty( void )
{
	g_gen++;
}

static void APIENTRY GLES_MatrixMode( GLenum mode )
{
	g_matMode = mode;
	if( mode == PX_PROJECTION ) g_curMat = g_proj;
	else if( mode == PX_TEXTURE ) g_curMat = g_tex;
	else g_curMat = g_mv;
}

static void APIENTRY GLES_LoadIdentity( void )
{
	Mat_Identity( g_curMat );
	GLES_Dirty();
}

static void APIENTRY GLES_LoadMatrixf( const GLfloat *m )
{
	memcpy( g_curMat, m, sizeof( float ) * 16 );
	GLES_Dirty();
}

static void APIENTRY GLES_Ortho( GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f )
{
	float o[16];

	Mat_Identity( o );
	o[0] = (float)( 2.0 / ( r - l ));
	o[5] = (float)( 2.0 / ( t - b ));
	o[10] = (float)( -2.0 / ( f - n ));
	o[12] = (float)( -( r + l ) / ( r - l ));
	o[13] = (float)( -( t + b ) / ( t - b ));
	o[14] = (float)( -( f + n ) / ( f - n ));
	Mat_Mul( g_curMat, o, g_curMat );
	GLES_Dirty();
}

static void APIENTRY GLES_AlphaFunc( GLenum func, GLfloat ref )
{
	g_alphaFunc = (int)( func - 0x0200 ) + 1;
	g_alphaRef = ref;
	GLES_Dirty();
}

static void APIENTRY GLES_ClipPlane( GLenum plane, const GLdouble *eq )
{
	float inv[16];
	float p[4] = { (float)eq[0], (float)eq[1], (float)eq[2], (float)eq[3] };

	if( plane != PX_CLIP_PLANE0 )
		return;

	if( !Mat_Invert( g_mv, inv ))
		Mat_Identity( inv );

	for( int i = 0; i < 4; i++ )
		g_clipEye[i] = inv[i * 4 + 0] * p[0] + inv[i * 4 + 1] * p[1] + inv[i * 4 + 2] * p[2] + inv[i * 4 + 3] * p[3];

	GLES_Dirty();
}

static void ObliqueClip( float *p, const float *c )
{
	if( c[3] >= 0.0f )
		return;

	float qx = (( c[0] > 0.0f ? 1.0f : ( c[0] < 0.0f ? -1.0f : 0.0f )) + p[8] ) / p[0];
	float qy = (( c[1] > 0.0f ? 1.0f : ( c[1] < 0.0f ? -1.0f : 0.0f )) + p[9] ) / p[5];
	float qz = -1.0f;
	float qw = ( 1.0f + p[10] ) / p[14];
	float d = c[0] * qx + c[1] * qy + c[2] * qz + c[3] * qw;

	if( fabsf( d ) < 1e-8f )
		return;

	float s = 2.0f / d;
	p[2] = c[0] * s;
	p[6] = c[1] * s;
	p[10] = c[2] * s + 1.0f;
	p[14] = c[3] * s;
}

/*
=============================================================================

PROGRAM STATE (uniforms emulating gl_ModelViewMatrix & friends)

=============================================================================
*/
struct ProgInfo
{
	GLint		mv = -1;
	GLint		mvp = -1;
	GLint		alphaFunc = -1;
	GLint		alphaRef = -1;
	GLint		useTex = -1;
	uint32_t	gen = 0;
	bool		looked = false;
};

static std::unordered_map<GLuint, ProgInfo>	g_progs;
static GLuint	g_appProgram = 0;
static GLuint	g_realProgram = 0;
static GLuint	g_ffProgram = 0;
static bool	g_ffFailed = false;
static GLuint	g_curVao = 0;
static GLuint	g_arrayBuf = 0;
static GLuint	g_framebuffer = 0;

static ProgInfo *GLES_GetProgInfo( GLuint prog )
{
	ProgInfo &pi = g_progs[prog];

	if( !pi.looked )
	{
		pi.looked = true;
		pi.mv = r_glGetUniformLocation( prog, "pxt_ModelViewMatrix" );
		pi.mvp = r_glGetUniformLocation( prog, "pxt_ModelViewProjectionMatrix" );
		pi.alphaFunc = r_glGetUniformLocation( prog, "pxt_AlphaFunc" );
		pi.alphaRef = r_glGetUniformLocation( prog, "pxt_AlphaRef" );
		pi.useTex = r_glGetUniformLocation( prog, "pxt_UseTex" );
		pi.gen = 0;
	}
	return &pi;
}

static void GLES_UploadState( GLuint prog )
{
	ProgInfo *pi = GLES_GetProgInfo( prog );

	if( pi->gen == g_gen )
		return;

	float proj[16], mvp[16];

	memcpy( proj, g_proj, sizeof( proj ));
	if( g_clipOn )
		ObliqueClip( proj, g_clipEye );
	Mat_Mul( proj, g_mv, mvp );

	if( pi->mv >= 0 ) r_glUniformMatrix4fv( pi->mv, 1, 0, g_mv );
	if( pi->mvp >= 0 ) r_glUniformMatrix4fv( pi->mvp, 1, 0, mvp );
	if( pi->alphaFunc >= 0 ) r_glUniform1i( pi->alphaFunc, g_alphaOn ? g_alphaFunc : 0 );
	if( pi->alphaRef >= 0 ) r_glUniform1f( pi->alphaRef, g_alphaRef );
	pi->gen = g_gen;
}

static void APIENTRY GLES_UseProgram( GLuint prog )
{
	g_appProgram = prog;
	g_realProgram = prog;
	r_glUseProgram( prog );
}

static void APIENTRY GLES_LinkProgram( GLuint prog )
{
	typedef void ( APIENTRY *linkfn )( GLuint );
	static linkfn real = NULL;

	if( !real ) real = (linkfn)GLES_Real( "glLinkProgram" );
	g_progs.erase( prog );
	real( prog );
}

static void APIENTRY GLES_DeleteProgram( GLuint prog )
{
	g_progs.erase( prog );
	if( g_appProgram == prog ) g_appProgram = 0;
	if( g_realProgram == prog ) g_realProgram = 0;
	r_glDeleteProgram( prog );
}

static void APIENTRY GLES_DeleteObject( GLuint obj )
{
	typedef GLboolean ( APIENTRY *isfn )( GLuint );
	static isfn isProgram = NULL;

	if( !isProgram ) isProgram = (isfn)GLES_Real( "glIsProgram" );
	if( isProgram && isProgram( obj )) GLES_DeleteProgram( obj );
	else r_glDeleteShader( obj );
}

static GLuint GLES_CompileStage( GLenum type, const char *src )
{
	GLuint sh = r_glCreateShader( type );
	GLint ok = 0;

	r_glShaderSource( sh, 1, &src, NULL );
	r_glCompileShader( sh );
	r_glGetShaderiv( sh, PX_COMPILE_STATUS, &ok );

	if( !ok )
	{
		char log[1024];
		r_glGetShaderInfoLog( sh, sizeof( log ), NULL, log );
		ALERT( at_error, "GLES fixed-function emulation shader failed: %s\n", log );
		r_glDeleteShader( sh );
		return 0;
	}
	return sh;
}

static void GLES_EnsureFFProgram( void )
{
	if( g_ffProgram || g_ffFailed )
		return;

	std::string vs = GLES_ShaderPrologue( false, false );
	vs += "in vec3 pxt_aPos;\nin vec3 pxt_aNormal;\nin vec2 pxt_aTex;\nin vec4 pxt_aColor;\n"
		"out vec4 v_color;\nout vec2 v_tex;\n"
		"void main( void )\n{\n\tv_color = pxt_aColor;\n\tv_tex = pxt_aTex;\n"
		"\tgl_Position = pxt_ModelViewProjectionMatrix * vec4( pxt_aPos, 1.0 );\n}\n";

	std::string fs = GLES_ShaderPrologue( true, false );
	fs += "uniform sampler2D pxt_Tex0;\nuniform int pxt_UseTex;\nin vec4 v_color;\nin vec2 v_tex;\n"
		"void main( void )\n{\n\tvec4 c = v_color;\n\tif( pxt_UseTex != 0 ) c *= texture( pxt_Tex0, v_tex );\n\tgl_FragColor = c;\n}\n";
	fs += GLES_ShaderEpilogue( true );

	GLuint v = GLES_CompileStage( PX_VERTEX_SHADER, vs.c_str( ));
	GLuint f = GLES_CompileStage( PX_FRAGMENT_SHADER, fs.c_str( ));

	if( !v || !f )
	{
		g_ffFailed = true;
		return;
	}

	GLuint p = r_glCreateProgram();
	r_glAttachShader( p, v );
	r_glAttachShader( p, f );
	r_glBindAttribLocation( p, PX_ATTR_POSITION, "pxt_aPos" );
	r_glBindAttribLocation( p, PX_ATTR_NORMAL, "pxt_aNormal" );
	r_glBindAttribLocation( p, PX_ATTR_TEXCOORD0, "pxt_aTex" );
	r_glBindAttribLocation( p, PX_ATTR_COLOR, "pxt_aColor" );
	r_glLinkProgram( p );

	GLint ok = 0;
	r_glGetProgramiv( p, PX_LINK_STATUS, &ok );
	r_glDeleteShader( v );
	r_glDeleteShader( f );

	if( !ok )
	{
		char log[1024];
		r_glGetProgramInfoLog( p, sizeof( log ), NULL, log );
		ALERT( at_error, "GLES fixed-function emulation program failed to link: %s\n", log );
		r_glDeleteProgram( p );
		g_ffFailed = true;
		return;
	}

	g_ffProgram = p;
	r_glUseProgram( p );
	r_glUniform1i( r_glGetUniformLocation( p, "pxt_Tex0" ), 0 );
	r_glUseProgram( g_realProgram );
}

static bool GLES_PreDraw( void )
{
	if( g_appProgram )
	{
		GLES_UploadState( g_appProgram );
		return true;
	}

	GLES_EnsureFFProgram();
	if( !g_ffProgram )
		return false;

	if( g_realProgram != g_ffProgram )
	{
		r_glUseProgram( g_ffProgram );
		g_realProgram = g_ffProgram;
	}

	ProgInfo *pi = GLES_GetProgInfo( g_ffProgram );
	GLint bound = 0;

	if( pi->useTex >= 0 )
	{
		GLint act = 0;
		r_glGetIntegerv( PX_ACTIVE_TEXTURE, &act );
		if( act != PX_TEXTURE0 ) r_glActiveTexture( PX_TEXTURE0 );
		r_glGetIntegerv( 0x8069, &bound );
		if( act != PX_TEXTURE0 ) r_glActiveTexture( act );
		r_glUniform1i( pi->useTex, ( g_tex2d && bound ) ? 1 : 0 );
	}

	GLES_UploadState( g_ffProgram );
	return true;
}

/*
=============================================================================

IMMEDIATE MODE AND CLIENT ARRAYS

=============================================================================
*/
struct ImmVertex
{
	float	pos[3];
	float	nrm[3];
	float	tex[2];
	float	col[4];
};

static GLuint	g_immVao = 0;
static GLuint	g_clientVao = 0;
static GLuint	g_immVbo = 0;
static GLuint	g_immIbo = 0;
static GLenum	g_beginMode = 0;
static bool	g_inBegin = false;
static std::vector<ImmVertex>	g_immVerts;
static std::vector<uint16_t>	g_immIdx;
static std::vector<uint8_t>	g_clientData;
static std::vector<uint16_t>	g_clientIdx;

static void GLES_EnsureImm( void )
{
	if( g_immVao )
		return;

	r_glGenVertexArrays( 1, &g_immVao );
	r_glGenVertexArrays( 1, &g_clientVao );
	r_glGenBuffers( 1, &g_immVbo );
	r_glGenBuffers( 1, &g_immIbo );

	r_glBindVertexArray( g_immVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_immVbo );
	r_glBindBuffer( PX_ELEMENT_ARRAY_BUFFER, g_immIbo );

	const GLsizei stride = sizeof( ImmVertex );
	r_glVertexAttribPointer( PX_ATTR_POSITION, 3, PX_FLOAT, 0, stride, (void *)offsetof( ImmVertex, pos ));
	r_glEnableVertexAttribArray( PX_ATTR_POSITION );
	r_glVertexAttribPointer( PX_ATTR_NORMAL, 3, PX_FLOAT, 0, stride, (void *)offsetof( ImmVertex, nrm ));
	r_glEnableVertexAttribArray( PX_ATTR_NORMAL );
	r_glVertexAttribPointer( PX_ATTR_TEXCOORD0, 2, PX_FLOAT, 0, stride, (void *)offsetof( ImmVertex, tex ));
	r_glEnableVertexAttribArray( PX_ATTR_TEXCOORD0 );
	r_glVertexAttribPointer( PX_ATTR_COLOR, 4, PX_FLOAT, 0, stride, (void *)offsetof( ImmVertex, col ));
	r_glEnableVertexAttribArray( PX_ATTR_COLOR );

	r_glBindVertexArray( g_curVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_arrayBuf );
}

static void APIENTRY GLES_Begin( GLenum mode )
{
	g_beginMode = mode;
	g_inBegin = true;
	g_immVerts.clear();
}

static void GLES_Vertex( float x, float y, float z )
{
	ImmVertex v;

	v.pos[0] = x; v.pos[1] = y; v.pos[2] = z;
	memcpy( v.nrm, g_normal, sizeof( v.nrm ));
	v.tex[0] = g_texcoord[0]; v.tex[1] = g_texcoord[1];
	memcpy( v.col, g_color, sizeof( v.col ));
	g_immVerts.push_back( v );
}

static void APIENTRY GLES_Vertex2f( GLfloat x, GLfloat y ) { GLES_Vertex( x, y, 0.0f ); }
static void APIENTRY GLES_Vertex3f( GLfloat x, GLfloat y, GLfloat z ) { GLES_Vertex( x, y, z ); }
static void APIENTRY GLES_Vertex3fv( const GLfloat *v ) { GLES_Vertex( v[0], v[1], v[2] ); }
static void APIENTRY GLES_Normal3f( GLfloat x, GLfloat y, GLfloat z ) { g_normal[0] = x; g_normal[1] = y; g_normal[2] = z; }
static void APIENTRY GLES_Normal3fv( const GLfloat *v ) { g_normal[0] = v[0]; g_normal[1] = v[1]; g_normal[2] = v[2]; }
static void APIENTRY GLES_TexCoord2f( GLfloat s, GLfloat t ) { g_texcoord[0] = s; g_texcoord[1] = t; }
static void APIENTRY GLES_TexCoord2fv( const GLfloat *v ) { g_texcoord[0] = v[0]; g_texcoord[1] = v[1]; }
static void APIENTRY GLES_TexCoord3f( GLfloat s, GLfloat t, GLfloat r ) { g_texcoord[0] = s; g_texcoord[1] = t; }
static void APIENTRY GLES_TexCoord4f( GLfloat s, GLfloat t, GLfloat r, GLfloat q ) { g_texcoord[0] = s; g_texcoord[1] = t; }
static void APIENTRY GLES_MultiTexCoord2f( GLenum unit, GLfloat s, GLfloat t ) { if( unit == PX_TEXTURE0 ) { g_texcoord[0] = s; g_texcoord[1] = t; } }
static void APIENTRY GLES_Color4f( GLfloat r, GLfloat g, GLfloat b, GLfloat a ) { g_color[0] = r; g_color[1] = g; g_color[2] = b; g_color[3] = a; }
static void APIENTRY GLES_Color3f( GLfloat r, GLfloat g, GLfloat b ) { GLES_Color4f( r, g, b, 1.0f ); }
static void APIENTRY GLES_Color3fv( const GLfloat *v ) { GLES_Color4f( v[0], v[1], v[2], 1.0f ); }
static void APIENTRY GLES_Color4fv( const GLfloat *v ) { GLES_Color4f( v[0], v[1], v[2], v[3] ); }
static void APIENTRY GLES_Color4ub( GLubyte r, GLubyte g, GLubyte b, GLubyte a ) { GLES_Color4f( r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f ); }
static void APIENTRY GLES_Color3ub( GLubyte r, GLubyte g, GLubyte b ) { GLES_Color4f( r / 255.0f, g / 255.0f, b / 255.0f, 1.0f ); }
static void APIENTRY GLES_Color4ubv( const GLubyte *v ) { GLES_Color4ub( v[0], v[1], v[2], v[3] ); }

static void APIENTRY GLES_End( void )
{
	if( !g_inBegin )
		return;
	g_inBegin = false;

	const size_t n = g_immVerts.size();

	if( !n || n > 65535 )
		return;

	if( !GLES_PreDraw( ))
		return;

	GLES_EnsureImm();

	GLenum mode = g_beginMode;
	g_immIdx.clear();

	switch( mode )
	{
	case PX_QUADS:
		for( size_t i = 0; i + 3 < n; i += 4 )
		{
			g_immIdx.push_back( (uint16_t)i ); g_immIdx.push_back( (uint16_t)( i + 1 )); g_immIdx.push_back( (uint16_t)( i + 2 ));
			g_immIdx.push_back( (uint16_t)i ); g_immIdx.push_back( (uint16_t)( i + 2 )); g_immIdx.push_back( (uint16_t)( i + 3 ));
		}
		mode = PX_TRIANGLES;
		break;
	case PX_QUAD_STRIP:
		for( size_t i = 0; i + 3 < n; i += 2 )
		{
			g_immIdx.push_back( (uint16_t)i ); g_immIdx.push_back( (uint16_t)( i + 1 )); g_immIdx.push_back( (uint16_t)( i + 2 ));
			g_immIdx.push_back( (uint16_t)( i + 1 )); g_immIdx.push_back( (uint16_t)( i + 3 )); g_immIdx.push_back( (uint16_t)( i + 2 ));
		}
		mode = PX_TRIANGLES;
		break;
	case PX_POLYGON:
		for( size_t i = 1; i + 1 < n; i++ )
		{
			g_immIdx.push_back( 0 ); g_immIdx.push_back( (uint16_t)i ); g_immIdx.push_back( (uint16_t)( i + 1 ));
		}
		mode = PX_TRIANGLES;
		break;
	default:
		break;
	}

	r_glBindVertexArray( g_immVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_immVbo );
	r_glBufferData( PX_ARRAY_BUFFER, (ptrdiff_t)( n * sizeof( ImmVertex )), g_immVerts.data(), PX_STREAM_DRAW );

	if( !g_immIdx.empty( ))
	{
		r_glBufferData( PX_ELEMENT_ARRAY_BUFFER, (ptrdiff_t)( g_immIdx.size() * sizeof( uint16_t )), g_immIdx.data(), PX_STREAM_DRAW );
		r_glDrawElements( mode, (GLsizei)g_immIdx.size(), PX_UNSIGNED_SHORT, NULL );
	}
	else if( mode != PX_QUADS && mode != PX_POLYGON )
	{
		r_glDrawArrays( mode, 0, (GLsizei)n );
	}

	r_glBindVertexArray( g_curVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_arrayBuf );
}

static unsigned int g_clientMask = 0;
static struct
{
	int		size;
	GLenum		type;
	int		stride;
	const void	*ptr;
} g_clientArr[4];

static int GLES_ClientIndex( GLenum array )
{
	switch( array )
	{
	case PX_VERTEX_ARRAY: return 0;
	case PX_NORMAL_ARRAY: return 1;
	case PX_COLOR_ARRAY: return 2;
	case PX_TEXTURE_COORD_ARRAY: return 3;
	}
	return -1;
}

static void APIENTRY GLES_EnableClientState( GLenum array )
{
	int i = GLES_ClientIndex( array );
	if( i >= 0 ) g_clientMask |= ( 1u << i );
}

static void APIENTRY GLES_DisableClientState( GLenum array )
{
	int i = GLES_ClientIndex( array );
	if( i >= 0 ) g_clientMask &= ~( 1u << i );
}

static void GLES_SetClientPointer( int idx, GLint size, GLenum type, GLsizei stride, const GLvoid *ptr )
{
	g_clientArr[idx].size = size;
	g_clientArr[idx].type = type;
	g_clientArr[idx].stride = stride;
	g_clientArr[idx].ptr = ptr;
}

static void APIENTRY GLES_VertexPointer( GLint size, GLenum type, GLsizei stride, const GLvoid *ptr ) { GLES_SetClientPointer( 0, size, type, stride, ptr ); }
static void APIENTRY GLES_NormalPointer( GLenum type, GLsizei stride, const GLvoid *ptr ) { GLES_SetClientPointer( 1, 3, type, stride, ptr ); }
static void APIENTRY GLES_ColorPointer( GLint size, GLenum type, GLsizei stride, const GLvoid *ptr ) { GLES_SetClientPointer( 2, size, type, stride, ptr ); }
static void APIENTRY GLES_TexCoordPointer( GLint size, GLenum type, GLsizei stride, const GLvoid *ptr ) { GLES_SetClientPointer( 3, size, type, stride, ptr ); }

static int GLES_TypeSize( GLenum type )
{
	switch( type )
	{
	case PX_UNSIGNED_BYTE: return 1;
	case PX_UNSIGNED_SHORT: return 2;
	default: return 4;
	}
}

static void GLES_DrawClient( GLenum mode, GLint first, GLsizei count, GLenum itype, const void *indices, GLuint vmax )
{
	static const int loc[4] = { PX_ATTR_POSITION, PX_ATTR_NORMAL, PX_ATTR_COLOR, PX_ATTR_TEXCOORD0 };

	if( !GLES_PreDraw( ))
		return;

	GLES_EnsureImm();

	GLuint vbegin = indices ? 0 : (GLuint)first;
	GLuint vend = indices ? vmax : (GLuint)( first + count - 1 );
	GLuint vcount = vend - vbegin + 1;

	size_t offs[4] = { 0, 0, 0, 0 };
	size_t total = 0;

	for( int a = 0; a < 4; a++ )
	{
		if( !( g_clientMask & ( 1u << a )) || !g_clientArr[a].ptr )
			continue;
		offs[a] = total;
		total += (size_t)g_clientArr[a].size * GLES_TypeSize( g_clientArr[a].type ) * vcount;
		total = ( total + 3 ) & ~(size_t)3;
	}

	g_clientData.resize( total ? total : 4 );

	for( int a = 0; a < 4; a++ )
	{
		if( !( g_clientMask & ( 1u << a )) || !g_clientArr[a].ptr )
			continue;

		int esz = g_clientArr[a].size * GLES_TypeSize( g_clientArr[a].type );
		int stride = g_clientArr[a].stride ? g_clientArr[a].stride : esz;
		const uint8_t *src = (const uint8_t *)g_clientArr[a].ptr + (size_t)stride * vbegin;
		uint8_t *dst = g_clientData.data() + offs[a];

		for( GLuint i = 0; i < vcount; i++ )
			memcpy( dst + (size_t)esz * i, src + (size_t)stride * i, esz );
	}

	r_glBindVertexArray( g_clientVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_immVbo );
	r_glBufferData( PX_ARRAY_BUFFER, (ptrdiff_t)g_clientData.size(), g_clientData.data(), PX_STREAM_DRAW );

	for( int a = 0; a < 4; a++ )
	{
		if( ( g_clientMask & ( 1u << a )) && g_clientArr[a].ptr )
		{
			r_glVertexAttribPointer( loc[a], g_clientArr[a].size, g_clientArr[a].type, g_clientArr[a].type == PX_UNSIGNED_BYTE ? 1 : 0, 0, (void *)offs[a] );
			r_glEnableVertexAttribArray( loc[a] );
		}
		else
		{
			r_glDisableVertexAttribArray( loc[a] );
			if( a == 2 ) r_glVertexAttrib4f( loc[a], g_color[0], g_color[1], g_color[2], g_color[3] );
			else if( a == 1 ) r_glVertexAttrib4f( loc[a], g_normal[0], g_normal[1], g_normal[2], 0.0f );
			else if( a == 3 ) r_glVertexAttrib4f( loc[a], g_texcoord[0], g_texcoord[1], 0.0f, 1.0f );
		}
	}

	if( indices )
	{
		g_clientIdx.clear();
		const uint8_t *ip = (const uint8_t *)indices;
		const bool quads = ( mode == PX_QUADS );

		if( quads )
		{
			for( GLsizei i = 0; i + 3 < count; i += 4 )
			{
				uint32_t q[4];
				for( int k = 0; k < 4; k++ )
					q[k] = ( itype == PX_UNSIGNED_INT ) ? ((const uint32_t *)ip )[i + k] : (( itype == PX_UNSIGNED_BYTE ) ? ip[i + k] : ((const uint16_t *)ip )[i + k] );
				g_clientIdx.push_back( (uint16_t)q[0] ); g_clientIdx.push_back( (uint16_t)q[1] ); g_clientIdx.push_back( (uint16_t)q[2] );
				g_clientIdx.push_back( (uint16_t)q[0] ); g_clientIdx.push_back( (uint16_t)q[2] ); g_clientIdx.push_back( (uint16_t)q[3] );
			}
			mode = PX_TRIANGLES;
		}
		else
		{
			for( GLsizei i = 0; i < count; i++ )
			{
				uint32_t q = ( itype == PX_UNSIGNED_INT ) ? ((const uint32_t *)ip )[i] : (( itype == PX_UNSIGNED_BYTE ) ? ip[i] : ((const uint16_t *)ip )[i] );
				g_clientIdx.push_back( (uint16_t)q );
			}
		}

		r_glBindBuffer( PX_ELEMENT_ARRAY_BUFFER, g_immIbo );
		r_glBufferData( PX_ELEMENT_ARRAY_BUFFER, (ptrdiff_t)( g_clientIdx.size() * sizeof( uint16_t )), g_clientIdx.data(), PX_STREAM_DRAW );
		r_glDrawElements( mode, (GLsizei)g_clientIdx.size(), PX_UNSIGNED_SHORT, NULL );
	}
	else if( mode == PX_QUADS || mode == PX_QUAD_STRIP || mode == PX_POLYGON )
	{
		g_clientIdx.clear();

		if( mode == PX_QUADS )
		{
			for( GLsizei i = 0; i + 3 < count; i += 4 )
			{
				g_clientIdx.push_back( (uint16_t)i ); g_clientIdx.push_back( (uint16_t)( i + 1 )); g_clientIdx.push_back( (uint16_t)( i + 2 ));
				g_clientIdx.push_back( (uint16_t)i ); g_clientIdx.push_back( (uint16_t)( i + 2 )); g_clientIdx.push_back( (uint16_t)( i + 3 ));
			}
		}
		else if( mode == PX_QUAD_STRIP )
		{
			for( GLsizei i = 0; i + 3 < count; i += 2 )
			{
				g_clientIdx.push_back( (uint16_t)i ); g_clientIdx.push_back( (uint16_t)( i + 1 )); g_clientIdx.push_back( (uint16_t)( i + 2 ));
				g_clientIdx.push_back( (uint16_t)( i + 1 )); g_clientIdx.push_back( (uint16_t)( i + 3 )); g_clientIdx.push_back( (uint16_t)( i + 2 ));
			}
		}
		else
		{
			for( GLsizei i = 1; i + 1 < count; i++ )
			{
				g_clientIdx.push_back( 0 ); g_clientIdx.push_back( (uint16_t)i ); g_clientIdx.push_back( (uint16_t)( i + 1 ));
			}
		}

		r_glBindBuffer( PX_ELEMENT_ARRAY_BUFFER, g_immIbo );
		r_glBufferData( PX_ELEMENT_ARRAY_BUFFER, (ptrdiff_t)( g_clientIdx.size() * sizeof( uint16_t )), g_clientIdx.data(), PX_STREAM_DRAW );
		r_glDrawElements( PX_TRIANGLES, (GLsizei)g_clientIdx.size(), PX_UNSIGNED_SHORT, NULL );
	}
	else
	{
		r_glDrawArrays( mode, 0, count );
	}

	r_glBindVertexArray( g_curVao );
	r_glBindBuffer( PX_ARRAY_BUFFER, g_arrayBuf );
}

static void APIENTRY GLES_DrawArrays( GLenum mode, GLint first, GLsizei count )
{
	if( g_clientMask )
	{
		GLES_DrawClient( mode, first, count, 0, NULL, 0 );
		return;
	}

	if( GLES_PreDraw( ))
		r_glDrawArrays( mode, first, count );
}

static void APIENTRY GLES_DrawElements( GLenum mode, GLsizei count, GLenum type, const void *indices )
{
	if( g_clientMask )
	{
		GLuint vmax = 0;
		const uint8_t *ip = (const uint8_t *)indices;

		for( GLsizei i = 0; i < count; i++ )
		{
			GLuint q = ( type == PX_UNSIGNED_INT ) ? ((const uint32_t *)ip )[i] : (( type == PX_UNSIGNED_BYTE ) ? ip[i] : ((const uint16_t *)ip )[i] );
			if( q > vmax ) vmax = q;
		}
		GLES_DrawClient( mode, 0, count, type, indices, vmax );
		return;
	}

	if( GLES_PreDraw( ))
		r_glDrawElements( mode, count, type, indices );
}

static void APIENTRY GLES_DrawRangeElements( GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices )
{
	if( g_clientMask )
	{
		GLES_DrawClient( mode, 0, count, type, indices, end );
		return;
	}

	if( GLES_PreDraw( ))
		r_glDrawRangeElements( mode, start, end, count, type, indices );
}

/*
=============================================================================

STATE QUERIES AND TOGGLES

=============================================================================
*/
static bool GLES_RealCap( GLenum cap )
{
	switch( cap )
	{
	case 0x0BE2: // blend
	case 0x0B44: // cull face
	case 0x0B71: // depth test
	case 0x0BD0: // dither
	case 0x8037: // polygon offset fill
	case 0x809E: // sample alpha to coverage
	case 0x80A0: // sample coverage
	case 0x0C11: // scissor
	case 0x0B90: // stencil
	case 0x8D69: // primitive restart fixed index
	case 0x8C89: // rasterizer discard
	case 0x92E0: // debug output
	case 0x8242: // debug output synchronous
		return true;
	}
	return false;
}

static void APIENTRY GLES_Enable( GLenum cap )
{
	switch( cap )
	{
	case PX_ALPHA_TEST: g_alphaOn = true; GLES_Dirty(); return;
	case PX_CLIP_PLANE0: g_clipOn = true; GLES_Dirty(); return;
	case PX_TEXTURE_2D: g_tex2d = true; return;
	}
	if( GLES_RealCap( cap )) r_glEnable( cap );
}

static void APIENTRY GLES_Disable( GLenum cap )
{
	switch( cap )
	{
	case PX_ALPHA_TEST: g_alphaOn = false; GLES_Dirty(); return;
	case PX_CLIP_PLANE0: g_clipOn = false; GLES_Dirty(); return;
	case PX_TEXTURE_2D: g_tex2d = false; return;
	}
	if( GLES_RealCap( cap )) r_glDisable( cap );
}

static GLboolean APIENTRY GLES_IsEnabled( GLenum cap )
{
	switch( cap )
	{
	case PX_ALPHA_TEST: return g_alphaOn ? 1 : 0;
	case PX_CLIP_PLANE0: return g_clipOn ? 1 : 0;
	case PX_TEXTURE_2D: return g_tex2d ? 1 : 0;
	}
	return GLES_RealCap( cap ) ? r_glIsEnabled( cap ) : 0;
}

static void APIENTRY GLES_GetFloatv( GLenum pname, GLfloat *params )
{
	if( pname == PX_MODELVIEW_MATRIX ) memcpy( params, g_mv, sizeof( g_mv ));
	else if( pname == PX_PROJECTION_MATRIX ) memcpy( params, g_proj, sizeof( g_proj ));
	else r_glGetFloatv( pname, params );
}

static void APIENTRY GLES_GetIntegerv( GLenum pname, GLint *params )
{
	switch( pname )
	{
	case PX_MAX_TEXTURE_UNITS:
		r_glGetIntegerv( PX_MAX_TEXTURE_IMAGE_UNITS, params );
		return;
	case PX_MAX_VARYING_FLOATS:
		r_glGetIntegerv( PX_MAX_VARYING_VECTORS, params );
		*params *= 4;
		return;
	}
	r_glGetIntegerv( pname, params );
}

static void APIENTRY GLES_GetDoublev( GLenum pname, GLdouble *params )
{
	float tmp[16];
	int n = ( pname == PX_MODELVIEW_MATRIX || pname == PX_PROJECTION_MATRIX ) ? 16 : 4;

	memset( tmp, 0, sizeof( tmp ));
	GLES_GetFloatv( pname, tmp );
	for( int i = 0; i < n; i++ )
		params[i] = tmp[i];
}

static void APIENTRY GLES_Hint( GLenum target, GLenum mode )
{
	if( target == 0x8192 || target == 0x8B8B )
		r_glHint( target, mode );
}

static void APIENTRY GLES_ClearDepth( GLdouble d ) { r_glClearDepthf( (float)d ); }
static void APIENTRY GLES_DepthRange( GLdouble n, GLdouble f ) { r_glDepthRangef( (float)n, (float)f ); }

static void APIENTRY GLES_BindVertexArray( GLuint vao )
{
	g_curVao = vao;
	r_glBindVertexArray( vao );
}

static void APIENTRY GLES_BindBuffer( GLenum target, GLuint buf )
{
	if( target == PX_ARRAY_BUFFER ) g_arrayBuf = buf;
	r_glBindBuffer( target, buf );
}

static void APIENTRY GLES_BindFramebuffer( GLenum target, GLuint fbo )
{
	if( target == PX_FRAMEBUFFER ) g_framebuffer = fbo;
	r_glBindFramebuffer( target, fbo );
}

// ARB_shader_objects glGetAttachedObjects: only programs have attached objects
static void APIENTRY GLES_GetAttachedObjects( GLuint program, GLsizei maxCount, GLsizei *count, GLuint *objects )
{
	if( r_glGetAttachedShaders )
		r_glGetAttachedShaders( program, maxCount, count, objects );
	else if( count )
		*count = 0;
}

// ES has no glMapBuffer: map the whole buffer with glMapBufferRange
static void *APIENTRY GLES_MapBuffer( GLenum target, GLenum access )
{
	GLint size = 0;
	unsigned flags;

	if( !r_glMapBufferRange || !r_glGetBufferParameteriv )
		return NULL;

	r_glGetBufferParameteriv( target, 0x8764 /* GL_BUFFER_SIZE */, &size );

	switch( access )
	{
	case 0x88B8: flags = 0x0001; break;			// GL_READ_ONLY -> MAP_READ_BIT
	case 0x88B9: flags = 0x0002 | 0x0008; break;	// GL_WRITE_ONLY -> MAP_WRITE_BIT | MAP_INVALIDATE_BUFFER_BIT
	default: flags = 0x0001 | 0x0002; break;	// GL_READ_WRITE
	}

	return r_glMapBufferRange( target, 0, size, flags );
}

static void APIENTRY GLES_DrawBuffer( GLenum mode )
{
	GLenum buf = mode;

	if( mode == PX_FRONT || mode == PX_FRONT_LEFT || mode == PX_BACK || mode == 0x0405 || mode == PX_FRONT_AND_BACK )
		buf = g_framebuffer ? PX_COLOR_ATTACHMENT0 : PX_BACK;

	r_glDrawBuffers( 1, &buf );
}

static void APIENTRY GLES_ReadBuffer( GLenum mode )
{
	GLenum buf = mode;

	if( mode == PX_FRONT || mode == PX_FRONT_LEFT || mode == PX_BACK )
		buf = g_framebuffer ? PX_COLOR_ATTACHMENT0 : PX_BACK;

	r_glReadBuffer( buf );
}

static void APIENTRY GLES_FramebufferTexture3D( GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level, GLint layer )
{
	r_glFramebufferTextureLayer( target, attachment, texture, level, layer );
}

static void APIENTRY GLES_BeginQuery( GLenum target, GLuint id )
{
	r_glBeginQuery( target == PX_SAMPLES_PASSED ? PX_ANY_SAMPLES_PASSED : target, id );
}

static void APIENTRY GLES_GetQueryObjectiv( GLuint id, GLenum pname, GLint *params )
{
	GLuint v = 0;
	r_glGetQueryObjectuiv( id, pname, &v );
	*params = (GLint)v;
}

static void APIENTRY GLES_EndQuery( GLenum target )
{
	typedef void ( APIENTRY *endfn )( GLenum );
	static endfn real = NULL;

	if( !real ) real = (endfn)GLES_Real( "glEndQuery" );
	real( target == PX_SAMPLES_PASSED ? PX_ANY_SAMPLES_PASSED : target );
}

static bool GLES_FormatFor( GLint internal, GLenum *format, GLenum *type )
{
	switch( internal )
	{
	case PX_RGBA16F: *format = PX_RGBA; *type = PX_HALF_FLOAT; return true;
	case PX_RGB16F: *format = PX_RGB; *type = PX_HALF_FLOAT; return true;
	case PX_RG16F: *format = PX_RG; *type = PX_HALF_FLOAT; return true;
	case PX_R16F: *format = PX_RED; *type = PX_HALF_FLOAT; return true;
	case PX_RGBA32F: *format = PX_RGBA; *type = PX_FLOAT; return true;
	case PX_RGB32F: *format = PX_RGB; *type = PX_FLOAT; return true;
	case PX_RG32F: *format = PX_RG; *type = PX_FLOAT; return true;
	case PX_R32F: *format = PX_RED; *type = PX_FLOAT; return true;
	case PX_R11F_G11F_B10F: *format = PX_RGB; *type = PX_HALF_FLOAT; return true;
	case PX_DEPTH_COMPONENT16: *format = PX_DEPTH_COMPONENT; *type = PX_UNSIGNED_SHORT; return true;
	case PX_DEPTH_COMPONENT24: *format = PX_DEPTH_COMPONENT; *type = PX_UNSIGNED_INT; return true;
	case PX_DEPTH_COMPONENT32F: *format = PX_DEPTH_COMPONENT; *type = PX_FLOAT; return true;
	case PX_DEPTH24_STENCIL8: *format = PX_DEPTH_STENCIL; *type = PX_UNSIGNED_INT_24_8; return true;
	case PX_DEPTH32F_STENCIL8: *format = PX_DEPTH_STENCIL; *type = PX_FLOAT_32_UNSIGNED_INT_24_8_REV; return true;
	}
	return false;
}

static void APIENTRY GLES_TexImage2D( GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLint border, GLenum format, GLenum type, const void *pixels )
{
	if( internal == PX_DEPTH_COMPONENT )
		internal = PX_DEPTH_COMPONENT24;

	if( !pixels )
		GLES_FormatFor( internal, &format, &type );
	else if( internal == PX_DEPTH_COMPONENT24 && format == PX_DEPTH_COMPONENT && type == PX_UNSIGNED_BYTE )
		type = PX_UNSIGNED_INT;

	r_glTexImage2D( target, level, internal, w, h, 0, format, type, pixels );
}

static void APIENTRY GLES_TexImage3D( GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLsizei d, GLint border, GLenum format, GLenum type, const void *pixels )
{
	if( internal == PX_DEPTH_COMPONENT )
		internal = PX_DEPTH_COMPONENT24;

	if( !pixels )
		GLES_FormatFor( internal, &format, &type );

	r_glTexImage3D( target, level, internal, w, h, d, 0, format, type, pixels );
}

static GLint GLES_FixWrap( GLenum pname, GLint param )
{
	if( pname == PX_TEXTURE_WRAP_S || pname == PX_TEXTURE_WRAP_T || pname == PX_TEXTURE_WRAP_R )
	{
		if( param == PX_CLAMP ) return PX_CLAMP_TO_EDGE;
		if( param == PX_CLAMP_TO_BORDER && ( g_major < 3 || ( g_major == 3 && g_minor < 2 ))) return PX_CLAMP_TO_EDGE;
	}
	return param;
}

static bool GLES_SkipTexParam( GLenum pname )
{
	switch( pname )
	{
	case PX_DEPTH_TEXTURE_MODE:
	case PX_GENERATE_MIPMAP:
	case PX_TEXTURE_LOD_BIAS:
		return true;
	case PX_TEXTURE_BORDER_COLOR:
		return g_major < 3 || ( g_major == 3 && g_minor < 2 );
	}
	return false;
}

static void APIENTRY GLES_TexParameteri( GLenum target, GLenum pname, GLint param )
{
	if( GLES_SkipTexParam( pname )) return;
	r_glTexParameteri( target, pname, GLES_FixWrap( pname, param ));
}

static void APIENTRY GLES_TexParameterf( GLenum target, GLenum pname, GLfloat param )
{
	if( GLES_SkipTexParam( pname )) return;
	r_glTexParameterf( target, pname, (GLfloat)GLES_FixWrap( pname, (GLint)param ));
}

static void APIENTRY GLES_TexParameterfv( GLenum target, GLenum pname, const GLfloat *params )
{
	if( GLES_SkipTexParam( pname )) return;
	r_glTexParameterfv( target, pname, params );
}

static void APIENTRY GLES_ReadPixels( GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *data )
{
	if( format == PX_GREEN && type == PX_FLOAT && w == 1 && h == 1 )
	{
		float rgba[4] = { 0, 0, 0, 0 };
		r_glReadPixels( x, y, 1, 1, PX_RGBA, PX_FLOAT, rgba );
		*(float *)data = rgba[1];
		return;
	}

	if( format == PX_DEPTH_COMPONENT )
	{
		memset( data, 0, (size_t)w * h * sizeof( float ));
		if( type == PX_FLOAT )
			for( int i = 0; i < w * h; i++ ) ((float *)data )[i] = 1.0f;
		return;
	}

	r_glReadPixels( x, y, w, h, format, type, data );
}

static void APIENTRY GLES_Noop( void )
{
}

static void APIENTRY GLES_GetInfoLog( GLuint obj, GLsizei maxLen, GLsizei *len, char *log )
{
	typedef GLboolean ( APIENTRY *isfn )( GLuint );
	static isfn isProgram = NULL;

	if( !isProgram ) isProgram = (isfn)GLES_Real( "glIsProgram" );
	if( isProgram && isProgram( obj )) r_glGetProgramInfoLog( obj, maxLen, len, log );
	else r_glGetShaderInfoLog( obj, maxLen, len, log );
}

/*
=============================================================================

PROC TABLE

=============================================================================
*/
struct EmuEntry
{
	const char	*name;
	void		*fn;
};

#define EMU( n, f ) { n, (void *)f }

static const EmuEntry g_emu[] =
{
	EMU( "glBegin", GLES_Begin ), EMU( "glEnd", GLES_End ),
	EMU( "glVertex2f", GLES_Vertex2f ), EMU( "glVertex3f", GLES_Vertex3f ), EMU( "glVertex3fv", GLES_Vertex3fv ),
	EMU( "glNormal3f", GLES_Normal3f ), EMU( "glNormal3fv", GLES_Normal3fv ),
	EMU( "glTexCoord2f", GLES_TexCoord2f ), EMU( "glTexCoord2fv", GLES_TexCoord2fv ),
	EMU( "glTexCoord3f", GLES_TexCoord3f ), EMU( "glTexCoord4f", GLES_TexCoord4f ),
	EMU( "glMultiTexCoord2f", GLES_MultiTexCoord2f ),
	EMU( "glColor3f", GLES_Color3f ), EMU( "glColor3fv", GLES_Color3fv ), EMU( "glColor4f", GLES_Color4f ), EMU( "glColor4fv", GLES_Color4fv ),
	EMU( "glColor3ub", GLES_Color3ub ), EMU( "glColor4ub", GLES_Color4ub ), EMU( "glColor4ubv", GLES_Color4ubv ),
	EMU( "glMatrixMode", GLES_MatrixMode ), EMU( "glLoadIdentity", GLES_LoadIdentity ), EMU( "glLoadMatrixf", GLES_LoadMatrixf ),
	EMU( "glOrtho", GLES_Ortho ), EMU( "glAlphaFunc", GLES_AlphaFunc ), EMU( "glClipPlane", GLES_ClipPlane ),
	EMU( "glEnableClientState", GLES_EnableClientState ), EMU( "glDisableClientState", GLES_DisableClientState ),
	EMU( "glVertexPointer", GLES_VertexPointer ), EMU( "glNormalPointer", GLES_NormalPointer ),
	EMU( "glColorPointer", GLES_ColorPointer ), EMU( "glTexCoordPointer", GLES_TexCoordPointer ),
	EMU( "glEnable", GLES_Enable ), EMU( "glDisable", GLES_Disable ), EMU( "glIsEnabled", GLES_IsEnabled ),
	EMU( "glGetFloatv", GLES_GetFloatv ), EMU( "glGetIntegerv", GLES_GetIntegerv ), EMU( "glGetDoublev", GLES_GetDoublev ),
	EMU( "glHint", GLES_Hint ), EMU( "glClearDepth", GLES_ClearDepth ), EMU( "glDepthRange", GLES_DepthRange ),
	EMU( "glBindVertexArray", GLES_BindVertexArray ), EMU( "glBindBuffer", GLES_BindBuffer ),
	EMU( "glBindFramebuffer", GLES_BindFramebuffer ),
	EMU( "glDrawBuffer", GLES_DrawBuffer ), EMU( "glReadBuffer", GLES_ReadBuffer ), EMU( "glMapBuffer", GLES_MapBuffer ), EMU( "glGetAttachedObjects", GLES_GetAttachedObjects ),
	EMU( "glFramebufferTexture3D", GLES_FramebufferTexture3D ),
	EMU( "glBeginQuery", GLES_BeginQuery ), EMU( "glEndQuery", GLES_EndQuery ), EMU( "glGetQueryObjectiv", GLES_GetQueryObjectiv ),
	EMU( "glTexImage2D", GLES_TexImage2D ), EMU( "glTexImage3D", GLES_TexImage3D ),
	EMU( "glTexParameteri", GLES_TexParameteri ), EMU( "glTexParameterf", GLES_TexParameterf ), EMU( "glTexParameterfv", GLES_TexParameterfv ),
	EMU( "glReadPixels", GLES_ReadPixels ),
	EMU( "glUseProgram", GLES_UseProgram ), EMU( "glLinkProgram", GLES_LinkProgram ), EMU( "glDeleteProgram", GLES_DeleteProgram ),
	EMU( "glDeleteObject", GLES_DeleteObject ), EMU( "glGetInfoLog", GLES_GetInfoLog ),
	EMU( "glDrawArrays", GLES_DrawArrays ), EMU( "glDrawElements", GLES_DrawElements ),
	EMU( "glDrawRangeElements", GLES_DrawRangeElements ),
	{ NULL, NULL }
};

static const char *g_stubNames[] =
{
	"glAccum", "glIndexPointer", "glArrayElement", "glTexCoord1f", "glTexCoord1fv", "glTexCoord3fv", "glTexCoord4fv",
	"glTexGenf", "glTexGenfv", "glTexGeni", "glPointSize", "glRasterPos2f", "glFrustum", "glPushMatrix", "glPopMatrix",
	"glPushAttrib", "glPopAttrib", "glLoadMatrixd", "glMultMatrixd", "glMultMatrixf", "glRotated", "glRotatef",
	"glScaled", "glScalef", "glTranslated", "glTranslatef", "glDrawPixels", "glIsList", "glTexEnvf", "glTexEnvfv",
	"glTexEnvi", "glPixelStoref", "glTexImage1D", "glTexSubImage1D", "glCopyTexImage1D", "glCopyTexSubImage1D",
	"glGetTexImage", "glGetTexEnviv", "glPolygonMode", "glPolygonStipple", "glGetClipPlane", "glShadeModel",
	"glFogfv", "glFogf", "glFogi", "glMultiTexCoord1f", "glMultiTexCoord3f", "glMultiTexCoord4f", "glVertexAttrib4ubv",
	"glFramebufferTexture1D", "glAlphaToCoverageDitherControl",
	NULL
};

static bool GLES_NameIs( const char *a, const char *b )
{
	return !strcmp( a, b );
}

static void *GLES_FindEmu( const char *name )
{
	for( const EmuEntry *e = g_emu; e->name; e++ )
	{
		if( GLES_NameIs( e->name, name ))
			return e->fn;
	}
	return NULL;
}

void *GLES_GetProcAddress( const char *name, bool allowStub )
{
	GLES_LoadReal();

	void *p = GLES_FindEmu( name );
	if( p ) return p;

	static const char *suffix[] = { "ARB", "EXT", "OES", "KHR", "NV" };
	size_t len = strlen( name );
	char buf[160];

	if( len < sizeof( buf ))
	{
		for( int i = 0; i < 5; i++ )
		{
			size_t sl = strlen( suffix[i] );

			if( len > sl && !strcmp( name + len - sl, suffix[i] ))
			{
				memcpy( buf, name, len - sl );
				buf[len - sl] = 0;
				if(( p = GLES_FindEmu( buf )) != NULL )
					return p;
			}
		}
	}

	p = GLES_Real( name );
	if( p ) return p;

	if( allowStub || GLES_NameIs( name, "glFramebufferTexture1D" ))
	{
		for( int i = 0; g_stubNames[i]; i++ )
		{
			if( GLES_NameIs( g_stubNames[i], name ))
				return (void *)GLES_Noop;

			size_t sl = strlen( g_stubNames[i] );
			if( !strncmp( name, g_stubNames[i], sl ) && ( !name[sl] || !strcmp( name + sl, "ARB" ) || !strcmp( name + sl, "EXT" )))
				return (void *)GLES_Noop;
		}
	}

	return NULL;
}

/*
=============================================================================

EXTENSIONS

=============================================================================
*/
bool GLES_Detect( const char *versionString )
{
	g_active = false;

	if( !versionString || strncmp( versionString, "OpenGL ES", 9 ))
		return false;

	int major = 0, minor = 0;
	const char *p = versionString + 9;

	while( *p && ( *p < '0' || *p > '9' )) p++;
	if( sscanf( p, "%d.%d", &major, &minor ) < 1 )
		return false;

	g_major = major;
	g_minor = minor;
	g_active = true;
	GLES_LoadReal();

	Mat_Identity( g_mv );
	Mat_Identity( g_proj );
	Mat_Identity( g_tex );
	return true;
}

bool GLES_IsActive( void ) { return g_active; }
int GLES_MajorVersion( void ) { return g_major; }
int GLES_MinorVersion( void ) { return g_minor; }

bool GLES_ExtensionAvailable( const char *name )
{
	if( g_major < 3 )
		return false;

	static const char *core[] =
	{
		"GL_ARB_multitexture", "GL_EXT_texture3D", "GL_ARB_occlusion_query", "GL_EXT_blend_func_separate",
		"GL_ARB_texture_cube_map", "GL_ARB_texture_non_power_of_two", "GL_ARB_draw_buffers",
		"GL_ARB_vertex_buffer_object", "GL_ARB_vertex_array_object", "GL_ARB_shader_objects",
		"GL_ARB_shading_language_100", "GL_ARB_vertex_shader", "GL_ARB_fragment_shader",
		"GL_ARB_get_program_binary", "GL_ARB_depth_texture", "GL_ARB_shadow", "GL_ARB_pixel_buffer_object",
		"GL_ARB_framebuffer_object", "GL_EXT_draw_range_elements", "GL_ARB_seamless_cube_map", NULL
	};

	for( int i = 0; core[i]; i++ )
	{
		if( !strcmp( core[i], name ))
			return true;
	}

	if( !strcmp( name, "GL_KHR_debug" ))
		return g_major > 3 || g_minor >= 2 || Q_strstr( glConfig.extensions_string, "GL_KHR_debug" ) != NULL;

	return false;
}

/*
=============================================================================

SHADERS

=============================================================================
*/
const char *GLES_ShaderPrologue( bool fragment, bool legacyAttribs )
{
	static std::string vs, fs, vsl;

	std::string &s = fragment ? fs : ( legacyAttribs ? vsl : vs );

	if( !s.empty( ))
		return s.c_str();

	s = "#version 300 es\n"
		"precision highp float;\n"
		"precision highp int;\n"
		"precision highp sampler2D;\n"
		"precision highp sampler3D;\n"
		"precision highp samplerCube;\n"
		"precision highp sampler2DArray;\n"
		"precision highp sampler2DShadow;\n"
		"precision highp samplerCubeShadow;\n"
		"precision highp sampler2DArrayShadow;\n"
		"#define PXT_GLES 1\n"
		"#define texture2D texture\n"
		"#define texture2DLod textureLod\n"
		"#define texture2DProj textureProj\n"
		"#define textureCube texture\n"
		"#define textureCubeLod textureLod\n"
		"#define texture2DArray texture\n"
		"#define sample pxt_sample\n";

	if( fragment )
	{
		s += "#define varying in\n"
			"out vec4 pxt_FragColor;\n"
			"#define gl_FragColor pxt_FragColor\n"
			"uniform int pxt_AlphaFunc;\n"
			"uniform float pxt_AlphaRef;\n"
			"uniform mat4 pxt_ModelViewMatrix;\n"
			"#define gl_ModelViewMatrix pxt_ModelViewMatrix\n"
			"#define main pxt_main\n";
	}
	else
	{
		s += "#define attribute in\n"
			"#define varying out\n"
			"uniform mat4 pxt_ModelViewMatrix;\n"
			"uniform mat4 pxt_ModelViewProjectionMatrix;\n"
			"vec4 pxt_ClipVertex;\n"
			"#define gl_ModelViewMatrix pxt_ModelViewMatrix\n"
			"#define gl_ModelViewProjectionMatrix pxt_ModelViewProjectionMatrix\n"
			"#define gl_ClipVertex pxt_ClipVertex\n";

		if( legacyAttribs )
		{
			s += "in vec4 pxt_Vertex;\n"
				"in vec3 pxt_Normal;\n"
				"in vec4 pxt_MultiTexCoord0;\n"
				"#define gl_Vertex pxt_Vertex\n"
				"#define gl_Normal pxt_Normal\n"
				"#define gl_MultiTexCoord0 pxt_MultiTexCoord0\n";
		}
	}

	return s.c_str();
}

const char *GLES_ShaderEpilogue( bool fragment )
{
	if( !fragment )
		return "";

	return "\n#undef main\n"
		"void main( void )\n"
		"{\n"
		"\tpxt_main();\n"
		"\tif( pxt_AlphaFunc != 0 )\n"
		"\t{\n"
		"\t\tfloat a = pxt_FragColor.a;\n"
		"\t\tbool pass = true;\n"
		"\t\tif( pxt_AlphaFunc == 1 ) pass = false;\n"
		"\t\telse if( pxt_AlphaFunc == 2 ) pass = a < pxt_AlphaRef;\n"
		"\t\telse if( pxt_AlphaFunc == 3 ) pass = a == pxt_AlphaRef;\n"
		"\t\telse if( pxt_AlphaFunc == 4 ) pass = a <= pxt_AlphaRef;\n"
		"\t\telse if( pxt_AlphaFunc == 5 ) pass = a > pxt_AlphaRef;\n"
		"\t\telse if( pxt_AlphaFunc == 6 ) pass = a != pxt_AlphaRef;\n"
		"\t\telse if( pxt_AlphaFunc == 7 ) pass = a >= pxt_AlphaRef;\n"
		"\t\tif( !pass ) discard;\n"
		"\t}\n"
		"}\n";
}

void GLES_BindProgramAttribs( unsigned int program )
{
	if( !r_glBindAttribLocation )
		return;

	r_glBindAttribLocation( program, PX_ATTR_POSITION, "pxt_Vertex" );
	r_glBindAttribLocation( program, PX_ATTR_NORMAL, "pxt_Normal" );
	r_glBindAttribLocation( program, PX_ATTR_TEXCOORD0, "pxt_MultiTexCoord0" );
}

/*
=============================================================================

ENGINE STATE HANDOFF

=============================================================================
*/
static struct
{
	GLint	program;
	GLint	vao;
	GLint	arrayBuffer;
	GLint	elementBuffer;
	GLint	framebuffer;
	GLint	activeTexture;
	GLint	attribs[16];
	bool	valid;
} g_saved;

void GLES_FrameBegin( void )
{
	if( !g_active )
		return;

	GLES_LoadReal();

	r_glGetIntegerv( PX_CURRENT_PROGRAM, &g_saved.program );
	r_glGetIntegerv( PX_VERTEX_ARRAY_BINDING, &g_saved.vao );
	r_glGetIntegerv( PX_ARRAY_BUFFER_BINDING, &g_saved.arrayBuffer );
	r_glGetIntegerv( PX_ELEMENT_BUFFER_BINDING, &g_saved.elementBuffer );
	r_glGetIntegerv( PX_FRAMEBUFFER_BINDING, &g_saved.framebuffer );
	r_glGetIntegerv( PX_ACTIVE_TEXTURE, &g_saved.activeTexture );

	for( int i = 0; i < 16; i++ )
	{
		g_saved.attribs[i] = 0;
		r_glGetVertexAttribiv( i, PX_ATTRIB_ENABLED, &g_saved.attribs[i] );
	}
	g_saved.valid = true;

	g_appProgram = 0;
	g_realProgram = g_saved.program;
	g_curVao = g_saved.vao;
	g_arrayBuf = g_saved.arrayBuffer;
	g_framebuffer = g_saved.framebuffer;
	g_clientMask = 0;
	GLES_Dirty();
}

void GLES_FrameEnd( void )
{
	if( !g_active || !g_saved.valid )
		return;

	r_glBindFramebuffer( PX_FRAMEBUFFER, g_saved.framebuffer );
	g_framebuffer = g_saved.framebuffer;

	r_glBindVertexArray( g_saved.vao );
	g_curVao = g_saved.vao;
	r_glBindBuffer( PX_ARRAY_BUFFER, g_saved.arrayBuffer );
	g_arrayBuf = g_saved.arrayBuffer;
	if( !g_saved.vao )
		r_glBindBuffer( PX_ELEMENT_ARRAY_BUFFER, g_saved.elementBuffer );

	for( int i = 0; i < 16; i++ )
	{
		if( g_saved.attribs[i] ) r_glEnableVertexAttribArray( i );
		else r_glDisableVertexAttribArray( i );
	}

	r_glUseProgram( g_saved.program );
	g_realProgram = g_saved.program;
	g_appProgram = g_saved.program;

	r_glActiveTexture( g_saved.activeTexture );
	g_saved.valid = false;
}

void GLES_Shutdown( void )
{
	if( !g_active || !g_loaded )
		return;

	if( g_immVao ) r_glDeleteVertexArrays( 1, &g_immVao );
	if( g_clientVao ) r_glDeleteVertexArrays( 1, &g_clientVao );
	if( g_immVbo ) r_glDeleteBuffers( 1, &g_immVbo );
	if( g_immIbo ) r_glDeleteBuffers( 1, &g_immIbo );
	if( g_ffProgram ) r_glDeleteProgram( g_ffProgram );

	g_immVao = g_clientVao = g_immVbo = g_immIbo = 0;
	g_ffProgram = 0;
	g_ffFailed = false;
	g_progs.clear();
}
