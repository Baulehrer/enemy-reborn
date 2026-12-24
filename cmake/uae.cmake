# The Amiga: PUAE, the UAE core of the libretro project (GPL-2.0), as a static library without the parts that
# Enemy does not need (compressed images of CDs, video CDs).
set(UAE_COMMIT cf9ae8b26fdb9a8c81f49cb4cc2345df9e758c53)
set(UAE_SOURCE_DIR "" CACHE PATH "Sources of libretro-uae ${UAE_COMMIT}; empty: downloaded")
if(UAE_SOURCE_DIR)
    set(uae "${UAE_SOURCE_DIR}")
else()
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    FetchContent_Declare(uae URL "https://github.com/libretro/libretro-uae/archive/${UAE_COMMIT}.tar.gz"
        SOURCE_SUBDIR none)  # no CMakeLists.txt there
    FetchContent_MakeAvailable(uae)
    set(uae "${uae_SOURCE_DIR}")
endif()

file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/uae-sources.txt" sources)
list(TRANSFORM sources PREPEND "${uae}/")
add_library(uae STATIC ${sources} "${CMAKE_CURRENT_LIST_DIR}/../src/machine/drive.c")
target_include_directories(uae PRIVATE "${uae}/sources/src" "${uae}/sources/src/include" "${uae}" "${uae}/retrodep"
    "${uae}/deps/7zip" "${uae}/deps/libz" "${uae}/libretro" "${uae}/libretro-common/include")
target_include_directories(uae SYSTEM INTERFACE "${uae}/libretro-common/include" "${uae}/deps/7zip" "${uae}/deps/libz")
target_compile_definitions(uae PRIVATE HAVE_ZLIB HAVE_7ZIP _7ZIP_ST INLINE=inline __LIBRETRO__ USE_LIBRETRO_VFS GIT_VERSION=" cf9ae8b")
if(WIN32)
    target_compile_definitions(uae PRIVATE WIN32)
elseif(APPLE)
    target_compile_definitions(uae PRIVATE USE_NAMED_SEMAPHORES)
endif()
# The core counts on the rules of old C compilers. Its warnings are not ours.
target_compile_options(uae PRIVATE -w -fno-strict-aliasing $<$<NOT:$<CONFIG:Debug>>:-O3>)
# Without the images of CDs this file misses a header that they bring along.
set_source_files_properties("${uae}/libretro/libretro-core.c" PROPERTIES COMPILE_OPTIONS "-include;retro_math.h")
# Some functions have other parameters than their declarations. Most systems do not mind, WebAssembly does.
foreach(file sources/src/misc.c sources/src/sndboard.c retrodep/stubs/inputrecord.c)
    set_source_files_properties("${uae}/${file}" PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_LIST_DIR}/uae-types.h")
endforeach()
# This version of the file layer still prints every name it opens.
set_source_files_properties("${uae}/libretro-common/vfs/vfs_implementation.c" PROPERTIES
    COMPILE_OPTIONS "-include;${CMAKE_CURRENT_LIST_DIR}/quiet.h")
set_target_properties(uae PROPERTIES C_STANDARD 99 C_EXTENSIONS ON POSITION_INDEPENDENT_CODE ON)
find_package(Threads REQUIRED)
target_link_libraries(uae PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX)
    target_link_libraries(uae PUBLIC m)
endif()
