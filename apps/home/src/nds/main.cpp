// Stubn Home — Nintendo DS entry point. Screens and device logic live in the
// platform-independent `home::App`; this file only wires it to hardware.

#include <fat.h>
#include <nds.h>

#include "app.hpp"
#include "network_nds.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"

int main() {
    defaultExceptionHandler();

    stubn::nds::Display display;
    stubn::nds::InputReader input;
    // home.cfg and settings live on the card the ROM runs from (DLDI).
    const bool haveFs = fatInitDefault();
    home::NdsNetwork net;
    home::App app(net, haveFs ? "/data/stubn-home" : "");

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        display.present();
        const home::Redraw redraw = app.update(input.read());
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
