# Kortnen DS — traditional South Tyrolean card games.

# Platform-independent application logic, shared by the ROM, desktop tools
# and tests.
add_library(kortnen_core STATIC
    src/app.cpp
    src/wattn/advisor.cpp
    src/wattn/cpu.cpp
    src/wattn/match.cpp
    src/wattn/net.cpp
    src/wattn/rules.cpp
    src/art.cpp
    src/assistant.cpp
    src/multiplayer_screen.cpp
    src/savegame.cpp
    src/settings.cpp
    src/sound.cpp
    src/help_strings.cpp
    src/strings.cpp
    src/themes.cpp
    src/menus.cpp
    src/tutorial.cpp
    src/wattn_help.cpp
    src/wattn_screen.cpp
    src/wattn_screen_draw.cpp
)
target_include_directories(kortnen_core PUBLIC src)
target_link_libraries(kortnen_core PUBLIC stubn::audio stubn::storage stubn::carddeck stubn::crypto stubn::theme stubn::ui stubn::gfx stubn::options)
target_compile_definitions(kortnen_core PRIVATE KORTNEN_VERSION="${PROJECT_VERSION}")

if(NINTENDO_DS)
    # Sound bank: mmutil packs the WAVs (SFX_<NAME>) and music modules
    # (MOD_<NAME>), bin2c embeds the bank.
    file(GLOB KORTNEN_SFX CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/sfx/*.wav"
        "${PROJECT_SOURCE_DIR}/assets/music/kortnen/*.xm")
    set(SB_DIR "${CMAKE_CURRENT_BINARY_DIR}/soundbank")
    add_custom_command(
        OUTPUT "${SB_DIR}/soundbank.h" "${SB_DIR}/soundbank_bin.c" "${SB_DIR}/soundbank_bin.h"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SB_DIR}"
        COMMAND "${BLOCKSDS}/tools/mmutil/mmutil" ${KORTNEN_SFX} -d -o${SB_DIR}/soundbank.bin -h${SB_DIR}/soundbank.h
        COMMAND "${BLOCKSDS}/tools/bin2c/bin2c" "${SB_DIR}/soundbank.bin" "${SB_DIR}"
        DEPENDS ${KORTNEN_SFX}
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        COMMENT "Building sound bank"
        VERBATIM
    )

    add_executable(kortnen src/nds/main.cpp src/nds/radio_nds.cpp src/nds/sound_nds.cpp
        "${SB_DIR}/soundbank_bin.c")
    target_include_directories(kortnen PRIVATE "${SB_DIR}")
    # Local multiplayer only: the variant without the IP stack saves ~100 KB.
    target_link_libraries(kortnen PRIVATE kortnen_core stubn::nds dswifi9_noip mm9)
    nds_create_rom(kortnen
        # ARM7 core with DSWifi (local multiplayer) and Maxmod (sound).
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_dswifi_maxmod.elf"
        NAME "Kortnen DS"
        SUBTITLE "Kortnspiel aus Südtirol"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    )
    set_property(TARGET kortnen APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
else()
    add_executable(kortnen-preview src/host/preview.cpp)
    target_link_libraries(kortnen-preview PRIVATE kortnen_core)
endif()
