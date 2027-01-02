# The reader and the two decoders of Bink from FFmpeg, as a static library. FFmpeg's own build needs a Unix shell and make; these are
# few files, so they are compiled here. Only parts under the LGPL.
FetchContent_Declare(FFmpeg URL https://ffmpeg.org/releases/ffmpeg-9.0.3.tar.xz
	URL_HASH SHA256=ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da EXCLUDE_FROM_ALL SYSTEM)
FetchContent_MakeAvailable(FFmpeg)

set(FILES)
foreach(name allcodecs avcodec bink binkaudio binkdsp bitstream_filters blockdsp bsf codec_desc codec_par decode encode exif get_buffer
		hpeldsp options packet parser parsers profiles raw threadprogress tiff_common to_upper4 utils vlc wma_freqs)
	list(APPEND FILES libavcodec/${name}.c)
endforeach()
foreach(name allformats avformat avio aviobuf bink demux demux_utils file format id3v1 id3v2 metadata options packet_list protocols seek url urldecode utils)
	list(APPEND FILES libavformat/${name}.c)
endforeach()
foreach(name avsscanf avstring bprint buffer channel_layout container_fifo cpu crc dict display error eval fifo file_open frame hwcontext iamf
		imgutils log log2_tab mastering_display_metadata mathematics mem opt parseutils pixdesc random_seed rational refstruct reverse samplefmt
		sha side_data time timecode_internal timestamp tx tx_double tx_float tx_int32 utils)
	list(APPEND FILES libavutil/${name}.c)
endforeach()
list(TRANSFORM FILES PREPEND ${ffmpeg_SOURCE_DIR}/)

# What FFmpeg's configure would find out. Every other setting that the files ask for is 0.
set(ON CONFIG_BINK_DEMUXER CONFIG_BINK_DECODER CONFIG_BINKAUDIO_DCT_DECODER CONFIG_FILE_PROTOCOL CONFIG_SAFE_BITSTREAM_READER
	HAVE_ATAN2F HAVE_ATANF HAVE_CBRT HAVE_CBRTF HAVE_COPYSIGN HAVE_COSF HAVE_ERF HAVE_EXP2 HAVE_EXP2F HAVE_EXPF HAVE_HYPOT HAVE_ISFINITE
	HAVE_ISINF HAVE_ISNAN HAVE_LDEXPF HAVE_LLRINT HAVE_LLRINTF HAVE_LOG10F HAVE_LOG2 HAVE_LOG2F HAVE_LRINT HAVE_LRINTF HAVE_POWF HAVE_RINT
	HAVE_ROUND HAVE_ROUNDF HAVE_SINF HAVE_TRUNC HAVE_TRUNCF)
if(WIN32)
	list(APPEND ON HAVE_ALIGNED_MALLOC HAVE_BCRYPT HAVE_DIRECT_H HAVE_DOS_PATHS HAVE_GETSYSTEMTIMEASFILETIME HAVE_IO_H HAVE_MALLOC_H
		HAVE_SETMODE HAVE_SLEEP HAVE_WINDOWS_H)
else()
	list(APPEND ON HAVE_CLOCK_GETTIME HAVE_GETTIMEOFDAY HAVE_GMTIME_R HAVE_LOCALTIME_R HAVE_MKSTEMP HAVE_POSIX_MEMALIGN HAVE_UNISTD_H HAVE_USLEEP)
endif()

set(OUT ${CMAKE_BINARY_DIR}/ffmpeg)
file(GLOB HEADERS ${ffmpeg_SOURCE_DIR}/libavcodec/*.h ${ffmpeg_SOURCE_DIR}/libavformat/*.h ${ffmpeg_SOURCE_DIR}/libavutil/*.h
	${ffmpeg_SOURCE_DIR}/libavcodec/*_template.c ${ffmpeg_SOURCE_DIR}/libavutil/*_template.c)
set(SETTINGS)
foreach(file ${FILES} ${HEADERS})
	file(STRINGS ${file} lines REGEX "(ARCH|CONFIG|HAVE)_[A-Z]")
	string(REGEX MATCHALL "(ARCH|CONFIG|HAVE)_[A-Z0-9_]+" names "${lines}")
	list(APPEND SETTINGS ${names})
endforeach()
list(REMOVE_DUPLICATES SETTINGS)
list(REMOVE_ITEM SETTINGS ${ON} HAVE_AV_CONFIG_H)
list(TRANSFORM SETTINGS REPLACE "(.+)" "#define \\1 0\n")
list(TRANSFORM ON REPLACE "(.+)" "#define \\1 1\n")
string(CONCAT CONFIG ${SETTINGS} ${ON} "#define FFMPEG_CONFIGURATION \"\"\n#define FFMPEG_LICENSE \"LGPL version 2.1 or later\"\n")
file(CONFIGURE OUTPUT ${OUT}/config.h CONTENT "${CONFIG}" @ONLY)
file(CONFIGURE OUTPUT ${OUT}/config_components.h CONTENT "" @ONLY)
file(CONFIGURE OUTPUT ${OUT}/libavutil/avconfig.h CONTENT "#define AV_HAVE_BIGENDIAN 0\n#define AV_HAVE_FAST_UNALIGNED 0\n" @ONLY)
file(CONFIGURE OUTPUT ${OUT}/libavutil/ffversion.h CONTENT "#define FFMPEG_VERSION \"9.0.3\"\n" @ONLY)
function(list_file name type variable)
	list(TRANSFORM ARGN REPLACE "(.+)" "&\\1, " OUTPUT_VARIABLE entries)
	string(CONCAT entries ${entries} "0")
	file(CONFIGURE OUTPUT ${OUT}/${name}.c CONTENT "static const ${type} * const ${variable}[] = { ${entries} };\n" @ONLY)
endfunction()
list_file(libavcodec/codec_list FFCodec codec_list ff_bink_decoder ff_binkaudio_dct_decoder)
list_file(libavcodec/parser_list FFCodecParser parser_list)
list_file(libavcodec/bsf_list FFBitStreamFilter bitstream_filters)
list_file(libavformat/demuxer_list FFInputFormat demuxer_list ff_bink_demuxer)
list_file(libavformat/muxer_list FFOutputFormat muxer_list)
list_file(libavformat/protocol_list URLProtocol url_protocols ff_file_protocol)

add_library(ffmpeg STATIC ${FILES})
target_include_directories(ffmpeg SYSTEM PUBLIC ${OUT} ${ffmpeg_SOURCE_DIR})
target_include_directories(ffmpeg PRIVATE ${ffmpeg_SOURCE_DIR}/compat/stdbit)
target_compile_definitions(ffmpeg PRIVATE HAVE_AV_CONFIG_H _FILE_OFFSET_BITS=64)
set_target_properties(ffmpeg PROPERTIES C_STANDARD 17)
if(WIN32)
	target_compile_definitions(ffmpeg PRIVATE WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
	target_link_libraries(ffmpeg PRIVATE bcrypt)
endif()
if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
	target_include_directories(ffmpeg PRIVATE ${ffmpeg_SOURCE_DIR}/compat/atomics/dummy)  # without threads
endif()
target_compile_options(ffmpeg PRIVATE -w)
