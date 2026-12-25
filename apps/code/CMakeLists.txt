# Stubn Code — write and run tiny Zirbl programs on the DS.

add_library(code_core STATIC
    src/app.cpp
    src/editor.cpp
    src/examples.cpp
    src/help.cpp
    src/keys.cpp
    src/script.cpp
    src/strings.cpp
)
target_include_directories(code_core PUBLIC src)
target_link_libraries(code_core PUBLIC stubn::storage stubn::ui stubn::gfx stubn::options)

if(NINTENDO_DS)
    add_executable(code src/nds/main.cpp)
    target_link_libraries(code PRIVATE code_core stubn::nds)
    nds_create_rom(code
        # No sound and no wireless: the smallest ARM7 core.
        ARM7 "${BLOCKSDS}/sys/arm7/main_core/arm7_minimal.elf"
        NAME "Stubn Code"
        SUBTITLE "Kleine Programme schreiben"
        AUTHOR "Stubn DS"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    )
    set_property(TARGET code APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
else()
    add_executable(code-preview src/host/preview.cpp)
    target_link_libraries(code-preview PRIVATE code_core)
endif()
