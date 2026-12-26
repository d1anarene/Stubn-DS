# Stubn Studio — beats, sampling and vocals on the DS.

add_library(studio_core STATIC
    src/app.cpp
    src/capture.cpp
    src/engine.cpp
    src/kit.cpp
    src/mic_sample.cpp
    src/strings.cpp
    src/tape.cpp
    src/wav.cpp
)
target_include_directories(studio_core PUBLIC src)
target_link_libraries(studio_core PUBLIC stubn::storage stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    add_executable(studio src/nds/main.cpp src/nds/audio_nds.cpp)
    target_link_libraries(studio PRIVATE studio_core stubn::nds mm9)
    nds_create_rom(studio
        # Maxmod for the output stream; the microphone comes with every core.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_maxmod.elf"
        NAME "Stubn Studio"
        SUBTITLE "Beats, Samples und Gesang"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    )
    set_property(TARGET studio APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
else()
    add_executable(studio-preview src/host/preview.cpp)
    target_link_libraries(studio-preview PRIVATE studio_core)
endif()
