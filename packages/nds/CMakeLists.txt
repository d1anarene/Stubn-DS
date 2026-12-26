# stubn::nds — Nintendo DS platform layer (libnds). DS builds only.
add_library(stubn_nds STATIC
    src/display.cpp
    src/radio.cpp
    src/input.cpp
    src/maxmod_audio.cpp
)
add_library(stubn::nds ALIAS stubn_nds)
target_include_directories(stubn_nds PUBLIC include)
target_link_libraries(stubn_nds PUBLIC stubn::net stubn::audio stubn::ui stubn::gfx stubn::options PRIVATE mm9)
