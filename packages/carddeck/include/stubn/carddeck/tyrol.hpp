#pragma once

#include "stubn/theme/theme.hpp"

namespace stubn::carddeck {

/// "Tirol": the default Kortnen deck. Original pixel art inspired by the
/// Tyrolean and Salzburg patterns: ivory cards, an illustrated Unter, Ober
/// and König for every suit, a laurel-framed Ass and a crowned Weli.
///
/// Draws at any card size; the artwork is never scaled (illustrations are
/// cropped at the bottom on small cards), so it stays crisp on the DS.
const theme::DeckTheme& tyrolDeck();

}  // namespace stubn::carddeck
