// Kortnen DS — Nintendo DS entry point. All game/UI logic lives in the
// platform-independent `kortnen::App`; this file only wires it to hardware.

#include <nds.h>

#include "app.hpp"
#include "nds/radio_nds.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"

int main() {
    // Show a register dump instead of a frozen screen if something crashes.
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    kortnen::NdsRadio radio;
    kortnen::App app(&radio);

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        // Upload the frame finished during the previous iteration while the
        // LCDs are in vertical blank, then compute the next one.
        display.present();

        kortnen::Redraw redraw = app.update(input.read());
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
