#pragma once

#include "stubn/gfx/canvas.hpp"

namespace raafn {

enum class Stage { Garden, Arcades, Parlour, Pass, Glacier, Schlern, Count };
void drawBackdrop(stubn::gfx::Canvas& canvas, Stage stage);

/// The Rosengarten at sunset ("Alpenglühen"): sky, glowing Dolomite peaks,
/// a larch meadow and the trampled fighting ground. Drawn once into a
/// background buffer; each frame starts from a copy of it.
void drawRosengarten(stubn::gfx::Canvas& canvas);
/// Far views for the brawl: the flat-topped Schlern at blue hour, and the
/// snowy Ortler group behind the Reschensee.
void drawSchlern(stubn::gfx::Canvas& canvas);
void drawReschen(stubn::gfx::Canvas& canvas);

}  // namespace raafn
