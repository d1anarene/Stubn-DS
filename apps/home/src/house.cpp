#include "house.hpp"

#include "json.hpp"

namespace home {

namespace {

std::string serviceFor(const Device& d, bool on) {
    if (d.domain == "button") return "button/press";
    if (d.domain == "scene" || d.domain == "script") return d.domain + "/turn_on";
    return d.domain + (on ? "/turn_on" : "/turn_off");
}

}  // namespace

House::House(Config config, Network& net)
    : config_(std::move(config)),
      net_(net),
      client_(net),
      states_(config_.devices.size()),
      challenges_(config_.devices.size()),
      nonceCount_(config_.devices.size(), 0) {
    refreshAll();
}

int House::pollGap() const {
    // Every device about every 10 seconds, but never more than 3 requests a
    // second.
    const int n = count() > 0 ? count() : 1;
    const int gap = 600 / n;
    return gap < 20 ? 20 : gap;
}

std::string House::displayName(int i) const {
    const Device& d = device(i);
    if (!d.name.empty()) return d.name;
    const DeviceState& s = state(i);
    if (!s.friendly.empty()) return s.friendly;
    return d.backend == Backend::Shelly ? d.host : d.entity;
}

void House::queue(const Job& job, bool urgent) {
    // A newer command for the same device replaces an older one.
    for (Job& j : jobs_) {
        if (j.device == job.device &&
            (j.op == job.op || (j.op != Op::Refresh && job.op != Op::Refresh))) {
            j = job;
            return;
        }
    }
    if (urgent) {
        jobs_.insert(jobs_.begin(), job);
    } else {
        jobs_.push_back(job);
    }
    states_[static_cast<std::size_t>(job.device)].busy =
        job.op != Op::Refresh || states_[static_cast<std::size_t>(job.device)].busy;
}

void House::refreshAll() {
    for (int i = 0; i < count(); ++i) queue({i, Op::Refresh, 0, 0}, false);
    pollTimer_ = 0;
}

bool House::activate(int i) {
    if (i < 0 || i >= count()) return false;
    const Device& d = device(i);
    DeviceState& s = states_[static_cast<std::size_t>(i)];
    switch (d.kind) {
        case Kind::Sensor:
            return false;
        case Kind::Action:
            queue({i, Op::Run, 0, 0}, true);
            break;
        case Kind::Switch:
        case Kind::Light:
            queue({i, s.on ? Op::TurnOff : Op::TurnOn, 0, 0}, true);
            s.on = !s.on;  // show the new state at once; the refresh confirms it
            if (!s.on) s.brightness = -1;
            break;
    }
    s.busy = true;
    return true;
}

bool House::dim(int i, int deltaPercent) {
    if (i < 0 || i >= count() || device(i).kind != Kind::Light ||
        device(i).backend != Backend::HomeAssistant) {
        return false;
    }
    DeviceState& s = states_[static_cast<std::size_t>(i)];
    int level = (s.on && s.brightness >= 0 ? s.brightness : 0) + deltaPercent;
    level = level < 1 ? 1 : (level > 100 ? 100 : level);
    s.on = true;
    s.brightness = level;
    s.busy = true;
    queue({i, Op::Brightness, level, 0}, true);
    return true;
}

http::Request House::request(const Job& job) {
    const Device& d = device(job.device);
    http::Request r;
    if (d.backend == Backend::HomeAssistant) {
        r.host = config_.server.host;
        r.port = config_.server.port;
        r.authorization = "Bearer " + config_.token;
        if (job.op == Op::Refresh) {
            r.path = "/api/states/" + d.entity;
        } else {
            r.method = "POST";
            r.path = "/api/services/" + serviceFor(d, job.op != Op::TurnOff);
            r.body = "{\"entity_id\":" + json::quote(d.entity);
            if (job.op == Op::Brightness) {
                r.path = "/api/services/light/turn_on";
                r.body += ",\"brightness_pct\":" + std::to_string(job.value);
            }
            r.body += "}";
        }
        return r;
    }
    r.host = d.host;
    r.port = d.port;
    const std::string id = std::to_string(d.channel);
    r.path = job.op == Op::Refresh
                 ? "/rpc/Switch.GetStatus?id=" + id
                 : "/rpc/Switch.Set?id=" + id + (job.op == Op::TurnOff ? "&on=false" : "&on=true");
    const DigestChallenge& ch = challenges_[static_cast<std::size_t>(job.device)];
    if (ch.valid()) {
        // xorshift32 for the client nonce.
        random_ ^= random_ << 13;
        random_ ^= random_ >> 17;
        random_ ^= random_ << 5;
        std::uint32_t& nc = nonceCount_[static_cast<std::size_t>(job.device)];
        r.authorization = digestAuthorization(ch, "admin", d.password, r.method, r.path,
                                              std::to_string(random_), ++nc);
    }
    return r;
}

void House::send(const Job& job) {
    current_ = job;
    client_.start(request(job), job.device);
}

void House::applyState(int i, const std::string& body) {
    DeviceState& s = states_[static_cast<std::size_t>(i)];
    const Device& d = device(i);
    s.status = Status::Ok;
    if (d.backend == Backend::Shelly) {
        if (const auto on = json::boolean(body, "output")) s.on = *on;
        s.unit.clear();
        s.value.clear();
        if (const auto w = json::number(body, "apower")) {
            s.value = *w;
            s.unit = "W";
        }
        return;
    }
    const std::string state = json::string(body, "state").value_or("");
    if (const auto name = json::string(body, "attributes.friendly_name")) s.friendly = *name;
    s.unit = json::string(body, "attributes.unit_of_measurement").value_or("");
    if (state == "unavailable" || state == "unknown") {
        s.status = Status::Unavailable;
        s.value.clear();
        return;
    }
    s.on = state == "on";
    s.value = state;
    s.brightness = -1;
    if (d.kind == Kind::Light && s.on) {
        if (const auto b = json::integer(body, "attributes.brightness")) {
            int pct = (*b * 100 + 127) / 255;
            s.brightness = pct < 1 ? 1 : (pct > 100 ? 100 : pct);
        }
    }
}

bool House::handle(const HttpClient::Result& res) {
    const int i = current_.device;
    DeviceState& s = states_[static_cast<std::size_t>(i)];
    const Device& d = device(i);
    if (res.error != HttpClient::Error::None) {
        s.status = Status::Unreachable;
        s.busy = false;
        return true;
    }
    if (res.status == 401 && d.backend == Backend::Shelly && current_.attempt == 0) {
        // Shelly with a password: answer the digest challenge once.
        const DigestChallenge ch = parseDigestChallenge(res.challenge);
        if (ch.valid() && !d.password.empty()) {
            challenges_[static_cast<std::size_t>(i)] = ch;
            nonceCount_[static_cast<std::size_t>(i)] = 0;
            Job retry = current_;
            retry.attempt = 1;
            send(retry);
            return false;
        }
    }
    bool more = false;
    for (const Job& j : jobs_) more = more || j.device == i;
    s.busy = more;
    if (res.status == 401 || res.status == 403) {
        s.status = Status::Unauthorized;
    } else if (res.status == 404) {
        s.status = Status::NotFound;
    } else if (res.status < 200 || res.status >= 300) {
        s.status = Status::Failed;
    } else if (current_.op == Op::Refresh) {
        applyState(i, res.body);
    } else {
        // Command accepted: read the real state back right away.
        s.status = Status::Ok;
        queue({i, Op::Refresh, 0, 0}, true);
        s.busy = true;
    }
    return true;
}

bool House::update() {
    bool changed = false;
    HttpClient::Result res;
    if (client_.busy() && client_.update(res)) changed = handle(res) || changed;
    if (!client_.busy()) {
        if (jobs_.empty() && count() > 0 && ++pollTimer_ >= pollGap()) {
            pollTimer_ = 0;
            queue({nextPoll_, Op::Refresh, 0, 0}, false);
            nextPoll_ = (nextPoll_ + 1) % count();
        }
        if (!jobs_.empty()) {
            const Job job = jobs_.front();
            jobs_.erase(jobs_.begin());
            send(job);
        }
    }
    return changed;
}

}  // namespace home
