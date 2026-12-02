# stubn::carddeck — card deck artwork for Kortnen games, drawn through the
# stubn::theme DeckTheme interface. Platform independent.
#
# The sprites in src/*_art.cpp are generated from the text pixel art in
# assets/cards/<deck>/ by tools/cards/build_deck.py (see docs/design/card-art.md).
add_library(stubn_carddeck STATIC
    src/tyrol.cpp
    src/tyrol_art.cpp
)
add_library(stubn::carddeck ALIAS stubn_carddeck)
target_include_directories(stubn_carddeck PUBLIC include)
target_link_libraries(stubn_carddeck PUBLIC stubn::theme stubn::gfx stubn::options)
