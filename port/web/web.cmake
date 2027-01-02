# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2027 NostalgiaRealm
# Additional attribution term under GPL section 7(b): see NOTICE.md
# The program for a browser: the same game and the same platform/ as on Linux, with WebGL instead of SDL_GPU and the
# page (source/) instead of SDL. Only SDL's headers are used: SDL_INCLUDE says where they are.
set(SDL_INCLUDE ${CMAKE_CURRENT_SOURCE_DIR}/../toolchain/dl/SDL3-3.4.22/include CACHE PATH "The headers of SDL3")
set(EXCEPTIONS -fwasm-exceptions)
target_compile_options(game PRIVATE ${EXCEPTIONS} -ffp-contract=off)
add_executable(vakantieracer web/host.cpp web/renderer.cpp web/sdl.cpp platform/direct3d.cpp platform/directdraw.cpp
    platform/directinput.cpp platform/directsound.cpp platform/files.cpp platform/mixer.cpp platform/settings.cpp
    platform/window.cpp platform/windows.cpp $<TARGET_OBJECTS:game>)
target_include_directories(vakantieracer PRIVATE compat/linux ${SDL_INCLUDE})
set_source_files_properties(web/host.cpp PROPERTIES INCLUDE_DIRECTORIES ${GAME_TREE}
    COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/compat/vc6.h")
target_compile_options(vakantieracer PRIVATE -Wall ${EXCEPTIONS})
target_link_options(vakantieracer PRIVATE ${EXCEPTIONS} -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB -sEXIT_RUNTIME=0 -sFORCE_FILESYSTEM -sMODULARIZE
    -sEXPORT_ES6 -sEXPORT_NAME=createEngine -sENVIRONMENT=web
    "-sEXPORTED_FUNCTIONS=_main,_malloc,_free" "-sEXPORTED_RUNTIME_METHODS=FS,UTF8ToString,stringToNewUTF8,HEAPU8,HEAP32,HEAPF32")
option(NAMES "Keep the names of the functions, for errors" OFF)
if(NAMES)
    target_link_options(vakantieracer PRIVATE --profiling-funcs)
endif()
option(MEMORY_CHECK "Stop at every access outside a table (tools/checks/tables.mjs)" OFF)
if(MEMORY_CHECK)
    target_compile_options(game PRIVATE -fsanitize=address -fsanitize-recover=address)
    target_compile_options(vakantieracer PRIVATE -fsanitize=address -fsanitize-recover=address)
    target_link_options(vakantieracer PRIVATE -fsanitize=address -fsanitize-recover=address -sINITIAL_MEMORY=1GB --profiling-funcs)
endif()
