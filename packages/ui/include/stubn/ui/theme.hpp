#pragma once

#include "stubn/gfx/color.hpp"

/// Stubn DS design tokens. See docs/design/visual-identity.md for the
/// rationale behind each value. Use these instead of literal colors/sizes.
namespace stubn::ui::tokens {

using gfx::Color;
using gfx::hex;

namespace color {
// Neutrals: warm ink on cream paper, like a printed Jass/Watten score pad.
inline constexpr Color ink = hex(0x2A211C);
inline constexpr Color inkSoft = hex(0x5C4A3E);
inline constexpr Color paper = hex(0xF4EAD5);
inline constexpr Color paperShade = hex(0xE6D7B8);
inline constexpr Color white = hex(0xFFFBF2);

// Zirbe (stone pine) wood of a South Tyrolean Stube.
inline constexpr Color woodLight = hex(0xE0B47E);
inline constexpr Color wood = hex(0xBF8550);
inline constexpr Color woodDark = hex(0x7E4F2C);
inline constexpr Color woodDeep = hex(0x4E2F1B);

// Card table felt.
inline constexpr Color feltLight = hex(0x3E8A63);
inline constexpr Color felt = hex(0x2D6B4B);
inline constexpr Color feltDark = hex(0x1D4A33);

// Accents: Tyrolean red and brass.
inline constexpr Color red = hex(0xC8352E);
inline constexpr Color redDark = hex(0x8E211D);
inline constexpr Color brass = hex(0xE8B64C);
inline constexpr Color brassDark = hex(0xA87A22);
}  // namespace color

/// "Abendstube": the Stube in the evening, for tool apps such as Stubn Home.
/// Dark blue-grey surfaces, warm lamp light for what is on, one clear colour
/// per kind of thing. See docs/design/visual-identity.md.
namespace evening {
inline constexpr Color night = hex(0x141A2A);   ///< Screen background
inline constexpr Color raised = hex(0x222B42);  ///< Cards, tiles, buttons
inline constexpr Color line = hex(0x35405E);    ///< Borders, empty bars, badges
inline constexpr Color text = hex(0xEEF1F7);
inline constexpr Color muted = hex(0x8E99B4);  ///< Secondary text
inline constexpr Color lamp = hex(0xFFC254);   ///< Lights that are on, main action
inline constexpr Color lampDeep = hex(0xC98A1E);
inline constexpr Color mint = hex(0x5CD6A0);    ///< Switches that are on, connected
inline constexpr Color sky = hex(0x6CB8FF);     ///< Sensors
inline constexpr Color violet = hex(0xB592FF);  ///< Scenes and scripts
inline constexpr Color alert = hex(0xFF6B6B);   ///< Errors
}  // namespace evening

namespace space {
inline constexpr int xs = 2;
inline constexpr int sm = 4;
inline constexpr int md = 8;
inline constexpr int lg = 12;
inline constexpr int xl = 16;
inline constexpr int xxl = 24;
}  // namespace space

namespace radius {
inline constexpr int sm = 3;
inline constexpr int md = 5;
}  // namespace radius

namespace size {
/// Minimum height of anything meant to be tapped (stylus or fingertip).
inline constexpr int touchTarget = 24;
/// Standard button height.
inline constexpr int button = 28;
/// Depth of the button "lip" that disappears when pressed.
inline constexpr int buttonDepth = 3;
}  // namespace size

}  // namespace stubn::ui::tokens
