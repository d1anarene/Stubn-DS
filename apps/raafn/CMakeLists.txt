# Raafn DS — South Tyrolean legends brawl (fighting game).

add_library(raafn_core STATIC
    src/app.cpp
    src/app_brawl.cpp
    src/brawl.cpp
    src/brawl_cpu.cpp
    src/brawl_draw.cpp
    src/duel.cpp
    src/wireless.cpp
    src/fight.cpp
    src/fighters_art.cpp
    src/settings.cpp
    src/stage.cpp
    src/strings.cpp
)
target_include_directories(raafn_core PUBLIC src)
target_compile_definitions(raafn_core PRIVATE RAAFN_VERSION="${PROJECT_VERSION}")
target_link_libraries(raafn_core PUBLIC stubn::net stubn::audio stubn::storage stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    # Sound bank: mmutil packs the WAVs (SFX_<NAME>) and music modules
    # (MOD_<NAME>), bin2c embeds the bank.
    file(GLOB RAAFN_SOUNDS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/sfx-raafn/*.wav"
        "${PROJECT_SOURCE_DIR}/assets/music/raafn/*.xm")
    set(SB_DIR "${CMAKE_CURRENT_BINARY_DIR}/soundbank")
    add_custom_command(
        OUTPUT "${SB_DIR}/soundbank.h" "${SB_DIR}/soundbank_bin.c" "${SB_DIR}/soundbank_bin.h"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SB_DIR}"
        COMMAND "${BLOCKSDS}/tools/mmutil/mmutil" ${RAAFN_SOUNDS} -d -o${SB_DIR}/soundbank.bin -h${SB_DIR}/soundbank.h
        COMMAND "${BLOCKSDS}/tools/bin2c/bin2c" "${SB_DIR}/soundbank.bin" "${SB_DIR}"
        DEPENDS ${RAAFN_SOUNDS}
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        COMMENT "Building Raafn sound bank"
        VERBATIM
    )

    add_executable(raafn src/nds/main.cpp src/nds/sound_nds.cpp "${SB_DIR}/soundbank_bin.c")
    target_include_directories(raafn PRIVATE "${SB_DIR}")
    target_link_libraries(raafn PRIVATE raafn_core stubn::nds dswifi9_noip mm9)
    nds_create_rom(raafn
        # Local multiplayer and Maxmod share the ARM7 core.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_dswifi_maxmod.elf"
        NAME "Raafn DS"
        SUBTITLE "Südtirol Legends"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    )
    set_property(TARGET raafn APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
else()
    add_executable(raafn-preview src/host/preview.cpp)
    target_link_libraries(raafn-preview PRIVATE raafn_core)
endif()
