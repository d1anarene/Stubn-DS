#pragma once

// A small simulated home for the desktop preview and the app tests: a Home
// Assistant with lights, switches, sensors and a scene, and one Shelly plug
// without a password.

#include <map>
#include <string>

#include "host/fake_network.hpp"

namespace home {

inline constexpr const char* kDemoConfig = R"(# Stubn Home demo
[wifi]
ssid = Stube

[homeassistant]
url = http://192.168.1.10:8123
token = demo

[device]
name = Stubenlicht
room = Stube
entity = light.stube

[device]
name = Herrgottswinkel
room = Stube
entity = light.winkel

[device]
room = Stube
entity = sensor.temperatur

[device]
name = Kachelofen
room = Stube
entity = switch.kachelofen

[device]
name = Gartenfest
entity = scene.gartenfest

[device]
name = Kaffeemaschine
room = Kuchl
shelly = 192.168.1.40
switch = 0

[device]
room = Keller
entity = binary_sensor.keller_tuer

[device]
name = Stall
entity = light.stall
)";

class DemoHome {
public:
    struct Entity {
        std::string state;
        int brightness = -1;  ///< 0..255, lights only
        std::string friendly;
        std::string unit;
    };

    std::map<std::string, Entity> entities{
        {"light.stube", {"on", 178, "Decke Stube", ""}},
        {"light.winkel", {"off", -1, "Winkel", ""}},
        {"sensor.temperatur", {"21.5", -1, "Temperatur Stube", "°C"}},
        {"switch.kachelofen", {"on", -1, "Kachelofen", ""}},
        {"scene.gartenfest", {"2026-12-07T10:00:00+00:00", -1, "Gartenfest", ""}},
        {"binary_sensor.keller_tuer", {"off", -1, "Kellertür", ""}},
        {"light.stall", {"unavailable", -1, "Stall", ""}},
    };
    bool plugOn = true;
    int sceneRuns = 0;

    /// Installs Home Assistant and the Shelly plug on `net`.
    void install(FakeNetwork& net) {
        net.servers["192.168.1.10:8123"] = [this](const std::string& r) { return ha(r); };
        net.servers["192.168.1.40:80"] = [this](const std::string& r) { return shelly(r); };
    }

private:
    static std::string entityOf(const std::string& req) {
        const std::size_t k = req.find("\"entity_id\":\"");
        if (k == std::string::npos) return {};
        const std::size_t s = k + 13;
        return req.substr(s, req.find('"', s) - s);
    }

    std::string ha(const std::string& req) {
        if (req.find("Authorization: Bearer demo\r\n") == std::string::npos) {
            return jsonResponse(401, "{\"message\":\"Invalid authentication\"}");
        }
        if (req.rfind("GET /api/states/", 0) == 0) {
            const std::string id = req.substr(16, req.find(' ', 16) - 16);
            const auto it = entities.find(id);
            if (it == entities.end())
                return jsonResponse(404, "{\"message\":\"Entity not found.\"}");
            const Entity& e = it->second;
            std::string attrs = "\"friendly_name\":\"" + e.friendly + "\"";
            if (!e.unit.empty()) attrs += ",\"unit_of_measurement\":\"" + e.unit + "\"";
            if (e.state == "on" && e.brightness >= 0) {
                attrs += ",\"brightness\":" + std::to_string(e.brightness);
            }
            return jsonResponse(200, "{\"entity_id\":\"" + id + "\",\"state\":\"" + e.state +
                                         "\",\"attributes\":{" + attrs + "}}");
        }
        if (req.rfind("POST /api/services/", 0) == 0) {
            const std::string id = entityOf(req);
            const auto it = entities.find(id);
            if (it == entities.end()) return jsonResponse(400, "{\"message\":\"bad\"}");
            Entity& e = it->second;
            if (id.rfind("scene.", 0) == 0) {
                ++sceneRuns;
            } else if (req.find("/turn_off ") != std::string::npos) {
                e.state = "off";
            } else {
                e.state = "on";
                const std::size_t b = req.find("\"brightness_pct\":");
                if (b != std::string::npos) {
                    e.brightness = std::stoi(req.substr(b + 17)) * 255 / 100;
                } else if (id.rfind("light.", 0) == 0 && e.brightness < 0) {
                    e.brightness = 255;
                }
            }
            return jsonResponse(200, "[]");
        }
        return jsonResponse(404, "");
    }

    std::string shelly(const std::string& req) {
        if (req.rfind("GET /rpc/Switch.Set?id=0&on=", 0) == 0) {
            plugOn = req.rfind("GET /rpc/Switch.Set?id=0&on=true", 0) == 0;
            return jsonResponse(200, "{\"was_on\":true}");
        }
        if (req.rfind("GET /rpc/Switch.GetStatus?id=0 ", 0) == 0) {
            return jsonResponse(200, std::string("{\"id\":0,\"output\":") +
                                         (plugOn ? "true" : "false") +
                                         ",\"apower\":" + (plugOn ? "1250.4" : "0.0") + "}");
        }
        return jsonResponse(404, "");
    }
};

}  // namespace home
