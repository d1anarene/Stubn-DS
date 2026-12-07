#include "config.hpp"

namespace home {

namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) {
        s.remove_suffix(1);
    }
    return s;
}

std::string lowerAscii(std::string_view s) {
    std::string out(s);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

bool parseInt(std::string_view s, int lo, int hi, int& out) {
    if (s.empty() || s.size() > 6) return false;
    int v = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        v = v * 10 + (c - '0');
    }
    if (v < lo || v > hi) return false;
    out = v;
    return true;
}

bool validHost(std::string_view h) {
    if (h.empty() || h.size() > 253) return false;
    for (char c : h) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
        if (!ok) return false;
    }
    return true;
}

}  // namespace

Kind kindForEntity(std::string_view entity) {
    const std::string_view domain = entity.substr(0, entity.find('.'));
    if (domain == "light") return Kind::Light;
    if (domain == "switch" || domain == "input_boolean" || domain == "fan" ||
        domain == "automation") {
        return Kind::Switch;
    }
    if (domain == "scene" || domain == "script" || domain == "button") return Kind::Action;
    return Kind::Sensor;
}

bool parseAddress(std::string_view text, int defaultPort, Endpoint& out, ConfigProblem& problem) {
    std::string_view s = trim(text);
    const std::size_t scheme = s.find("://");
    if (scheme != std::string_view::npos) {
        if (lowerAscii(s.substr(0, scheme)) != "http") {
            problem = ConfigProblem::NotHttp;
            return false;
        }
        s.remove_prefix(scheme + 3);
    }
    while (!s.empty() && s.back() == '/') s.remove_suffix(1);
    if (s.find('/') != std::string_view::npos) {
        problem = ConfigProblem::BadAddress;  // paths are not supported
        return false;
    }
    int port = defaultPort;
    const std::size_t colon = s.rfind(':');
    if (colon != std::string_view::npos) {
        if (!parseInt(s.substr(colon + 1), 1, 65535, port)) {
            problem = ConfigProblem::BadAddress;
            return false;
        }
        s = s.substr(0, colon);
    }
    if (!validHost(s)) {
        problem = ConfigProblem::BadAddress;
        return false;
    }
    out.host = std::string(s);
    out.port = port;
    return true;
}

Config parseConfig(std::string_view text) {
    Config cfg;
    enum class Section { None, Wifi, Server, Device, Unknown } section = Section::None;
    int lineNo = 0;
    std::vector<int> deviceLines;
    std::size_t start = 0;
    auto issue = [&](ConfigProblem p, int line) { cfg.issues.push_back({p, line}); };
    while (start <= text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(start, end - start);
        start = end + 1;
        ++lineNo;
        if (lineNo == 1 && line.substr(0, 3) == "\xEF\xBB\xBF") line.remove_prefix(3);  // BOM
        // Comments start with # or ; at the beginning of the line (a # in a
        // token or password is kept).
        line = trim(line);
        if (line.empty() || line.front() == '#' || line.front() == ';') continue;
        if (line.front() == '[') {
            const std::string name = lowerAscii(trim(line.substr(1, line.find(']') - 1)));
            if (name == "wifi") {
                section = Section::Wifi;
            } else if (name == "homeassistant") {
                section = Section::Server;
            } else if (name == "device") {
                section = Section::Device;
                if (cfg.devices.size() >= Config::kMaxDevices) {
                    issue(ConfigProblem::TooMany, lineNo);
                    section = Section::Unknown;
                } else {
                    cfg.devices.emplace_back();
                    deviceLines.push_back(lineNo);
                }
            } else {
                issue(ConfigProblem::UnknownSection, lineNo);
                section = Section::Unknown;
            }
            continue;
        }
        const std::size_t eq = line.find('=');
        if (eq == std::string_view::npos) {
            issue(ConfigProblem::UnknownKey, lineNo);
            continue;
        }
        const std::string key = lowerAscii(trim(line.substr(0, eq)));
        const std::string_view value = trim(line.substr(eq + 1));
        ConfigProblem problem = ConfigProblem::None;
        switch (section) {
            case Section::Wifi:
                if (key == "ssid") {
                    cfg.wifiSsid = value;
                } else if (key == "password") {
                    cfg.wifiPassword = value;
                } else {
                    problem = ConfigProblem::UnknownKey;
                }
                break;
            case Section::Server:
                if (key == "url") {
                    if (!parseAddress(value, 8123, cfg.server, problem)) cfg.server = {};
                } else if (key == "token") {
                    cfg.token = value;
                } else {
                    problem = ConfigProblem::UnknownKey;
                }
                break;
            case Section::Device: {
                Device& d = cfg.devices.back();
                if (key == "name") {
                    d.name = value;
                } else if (key == "room") {
                    d.room = value;
                } else if (key == "entity") {
                    d.backend = Backend::HomeAssistant;
                    d.entity = lowerAscii(value);
                    d.domain = d.entity.substr(0, d.entity.find('.'));
                    d.kind = kindForEntity(d.entity);
                    if (d.entity.find('.') == std::string::npos)
                        problem = ConfigProblem::BadAddress;
                } else if (key == "shelly") {
                    Endpoint e;
                    if (parseAddress(value, 80, e, problem)) {
                        d.backend = Backend::Shelly;
                        d.kind = Kind::Switch;
                        d.host = e.host;
                        d.port = e.port;
                    }
                } else if (key == "switch") {
                    if (!parseInt(value, 0, 15, d.channel)) problem = ConfigProblem::BadNumber;
                } else if (key == "password") {
                    d.password = value;
                } else {
                    problem = ConfigProblem::UnknownKey;
                }
                break;
            }
            case Section::None:
                problem = ConfigProblem::UnknownKey;
                break;
            case Section::Unknown:
                break;  // already reported
        }
        if (problem != ConfigProblem::None) issue(problem, lineNo);
    }
    // Check the devices as a whole; drop the unusable ones.
    const bool haUsable = cfg.server.valid() && !cfg.token.empty();
    std::vector<Device> kept;
    for (std::size_t i = 0; i < cfg.devices.size(); ++i) {
        const Device& d = cfg.devices[i];
        if (d.entity.empty() && d.host.empty()) {
            issue(ConfigProblem::NoEntity, deviceLines[i]);
        } else if (d.backend == Backend::HomeAssistant && !haUsable) {
            issue(ConfigProblem::NoServer, deviceLines[i]);
        } else {
            kept.push_back(d);
        }
    }
    cfg.devices = std::move(kept);
    return cfg;
}

}  // namespace home
