cmake_minimum_required(VERSION 3.20)
project(enemy_reborn VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(enemy_warnings INTERFACE)
target_compile_options(enemy_warnings INTERFACE -Wall -Wextra)

include(cmake/uae.cmake)

# The Amiga and the disks, without a window.
add_library(enemy_machine STATIC src/machine/disk_image.cpp src/machine/machine.cpp)
target_include_directories(enemy_machine PUBLIC src)
target_link_libraries(enemy_machine PUBLIC uae PRIVATE enemy_warnings)

find_package(SDL3 3.4 REQUIRED CONFIG)
# Menus, window, looks and import are shared by all Reborn ports.
set(REBORN_KIT_DIR "" CACHE PATH "Sources of the Reborn Kit; empty: beside this project, or downloaded")
if(NOT REBORN_KIT_DIR AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../reborn-kit/CMakeLists.txt")
    set(REBORN_KIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../reborn-kit")
endif()
if(REBORN_KIT_DIR)
    add_subdirectory("${REBORN_KIT_DIR}" reborn-kit EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(reborn_kit GIT_REPOSITORY https://github.com/Baulehrer/reborn-kit.git GIT_TAG main)
    FetchContent_MakeAvailable(reborn_kit)
endif()

# Files of the program, also for the tests and tools.
add_library(enemy_files STATIC src/app/files.cpp src/app/film.cpp src/app/library.cpp src/app/pack.cpp src/app/saves.cpp)
target_link_libraries(enemy_files PUBLIC enemy_machine reborn::kit PRIVATE enemy_warnings)

add_library(enemy_vorbis STATIC third_party/stb/stb_vorbis.c)
target_include_directories(enemy_vorbis SYSTEM PUBLIC third_party/stb)
target_compile_options(enemy_vorbis PRIVATE -w)

add_executable(enemy-reborn src/app/audio.cpp src/app/intro.cpp src/app/keys.cpp src/app/main.cpp)
target_compile_definitions(enemy-reborn PRIVATE ENEMY_VERSION="${PROJECT_VERSION}")
target_link_libraries(enemy-reborn PRIVATE enemy_files enemy_vorbis SDL3::SDL3 enemy_warnings)
if(WIN32)
    set_target_properties(enemy-reborn PROPERTIES WIN32_EXECUTABLE ON)
endif()
# Beside the program, as in the packages.
add_custom_command(TARGET enemy-reborn POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/resources" "$<TARGET_FILE_DIR:enemy-reborn>/data" VERBATIM)

foreach(tool record_intro film_check machine_probe)
    add_executable(${tool} EXCLUDE_FROM_ALL tools/${tool}.cpp)
    target_link_libraries(${tool} PRIVATE enemy_files enemy_warnings)
endforeach()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
