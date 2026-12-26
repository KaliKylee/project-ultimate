// rb_gl.h - the OpenGL 1.1 calls REBIRTH's Battle Grounds particle code makes, loaded at run
// time from the renderer's OpenGL library (the client doesn't link OpenGL). The particle
// systems draw in HUD_DrawTransparentTriangles with no shader bound.
#pragma once
#ifdef _WIN32
#include <windows.h>
#endif
#if defined(__ANDROID__) || defined(ULT_NO_GL_HEADERS)
#include "../gl_shim.h"
#else
#include <GL/gl.h>
#endif

namespace rb {
struct RBGL
{
	bool loaded;
	void ( APIENTRY *Begin )( GLenum );
	void ( APIENTRY *End )( void );
	void ( APIENTRY *Vertex3fv )( const GLfloat * );
	void ( APIENTRY *TexCoord2f )( GLfloat, GLfloat );
	void ( APIENTRY *Color4ub )( GLubyte, GLubyte, GLubyte, GLubyte );
	void ( APIENTRY *Color3ub )( GLubyte, GLubyte, GLubyte );
	void ( APIENTRY *Enable )( GLenum );
	void ( APIENTRY *Disable )( GLenum );
	void ( APIENTRY *BlendFunc )( GLenum, GLenum );
	void ( APIENTRY *DepthMask )( GLboolean );
	void ( APIENTRY *BindTexture )( GLenum, GLuint );
	void ( APIENTRY *GenTextures )( GLsizei, GLuint * );
	void ( APIENTRY *DeleteTextures )( GLsizei, const GLuint * );
	void ( APIENTRY *TexImage2D )( GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid * );
	void ( APIENTRY *TexParameteri )( GLenum, GLenum, GLint );
	void ( APIENTRY *UseProgram )( GLuint );		// GL 2.0 (wglGetProcAddress), may be null
	void ( APIENTRY *ActiveTexture )( GLenum );	// GL 1.3 (wglGetProcAddress), may be null
};
extern RBGL rbgl;
bool RB_LoadGL();
// fixed-function state for REBIRTH's immediate-mode drawing after PrimeXT's shaders
void RB_GLBeginFixedFunction();
}

#define glBegin			rb::rbgl.Begin
#define glEnd			rb::rbgl.End
#define glVertex3fv		rb::rbgl.Vertex3fv
#define glTexCoord2f	rb::rbgl.TexCoord2f
#define glColor4ub		rb::rbgl.Color4ub
#define glColor3ub		rb::rbgl.Color3ub
#define glEnable		rb::rbgl.Enable
#define glDisable		rb::rbgl.Disable
#define glBlendFunc		rb::rbgl.BlendFunc
#define glDepthMask		rb::rbgl.DepthMask
#define glBindTexture	rb::rbgl.BindTexture
#define glGenTextures	rb::rbgl.GenTextures
#define glDeleteTextures rb::rbgl.DeleteTextures
#define glTexImage2D	rb::rbgl.TexImage2D
#define glTexParameteri	rb::rbgl.TexParameteri
