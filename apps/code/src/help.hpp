#pragma once

// The built-in Zirbl guide: short chapters, each with an example that can be
// loaded into the editor ("Ausprobieren").

#include <string_view>

#include "strings.hpp"

namespace scode {

inline constexpr int kHelpPages = 8;

std::string_view helpTitle(Language lang, int page);
std::string_view helpBody(Language lang, int page);
/// Example code of a chapter (the same in every language).
std::string_view helpCode(int page);
/// The chapter on mistakes deliberately shows a broken program.
inline constexpr int kHelpMistakesPage = 7;

}  // namespace scode
