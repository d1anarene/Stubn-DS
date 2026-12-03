// Raafn DS — Nintendo DS entry point. All game logic lives in the
// platform-independent `raafn::App`; this file only wires it to hardware.

#include <nds.h>

#include "app.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"

int main() {
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    raafn::App app;

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        // Upload the frame finished during the previous iteration, then
        // compute the next one.
        display.present();
        raafn::Redraw redraw = app.update(input.read());
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
