#pragma once

// Just enough JSON for Home Assistant and Shelly answers: find a value by a
// dotted path ("attributes.friendly_name") and read it. No allocation while
// searching; malformed input yields "not found".

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace home::json {

/// The raw text of the value at `path` (objects only; no arrays in paths),
/// e.g. `"on"` with quotes, `12.5`, `true`, `{...}`.
std::optional<std::string_view> find(std::string_view doc, std::string_view path);

/// String value at `path`, unescaped (\uXXXX becomes UTF-8).
std::optional<std::string> string(std::string_view doc, std::string_view path);
std::optional<bool> boolean(std::string_view doc, std::string_view path);
/// A number as text exactly as sent ("21.5"), for display without floats.
std::optional<std::string> number(std::string_view doc, std::string_view path);
/// A number rounded to an integer (fractions are cut off).
std::optional<std::int32_t> integer(std::string_view doc, std::string_view path);

/// Quotes and escapes `s` as a JSON string.
std::string quote(std::string_view s);

}  // namespace home::json
