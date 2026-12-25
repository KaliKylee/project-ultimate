# PrimeXT renderer merged into the Project: Ultimate client.
# Built as a static library with PrimeXT's own headers (its math types differ
# from the HLSDK ones), linked into client.dll; src/primext_bridge connects
# it to our client code.
set(PXT ${CMAKE_CURRENT_SOURCE_DIR}/../../primext)
file(GLOB PXT_RENDER_SOURCES ${PXT}/client/render/*.cpp)
set(PXT_SOURCES
	${PXT_RENDER_SOURCES}
	${PXT}/client/entities/cl_env_dynlight.cpp
	${PXT}/client/utils.cpp
	${PXT}/client/postfx_controller.cpp
	${PXT}/client/postfx_parameters.cpp
	${PXT}/client/visualizer/debug_visualizer.cpp
	${PXT}/client/ui/vgui_support_int.cpp
	${PXT}/client/ui/imgui_manager.cpp
	${PXT}/client/ui/imgui_window_system.cpp
	${PXT}/client/ui/ui_main.cpp
	${PXT}/client/ui/ui_demo_window.cpp
	${PXT}/client/ui/ui_material_editor.cpp
	${PXT}/client/ui/ui_postfx_menu.cpp
	${PXT}/game_shared/bone_setup.cpp
	${PXT}/game_shared/common.cpp
	${PXT}/game_shared/ikcontext.cpp
	${PXT}/game_shared/jigglebones.cpp
	${PXT}/game_shared/material.cpp
	${PXT}/game_shared/mathlib.cpp
	${PXT}/game_shared/matrix.cpp
	${PXT}/game_shared/bounding_box.cpp
	${PXT}/game_shared/frustum.cpp
	${PXT}/game_shared/meshdesc.cpp
	${PXT}/game_shared/meshdesc_factory.cpp
	${PXT}/game_shared/procbones.cpp
	${PXT}/game_shared/stringlib.cpp
	${PXT}/game_shared/virtualfs.cpp
	${PXT}/game_shared/trace.cpp
	${PXT}/game_shared/filesystem_utils.cpp
	${PXT}/game_shared/filesystem_manager.cpp
	${PXT}/public/crclib.cpp
	${PXT}/external/imgui/imgui.cpp
	${PXT}/external/imgui/imgui_draw.cpp
	${PXT}/external/imgui/imgui_tables.cpp
	${PXT}/external/imgui/imgui_widgets.cpp
	${PXT}/external/imgui/imgui_demo.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/../primext_bridge/pxt_bridge.cpp
)
add_library(pxt_render STATIC ${PXT_SOURCES})
set_target_properties(pxt_render PROPERTIES CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)
set_property(TARGET pxt_render PROPERTY INCLUDE_DIRECTORIES "")
target_include_directories(pxt_render PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/../primext_bridge
	${PXT}/client ${PXT}/client/render ${PXT}/client/ui ${PXT}/client/entities
	${PXT}/common ${PXT}/engine ${PXT}/game_shared ${PXT}/public
	${PXT}/external/imgui ${PXT}/external/fmt/include)
target_compile_definitions(pxt_render PRIVATE CLIENT_WEAPONS=1 CLIENT_DLL=1 _LINUX=1 LINUX=1
	stricmp=strcasecmp strnicmp=strncasecmp FMT_HEADER_ONLY=1 PRIMEXT_MERGED=1)
target_compile_options(pxt_render PRIVATE -frtti -Wno-write-strings -fno-unsafe-math-optimizations
	-include ${CMAKE_CURRENT_SOURCE_DIR}/../primext_bridge/pxt_prefix.h)
