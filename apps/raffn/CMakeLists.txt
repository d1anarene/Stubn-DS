# Raffn DS — South Tyrolean legends brawl (fighting game).

add_library(raffn_core STATIC
    src/app.cpp
    src/fight.cpp
    src/fighters_art.cpp
    src/stage.cpp
    src/strings.cpp
)
target_include_directories(raffn_core PUBLIC src)
target_link_libraries(raffn_core PUBLIC stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    add_executable(raffn src/nds/main.cpp)
    target_link_libraries(raffn PRIVATE raffn_core stubn::nds)
    nds_create_rom(raffn
        # No wireless or sound yet: the minimal ARM7 core is enough.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_minimal.elf"
        NAME "Raffn DS"
        SUBTITLE "Südtiroler Sagen raufen"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.bmp"
    )
else()
    add_executable(raffn-preview src/host/preview.cpp)
    target_link_libraries(raffn-preview PRIVATE raffn_core)
endif()
