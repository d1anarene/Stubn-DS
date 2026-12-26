# Stubn Home — switch lights and read sensors over Wi-Fi (Home Assistant,
# Shelly).

add_library(home_core STATIC
    src/app.cpp
    src/client.cpp
    src/config.cpp
    src/house.cpp
    src/http.cpp
    src/json.cpp
    src/sha256.cpp
    src/strings.cpp
)
target_include_directories(home_core PUBLIC src)
target_link_libraries(home_core PUBLIC stubn::storage stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    add_executable(home src/nds/main.cpp src/nds/network_nds.cpp)
    target_link_libraries(home PRIVATE home_core stubn::nds dswifi9)
    nds_create_rom(home
        # Wi-Fi (internet mode) without sound.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_dswifi.elf"
        NAME "Stubn Home"
        SUBTITLE "Licht und Geraete schalten"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    )
    set_property(TARGET home APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
else()
    add_executable(home-preview src/host/preview.cpp)
    target_link_libraries(home-preview PRIVATE home_core)
endif()
