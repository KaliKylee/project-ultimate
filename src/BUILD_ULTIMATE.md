# Half-Life: Ultimate - source

Featureful SDK with the Trinity renderer (from halflife-planckepoch / Spirinity)
merged in, plus re-implementations of Delta Particles, HL: MMod and Big Boned
code features.

## Building the Windows DLLs (MinGW, Linux or WSL)

```sh
sudo apt install g++-mingw-w64-i686 cmake
cmake -S . -B build-srv -DCMAKE_TOOLCHAIN_FILE=tools/mingw32.cmake -DBUILD_CLIENT=OFF -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-cl  -DCMAKE_TOOLCHAIN_FILE=tools/mingw32.cmake -DBUILD_SERVER=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-srv -j && cmake --build build-cl -j
# -> build-srv/dlls/hl.dll, build-cl/cl_dll/client.dll
```

MinGW builds set `USE_VGUI=0` (Valve's VGUI1 is an MSVC-only C++ library).
An MSVC build (Visual Studio 2022, `-A Win32`) can use `USE_VGUI=1` if you add
Valve's `vgui.lib` from the HL SDK to `utils/vgui/lib/win32_vc6/`.

## Source changes (search for these markers)

* `RENDERERS START (Trinity)` - Trinity hooks in Featureful's client.
* Client: `bsprenderer`, `watershader`, `particle_engine`, `propmanager`,
  `mirrormanager`, `textureloader`, `rendererdefs`, `frustum`, `postprocess`,
  Trinity's `StudioModelRenderer` replaces Featureful's.
  - `trinity_gl.h`: GL/windows headers for MinGW; MSVC inline SSE asm rewritten.
  - `common/com_model.h`: GoldSrc GL-mode struct layouts (Trinity reads engine memory).
  - `common/trinity_defs.h`: Trinity effect flags moved to bits 12-19 (Featureful
    uses 8-11); `delta.lst` sends 21 bits of `effects`.
  - Engine decals: Trinity draws the world itself, so engine decals were
    invisible. `CBSPRenderer::LoadWADDecal` loads any `{decal` from decals.wad,
    infodecals persist server-side and re-send themselves, `UTIL_DecalTrace` and
    client gunshot decals go through Trinity.
  - World-brush water (`!water` textures) is now rendered by the water shader
    (`CWaterShader::ScanWorldWater`), not only `func_water`.
  - Detail textures fall back to Steam HL's `maps/<map>_detail.txt` + `gfx/detail/*.tga`.
  - Fixed Trinity reading decal message fields in unspecified order.
* Server: `dlls/trinity.cpp` (messages, light-style mirroring, fog, dlights,
  particles, decals, sky markers), `TrFog`/`TrParticle` renamed to avoid
  Featureful's `SetFog`/`Particle`; `env_dlight_trinity`, `env_decal_trinity`.
* `dlls/bigboned_food.cpp`: item_food, item_candybar, env_candybar_dispenser,
  snack drops from env_beverage.
* `dlls/mmod_fx.cpp`, `cl_dll/ultimate_fx.cpp`: MMod-style explosions, water
  splashes, material impact particles.
* `dlls/ultimate_substitute.cpp`: map entity substitution
  (`features/ultimate_substitutions.cfg`).
* `cl_dll/novgui.h/.cpp`: client builds without VGUI1.
