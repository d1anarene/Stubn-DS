# stubn::theme — cosmetic themes (card decks, backs, tables) shared by all
# Kortnen games. Platform independent.
add_library(stubn_theme STATIC src/theme.cpp)
add_library(stubn::theme ALIAS stubn_theme)
target_include_directories(stubn_theme PUBLIC include)
target_link_libraries(stubn_theme PUBLIC stubn::gfx stubn::options)
