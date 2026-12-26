// trinity_gl.h - single place where the Trinity renderer pulls in the
// platform and OpenGL headers. Trinity was written against MSVC with
// <windows.h>, <gl/gl.h>, <gl/glu.h> and an old glext.h; this header makes
// the same code build with MinGW (and on case-sensitive file systems).
#pragma once
#ifndef TRINITY_GL_H
#define TRINITY_GL_H

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define HSPRITE WINDOWS_HSPRITE
#include <windows.h>
#undef HSPRITE
// windows.h defines these as macros, which collide with HL SDK identifiers
#undef PlaySound
#undef LoadImage
#undef GetCurrentTime
#endif

#if defined(__ANDROID__) || defined(ULT_NO_GL_HEADERS)
#include "gl_shim.h"
#else
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glext.h>

#if !defined(_WIN32)
#include <GL/glx.h>
#define wglGetProcAddress(name) glXGetProcAddressARB((const GLubyte *)(name))
#endif
#endif

// Trinity's old glext.h used these names; modern headers may omit the NV/ATI bits
#ifndef GL_FOG_DISTANCE_MODE_NV
#define GL_FOG_DISTANCE_MODE_NV 0x855A
#endif
#ifndef GL_EYE_RADIAL_NV
#define GL_EYE_RADIAL_NV 0x855B
#endif
#ifndef GL_EYE_PLANE_ABSOLUTE_NV
#define GL_EYE_PLANE_ABSOLUTE_NV 0x855C
#endif

#include "trinity_defs.h"

#ifndef _cdecl
#define _cdecl
#endif

#endif // TRINITY_GL_H
