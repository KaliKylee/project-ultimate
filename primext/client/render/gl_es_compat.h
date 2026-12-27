#ifndef GL_ES_COMPAT_H
#define GL_ES_COMPAT_H

// OpenGL ES 3.x compatibility layer for the desktop-GL renderer.
// Active only when the context reports an "OpenGL ES" version string,
// on every other platform the renderer behaves exactly as before.

bool GLES_Detect( const char *versionString );
bool GLES_IsActive( void );
int GLES_MajorVersion( void );
int GLES_MinorVersion( void );

void *GLES_GetProcAddress( const char *name, bool allowStub );
bool GLES_ExtensionAvailable( const char *name );

const char *GLES_ShaderPrologue( bool fragment, bool legacyAttribs );
const char *GLES_ShaderEpilogue( bool fragment );

void GLES_BindProgramAttribs( unsigned int program );

void GLES_Shutdown( void );
void GLES_FrameBegin( void );
void GLES_FrameEnd( void );

#endif // GL_ES_COMPAT_H
