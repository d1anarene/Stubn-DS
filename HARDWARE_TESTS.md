# Hardware tests

Checks that need a real console. Available hardware: 2× Nintendo DSi, 2× DSpico.
Record results as `✅ / ❌ — console, cartridge, ROM version, date, notes`.

## Pending

### HW-1 — Kortnen DS boots on DSi via DSpico (v0.1.0)
1. Copy `kortnen.nds` to the DSpico microSD card, launch it from the menu.
2. Expect: title screen on top (logo, suits, plaque "Stubn DS · v0.1.0"), menu
   on the touchscreen within ~1 s, no garbage or flicker.
- Result: _not yet tested_

### HW-2 — Touch and button input (v0.1.0)
1. Tap each menu button with the stylus: it sinks while held and activates on
   release; sliding off before release cancels.
2. D-pad Up/Down moves the brass focus ring (holding repeats); A activates;
   B leaves the Info/Wattn pages.
3. Check that tap positions match the drawn buttons (touch calibration).
- Result: _not yet tested_

### HW-3 — Colors and readability on DSi LCDs (v0.1.0)
1. Compare the screens with `docs/images/kortnen-title.png`. Note any color
   that looks washed out or too dark, and whether 1× text is readable at
   arm's length.
- Result: _not yet tested_

### HW-4 — No tearing on full redraws (v0.1.0)
1. Hold Down on the title menu to scroll focus quickly; switch languages
   repeatedly (both screens redraw).
2. Expect: no horizontal tear lines or partial frames.
- Result: _not yet tested_

### HW-5 — Lid sleep (v0.1.0)
1. Close the lid on the title screen, wait 10 s, open it.
2. Expect: the console sleeps (power LED changes) and resumes exactly where it was.
- Result: _not yet tested_

### HW-7 — Play a full Wattn match (v0.1.0+)
1. Start "Wattn spielen", play a match to 15 points using only buttons, then
   another using only the stylus.
2. Expect: smooth CPU pacing (~0.5 s per move), tricks stay visible ~1 s,
   no stutter when both screens redraw, cards readable on the DSi LCD.
3. Note how long a match takes and any rule that feels wrong to a local player
   (see open questions in docs/games/wattn-rules.md).
- Result: _not yet tested_

### HW-6 — Original DS / DS Lite (when available)
Repeat HW-1 to HW-4 on a DS or DS Lite if one becomes available.
- Result: _no hardware available_

## Completed

_None yet._
