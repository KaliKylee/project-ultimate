// rb_gl.cpp - see rb_gl.h
#include "rb_gl.h"

namespace rb {
RBGL rbgl;

bool RB_LoadGL()
{
	if( rbgl.loaded )
		return rbgl.Begin != nullptr;
	rbgl.loaded = true;
#ifdef _WIN32
	HMODULE h = GetModuleHandleA( "opengl32.dll" );
	if( !h )
		h = LoadLibraryA( "opengl32.dll" );
	if( !h )
		return false;
#define RBGL_GET( name ) rbgl.name = ( decltype( rbgl.name ))GetProcAddress( h, "gl" #name )
	RBGL_GET( Begin ); RBGL_GET( End ); RBGL_GET( Vertex3fv ); RBGL_GET( TexCoord2f );
	RBGL_GET( Color4ub ); RBGL_GET( Color3ub ); RBGL_GET( Enable ); RBGL_GET( Disable );
	RBGL_GET( BlendFunc ); RBGL_GET( DepthMask ); RBGL_GET( BindTexture ); RBGL_GET( GenTextures );
	RBGL_GET( DeleteTextures ); RBGL_GET( TexImage2D ); RBGL_GET( TexParameteri );
#undef RBGL_GET
	typedef PROC ( WINAPI *WGLGETPROC )( LPCSTR );
	WGLGETPROC wglGet = ( WGLGETPROC )GetProcAddress( h, "wglGetProcAddress" );
	if( wglGet )
	{
		rbgl.UseProgram = ( decltype( rbgl.UseProgram ))wglGet( "glUseProgram" );
		rbgl.ActiveTexture = ( decltype( rbgl.ActiveTexture ))wglGet( "glActiveTexture" );
	}
	if( !rbgl.Begin || !rbgl.End || !rbgl.BindTexture || !rbgl.TexImage2D )
	{
		rbgl.Begin = nullptr;
		return false;
	}
	return true;
#else
	return false;
#endif
}

void RB_GLBeginFixedFunction()
{
	if( !RB_LoadGL())
		return;
	if( rbgl.UseProgram )
		rbgl.UseProgram( 0 );
	if( rbgl.ActiveTexture )
		rbgl.ActiveTexture( 0x84C0 ); // GL_TEXTURE0
}
}
