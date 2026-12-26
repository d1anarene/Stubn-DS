# Hardware tests

Checks that need a real console. Available hardware: 2× Nintendo DSi, 2× DSpico.
Record results as `✅ / ❌ — console, cartridge, ROM version, date, notes`.

## Raafn emulator checks

DeSmuME (py-desmume 0.0.9, interpreter), Raafn 0.9.0 Story build.
The ROM booted and accepted D-pad and A input through the first Story fight.
Stylus input returned to the title, entered Training and activated Ötzi’s
two specials and Super. Dolasilla’s shield stayed up with Down held and
after release, then expired. Console performance, audio and physical
touch accuracy remain pending.

Two linked melonDS 1.1 instances running the same Raafn ROM passed discovery,
joining, two rounds and a rematch. Both displayed the same health after
repeated kicks and showed the correct win and loss screens.
Physical radio range and input latency remain unverified.

## Pending

### HW-23 — Alpenglow screens and calls (Wattn protocol 3)
1. Use matching ROMs on both consoles. Take turns as dealer and Vorhand.
2. Select a card with the D-pad and A, then try two taps on another deal.
   Check that two cards with the same rank remain distinguishable.
3. Each caller should see the exact opposite card before the lead. Check
   that partners see no card in open or blind play. Verify all five remain.
4. Confirm opponents on the left and local scores on the right on both systems.
5. Check menu focus, editor contrast, light controls and arena readability.
- Result pending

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

### HW-8 — Wireless lobby between two DSi (v0.1.0+)
1. Console A: Mehrspieler → Spiel eröffnen → Zu zweit miteinander.
2. Console B: Mehrspieler → Spiel beitreten. Expect A's table in the list
   within a few seconds (name = A's firmware user name, "1/2").
3. B joins; A's lobby shows "Spieler 3". A presses Starten.
4. Expect both consoles on the table within ~1 s; B sits opposite A.
- Result: _not yet tested_

### HW-9 — Wireless match, all modes (v0.1.0+)
1. Play a complete match in "Zu zweit miteinander" and one in
   "Zu zweit gegeneinander" between the two DSi.
2. Expect identical scores on both consoles at every hand, no stalls longer
   than CPU thinking time, actions of the other player appear within ~0.5 s.
3. Walk apart until the link drops: the host should give the seat to a CPU
   after ~3 s; the guest should return to the menu with "Verbindung verloren".
4. "Zu viert" needs four consoles (2× DSi available) — test in melonDS with
   four instances (System → Multiplayer) until more hardware is available.
- Result: _not yet tested_

### HW-10 — Language is remembered (v0.1.0+)
1. On the DSpico, switch the language to Italiano, power off, start again.
2. Expect: Italian on start; `/data/kortnen/settings.dat` (8 bytes) on the card.
3. In melonDS without an SD image: the game must still start (nothing saved).
- Result: _not yet tested_

### HW-11 — Sound (v0.1.0+)
1. Play a hand with the volume at about half.
2. Expect: soft thump per card, swish when a trick is collected, double knock
   on a raise, bell on your turn, jingle at the end of a hand, ticks on buttons.
   Nothing harsh or clipped; nothing louder than the DS menu sounds.
- Result: _not yet tested_

### HW-16 — Music and navigation sounds (both games)
1. Kortnen: the menu tune plays from boot and loops without a gap or click;
   every new match starts a different table tune; leaving the match returns
   to the menu tune.
2. Moving through menus with the D-pad clicks; B to go back plays a lower
   blip. Sounds and music together never crackle or drop notes (Maxmod
   channels: music uses 8, effects get the rest).
3. Settings → Musik and Geräusche go from "aus" to 10 / 10 in steps
   (left/right, A, or tapping the left/right half). Each step is audibly
   quieter or louder; "aus" stops the music at once; the levels stay after a
   restart. Raafn's title has the same with "-" and "+" on the buttons.
4. Raafn: the menu tune loops on the title; a duel starts a fight tune, which
   ends after about two minutes and the next one follows; each duel starts
   with a different tune. Hits, kicks, blocks, K.O., round start and the
   duel result have their sounds. The title's Musik/Geräusche buttons work by
   buttons and touch.
5. Raafn: the fight runs at full speed (a 45-second round takes 45 seconds
   on a stopwatch), also while music plays.
- Result: _not yet tested_

### HW-12 — "Watten lernen" and beginner help (v0.1.0+)
1. Title → Watten lernen. Read every message (A or tap), do each requested move
   both ways at least once: tap a card once (it lifts, status says "tap
   again"), tap again to play; or press A.
2. Expect: highlights point at the right plaque/header/card, nothing is cut
   off, the lesson ends with "Partie gewonnen" 5:0 and returns to the menu.
3. Normal game with help on: tips appear once per concept, the star marks the
   recommended choice, SELECT/? opens the explanation on the top screen,
   START shows the card ranking; turning help off in the pause menu removes
   tips and star.
4. Ask a Watten player whether the explanations and the default rules match
   their experience (docs/games/wattn-rules.md).
- Result: _not yet tested_

### HW-13 — Menus, save games and the Tirol deck (v0.2.0+)
1. Start a new game from the Wattn menu with changed setup values; power off,
   power on: the values are kept (`/data/kortnen/settings.dat`).
2. Pause (START) → Save & exit; power off; "Continue" restores the same hand,
   scores and turn. Delete or truncate `wattn.sav` on the SD card: the menu
   shows a notice instead of crashing.
3. Every CPU speed feels right (slow ~1.5 s, normal ~0.8 s, fast ~0.3 s,
   instant); manual trick confirmation waits for A or a tap.
4. On both DSi screens the Tirol deck is crisp and every card (VII–X, U, O,
   K, A, Weli) is recognisable at arm's length; compare backs and tables.
5. Screen fades look smooth (master brightness) and never swallow input.
6. Living figures: Unter/Ober/König in the hand blink and breathe, the
   focused one moves, a played one bows, the trick winner cheers. The game
   stays smooth (no stutter in card flights or menus) with figures on; with
   *Lebende Figuren* off all cards are still. Index and suit symbol never move.
- Result: _not yet tested_

### HW-14 — Raafn DS arena (melonDS is enough to start)
1. `raafn.nds` boots to the title; the banner shows the Ötzi icon and
   "Raafn DS".
2. Training room: walking, punch (A), kick (B) and block (R) react at once;
   the game runs smoothly at 60 frames per second with both fighters on
   screen (no stutter while walking or kicking).
3. The same works with the stylus only (arrow pads held, Schlag/Tritt
   tapped, Block held); START or "Zurück" returns to the title.
4. Hits lower the partner's bar; a K.O. shows "K.O.!" and the partner gets
   up after about 2.5 s.
5. Jump, crouch, low punch and low kick work on buttons and with one stylus.
6. Duel against Laurin through two round wins and start a rematch.
7. The language button cycles all four languages; every text fits.
8. Character select: pick Ötzi and Laurin with the D-pad + A and by touch.
9. Specials: icicle (X) flies and freezes, duck under it; ice axe (↓+X);
   silk thread pulls in; the magic cap hides Laurin and he reappears behind.
   Test both touch buttons at either distance. Hold Down after Dolasilla's
   second special and check her shield persists, then expires.
10. Ultimates: the meter fills while fighting; Y / "Super" with a full
    meter shows the name, then the storm or the glow; no slowdown while the
    effect is drawn. Punch → kick combos show "2 Treffer!".
- Result: _not yet tested_

### HW-15 — Fair-play multiplayer (Wattn protocol 2, two or more consoles)
1. Host and join a table as in the multiplayer tests. "Starten" turns active
   within about a second of everyone joining (keys and random bytes
   exchanged); note any visible hitch when a guest joins (X25519 takes
   longest on the ARM9).
2. Play a match to the end with two and with four consoles. Every guest's
   result screen shows "Ergebnis wird geprüft ..." briefly, then "Ergebnis
   bestätigt"; the host shows the same line once all guests confirmed. Note
   how long the check takes on a guest.
3. Repeat with Blindwatten: guests who are not announcers never see Schlag
   or Trumpf before the hand ends; the announcers do.
4. Two matches in a row on the same consoles give different deals.
5. Switch a guest off mid-match: the others still finish and confirm.
- Result: _not yet tested_

### HW-17 — Stubn Code (melonDS is enough to start)
1. `code.nds` boots into the editor with "Hallo Welt"; the banner shows the
   code icon and "Stubn Code".
2. Type a line by touch and with the D-pad + A; B deletes, Y starts a new
   line (indented after `for`), X / *Aa* gives capitals and `! ? # …`,
   L or R + D-pad moves the cursor.
3. START runs the program; every example in the menu runs (Sterne and
   Steuern until START stops them; Steuern draws with the D-pad).
4. A typo (`prnt`) marks the line red with the message; `print 1 / 0`
   shows the error after the run and *Zurück* jumps to the line.
5. Switch off and on: the program and the language are still there
   (`/data/stubn-code/` on the card).
6. `while 1` with nothing else inside: the console stays responsive and
   START stops it at once.
7. *Hilfe*: leaf through all eight chapters (touch, D-pad, L / R) in every
   language; texts and examples fit; *Ausprobieren* loads and runs the
   example, *Rückgängig* in the menu brings the own program back.
- Result: _not yet tested_

### HW-18 — Raafn wide stage and camera
1. In a duel walk both fighters apart: the camera glides with them and
   stops at the stage edges; neither fighter ever leaves the screen.
2. The scrolling is smooth (no tearing or stutter) on DS Lite and DSi; the
   1.5× fighters look clean and do not shimmer while walking.
3. Icicle, silk thread, ice block and the ultimate storm appear where the
   fighters are, also with the camera at either end of the stage.
- Result: _not yet tested_

### HW-19 — Raafn roster
1. The select grid shows eleven portraits; D-pad (rows and columns) and
   touch (tap to pick, tap again or *Auswählen* to fight) both work.
2. Every legend's two specials and ultimate work against the CPU and in the
   training room; the effects (hail cloud, shield, notes over a dazed
   fighter, mound when burrowed, selfie flash) are drawn in place.
3. Win a duel: the next legend comes, ending with the Tatzelwurm; lose: the
   rematch is against the same legend.
4. No legend is clearly too strong or weak (note which specials feel unfair,
   e.g. throws, dazes).
5. The Raafn ROM loads from the card on DS Lite and DSi without delay.
- Result: _not yet tested_

### HW-21 — Raafn touch controller
1. In a duel, play only with the stylus: the D-pad cross (jump, crouch,
   walk), the round Schlag and Tritt buttons, the low attacks, Spezial 1 and 2,
   Super and Block all react at once and sink while held.
2. Super fills from left to right as the meter charges and turns gold with
   "Super!" when full; each special dims during its cooldown.
   Try both at close range and at a distance. Ötzi should always throw an icicle
   with the first and lunge with the second.
3. With a fingertip instead of the stylus, neighbouring buttons are not
   hit by mistake (note which ones are too close).
- Result: _not yet tested_

### HW-27 — Raafn Story
1. Press Right from Duel and confirm with A. Pick a fighter. Leave the first
   chapter open for ten seconds and check the clock still shows 45.
2. Start the fight by touch. Win two rounds and check the next stage loads
   without flicker. Lose a match and retry the same opponent.
3. Check all six stages at both camera edges. Check the Schlern ending,
   then return to the title and verify the Rosengarten is restored.
4. Pick Tatzelwurm and check the boss wears a different costume.
- Result: _not yet tested_

### HW-28 — Raafn local wireless on two consoles

1. Launch the same `raafn.nds` on both systems without a router. Choose
   Local wireless on each, pick the same fighter and host on one console.
2. On the other, choose Find duel and select the displayed host name.
   Check P1 starts left and P2 starts right in the alternate costume.
3. Try D-pad movement, low attacks, touch specials and blocking on both.
   Compare damage, clock and round wins. Note input delay and audio glitches.
4. Confirm on only one DS and check that it waits. Confirm on the second.
   Finish the match and accept a rematch. Check health and wins reset.
5. Exit on one console. The other should pause and report a lost link after
   about five seconds. Swap host roles and play again without rebooting.

### HW-25 — Raafn summit brawl
1. Play each arena with 3 opponents. Does it stay smooth, also during a Super?
2. Are the small legends and the coloured pointers easy to follow?
3. Jump, jump again, then X: the rescue leap brings you back from the edge.
4. The same with the stylus only.
5. Stand on the cable car: it carries you, and nobody slips through its roof.
6. Leave to the title and start a duel: the usual Rosengarten is back.
- Result pending

### HW-22 — Raafn movement
1. Run and back off with Hofer, Ötzi and Krampus: three clearly different
   speeds, feet do not slide, the backstep is easy to tell from the run and
   from the block. Controls answer at once and do not feel slippery.
2. Hold ▶, press ↑, then B (and A) while flying: the fighter keeps travelling
   until the landing. Repeat with all three pressed at once.
3. Punch and kick out of a run: a short slide, then rest; the run resumes
   while ▶ is still held.
4. The same with the D-pad and the touch pads for jump, punch and kick.
5. Stylus only: hold an arrow, then tap Jump, Schlag or Tritt. The move starts
   out of the run, and a quarter of a second is enough to reach the pad.
   Lifting the stylus alone stops at once.
6. Yeti against Tatzelwurm (the largest sprites): still full speed, no
   flicker, and the camera keeps both on the screen during running jumps.
7. The CPU is beatable, but not by running and kicking alone.
- Result: _not yet tested_

### HW-20 — Stubn Home against a real home
Needs a Home Assistant with a long-lived token and, if possible, a Shelly
Gen2 relay; `home.cfg` as in `docs/apps/stubn-home.md`.
1. DSi (DSi mode) on the normal WPA2 network: the header turns green with
   the console's address and the tiles open by themselves; every device
   shows its real state within about 10 seconds.
2. DS Lite on a WPA2 network: the connection screen says that only a DSi
   can do WPA2. On an open or WEP guest network the DS Lite connects.
3. Switch a light by touch and with A; − / + and Y / X change the brightness
   in 10 % steps; the lamp follows within a second.
4. Run a scene; switch the Shelly (with and without a password).
5. Wrong token: the device shows "Abgelehnt: Token oder Passwort prüfen".
   Home Assistant switched off: "Keine Antwort: Adresse prüfen", and it
   recovers once Home Assistant is back.
6. No `home.cfg`, or one with a mistake: the connection screen explains it
   with the line number.
7. Switch the router off for a moment: the header shows the lost
   connection; *Nochmal* connects again.
8. Leave it running for 30 minutes: still responsive, no freeze.
- Result: _not yet tested_

### HW-24 — Alpenglow and Raiffeisen
1. Select Alpenglow on DSpico. Check the theme preview, grid focus, list
   contrast and cover position. Try both touch and buttons.
2. Check all four icons for transparent corners with and without overrides.
   In coverflow view, check that all four apps show their cover.
3. In Kortnen, select the Raiffeisen back with both decks. Check the
   face-down pile and unchanged faces, then reboot and verify persistence.
- Result pending

### HW-26 — Stubn Studio: sound, microphone and card
Decides how the studio is built further. Use headphones for steps 4 and 5.
1. `studio.nds` starts; START plays the demo: tight, no crackling, no gaps,
   also while tapping steps and changing pages.
2. *Mehr*: note whether the console line says DSi or DS, and the mixer load
   (highest) after a minute. Above 70 % is too much.
3. *Sample*: record a word and a hand clap. Note hiss, hum or crackle; play the
   pads over several octaves; put the sample on a few steps of track Mic.
4. *Gesang*: record two minutes over the beat, then listen. Dropouts must be
   0 / 0; note the longest wait of the card.
5. Clap along with the kick for a few bars. Note the shift in ms at which the
   claps sit on the beat, and whether a second take needs the same value.
6. Switch off and on: song, sample and vocal are still there; `vocal.wav`
   plays on a computer.
7. Record a take with the DSi in DS mode or on a DS Lite, if possible, and
   compare the microphone noise.
- Result: _not yet tested_

### HW-29 — Kortnen: requests and the open first trick
1. New match on a DS: when you name the Schlag or Trumpf, ask with X and Y and
   with the stylus. The buttons are easy to hit and never play a card.
2. Get better cards once: the new hand slides in without stutter.
3. The first trick lies open at the lower edge of the top screen; rank and
   suit of all four cards are readable.
4. Two consoles: ask from the host and from the guest, also in Blindwatten.
   Both show the same calls, and the result is confirmed at the end.
- Result: _not yet tested_

### HW-6 — Original DS / DS Lite (when available)
Repeat HW-1 to HW-4 on a DS or DS Lite if one becomes available.
- Result: _no hardware available_

## Completed

_None yet._
