# Stubn Code — write and run small programs on the DS

A tiny code editor with its own small language, **Zirbl** (after the Zirbe,
the stone pine of the Stube panelling). The idea: a "minimal VS Code" that
fits a DS. You type on the touchscreen (or with the buttons), press START,
and your program prints, draws and reads the buttons on the top screen.

## Screens

- **Editor.** Top: the code with line numbers and syntax colours (commands
  red, numbers brass, text green, comments grey). Bottom: *Starten*,
  *Hilfe*, *Menü* and a code keyboard (digits, letters, `= + - * / % < > ( ) , "`; *Aa*
  switches to capitals and `! ? # : ; ' . _ & ä ö ü`).
- **Run.** The program's picture fills the top screen; the bottom shows
  *Läuft…*, *Fertig.*, *Angehalten.* or the error, with *Stopp*,
  *Zurück* and *Nochmal*.
- **Menu.** Six examples (Hallo Welt, Einmaleins, Farben, Berge, Sterne,
  Steuern), *Neu*, *Rückgängig* (undoes the last example, new program or
  help example), language and *Hilfe*. The top screen is a command
  reference card with the 16 colours.
- **Hilfe (help).** Eight short chapters in all four languages: first
  steps, variables and maths, printing, decisions, loops, drawing,
  movement and buttons, finding mistakes. The top screen shows the
  explanation and an example; *Ausprobieren* loads the example into the
  editor (*Rückgängig* in the menu brings your program back). L / R leaf
  through the chapters.

## Controls

| | Buttons | Touch |
| --- | --- | --- |
| Type | D-pad picks a key, A types | tap a key |
| Delete / new line | B / Y | ⌫ / ↵ keys |
| Capitals and symbols | X | *Aa* |
| Move the cursor | L or R held + D-pad | arrow keys |
| Run / stop | START | *Starten* / *Stopp* |
| Menu | SELECT | *Menü* |
| Help | SELECT, then *Hilfe* | *Hilfe* |

While a program runs, the D-pad and A, B, X, Y belong to the program
(`key()`); START always stops it.

## Zirbl

The full language reference is **[zirbl.md](zirbl.md)**: operators,
statements, blocks, colours, buttons, errors, limits, grammar and recipes.
Its examples are run by the tests, so it stays correct.

At a glance:

```
# comment
x = (1 + 2) * 3          # whole numbers; + - * / % and brackets
print "x is", x
if x > 5 and not x = 7   # = <> < > <= >=, and or not
  print "big"
else
  print "small"
end
for i = 1 to 10 step 2
  plot i, i, 2           # also: cls, color, rect, line
end
while key() = 0          # rnd(n), abs(n), key()
  wait 1                 # 60 frames per second
end
```

## How it works

- `script.cpp` compiles each line to a statement with reverse-Polish
  expressions; blocks are matched at compile time, so `if`/`while`/`for`
  are plain jumps. The machine runs at most 3000 statements per frame, so an
  endless loop never freezes the console and START always works.
- No exceptions, no heap in the inner loop (a fixed 32-entry stack), no
  floating point; division only where the program asks for it.
- `help.cpp` holds the help chapters (texts in four languages, one example
  each); tests check every page fits the screen and every example runs.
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
