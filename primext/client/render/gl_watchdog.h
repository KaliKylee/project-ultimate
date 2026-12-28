#ifndef GL_WATCHDOG_H
#define GL_WATCHDOG_H

// hang diagnostics (Android only, no-ops elsewhere)
void GLWD_Start( void );	// call from the game thread
void GLWD_Tick( void );		// "still alive"
void GLWD_Mark( const char *what, const char *arg = NULL );	// breadcrumb + tick

// load/render statistics printed by the heartbeat line
enum { GLWD_STAT_WORLD = 0, GLWD_STAT_MODEL, GLWD_STAT_MATERIALS, GLWD_STAT_COUNT };
void GLWD_Stat( int slot, double seconds );
void GLWD_Frame( void );	// one rendered frame

#endif // GL_WATCHDOG_H
