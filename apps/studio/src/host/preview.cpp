// studio-preview: renders Stubn Studio's screens to PNG and its sound to WAV,
// by feeding scripted input into the same code that runs on the console.
//
// Usage: studio-preview <output-dir> [scale]

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "app.hpp"
#include "fake_audio.hpp"
#include "stubn/gfx/png.hpp"

namespace {

using stubn::gfx::Canvas;
using stubn::gfx::Color;
using stubn::gfx::kScreenHeight;
using stubn::gfx::kScreenWidth;
namespace ui = stubn::ui;

constexpr int kHinge = 12;

struct Console {
    std::vector<Color> top = std::vector<Color>(kScreenWidth * kScreenHeight);
    std::vector<Color> bottom = std::vector<Color>(kScreenWidth * kScreenHeight);
    Canvas topCanvas{top.data(), kScreenWidth, kScreenHeight};
    Canvas bottomCanvas{bottom.data(), kScreenWidth, kScreenHeight};
    std::unique_ptr<studio::Engine> engine = std::make_unique<studio::Engine>();
    std::unique_ptr<studio::App> app;
    std::unique_ptr<studio::FakeAudio> audio;
    ui::InputTracker tracker;

    explicit Console(const std::string& dir) {
        audio = std::make_unique<studio::FakeAudio>(*engine);
        app = std::make_unique<studio::App>(*engine, *audio, dir);
        app->draw(topCanvas, bottomCanvas, {true, true});
    }
    void frame(std::uint32_t held = 0) {
        audio->videoFrame();
        const studio::Redraw r = app->update(tracker.next(held, false));
        app->draw(topCanvas, bottomCanvas, r);
    }
    void frames(int n) {
        for (int i = 0; i < n; ++i) frame();
    }
    void press(std::uint32_t button) { frame(button), frame(); }

    bool save(const std::string& path, int scale) {
        std::vector<Color> both(kScreenWidth * (2 * kScreenHeight + kHinge),
                                stubn::gfx::hex(0x1A1A1A));
        for (int y = 0; y < kScreenHeight; ++y) {
            for (int x = 0; x < kScreenWidth; ++x) {
                both[y * kScreenWidth + x] = top[y * kScreenWidth + x];
                both[(y + kScreenHeight + kHinge) * kScreenWidth + x] =
                    bottom[y * kScreenWidth + x];
            }
        }
        Canvas c(both.data(), kScreenWidth, 2 * kScreenHeight + kHinge);
        const bool ok = stubn::gfx::writePng(path, c, scale);
        std::printf("%s %s\n", ok ? "wrote" : "FAILED", path.c_str());
        return ok;
    }
};

/// A made-up voice: a buzzing tone with syllables, over some hiss.
std::int16_t voice(std::uint32_t frame) {
    const auto period = static_cast<std::int32_t>(frame % 150);
    const auto syllable = static_cast<std::int32_t>(frame % 9000);
    const std::int32_t loud = syllable < 6000 ? 6000 - syllable : 0;
    return static_cast<std::int16_t>((period - 75) * loud / 60);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <output-dir> [scale]\n", argv[0]);
        return 2;
    }
    const std::string dir = argv[1];
    const int scale = argc > 2 ? std::atoi(argv[2]) : 1;
    bool ok = true;
    const std::string data = dir + "/studio-data";
    std::filesystem::remove_all(data);
    Console c(data);
    c.audio->room = voice;

    // The demo groove, on the bass track.
    c.press(ui::kButtonStart);
    for (int i = 0; i < 4; ++i) c.press(ui::kButtonR);
    c.frames(95);
    ok &= c.save(dir + "/studio-beat.png", scale);
    c.frames(250);
    c.press(ui::kButtonStart);

    // The song, from its third bar.
    c.press(ui::kButtonSelect);
    c.press(ui::kButtonRight);
    c.press(ui::kButtonRight);
    c.press(ui::kButtonStart);
    c.frames(330);
    ok &= c.save(dir + "/studio-song.png", scale);
    c.press(ui::kButtonStart);

    // Sampling.
    c.press(ui::kButtonSelect);
    c.press(ui::kButtonX);
    c.frames(90);
    ok &= c.save(dir + "/studio-sampling.png", scale);
    c.press(ui::kButtonX);
    c.press(ui::kButtonA);
    c.frames(20);
    ok &= c.save(dir + "/studio-sample.png", scale);
    c.frames(60);

    // A vocal take over the beat, then listening to it.
    c.press(ui::kButtonSelect);
    c.press(ui::kButtonX);
    c.frames(80);
    ok &= c.save(dir + "/studio-countin.png", scale);
    c.frames(280);
    ok &= c.save(dir + "/studio-recording.png", scale);
    c.press(ui::kButtonX);
    c.press(ui::kButtonStart);
    c.frames(180);
    ok &= c.save(dir + "/studio-vocal.png", scale);
    c.press(ui::kButtonStart);

    c.press(ui::kButtonSelect);
    ok &= c.save(dir + "/studio-setup.png", scale);

    // Everything that came out of the speakers, as stereo WAV.
    const std::vector<std::int16_t>& pcm = c.audio->output;
    const auto bytes = static_cast<std::uint32_t>(pcm.size() * 2);
    const std::uint32_t header[] = {0x46464952,
                                    36 + bytes,
                                    0x45564157,
                                    0x20746D66,
                                    16,
                                    0x00020001,
                                    studio::kOutputRate,
                                    studio::kOutputRate * 4,
                                    0x00100004,
                                    0x61746164,
                                    bytes};
    const std::string wav = dir + "/studio-session.wav";
    std::FILE* f = std::fopen(wav.c_str(), "wb");
    ok &= f && std::fwrite(header, 4, 11, f) == 11 &&
          std::fwrite(pcm.data(), 2, pcm.size(), f) == pcm.size();
    if (f) std::fclose(f);
    std::printf("wrote %s\n", wav.c_str());
    return ok ? 0 : 1;
}
