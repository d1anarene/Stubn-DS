#pragma once

#include <string>

#include "strings.hpp"

namespace scode {

/// Built-in example programs, shown in the menu.
inline constexpr int kExamples = 6;

/// Menu name of example `i`.
Text exampleName(int i);
/// Source of example `i`; texts the program prints are in `lang`.
std::string exampleSource(int i, Language lang);

}  // namespace scode
