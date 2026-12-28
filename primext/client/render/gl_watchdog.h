#ifndef GL_WATCHDOG_H
#define GL_WATCHDOG_H

// hang diagnostics (Android only, no-ops elsewhere)
void GLWD_Start( void );	// call from the game thread
void GLWD_Tick( void );		// "still alive"
void GLWD_Mark( const char *what, const char *arg = NULL );	// breadcrumb + tick

#endif // GL_WATCHDOG_H
