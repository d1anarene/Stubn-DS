// Kortnen DS — Nintendo DS entry point. All game/UI logic lives in the
// platform-independent `kortnen::App`; this file only wires it to hardware.

#include <fat.h>
#include <nds.h>
#include <time.h>

#include "app.hpp"
#include "nds/sound_nds.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"
#include "stubn/nds/radio.hpp"
#include "wattn/net.hpp"

int main() {
    // Show a register dump instead of a frozen screen if something crashes.
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    // Settings live on the card the ROM runs from (DLDI). Without a card
    // filesystem the game still runs, it just doesn't remember anything.
    const bool haveFs = fatInitDefault();
    kortnen::SettingsFile settingsFile("/data/kortnen/settings.dat");
    kortnen::SaveFile saveFile("/data/kortnen/wattn.sav");

    kortnen::initNdsSound();
    static_assert(kortnen::wattn::net::kClientPacketSize == stubn::nds::NdsRadio::kReplyBytes);
    stubn::nds::NdsRadio radio("KortnenDS", kortnen::wattn::net::kGameId,
                               kortnen::wattn::net::kHostPacketSize);
    kortnen::App::Services services;
    services.radio = &radio;
    services.settings = haveFs ? &settingsFile : nullptr;
    services.save = haveFs ? &saveFile : nullptr;
    services.firmwareName = radio.playerName();
    kortnen::App app(services);
    // The DS has no random number generator. Multiplayer randomness comes
    // from the clock, the console's identity, input timing (in App) and the
    // noisy raw readings of the touch screen.
    app.mixEntropy(static_cast<std::uint32_t>(time(nullptr)));
    app.mixEntropy(radio.token());

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        // Upload the frame finished during the previous iteration while the
        // LCDs are in vertical blank, then compute the next one.
        display.present();
        // Screen changes fade in through the hardware master brightness.
        setBrightness(3, -app.fadeLevel());

        const stubn::ui::InputFrame frame = input.read();
        if (frame.touching) {
            touchPosition raw;
            touchRead(&raw);
            app.mixEntropy(static_cast<std::uint32_t>(raw.rawx) |
                           (static_cast<std::uint32_t>(raw.rawy) << 16));
            app.mixEntropy(static_cast<std::uint32_t>(raw.z1) |
                           (static_cast<std::uint32_t>(raw.z2) << 16));
        }
        kortnen::Redraw redraw = app.update(frame);
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
