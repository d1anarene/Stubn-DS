// Stubn Home: config file and talking to Home Assistant and Shelly.

#include <string>

#include "config.hpp"
#include "host/fake_network.hpp"
#include "house.hpp"
#include "test.hpp"

using namespace home;

namespace {

constexpr const char* kConfig = R"(# Stubn Home
[wifi]
ssid = Stube
password = geheim#1

[homeassistant]
url = http://192.168.1.10:8123/
token = abc.def

[device]
name = Stubenlicht
room = Stube
entity = light.stube

[device]
entity = sensor.temperatur

[device]
name = Gartenfest
entity = scene.gartenfest

[device]
name = Kaffee
shelly = 192.168.1.40
switch = 1
password = bohne
)";

int run(House& house, int frames) {
    int changes = 0;
    for (int i = 0; i < frames; ++i) changes += house.update() ? 1 : 0;
    return changes;
}

/// Home Assistant: a light that toggles, a sensor and a scene.
struct FakeHa {
    bool lightOn = false;
    int brightness = 255;
    std::string token = "abc.def";
    int sceneRuns = 0;

    std::string operator()(const std::string& req) {
        if (req.find("Authorization: Bearer " + token + "\r\n") == std::string::npos) {
            return jsonResponse(401, "{\"message\":\"Invalid authentication\"}");
        }
        if (req.rfind("GET /api/states/light.stube ", 0) == 0) {
            return jsonResponse(
                200, std::string("{\"entity_id\":\"light.stube\",\"state\":\"") +
                         (lightOn ? "on" : "off") +
                         "\",\"attributes\":{\"friendly_name\":\"Decke\"" +
                         (lightOn ? ",\"brightness\":" + std::to_string(brightness) : "") + "}}");
        }
        if (req.rfind("GET /api/states/sensor.temperatur ", 0) == 0) {
            return jsonResponse(
                200,
                "{\"state\":\"21.5\",\"attributes\":{\"friendly_name\":\"Temperatur "
                "Stube\",\"unit_of_measurement\":\"\\u00b0C\"}}");
        }
        if (req.rfind("GET /api/states/scene.gartenfest ", 0) == 0) {
            return jsonResponse(200, "{\"state\":\"2026-12-07T10:00:00+00:00\",\"attributes\":{}}");
        }
        if (req.rfind("POST /api/services/light/turn_on ", 0) == 0) {
            lightOn = true;
            const std::size_t b = req.find("\"brightness_pct\":");
            if (b != std::string::npos) brightness = std::stoi(req.substr(b + 17)) * 255 / 100;
            return jsonResponse(200, "[]");
        }
        if (req.rfind("POST /api/services/light/turn_off ", 0) == 0) {
            lightOn = false;
            return jsonResponse(200, "[]");
        }
        if (req.rfind("POST /api/services/scene/turn_on ", 0) == 0) {
            ++sceneRuns;
            return jsonResponse(200, "[]");
        }
        return jsonResponse(404, "{\"message\":\"Entity not found.\"}");
    }
};

/// Shelly Gen2 with a password (digest SHA-256).
struct FakeShelly {
    bool on = false;
    std::string password = "bohne";
    int nonce = 0;

    std::string operator()(const std::string& req) {
        const std::string challenge = "Digest qop=\"auth\", realm=\"shellyplus1-abc\", nonce=\"" +
                                      std::to_string(1000 + nonce) + "\", algorithm=SHA-256";
        const std::size_t a = req.find("Authorization: ");
        if (a == std::string::npos) {
            return jsonResponse(401, "", "WWW-Authenticate: " + challenge + "\r\n");
        }
        // Check the answer by computing it again.
        const std::string line = req.substr(a + 15, req.find("\r\n", a) - a - 15);
        const std::size_t sp = req.find(' ');
        const std::string path = req.substr(sp + 1, req.find(' ', sp + 1) - sp - 1);
        auto field = [&](const std::string& key) {
            const std::size_t k = line.find(key + "=");
            std::size_t s = k + key.size() + 1;
            if (line[s] == '"') return line.substr(s + 1, line.find('"', s + 1) - s - 1);
            return line.substr(s, line.find(',', s) - s);
        };
        const DigestChallenge ch = parseDigestChallenge(challenge);
        const std::string expect =
            digestAuthorization(ch, "admin", password, "GET", path, field("cnonce"),
                                static_cast<std::uint32_t>(std::stoul(field("nc"), nullptr, 16)));
        if (line != expect) return jsonResponse(401, "", "WWW-Authenticate: " + challenge + "\r\n");
        if (path.rfind("/rpc/Switch.Set?id=1&on=", 0) == 0) {
            const bool was = on;
            on = path.find("on=true") != std::string::npos;
            return jsonResponse(200, std::string("{\"was_on\":") + (was ? "true" : "false") + "}");
        }
        if (path == "/rpc/Switch.GetStatus?id=1") {
            return jsonResponse(200, std::string("{\"id\":1,\"source\":\"HTTP\",\"output\":") +
                                         (on ? "true" : "false") + ",\"apower\":" +
                                         (on ? "1250.4" : "0.0") + ",\"voltage\":231.2}");
        }
        return jsonResponse(404, "");
    }
};

}  // namespace

TEST(config_reads_sections_and_devices) {
    const Config cfg = parseConfig(kConfig);
    CHECK(cfg.issues.empty());
    CHECK_EQ(cfg.wifiSsid, std::string("Stube"));
    CHECK_EQ(cfg.wifiPassword, std::string("geheim#1"));
    CHECK_EQ(cfg.server.host, std::string("192.168.1.10"));
    CHECK_EQ(cfg.server.port, 8123);
    CHECK_EQ(cfg.token, std::string("abc.def"));
    CHECK_EQ(cfg.devices.size(), 4u);
    CHECK(cfg.devices[0].kind == Kind::Light);
    CHECK_EQ(cfg.devices[0].room, std::string("Stube"));
    CHECK(cfg.devices[1].kind == Kind::Sensor);
    CHECK(cfg.devices[2].kind == Kind::Action);
    CHECK(cfg.devices[3].backend == Backend::Shelly);
    CHECK_EQ(cfg.devices[3].channel, 1);
    CHECK_EQ(cfg.devices[3].port, 80);
}

TEST(config_reports_problems_with_lines) {
    const Config cfg = parseConfig(
        "[homeassistant]\nurl = https://ha.example.org\ntoken = x\n[garage]\nfoo = 1\n"
        "[device]\nname = Leer\n[device]\nentity = light.a\nbogus = 2\n[device]\nshelly = "
        "10.0.0.5:99999\n"
        "[device]\nshelly = 10.0.0.6\nswitch = x\n");
    auto has = [&](ConfigProblem p, int line) {
        for (const ConfigIssue& i : cfg.issues) {
            if (i.problem == p && i.line == line) return true;
        }
        return false;
    };
    CHECK(has(ConfigProblem::NotHttp, 2));
    CHECK(has(ConfigProblem::UnknownSection, 4));
    CHECK(has(ConfigProblem::NoEntity, 6));
    CHECK(has(ConfigProblem::NoServer, 8));  // the https server was refused
    CHECK(has(ConfigProblem::UnknownKey, 10));
    CHECK(has(ConfigProblem::BadAddress, 12));
    CHECK(has(ConfigProblem::BadNumber, 15));
    CHECK_EQ(cfg.devices.size(), 1u);  // only the last Shelly is usable
    Endpoint e;
    ConfigProblem p = ConfigProblem::None;
    CHECK(parseAddress("homeassistant.local", 8123, e, p) && e.port == 8123);
    CHECK(!parseAddress("http://a/b", 80, e, p));
    CHECK(!parseAddress("bad host", 80, e, p));
}

TEST(home_assistant_states_and_commands) {
    FakeNetwork net;
    FakeHa ha;
    FakeShelly shelly;
    net.servers["192.168.1.10:8123"] = [&](const std::string& r) { return ha(r); };
    net.servers["192.168.1.40:80"] = [&](const std::string& r) { return shelly(r); };
    House house(parseConfig(kConfig), net);
    run(house, 200);
    CHECK(house.state(0).status == Status::Ok);
    CHECK(!house.state(0).on);
    CHECK_EQ(house.displayName(0), std::string("Stubenlicht"));
    CHECK_EQ(house.displayName(1), std::string("Temperatur Stube"));  // friendly name
    CHECK_EQ(house.state(1).value, std::string("21.5"));
    CHECK_EQ(house.state(1).unit, std::string("\xC2\xB0"
                                              "C"));

    // Toggle: shown at once, sent, then confirmed by a refresh.
    CHECK(house.activate(0));
    CHECK(house.state(0).on);
    CHECK(house.state(0).busy);
    run(house, 60);
    CHECK(ha.lightOn);
    CHECK(house.state(0).on);
    CHECK(!house.state(0).busy);
    CHECK_EQ(house.state(0).brightness, 100);
    const std::string& post = net.requests[net.requests.size() - 2];
    CHECK(post.find("{\"entity_id\":\"light.stube\"}") != std::string::npos);

    CHECK(house.dim(0, -50));
    run(house, 60);
    CHECK_EQ(ha.brightness, 127);
    CHECK_EQ(house.state(0).brightness, 50);

    CHECK(house.activate(2));  // scene
    run(house, 60);
    CHECK_EQ(ha.sceneRuns, 1);
    CHECK(!house.activate(1));  // sensors do nothing
    CHECK(!house.dim(1, 10));
    CHECK_EQ(net.openConnections(), 0);
}

TEST(shelly_with_digest_password) {
    FakeNetwork net;
    FakeShelly shelly;
    net.servers["192.168.1.40:80"] = [&](const std::string& r) { return shelly(r); };
    Config cfg = parseConfig(
        "[device]\nname = Kaffee\nshelly = 192.168.1.40\nswitch = 1\npassword = bohne\n");
    House house(cfg, net);
    run(house, 60);
    CHECK(house.state(0).status == Status::Ok);
    CHECK(!house.state(0).on);
    house.activate(0);
    run(house, 60);
    CHECK(shelly.on);
    CHECK(house.state(0).on);
    CHECK_EQ(house.state(0).value, std::string("1250.4"));
    CHECK_EQ(house.state(0).unit, std::string("W"));

    // Wrong password: the device says so.
    cfg.devices[0].password = "falsch";
    House wrong(cfg, net);
    run(wrong, 60);
    CHECK(wrong.state(0).status == Status::Unauthorized);
}

TEST(errors_are_shown_per_device) {
    FakeNetwork net;
    FakeHa ha;
    ha.token = "other";
    net.servers["192.168.1.10:8123"] = [&](const std::string& r) { return ha(r); };
    Config cfg = parseConfig(
        "[homeassistant]\nurl = 192.168.1.10\ntoken = abc.def\n[device]\nentity = light.stube\n");
    House bad(cfg, net);
    run(bad, 60);
    CHECK(bad.state(0).status == Status::Unauthorized);

    ha.token = "abc.def";
    cfg.devices[0].entity = "light.keller";
    House missing(cfg, net);
    run(missing, 60);
    CHECK(missing.state(0).status == Status::NotFound);

    cfg.server.host = "192.168.1.99";  // nobody there
    House offline(cfg, net);
    run(offline, 2 * HttpClient::kTimeoutFrames);
    CHECK(offline.state(0).status == Status::Unreachable);
    CHECK(net.openConnections() <= 1);  // at most the next poll, nothing leaked
}

TEST(polling_refreshes_every_device_in_turn) {
    FakeNetwork net;
    FakeHa ha;
    FakeShelly shelly;
    net.servers["192.168.1.10:8123"] = [&](const std::string& r) { return ha(r); };
    net.servers["192.168.1.40:80"] = [&](const std::string& r) { return shelly(r); };
    House house(parseConfig(kConfig), net);
    run(house, 200);
    const std::size_t before = net.requests.size();
    ha.lightOn = true;  // switched elsewhere
    run(house, 4 * house.pollGap() + 60);
    CHECK(net.requests.size() >= before + 4);
    CHECK(house.state(0).on);
}

TEST_MAIN()
