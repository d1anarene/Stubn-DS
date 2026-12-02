#pragma once

#include <cstddef>
#include <string_view>

namespace stubn::gfx {

/// Replacement character returned for malformed input.
inline constexpr char32_t kReplacementChar = U'�';

/// Decodes the UTF-8 code point starting at `pos` and advances `pos` past it.
/// Malformed sequences yield U+FFFD and advance by one byte.
char32_t decodeUtf8(std::string_view text, std::size_t& pos);

}  // namespace stubn::gfx
