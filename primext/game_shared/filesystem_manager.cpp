/*
filesystem_manager.cpp - class that encapsulates filesystem state & initialization
Copyright (C) 2023 SNMetamorph

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#include "filesystem_manager.h"
#include "port.h"
#include "assert.h"
#include "stringlib.h"
#include <fmt/format.h>
#include <string>

#ifdef _WIN32
using dllhandle_t = HMODULE;
#else
using dllhandle_t = void*;
#endif

using pfnCreateInterface_t = void *(*)(const char *interfaceName, int *retval);

bool fs::CFilesystemManager::Initialize()
{
	assert(m_pFileSystem == nullptr);

	dllhandle_t filesystemModule = nullptr;
#if XASH_ANDROID
	// The engine has already loaded its filesystem library: take the loaded
	// copy by soname first, then fall back to the directories the engine
	// exports (XASH3D_ENGLIBDIR is not set by current engines, hence the checks).
	filesystemModule = dlopen("libfilesystem_stdio.so", RTLD_NOW | RTLD_NOLOAD);
	const char *dirs[] = { getenv("XASH3D_ENGLIBDIR"), getenv("XASH3D_GAMELIBDIR") };
	for (const char *dir : dirs)
	{
		if (filesystemModule)
			break;
		if (dir && dir[0])
		{
			std::string path = std::string(dir) + "/libfilesystem_stdio.so";
			filesystemModule = LoadLibrary(path.c_str());
		}
	}
	if (!filesystemModule)
		filesystemModule = LoadLibrary("libfilesystem_stdio.so");
#else
	std::string path("filesystem_stdio." OS_LIB_EXT);
	filesystemModule = LoadLibrary(path.c_str());
#endif
	if (!filesystemModule) {
		return false;
	}

	pfnCreateInterface_t createInterfaceFn = reinterpret_cast<pfnCreateInterface_t>(
		GetProcAddress(filesystemModule, "CreateInterface")
	);

	if (!createInterfaceFn) {
		return false;
	}

	void *interfacePtr = createInterfaceFn(FILESYSTEM_INTERFACE_VERSION, nullptr);
	if (!interfacePtr) {
		return false;
	}

	m_pFileSystem = reinterpret_cast<IVFileSystem009*>(interfacePtr);
	return true;
}

IVFileSystem009 *fs::CFilesystemManager::GetInterface()
{
	assert(m_pFileSystem != nullptr);
	return m_pFileSystem;
}
