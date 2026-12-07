# Stubn Code — write and run small programs on the DS

A tiny code editor with its own small language, **Zirbl** (after the Zirbe,
the stone pine of the Stube panelling). The idea: a "minimal VS Code" that
fits a DS. You type on the touchscreen (or with the buttons), press START,
and your program prints, draws and reads the buttons on the top screen.

## Screens

- **Editor.** Top: the code with line numbers and syntax colours (commands
  red, numbers brass, text green, comments grey). Bottom: *Starten*, *Menü*
  and a code keyboard (digits, letters, `= + - * / % < > ( ) , "`; *Aa*
  switches to capitals and `! ? # : ; ' . _ & ä ö ü`).
- **Run.** The program's picture fills the top screen; the bottom shows
  *Läuft…*, *Fertig.*, *Angehalten.* or the error, with *Stopp*,
  *Zurück* and *Nochmal*.
- **Menu.** Six examples (Hallo Welt, Einmaleins, Farben, Berge, Sterne,
  Steuern), *Neu*, *Rückgängig* (undoes the last example/new), language.
  The top screen is a command reference with the 16 colours.

## Controls

| | Buttons | Touch |
| --- | --- | --- |
| Type | D-pad picks a key, A types | tap a key |
| Delete / new line | B / Y | ⌫ / ↵ keys |
| Capitals and symbols | X | *Aa* |
| Move the cursor | L or R held + D-pad | arrow keys |
| Run / stop | START | *Starten* / *Stopp* |
| Menu | SELECT | *Menü* |

While a program runs, the D-pad and A, B, X, Y belong to the program
(`key()`); START always stops it.

## Zirbl

One statement per line; whole numbers (32 bit, wrapping); blocks end with
`end`. Keywords are English in every language, like in other programming
languages; everything the app says is translated.

```
# comment
x = (1 + 2) * 3          # + - * / % and brackets
print "x is", x          # text and numbers, separated by spaces
if x > 5                 # = <> < > <= >= (also == and !=), and or not
  print "big"
else
  print "small"
end
while x > 0
  x = x - 1
end
for i = 1 to 10 step 2   # step is optional (and may be negative)
  plot i, i, 2
end
```

| Command | Meaning |
| --- | --- |
| `print a, "text", …` | prints a line (wraps, scrolls the picture up) |
| `cls [c]` | fills the screen with colour `c` (default 15, paper) |
| `color c` | text colour for `print` |
| `plot x, y, c` | one pixel (256 × 192, off-screen is ignored) |
| `rect x, y, w, h, c` | filled rectangle |
| `line x1, y1, x2, y2, c` | line |
| `wait n` | waits `n` frames (60 per second) |
| `rnd(n)` | random number 0 … n-1 (same sequence every run) |
| `abs(n)` | absolute value |
| `key()` | held button: 0 none, 1 left, 2 right, 3 up, 4 down, 5 A, 6 B, 7 X, 8 Y |

Colours 0–15: ink, white, red, green, blue, brass, wood, grey, dark grey,
pink, light green, light blue, yellow, dark wood, light paper, paper.

Errors name the line, in the editor (the line is marked, the cursor goes
there) or after a run: *Das verstehe ich nicht* (syntax), *Unbekannter
Befehl*, *Hier fehlt ein end*, *end oder else ohne Block*, *Division durch
0*, *Zu viele Variablen* (64), *Programm zu groß* (999 statements; also
expressions nested more than 32 deep).

## How it works

- `script.cpp` compiles each line to a statement with reverse-Polish
  expressions; blocks are matched at compile time, so `if`/`while`/`for`
  are plain jumps. The machine runs at most 3000 statements per frame, so an
  endless loop never freezes the console and START always works.
- No exceptions, no heap in the inner loop (a fixed 32-entry stack), no
  floating point; division only where the program asks for it.
- `editor.cpp` is the text buffer (UTF-8 aware, 400 lines × 38 characters,
  auto-indent after `if`/`else`/`while`/`for`). `keys.cpp` is the code
  keyboard.
- The program is saved to `/data/stubn-code/program.zb` when it runs, when
  the menu opens and 5 s after an edit; the language to `settings.dat`.

## Later

- Several program files with names (uses the existing name keyboard).
- `input` for typing numbers while a program runs, sound (`beep`), sprites.
- Strings as values, arrays, own functions (`def … end`).
- Sharing programs over local wireless (reusing Kortnen's network layer).
