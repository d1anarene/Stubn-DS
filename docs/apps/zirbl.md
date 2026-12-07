# Zirbl language reference

Zirbl is the small programming language of [Stubn Code](stubn-code.md). It
is named after the *Zirbe*, the stone pine of the Stube panelling. It is
made for typing on a DS touchscreen: few keywords, one statement per line,
whole numbers only.

On the console, **Hilfe** (help) teaches the same material in eight short
chapters, in German, Italian, English and South Tyrolean. Each chapter's
example loads into the editor with **Ausprobieren** ("try it").

- [A first program](#a-first-program)
- [Lines, comments, names](#lines-comments-names)
- [Numbers and expressions](#numbers-and-expressions)
- [Statements](#statements)
- [Blocks: if, while, for](#blocks-if-while-for)
- [Drawing](#drawing)
- [Time, buttons and chance](#time-buttons-and-chance)
- [Errors](#errors)
- [Limits](#limits)
- [Grammar](#grammar)
- [Recipes](#recipes)

## A first program

```
# My first program
print "Servus!"
for i = 1 to 3
  print i, "times", i * i
end
```

START (or *Starten*) runs it. The program's output appears on the top
screen. START also stops a running program at any time.

## Lines, comments, names

- **One statement per line.** Empty lines are allowed.
- `#` starts a **comment** that runs to the end of the line. Inside a text,
  `#` is just a character.
- **Indentation** doesn't matter to Zirbl. The editor indents after `if`,
  `else`, `while` and `for` to make blocks easy to see.
- **Names of variables** are letters, digits and `_`, starting with a letter
  or `_`:
  - `x`, `score`, `enemy_x`, `p2`
  - Names are case-sensitive: `X` and `x` are different variables.
  - Keywords can't be used as names (see [Grammar](#grammar)).
- **Variables** need no declaration and start at `0`.

## Numbers and expressions

Zirbl only knows **whole numbers** (32-bit integers, −2147483648 to
2147483647). Results that would overflow wrap around instead of crashing.
Number literals are decimal digits, such as `0`, `42` or `2147483647`; a
negative number is written with a leading minus (`-5`).

Operators, from the **weakest to the strongest binding**:

| Operators | Meaning |
| --- | --- |
| `or` | 1 if either side is not 0 |
| `and` | 1 if both sides are not 0 |
| `not` | 1 if the value is 0, otherwise 0 |
| `=` `==` `<>` `!=` `<` `>` `<=` `>=` | comparison: 1 (true) or 0 (false) |
| `+` `-` | addition, subtraction |
| `*` `/` `%` | multiplication, division, remainder |
| `-` (prefix) | negation |

Details:
- Brackets group: `(1 + 2) * 3` is 9; `1 + 2 * 3` is 7.
- `/` rounds toward zero:
  - `7 / 2` is `3`
  - `-7 / 2` is `-3`
- `%` is the remainder and has the sign of the left side:
  - `7 % 3` is `1`
  - `-7 % 3` is `-1`
- Dividing by 0 (with `/` or `%`) stops the program with an error.
- In a condition, `=` compares. As a statement (`x = 5`) it assigns.
- Every value can be a condition: 0 is false, anything else is true. A
  comparison is a number too, so you can compute with it:

  ```
  x = x + (key() = 2) - (key() = 1)   # right adds 1, left subtracts 1
  ```

Functions:

| Function | Value |
| --- | --- |
| `rnd(n)` | a random number from 0 to n−1 (0 if n ≤ 0) |
| `abs(n)` | the absolute value of n |
| `key()` | the button held right now (see [Time, buttons and chance](#time-buttons-and-chance)) |

## Statements

| Statement | Effect |
| --- | --- |
| `name = expr` | stores the value in the variable |
| `print item, item, …` | prints one line; each item is `"text"` or an expression; items are separated by a space; `print` alone prints an empty line |
| `color c` | text colour for the following `print`s |
| `cls` / `cls c` | fills the screen with colour `c` (default 15, paper) and puts the text cursor back at the top |
| `plot x, y, c` | sets one pixel |
| `rect x, y, w, h, c` | filled rectangle, top-left corner at x, y |
| `line x1, y1, x2, y2, c` | straight line |
| `wait n` | pauses for n frames (60 frames are one second) |

Text in `print`:
- Text goes between double quotes and can't contain a `"`.
- Long lines wrap at the screen edge.
- When the screen is full, the whole picture scrolls up by one line.

## Blocks: if, while, for

Every block ends with `end`. Blocks can be nested.

```
if condition          # `then` may follow: if x > 3 then
  ...
else                  # optional
  ...
end

while condition       # repeats while the condition is not 0
  ...
end

for i = start to stop             # i = start, start+1, ..., stop
  ...
end

for i = start to stop step s      # s may be negative; 0 runs nothing
  ...
end
```

How `for` works:
- `start`, `stop` and `step` are calculated **once**, when the loop begins.
- If the range is empty, the body doesn't run at all (`for i = 5 to 1`
  without a negative step).
- After the loop, the variable keeps its last value inside the range.

Not supported:
- An `if` on a single line, like `if x then print x`.
- `else if`. Nest a second `if` inside the `else` instead.

## Drawing

- **Screen:** the top screen is 256 × 192 pixels, and `0, 0` is the top-left
  corner. Anything outside is clipped silently.
- **Text colour:** after `cls` the text colour is ink (0), or white (1) on a
  dark background (colours 0, 3, 4, 8, 13). Change it with `color`.
- **Colours:**

| # | Colour | # | Colour |
| --- | --- | --- | --- |
| 0 | ink (near black) | 8 | dark grey |
| 1 | white | 9 | pink |
| 2 | Tyrolean red | 10 | light green |
| 3 | felt green | 11 | sky blue |
| 4 | blue | 12 | yellow |
| 5 | brass | 13 | dark wood |
| 6 | wood | 14 | light paper |
| 7 | grey | 15 | paper (the default background) |

Colour numbers below 0 count as 0; numbers above 15 count as 15.

## Time, buttons and chance

- **`wait n`** gives the console back for n frames. Animations need it,
  otherwise they run too fast to see.
- **Loops without `wait`** are fine: Zirbl runs at most 3000 statements per
  frame, then shows the picture and continues.
- **`key()`** tells which button is held:

| `key()` | Button |
| --- | --- |
| 0 | none |
| 1 | ← left |
| 2 | → right |
| 3 | ↑ up |
| 4 | ↓ down |
| 5 | A |
| 6 | B |
| 7 | X |
| 8 | Y |

  If several buttons are held, `key()` gives the first one in this list.
  START always stops the program and can't be read.
- **`rnd(n)`** gives the same sequence on every run, so a program behaves
  the same each time.

## Errors

Errors are found in two places:
- **Before the run:** the line is marked red in the editor, the message
  appears under the code, and the cursor jumps there.
- **During the run:** the message appears on the bottom screen, and *Zurück*
  jumps to the line.

| Message (German) | Meaning |
| --- | --- |
| Das verstehe ich nicht. | syntax error: a missing bracket, comma or quote, an unknown character, a number such as `3x` or a number that's too big |
| Unbekannter Befehl. | the line starts with a word that's neither a command nor `name =` (e.g. `prnt`) |
| Hier fehlt ein end. | an `if`, `while` or `for` is never closed; the message names the line where it starts |
| end oder else ohne Block. | `end` with no open block, or `else` outside an `if` |
| Division durch 0. | `/` or `%` by 0 while running |
| Zu viele Variablen. | more than 64 different names |
| Programm zu groß. | more than 999 statements, or an expression nested too deeply |

## Limits

| What | Limit |
| --- | --- |
| Lines in the editor | 400 |
| Characters per line | 38 |
| Statements | 999 |
| Variables | 64 |
| Expression depth | 32 values waiting at once (e.g. `1 + (1 + (1 + …)))` nested about 30 deep) |
| Values per `print` | 8 |
| Statements per frame | 3000 |

## Grammar

```
program    = { line "\n" } ;
line       = [ statement ] [ "#" comment ] ;
statement  = name "=" expr
           | "print" [ item { "," item } ]
           | "cls" [ expr ] | "color" expr
           | "plot" expr "," expr "," expr
           | "rect" expr "," expr "," expr "," expr "," expr
           | "line" expr "," expr "," expr "," expr "," expr
           | "wait" expr
           | "if" expr [ "then" ] | "else" | "end"
           | "while" expr
           | "for" name "=" expr "to" expr [ "step" expr ] ;
item       = text | expr ;
expr       = and { "or" and } ;
and        = not { "and" not } ;
not        = "not" not | compare ;
compare    = sum { ( "=" | "==" | "<>" | "!=" | "<" | ">" | "<=" | ">=" ) sum } ;
sum        = product { ( "+" | "-" ) product } ;
product    = unary { ( "*" | "/" | "%" ) unary } ;
unary      = ( "-" | "+" ) unary | primary ;
primary    = number | name | "(" expr ")"
           | "rnd" "(" expr ")" | "abs" "(" expr ")" | "key" "(" ")" ;
```

Keywords: `print cls color plot rect line wait if then else end while for to
step and or not rnd abs key`.

## Recipes

**Count down**
```
for i = 10 to 1 step -1
  print i
end
print "Los!"
```

**Is it even?**
```
for i = 1 to 6
  if i % 2 = 0
    print i, "even"
  else
    print i, "odd"
  end
end
```

**Bouncing ball**
```
x = 10
dx = 2
while 1
  cls 11
  rect x, 90, 8, 8, 2
  x = x + dx
  if x < 0 or x > 248
    dx = -dx
  end
  wait 1
end
```

**Dice with A**
```
cls 15
while 1
  if key() = 5
    cls 15
    print "Würfel:", rnd(6) + 1
    wait 20
  end
  wait 1
end
```

**Draw with the D-pad**: the *Steuern* example in the menu.
