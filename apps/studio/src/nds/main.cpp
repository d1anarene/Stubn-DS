// Stubn Studio — Nintendo DS entry point. Sequencer, mixer and screens are
// platform independent; this file only wires them to hardware.

#include <fat.h>
#include <nds.h>

#include "app.hpp"
#include "audio_nds.hpp"
#include "stubn/nds/display.hpp"
#include "stubn/nds/input.hpp"

int main() {
    defaultExceptionHandler();

    static stubn::nds::Display display;
    static stubn::nds::InputReader input;
    // Song and recordings live on the card the ROM runs from (DLDI).
    const bool haveFs = fatInitDefault();
    static studio::NdsAudio audio;
    static studio::Engine engine;
    static studio::App app(engine, audio, haveFs ? "/data/stubn-studio" : "");
    if (!audio.begin(engine)) libndsCrash("Sound did not start");

    app.draw(display.top(), display.bottom(), {true, true});
    display.invalidateAll();

    while (true) {
        swiWaitForVBlank();
        display.present();
        const studio::Redraw redraw = app.update(input.read());
        if (redraw.any()) {
            app.draw(display.top(), display.bottom(), redraw);
            display.invalidate(redraw.top, redraw.bottom);
        }
    }
}
