cmake_minimum_required(VERSION 3.24)
project(club2 C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "only 32-bit for now: cmake -A Win32, the x86 tools of Visual Studio, or -m32")
endif()

# tools/gamedata.py makes this from the files of the game: the font.
set(RETAIL ${PROJECT_SOURCE_DIR}/build/gamedata)
if(NOT EXISTS ${RETAIL}/retail_data.cpp)
	message(FATAL_ERROR "run python -I tools/gamedata.py first")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.c src/*.cpp)
set(ENGINE ${SOURCES})
list(FILTER ENGINE EXCLUDE REGEX "/src/zlib/")
set_source_files_properties(${ENGINE} PROPERTIES LANGUAGE CXX)  # the .c files of the game are C++ too
set(THIRD_PARTY ${SOURCES})
list(FILTER THIRD_PARTY INCLUDE REGEX "/src/zlib/")
set_source_files_properties(${THIRD_PARTY} PROPERTIES COMPILE_OPTIONS -w)  # only our own code has to be without warnings

# SDL3, linked into the program, without the parts that the game does not use.
include(FetchContent)
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
foreach(part SENSOR GPU RENDER CAMERA DIALOG)
	set(SDL_${part} OFF)
endforeach()
FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
	URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427 EXCLUDE_FROM_ALL SYSTEM)
FetchContent_MakeAvailable(SDL3)

include(tools/ffmpeg.cmake)

add_executable(mc2 WIN32 ${SOURCES} ${RETAIL}/retail_data.cpp)
target_include_directories(mc2 PRIVATE src src/age)
target_compile_definitions(mc2 PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS _WINSOCK_DEPRECATED_NO_WARNINGS)
set_target_properties(mc2 PROPERTIES COMPILE_WARNING_AS_ERROR ON)  # a newer compiler with new warnings: cmake --compile-no-warning-as-error
if(CMAKE_CXX_COMPILER_ID STREQUAL Clang)
	target_compile_options(mc2 PRIVATE -Wno-c++11-narrowing)  # the numbers of the events of age/ui are enumerators above INT_MAX
	if(NOT MSVC)
		target_compile_options(mc2 PRIVATE -msse2 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing)  # as for gcc
	endif()
elseif(CMAKE_CXX_COMPILER_ID STREQUAL GNU)
	# Arithmetic in SSE2 as with the other compilers. The code reads floats as integers and the like, which only gcc would use against it.
	target_compile_options(mc2 PRIVATE -msse2 -mfpmath=sse -ffp-contract=off -fno-strict-aliasing -Wno-narrowing
		-Wno-multichar)  # the marks of file formats, which all three compilers read alike
	target_compile_definitions(mc2 PRIVATE __USE_MINGW_ANSI_STDIO=0)  # the printf of Windows
endif()
if(NOT MSVC)
	target_compile_definitions(mc2 PRIVATE _GLIBCXX_INCLUDE_NEXT_C_HEADERS)  # the math.h of C: sin of a float in double precision, not sinf
endif()
target_link_libraries(mc2 PRIVATE SDL3::SDL3-static ffmpeg)
if(WIN32)
	target_link_libraries(mc2 PRIVATE opengl32 ws2_32)
else()
	target_compile_options(mc2 PRIVATE -fshort-wchar -fno-builtin-wcslen)  # src/age/data/unicode.h; clang would put the 32-bit wcslen of the system into our loops
	target_compile_definitions(mc2 PRIVATE stricmp=strcasecmp strnicmp=strncasecmp _vsnprintf=vsnprintf)
	target_link_libraries(mc2 PRIVATE GL)
endif()
# The physics orders and hashes objects by address (docs/BUGS.md): without fixed addresses a run does not repeat itself.
if(MSVC)
	target_link_options(mc2 PRIVATE /DYNAMICBASE:NO)
elseif(WIN32)
	target_link_options(mc2 PRIVATE -static -Wl,--disable-dynamicbase)
else()
	target_compile_options(mc2 PRIVATE -fno-pie)
	# The heap of the game is for the game alone: without these the libraries of the system would take its operator new.
	target_link_options(mc2 PRIVATE -no-pie -static-libstdc++ -static-libgcc -Wl,--version-script=${PROJECT_SOURCE_DIR}/tools/symbols.map)
endif()
