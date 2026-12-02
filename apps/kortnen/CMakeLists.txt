# Kortnen DS — traditional South Tyrolean card games.

# Platform-independent application logic, shared by the ROM, desktop tools
# and tests.
add_library(kortnen_core STATIC
    src/app.cpp
    src/wattn/cpu.cpp
    src/wattn/match.cpp
    src/wattn/net.cpp
    src/wattn/rules.cpp
    src/art.cpp
    src/multiplayer_screen.cpp
    src/settings.cpp
    src/strings.cpp
    src/wattn_screen.cpp
)
target_include_directories(kortnen_core PUBLIC src)
target_link_libraries(kortnen_core PUBLIC stubn::ui stubn::gfx stubn::options)
target_compile_definitions(kortnen_core PRIVATE KORTNEN_VERSION="${PROJECT_VERSION}")

if(NINTENDO_DS)
    add_executable(kortnen src/nds/main.cpp src/nds/radio_nds.cpp)
    # Local multiplayer only: the variant without the IP stack saves ~100 KB.
    target_link_libraries(kortnen PRIVATE kortnen_core stubn::nds dswifi9_noip)
    nds_create_rom(kortnen
        # ARM7 core with DSWifi (local multiplayer) and Maxmod (sound).
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_dswifi_maxmod.elf"
        NAME "Kortnen DS"
        SUBTITLE "Kortnspiel aus Südtirol"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.bmp"
    )
else()
    add_executable(kortnen-preview src/host/preview.cpp)
    target_link_libraries(kortnen-preview PRIVATE kortnen_core)
endif()
