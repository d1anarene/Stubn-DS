// Raafn DS — Nintendo DS entry point. All game logic lives in the
// platform-independent `raafn::App`; this file only wires it to hardware.

#include <fat.h>
#include <nds.h>

#include <cstdint>

#include "app.hpp"
#include "nds/sound_nds.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"
#include "stubn/nds/radio.hpp"

namespace {

// Counts screen refreshes, so the fight runs at 60 steps per second even
// when drawing a frame takes longer than one refresh.
volatile std::uint32_t gRefreshes = 0;
void onVBlank() {
    gRefreshes = gRefreshes + 1;
}

/// The same buttons still held, without new presses or releases.
stubn::ui::InputFrame heldOnly(const stubn::ui::InputFrame& in) {
    stubn::ui::InputFrame f;
    f.held = in.held;
    f.touching = in.touching;
    f.touch = in.touch;
    return f;
}

}  // namespace

int main() {
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    // Settings live on the card the ROM runs from (DLDI); without a card
    // filesystem the game runs and just doesn't remember anything.
    const bool haveFs = fatInitDefault();
    raafn::initNdsSound();
    static_assert(raafn::Wireless::kBytes == stubn::nds::NdsRadio::kReplyBytes);
    stubn::nds::NdsRadio radio("RaafnDS", raafn::Wireless::kGameId, raafn::Wireless::kBytes);
    raafn::App app(haveFs ? "/data/raafn/settings.dat" : "", &radio);

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    irqSet(IRQ_VBLANK, onVBlank);
    irqEnable(IRQ_VBLANK);
    std::uint32_t stepped = gRefreshes;

    while (true) {
        swiWaitForVBlank();
        // Upload the frame finished during the previous iteration, then
        // compute the next one.
        display.present();
        // Catch up on refreshes missed while drawing (at most 4, so a long
        // stall never fast-forwards the fight).
        const std::uint32_t now = gRefreshes;
        std::uint32_t steps = now - stepped;
        stepped = now;
        if (steps < 1) steps = 1;
        if (steps > 4) steps = 4;
        const stubn::ui::InputFrame in = input.read();
        raafn::Redraw redraw = app.update(in);
        for (std::uint32_t i = 1; i < steps; ++i) {
            const raafn::Redraw more = app.update(heldOnly(in));
            redraw.top |= more.top;
            redraw.bottom |= more.bottom;
        }
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
