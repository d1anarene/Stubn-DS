# stubn::gfx — platform-independent software rendering: colors, canvas,
# bitmap fonts. Builds for host and DS.
add_library(stubn_gfx STATIC
    src/animation.cpp
    src/canvas.cpp
    src/font.cpp
    src/font_stubn_sans.cpp
    src/utf8.cpp
)
add_library(stubn::gfx ALIAS stubn_gfx)
target_include_directories(stubn_gfx PUBLIC include)
target_link_libraries(stubn_gfx PUBLIC stubn::options)

# PNG export is only used by desktop tools and tests.
if(NOT NINTENDO_DS)
    target_sources(stubn_gfx PRIVATE src/png.cpp)
endif()
