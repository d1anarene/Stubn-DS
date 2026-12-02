#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "stubn/gfx/canvas.hpp"

namespace stubn::gfx {

/// Encodes a canvas as an RGB PNG, each pixel scaled up by `scale`.
/// Uses uncompressed deflate blocks: simple, dependency-free, desktop only.
std::vector<std::uint8_t> encodePng(const Canvas& canvas, int scale = 1);

/// Writes `encodePng(canvas, scale)` to `path`. Returns false on I/O error.
bool writePng(const std::string& path, const Canvas& canvas, int scale = 1);

}  // namespace stubn::gfx
