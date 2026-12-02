# Kortnen DS — traditional South Tyrolean card games.

# Platform-independent application logic, shared by the ROM, desktop tools
# and tests.
add_library(kortnen_core STATIC
    src/app.cpp
    src/wattn/cpu.cpp
    src/wattn/match.cpp
    src/wattn/rules.cpp
    src/art.cpp
    src/strings.cpp
    src/wattn_screen.cpp
)
target_include_directories(kortnen_core PUBLIC src)
target_link_libraries(kortnen_core PUBLIC stubn::ui stubn::gfx stubn::options)
target_compile_definitions(kortnen_core PRIVATE KORTNEN_VERSION="${PROJECT_VERSION}")

if(NINTENDO_DS)
    add_executable(kortnen src/nds/main.cpp)
    target_link_libraries(kortnen PRIVATE kortnen_core stubn::nds)
    nds_create_rom(kortnen
        NAME "Kortnen DS"
        SUBTITLE "Kortnspiel aus Südtirol"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.bmp"
    )
else()
    add_executable(kortnen-preview src/host/preview.cpp)
    target_link_libraries(kortnen-preview PRIVATE kortnen_core)
endif()
