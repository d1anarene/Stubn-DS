#pragma once

// Kortnen's look, chosen per console (never sent over the network). The
// building blocks live in packages/theme; this file lists the themes the
// app ships and resolves the player's choices.

#include <string_view>

#include "strings.hpp"

namespace stubn::theme {
struct DeckTheme;
struct BackTheme;
struct TableTheme;
}  // namespace stubn::theme

namespace kortnen::themes {

int deckCount();
int backCount();
int tableCount();
std::string_view deckName(int index, Language lang);
std::string_view backName(int index, Language lang);
std::string_view tableName(int index, Language lang);

const stubn::theme::DeckTheme& deck(int index);
const stubn::theme::BackTheme& back(int index);
const stubn::theme::TableTheme& table(int index);

/// Makes the choices in `Settings` the ones art:: draws with.
void select(int deckIndex, int backIndex, int tableIndex);

}  // namespace kortnen::themes
