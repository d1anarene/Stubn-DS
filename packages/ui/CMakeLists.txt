# stubn::ui — design tokens, input model and UI components. Platform independent.
add_library(stubn_ui STATIC
    src/coach.cpp
    src/keyboard.cpp
    src/option_list.cpp
    src/focus_list.cpp
    src/input.cpp
    src/widgets.cpp
)
add_library(stubn::ui ALIAS stubn_ui)
target_include_directories(stubn_ui PUBLIC include)
target_link_libraries(stubn_ui PUBLIC stubn::gfx stubn::options PRIVATE stubn::audio)
