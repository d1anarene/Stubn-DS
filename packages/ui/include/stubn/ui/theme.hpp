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

/// Alpenglow, shared with the Pico launcher. Mint marks focus and primary actions.
namespace evening {
inline constexpr Color night = hex(0x101830);   ///< Screen background
inline constexpr Color raised = hex(0x242E51);  ///< Cards, tiles, buttons
inline constexpr Color line = hex(0x495782);    ///< Borders, empty bars, badges
inline constexpr Color text = hex(0xF8F8FF);
inline constexpr Color muted = hex(0xB9BFE9);  ///< Secondary text
inline constexpr Color lamp = hex(0xFFCA71);   ///< Lights that are on, main action
inline constexpr Color lampDeep = hex(0xC98A1E);
inline constexpr Color mint = hex(0x65FFDC);    ///< Switches that are on, connected
inline constexpr Color sky = hex(0x79CEFF);     ///< Sensors
inline constexpr Color violet = hex(0xC4A1FF);  ///< Scenes and scripts
inline constexpr Color alert = hex(0xFF8191);   ///< Errors
inline constexpr Color active = hex(0x18415A);
inline constexpr Color dusk = hex(0x372B61);
inline constexpr Color ember = hex(0xDE465B);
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
