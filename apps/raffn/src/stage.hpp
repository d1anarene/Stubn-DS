#pragma once

#include "stubn/gfx/canvas.hpp"

namespace raffn {

/// The Rosengarten at sunset ("Alpenglühen"): sky, glowing Dolomite peaks,
/// a larch meadow and the trampled fighting ground. Drawn once into a
/// background buffer; each frame starts from a copy of it.
void drawRosengarten(stubn::gfx::Canvas& canvas);

}  // namespace raffn
