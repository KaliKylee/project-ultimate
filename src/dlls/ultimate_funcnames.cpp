/*
ultimate_funcnames.cpp - save/restore function pointer lookup for MinGW builds.

Xash3D FWGS (MSVC build) saves think/touch/use functions under platform
neutral names such as "Swing@CPendulum", but when it restores them it compares
those names with the raw export names of the game DLL. A MinGW-built DLL
exports Itanium names (_ZN9CPendulum5SwingEv), so every function failed to
restore ("Can't find proc") and entities lost their think/touch/use after a
save game load or a level transition (doors, triggers, changelevels...).

Here the DLL reads its own export table and resolves neutral names itself.
*/
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <unordered_map>
#include <cstring>
#include <cstdlib>

static std::unordered_map<std::string, void *> *g_pFuncMap = nullptr;

// _ZN9CPendulum5SwingEv -> "Swing@CPendulum"
static bool NeutralName( const char *mangled, std::string &out )
{
	if( strncmp( mangled, "_ZN", 3 ) != 0 )
		return false;
	const char *p = mangled + 3;
	std::string parts[8];
	int n = 0;
	while( *p && *p != 'E' && n < 8 )
	{
		if( *p == 'K' ) { p++; continue; } // const method
		if( *p < '0' || *p > '9' )
			return false;
		int len = (int)strtol( p, (char **)&p, 10 );
		if( len <= 0 || (int)strlen( p ) < len )
			return false;
		parts[n++].assign( p, len );
		p += len;
	}
	if( n < 2 )
		return false;
	out.clear();
	for( int i = n - 1; i >= 0; i-- )
	{
		out += parts[i];
		if( i ) out += '@';
	}
	return true;
}

static void BuildMap()
{
	g_pFuncMap = new std::unordered_map<std::string, void *>();
	HMODULE hMod = NULL;
	if( !GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCSTR)&BuildMap, &hMod ) || !hMod )
		return;
	BYTE *base = (BYTE *)hMod;
	IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
	IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)( base + dos->e_lfanew );
	IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
	if( !dir.VirtualAddress )
		return;
	IMAGE_EXPORT_DIRECTORY *exp = (IMAGE_EXPORT_DIRECTORY *)( base + dir.VirtualAddress );
	DWORD *names = (DWORD *)( base + exp->AddressOfNames );
	WORD *ords = (WORD *)( base + exp->AddressOfNameOrdinals );
	DWORD *funcs = (DWORD *)( base + exp->AddressOfFunctions );
	std::string neutral;
	for( DWORD i = 0; i < exp->NumberOfNames; i++ )
	{
		const char *nm = (const char *)( base + names[i] );
		void *addr = base + funcs[ords[i]];
		if( NeutralName( nm, neutral ) && !g_pFuncMap->count( neutral ) )
			( *g_pFuncMap )[neutral] = addr;
		( *g_pFuncMap )[nm] = addr;
	}
}

void *Ultimate_FunctionFromName( const char *pszName )
{
	if( !g_pFuncMap )
		BuildMap();
	auto it = g_pFuncMap->find( pszName );
	return it == g_pFuncMap->end() ? nullptr : it->second;
}
#else
void *Ultimate_FunctionFromName( const char * ) { return nullptr; }
#endif
