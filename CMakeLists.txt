# Stubn DS monorepo root.
#
# The same CMake tree builds for two targets:
#   * host (macOS/Linux): shared packages, desktop tools and unit tests
#   * Nintendo DS: shared packages and .nds ROMs, via the BlocksDS toolchain file
# See docs/build.md and CMakePresets.json.
cmake_minimum_required(VERSION 3.21)

project(StubnDS VERSION 0.9.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/StubnCompileOptions.cmake)

if(NINTENDO_DS)
    message(STATUS "Stubn DS: building for Nintendo DS (BlocksDS: ${BLOCKSDS})")
else()
    message(STATUS "Stubn DS: building for host (${CMAKE_SYSTEM_NAME})")
endif()

# Shared packages
add_subdirectory(packages/gfx)
add_subdirectory(packages/net)
add_subdirectory(packages/audio)
add_subdirectory(packages/storage)
add_subdirectory(packages/ui)
add_subdirectory(packages/theme)
add_subdirectory(packages/carddeck)
add_subdirectory(packages/crypto)
if(NINTENDO_DS)
    add_subdirectory(packages/nds)
endif()

# Applications
add_subdirectory(apps/kortnen)
add_subdirectory(apps/raafn)
add_subdirectory(apps/code)
add_subdirectory(apps/home)
add_subdirectory(apps/studio)

# Native unit tests
if(NOT NINTENDO_DS)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()
