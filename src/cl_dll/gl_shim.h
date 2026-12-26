#pragma once
#ifndef GL_SHIM_H
#define GL_SHIM_H

#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef GLAPI
#define GLAPI
#endif
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef signed char GLbyte;
typedef short GLshort;
typedef int GLint;
typedef int GLsizei;
typedef unsigned char GLubyte;
typedef unsigned short GLushort;
typedef unsigned int GLuint;
typedef float GLfloat;
typedef float GLclampf;
typedef double GLdouble;
typedef double GLclampd;
typedef void GLvoid;
#ifndef GL_FALSE
#define GL_FALSE 0
#endif
#ifndef GL_TRUE
#define GL_TRUE 1
#endif
#ifndef GL_ZERO
#define GL_ZERO 0
#endif
#ifndef GL_ONE
#define GL_ONE 1
#endif
#ifndef GL_QUADS
#define GL_QUADS 0x0007
#endif
#ifndef GL_SRC_ALPHA
#define GL_SRC_ALPHA 0x0302
#endif
#ifndef GL_ONE_MINUS_SRC_ALPHA
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#endif
#ifndef GL_CULL_FACE
#define GL_CULL_FACE 0x0B44
#endif
#ifndef GL_COLOR_MATERIAL
#define GL_COLOR_MATERIAL 0x0B57
#endif
#ifndef GL_FOG_MODE
#define GL_FOG_MODE 0x0B65
#endif
#ifndef GL_MODELVIEW_MATRIX
#define GL_MODELVIEW_MATRIX 0x0BA6
#endif
#ifndef GL_PROJECTION_MATRIX
#define GL_PROJECTION_MATRIX 0x0BA7
#endif
#ifndef GL_BLEND
#define GL_BLEND 0x0BE2
#endif
#ifndef GL_TEXTURE_2D
#define GL_TEXTURE_2D 0x0DE1
#endif
#ifndef GL_EXP
#define GL_EXP 0x0800
#endif
#ifndef GL_EXP2
#define GL_EXP2 0x0801
#endif
#ifndef GL_UNSIGNED_BYTE
#define GL_UNSIGNED_BYTE 0x1401
#endif
#ifndef GL_RGB
#define GL_RGB 0x1907
#endif
#ifndef GL_RGBA
#define GL_RGBA 0x1908
#endif
#ifndef GL_LINEAR
#define GL_LINEAR 0x2601
#endif
#ifndef GL_TEXTURE_MAG_FILTER
#define GL_TEXTURE_MAG_FILTER 0x2800
#endif
#ifndef GL_TEXTURE_MIN_FILTER
#define GL_TEXTURE_MIN_FILTER 0x2801
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif

typedef void *PFNGLACTIVETEXTUREARBPROC;
typedef void *PFNGLBINDBUFFERARBPROC;
typedef void *PFNGLBINDPROGRAMARBPROC;
typedef void *PFNGLBUFFERDATAARBPROC;
typedef void *PFNGLCLIENTACTIVETEXTUREARBPROC;
typedef void *PFNGLCOMBINERINPUTNVPROC;
typedef void *PFNGLCOMBINEROUTPUTNVPROC;
typedef void *PFNGLCOMBINERPARAMETERFNVPROC;
typedef void *PFNGLCOMBINERPARAMETERFVNVPROC;
typedef void *PFNGLCOMBINERPARAMETERINVPROC;
typedef void *PFNGLCOMBINERPARAMETERIVNVPROC;
typedef void *PFNGLCOMPRESSEDTEXIMAGE2DARBPROC;
typedef void *PFNGLDELETEBUFFERSARBPROC;
typedef void *PFNGLFINALCOMBINERINPUTNVPROC;
typedef void *PFNGLFOGCOORDPOINTEREXTPROC;
typedef void *PFNGLGENBUFFERSARBPROC;
typedef void *PFNGLGENPROGRAMSARBPROC;
typedef void *PFNGLGETCOMBINERINPUTPARAMETERFVNVPROC;
typedef void *PFNGLGETCOMBINERINPUTPARAMETERIVNVPROC;
typedef void *PFNGLGETCOMBINEROUTPUTPARAMETERFVNVPROC;
typedef void *PFNGLGETCOMBINEROUTPUTPARAMETERIVNVPROC;
typedef void *PFNGLGETFINALCOMBINERINPUTPARAMETERFVNVPROC;
typedef void *PFNGLGETFINALCOMBINERINPUTPARAMETERIVNVPROC;
typedef void *PFNGLGETPROGRAMIVARBPROC;
typedef void *PFNGLLOCKARRAYSEXTPROC;
typedef void *PFNGLMULTITEXCOORD2FARBPROC;
typedef void *PFNGLPROGRAMLOCALPARAMETER4FARBPROC;
typedef void *PFNGLPROGRAMSTRINGARBPROC;
typedef void *PFNGLTEXIMAGE3DEXTPROC;
typedef void *PFNGLUNLOCKARRAYSEXTPROC;

#endif
