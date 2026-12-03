# Raafn DS — South Tyrolean legends brawl (fighting game).

add_library(raafn_core STATIC
    src/app.cpp
    src/duel.cpp
    src/fight.cpp
    src/fighters_art.cpp
    src/stage.cpp
    src/strings.cpp
)
target_include_directories(raafn_core PUBLIC src)
target_link_libraries(raafn_core PUBLIC stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    add_executable(raafn src/nds/main.cpp)
    target_link_libraries(raafn PRIVATE raafn_core stubn::nds)
    nds_create_rom(raafn
        # No wireless or sound yet: the minimal ARM7 core is enough.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_minimal.elf"
        NAME "Raafn DS"
        SUBTITLE "Südtiroler Sagen raufen"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.bmp"
    )
else()
    add_executable(raafn-preview src/host/preview.cpp)
    target_link_libraries(raafn-preview PRIVATE raafn_core)
endif()
