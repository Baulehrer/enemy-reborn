cmake_minimum_required(VERSION 3.20)
project(enemy_reborn VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Menus, window, looks and import are shared by all Reborn ports. First, as it
# sets options for everything that is compiled.
include(cmake/reborn-kit.cmake)

add_library(enemy_warnings INTERFACE)
target_compile_options(enemy_warnings INTERFACE -Wall -Wextra)

include(cmake/uae.cmake)

# The Amiga and the disks, without a window.
add_library(enemy_machine STATIC src/machine/disk_image.cpp src/machine/machine.cpp)
target_include_directories(enemy_machine PUBLIC src)
target_link_libraries(enemy_machine PUBLIC uae PRIVATE enemy_warnings)

# Files of the program, also for the tests and tools.
add_library(enemy_files STATIC src/app/files.cpp src/app/film.cpp src/app/library.cpp src/app/pack.cpp src/app/saves.cpp)
target_link_libraries(enemy_files PUBLIC enemy_machine reborn::kit PRIVATE enemy_warnings)

add_library(enemy_vorbis STATIC third_party/stb/stb_vorbis.c)
target_include_directories(enemy_vorbis SYSTEM PUBLIC third_party/stb)
target_compile_options(enemy_vorbis PRIVATE -w)

add_executable(enemy-reborn src/app/audio.cpp src/app/intro.cpp src/app/keys.cpp src/app/main.cpp)
target_compile_definitions(enemy-reborn PRIVATE ENEMY_VERSION="${PROJECT_VERSION}")
target_link_libraries(enemy-reborn PRIVATE enemy_files enemy_vorbis SDL3::SDL3 enemy_warnings)
reborn_package(enemy-reborn NAME "Enemy Reborn" SUMMARY "Enemy: Tempest of Violence and Enemy 2: Missing in Action, for the computers of today"
    ICONS packaging/icons DATA resources LICENSES LICENSE LICENSES.md WEB_STORE /libsdl)

foreach(tool record_intro film_check machine_probe)
    add_executable(${tool} EXCLUDE_FROM_ALL tools/${tool}.cpp)
    target_link_libraries(${tool} PRIVATE enemy_files enemy_warnings)
endforeach()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
