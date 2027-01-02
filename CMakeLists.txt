cmake_minimum_required(VERSION 3.24)
project(club2 C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "only 32-bit for now: cmake -A Win32, or the x86 tools of Visual Studio")
endif()

# The DirectX 9 SDK, only for DirectMusic, which newer SDKs have no header for.
file(READ local.json LOCAL)
string(JSON DX9SDK GET ${LOCAL} dx9sdk)
file(TO_CMAKE_PATH ${DX9SDK} DX9SDK)
foreach(name dmusici dmusicc dmusbuff dmplugin dmerror dls1 dls2)  # without the rest, which would hide the headers of the current SDK
	configure_file(${DX9SDK}/Include/${name}.h dmusic/${name}.h COPYONLY)
endforeach()

# tools/gamedata.py makes these from the files of the game: the imports of Miles and Bink, the shader programs and the font.
set(RETAIL ${PROJECT_SOURCE_DIR}/build/gamedata)
if(NOT EXISTS ${RETAIL}/retail_data.cpp)
	message(FATAL_ERROR "run python -I tools/gamedata.py first")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.c src/*.cpp)
set(ENGINE ${SOURCES})
list(FILTER ENGINE EXCLUDE REGEX "/src/zlib/")
set_source_files_properties(${ENGINE} PROPERTIES LANGUAGE CXX)  # the .c files of the game are C++ too
set_source_files_properties(src/age/agesnd/song_dx.cpp src/mcaudio/musicscript.c PROPERTIES INCLUDE_DIRECTORIES ${CMAKE_BINARY_DIR}/dmusic)

# SDL3, linked into the program, without the parts that the game does not use.
include(FetchContent)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
foreach(part AUDIO JOYSTICK HAPTIC HIDAPI SENSOR GPU RENDER CAMERA DIALOG)
	set(SDL_${part} OFF)
endforeach()
FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
	URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427 EXCLUDE_FROM_ALL SYSTEM)
FetchContent_MakeAvailable(SDL3)

add_executable(mc2 WIN32 ${SOURCES} ${RETAIL}/retail_data.cpp ${RETAIL}/dlls.obj)
target_include_directories(mc2 PRIVATE src src/age)
target_compile_definitions(mc2 PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS _WINSOCK_DEPRECATED_NO_WARNINGS)
if(CMAKE_CXX_COMPILER_ID STREQUAL Clang)
	target_compile_options(mc2 PRIVATE -Wno-c++11-narrowing)  # the numbers of the events of age/ui are enumerators above INT_MAX
elseif(CMAKE_CXX_COMPILER_ID STREQUAL GNU)
	# Arithmetic in SSE2 as with the other compilers. The code reads floats as integers and the like, which only gcc would use against it.
	target_compile_options(mc2 PRIVATE -msse2 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing -Wno-narrowing)
	target_compile_definitions(mc2 PRIVATE _GLIBCXX_INCLUDE_NEXT_C_HEADERS)  # the math.h of C: sin of a float in double precision, not sinf
	target_compile_definitions(mc2 PRIVATE __USE_MINGW_ANSI_STDIO=0)  # the printf of Windows
endif()
target_link_libraries(mc2 PRIVATE SDL3::SDL3-static d3d9 dinput8 ${DX9SDK}/Lib/dxguid.lib ws2_32 winmm)
# The physics orders and hashes objects by address (docs/BUGS.md): without fixed addresses a run does not repeat itself.
if(MSVC)
	target_link_options(mc2 PRIVATE /DYNAMICBASE:NO)
	target_link_options(mc2 PRIVATE /SAFESEH:NO)  # dxguid.lib of the DirectX 9 SDK is older than it
else()
	target_link_options(mc2 PRIVATE -static -Wl,--disable-dynamicbase)
endif()
