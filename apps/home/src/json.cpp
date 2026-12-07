#include "json.hpp"

namespace home::json {

namespace {

struct Reader {
    std::string_view s;
    std::size_t i = 0;
    int depth = 0;

    void ws() {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i;
    }
    bool at(char c) {
        ws();
        return i < s.size() && s[i] == c;
    }
    /// Skips a string starting at the opening quote; false if unterminated.
    bool skipString() {
        if (i >= s.size() || s[i] != '"') return false;
        ++i;
        while (i < s.size() && s[i] != '"') {
            if (s[i] == '\\') ++i;
            ++i;
        }
        if (i >= s.size()) return false;
        ++i;
        return true;
    }
    /// Skips any value; false on malformed input or nesting deeper than 32.
    bool skipValue() {
        ws();
        if (i >= s.size()) return false;
        const char c = s[i];
        if (c == '"') return skipString();
        if (c == '{' || c == '[') {
            if (++depth > 32) return false;
            const char close = c == '{' ? '}' : ']';
            ++i;
            if (at(close)) {
                ++i;
                --depth;
                return true;
            }
            while (true) {
                if (c == '{') {
                    ws();
                    if (!skipString() || !at(':')) return false;
                    ++i;
                }
                if (!skipValue()) return false;
                if (at(',')) {
                    ++i;
                    continue;
                }
                if (at(close)) {
                    ++i;
                    --depth;
                    return true;
                }
                return false;
            }
        }
        // Number, true, false, null.
        const std::size_t start = i;
        while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' && s[i] != ' ' &&
               s[i] != '\n' && s[i] != '\r' && s[i] != '\t') {
            ++i;
        }
        return i > start;
    }
};

/// Finds `key` among the members of the object starting at r.i.
std::optional<std::string_view> member(std::string_view obj, std::string_view key) {
    Reader r{obj};
    r.ws();
    if (!r.at('{')) return std::nullopt;
    ++r.i;
    if (r.at('}')) return std::nullopt;
    while (true) {
        r.ws();
        const std::size_t ks = r.i;
        if (!r.skipString()) return std::nullopt;
        const std::string_view k = obj.substr(ks + 1, r.i - ks - 2);
        if (!r.at(':')) return std::nullopt;
        ++r.i;
        r.ws();
        const std::size_t vs = r.i;
        if (!r.skipValue()) return std::nullopt;
        if (k == key) return obj.substr(vs, r.i - vs);
        if (r.at(',')) {
            ++r.i;
            continue;
        }
        return std::nullopt;
    }
}

void appendUtf8(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool hex4(std::string_view s, std::size_t at, std::uint32_t& out) {
    if (at + 4 > s.size()) return false;
    out = 0;
    for (std::size_t k = 0; k < 4; ++k) {
        const int d = hexDigit(s[at + k]);
        if (d < 0) return false;
        out = out * 16 + static_cast<std::uint32_t>(d);
    }
    return true;
}

}  // namespace

std::optional<std::string_view> find(std::string_view doc, std::string_view path) {
    std::string_view cur = doc;
    while (true) {
        const std::size_t dot = path.find('.');
        const std::optional<std::string_view> v = member(cur, path.substr(0, dot));
        if (!v) return std::nullopt;
        if (dot == std::string_view::npos) return v;
        cur = *v;
        path.remove_prefix(dot + 1);
    }
}

std::optional<std::string> string(std::string_view doc, std::string_view path) {
    const auto v = find(doc, path);
    if (!v || v->size() < 2 || v->front() != '"') return std::nullopt;
    const std::string_view s = v->substr(1, v->size() - 2);
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\') {
            out += s[i];
            continue;
        }
        if (++i >= s.size()) break;
        switch (s[i]) {
            case 'n':
                out += '\n';
                break;
            case 't':
                out += '\t';
                break;
            case 'r':
                out += '\r';
                break;
            case 'b':
                out += '\b';
                break;
            case 'f':
                out += '\f';
                break;
            case 'u': {
                std::uint32_t cp = 0;
                if (!hex4(s, i + 1, cp)) return std::nullopt;
                i += 4;
                // Surrogate pair.
                if (cp >= 0xD800 && cp < 0xDC00 && i + 6 < s.size() && s[i + 1] == '\\' &&
                    s[i + 2] == 'u') {
                    std::uint32_t lo = 0;
                    if (hex4(s, i + 3, lo) && lo >= 0xDC00 && lo < 0xE000) {
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                        i += 6;
                    }
                }
                appendUtf8(out, cp);
                break;
            }
            default:
                out += s[i];
                break;  // \" \\ \/
        }
    }
    return out;
}

std::optional<bool> boolean(std::string_view doc, std::string_view path) {
    const auto v = find(doc, path);
    if (!v) return std::nullopt;
    if (*v == "true") return true;
    if (*v == "false") return false;
    return std::nullopt;
}

std::optional<std::string> number(std::string_view doc, std::string_view path) {
    const auto v = find(doc, path);
    if (!v || v->empty()) return std::nullopt;
    for (char c : *v) {
        if (!((c >= '0' && c <= '9') || c == '-' || c == '.' || c == 'e' || c == 'E' || c == '+')) {
            return std::nullopt;
        }
    }
    return std::string(*v);
}

std::optional<std::int32_t> integer(std::string_view doc, std::string_view path) {
    const auto v = number(doc, path);
    if (!v) return std::nullopt;
    std::int64_t n = 0;
    std::size_t i = 0;
    const bool neg = (*v)[0] == '-';
    if (neg) ++i;
    if (i >= v->size() || (*v)[i] < '0' || (*v)[i] > '9') return std::nullopt;
    for (; i < v->size() && (*v)[i] >= '0' && (*v)[i] <= '9'; ++i) {
        n = n * 10 + ((*v)[i] - '0');
        if (n > 0x7FFFFFFF) return std::nullopt;
    }
    return static_cast<std::int32_t>(neg ? -n : n);
}

std::string quote(std::string_view s) {
    std::string out = "\"";
    for (char c : s) {
        switch (c) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    static constexpr char kHex[] = "0123456789abcdef";
                    out += "\\u00";
                    out += kHex[(c >> 4) & 15];
                    out += kHex[c & 15];
                } else {
                    out += c;
                }
        }
    }
    out += '"';
    return out;
}

}  // namespace home::json
