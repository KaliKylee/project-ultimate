/*
gl_watchdog.cpp - hang diagnostics for the Android build

A helper thread watches a progress counter that the render code bumps while
the game thread is alive (frames, model loads, map changes). When nothing has
moved for a while it interrupts the game thread with a signal, captures a
stack trace there and prints it (plus the last breadcrumb) to the engine log.
The log lines are "module+offset" pairs; the CI publishes matching symbol
tables so the offsets can be resolved offline.
*/

#include "gl_local.h"
#include "gl_watchdog.h"

#if defined( __ANDROID__ )

#include <pthread.h>
#include <signal.h>
#include <unwind.h>
#include <dlfcn.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
#include <atomic>

#define WD_MAX_FRAMES	40
#define WD_IDLE_MS	15000
#define WD_MAX_REPORTS	6

static std::atomic<long long>	g_wdTick( 0 );
static std::atomic<int>		g_wdStarted( 0 );
static pthread_t		g_wdTarget;
static char			g_wdMark[160];
static uintptr_t		g_wdPcs[WD_MAX_FRAMES];
static volatile int		g_wdCount = 0;
static volatile int		g_wdReady = 0;

static std::atomic<long long>	g_wdStatUs[GLWD_STAT_COUNT];
static std::atomic<int>		g_wdStatCount[GLWD_STAT_COUNT];
static std::atomic<int>		g_wdFrames( 0 );
static long long		g_wdStartMs = 0;

static long long WD_NowMs( void )
{
	timespec t;
	clock_gettime( CLOCK_MONOTONIC, &t );
	return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static _Unwind_Reason_Code WD_UnwindCb( struct _Unwind_Context *ctx, void *arg )
{
	uintptr_t pc = _Unwind_GetIP( ctx );

	if( !pc ) return _URC_END_OF_STACK;
	if( g_wdCount >= WD_MAX_FRAMES ) return _URC_END_OF_STACK;
	g_wdPcs[g_wdCount++] = pc;
	return _URC_NO_REASON;
}

static void WD_SignalHandler( int )
{
	g_wdCount = 0;
	_Unwind_Backtrace( WD_UnwindCb, NULL );
	g_wdReady = 1;
}

static void *WD_Thread( void * )
{
	int reports = 0;
	int beat = 0;

	for( ;; )
	{
		sleep( 1 );

		long long idle = WD_NowMs() - g_wdTick.load();

		// heartbeat: a timeline for the log (the engine log has no timestamps)
		if( ++beat >= 10 )
		{
			beat = 0;
			gEngfuncs.Con_Printf( "^3PXT^7 t=%llds idle=%lldms last=\"%s\" frames=%d | world %.1fs, models %d in %.1fs (materials %.1fs)\n",
				( WD_NowMs() - g_wdStartMs ) / 1000, idle < 0 ? 0 : idle, g_wdMark, g_wdFrames.load(),
				g_wdStatUs[GLWD_STAT_WORLD].load() / 1e6,
				g_wdStatCount[GLWD_STAT_MODEL].load(), g_wdStatUs[GLWD_STAT_MODEL].load() / 1e6,
				g_wdStatUs[GLWD_STAT_MATERIALS].load() / 1e6 );
		}

		if( idle < 3000 )
			reports = 0;

		if( idle < WD_IDLE_MS || reports >= WD_MAX_REPORTS )
			continue;

		g_wdReady = 0;
		pthread_kill( g_wdTarget, SIGUSR2 );

		for( int i = 0; i < 20 && !g_wdReady; i++ )
			usleep( 100000 );

		gEngfuncs.Con_Printf( "^1WATCHDOG^7: no progress for %lld ms (report %d), last mark: %s\n", idle, reports + 1, g_wdMark );

		if( !g_wdReady )
		{
			gEngfuncs.Con_Printf( "^1WATCHDOG^7: game thread did not answer the signal (uninterruptible wait?)\n" );
		}
		else
		{
			for( int i = 0; i < g_wdCount; i++ )
			{
				Dl_info	info;
				uintptr_t	pc = g_wdPcs[i];

				if( dladdr( (void *)pc, &info ) && info.dli_fname )
				{
					const char *name = strrchr( info.dli_fname, '/' );
					name = name ? name + 1 : info.dli_fname;
					gEngfuncs.Con_Printf( "WATCHDOG #%d %s+0x%lx %s\n", i, name, (unsigned long)( pc - (uintptr_t)info.dli_fbase ),
						info.dli_sname ? info.dli_sname : "" );
				}
				else
				{
					gEngfuncs.Con_Printf( "WATCHDOG #%d 0x%lx\n", i, (unsigned long)pc );
				}
			}
		}

		reports++;
		g_wdTick.store( WD_NowMs() - WD_IDLE_MS + 5000 ); // next report in ~5 seconds
	}

	return NULL;
}

void GLWD_Start( void )
{
	if( g_wdStarted.exchange( 1 ))
		return;

	g_wdTarget = pthread_self();
	g_wdStartMs = WD_NowMs();
	g_wdTick.store( g_wdStartMs );
	snprintf( g_wdMark, sizeof( g_wdMark ), "start" );

	struct sigaction sa;
	memset( &sa, 0, sizeof( sa ));
	sa.sa_handler = WD_SignalHandler;
	sigemptyset( &sa.sa_mask );
	sa.sa_flags = SA_RESTART;
	sigaction( SIGUSR2, &sa, NULL );

	pthread_t th;
	if( pthread_create( &th, NULL, WD_Thread, NULL ) == 0 )
		pthread_detach( th );
}

void GLWD_Tick( void )
{
	g_wdTick.store( WD_NowMs() );
}

void GLWD_Mark( const char *what, const char *arg )
{
	if( !g_wdStarted.load() ) return;

	snprintf( g_wdMark, sizeof( g_wdMark ), "%s %s", what, arg ? arg : "" );
	g_wdTick.store( WD_NowMs() );
}

void GLWD_Stat( int slot, double seconds )
{
	if( slot < 0 || slot >= GLWD_STAT_COUNT ) return;

	g_wdStatUs[slot].fetch_add( (long long)( seconds * 1e6 ));
	g_wdStatCount[slot].fetch_add( 1 );
}

void GLWD_Frame( void )
{
	g_wdFrames.fetch_add( 1 );
}

#else

void GLWD_Start( void ) { }
void GLWD_Tick( void ) { }
void GLWD_Mark( const char *, const char * ) { }
void GLWD_Stat( int, double ) { }
void GLWD_Frame( void ) { }

#endif
