// Stubn Code — Nintendo DS entry point. Editor and interpreter live in the
// platform-independent `scode::App`; this file only wires it to hardware.

#include <fat.h>
#include <nds.h>

#include "app.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"

int main() {
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    // Programs live on the card the ROM runs from (DLDI); without a card
    // filesystem nothing is saved.
    const bool haveFs = fatInitDefault();
    scode::App app(haveFs ? "/data/stubn-code" : "");

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        display.present();
        const scode::Redraw redraw = app.update(input.read());
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
