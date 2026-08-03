# ADDICTION

A 3D visual poem about digital addiction and dark patterns, written in C++ and
OpenGL, whose source code is typeset in the shape of the word **ADDICTION**,
repeated nine times down the file, because once is never how it goes.

![the poem running](doc/poem.gif)

## Running it

Needs SDL2 and OpenGL.

```sh
make run
```

Fly forward, forever, down a corridor with no floor. The poem comes at you down
the middle in extruded white letters. The walls carry the actual vocabulary of
dark patterns, `MAYBE LATER`, `ONLY 2 LEFT`, `ARE YOU STILL THERE?`,
`NO THANKS I HATE SAVING`, pulsing red and drifting past, never addressed to you
so much as aimed at you. The travel speed surges and slackens on two
incommensurate sine periods, a variable reward schedule you feel in your inner
ear rather than read.

There is no end state, no score, and no progression. Press `Esc` or `Q` to
leave, which the piece will not make difficult, because that is the one dark
pattern it declines to reproduce.

## The poem

> JUST ONE MORE / THE FEED HAS NO FLOOR / THE THUMB REMEMBERS / WHAT THE MIND
> FORGOT / THEY SELL YOUR HOURS / BY THE MILLISECOND / A STREAK IS A LEASH /
> WITH A FRIENDLY NAME / THE RED DOT KNOWS / WHERE YOU SLEEP / YOU ARE NOT
> SCROLLING / YOU ARE BEING SCROLLED / THE FLOOR WAS NEVER BUILT / NO END NO
> END NO END / JUST ONE MORE

It loops. The last line is the first line.

## The shape of the source

`src/main.cpp` is the program. It is also this, nine times over:

```
..#######....#########....#########....###########....#######....###########..###########....#######....####...####
###########..###########..###########..###########..###########..###########..###########..###########..#####..####
###########..###########..###########......####.....###########......####.........####.....###########..#####..####
####...####..####...####..####...####......####.....####.............####.........####.....####...####..######.####
####...####..####...####..####...####......####.....####.............####.........####.....####...####..######.####
####...####..####...####..####...####......####.....####.............####.........####.....####...####..###########
###########..####...####..####...####......####.....####.............####.........####.....####...####..###########
###########..####...####..####...####......####.....####.............####.........####.....####...####..####.######
####...####..####...####..####...####......####.....####.............####.........####.....####...####..####.######
####...####..####...####..####...####......####.....####.............####.........####.....####...####..####..#####
####...####..###########..###########......####.....###########......####.........####.....###########..####..#####
####...####..###########..###########..###########..###########......####.....###########..###########..####...####
####...####..#########....#########....###########....#######........####.....###########....#######....####...####
```

Every `#` above is one character of working C++:

![the source revealing itself](doc/source.gif)

## Layout

| File | What it is |
| --- | --- |
| `src/main.cpp` | **The artifact.** The program, poured into the letterforms. |
| `src/kernel.cpp` | The same program written densely on ordinary lines. Input to the shaper. |
| `src/veneer.h` | Macro aliases that shorten every SDL and OpenGL name. |
| `tools/shape.py` | Tokenises the kernel and lays it out inside the stencil letters. |
| `doc/readable.cpp` | The de-obfuscated twin, the same program written to be understood. |
| `tools/record.sh` | Captures the running window as `doc/poem.gif`. |
| `tools/source.tape` | VHS script that records `doc/source.gif`. |

Read `doc/readable.cpp` if you want to know how the renderer works. It is the
same program: a stroke font on a 5x6 lattice, every stroke extruded into a box
with hand-shaded faces so no light ever has to be configured, drawn into a
fogged frustum whose contents recycle around the camera modulo their spacing.

## How the source gets its shape

`tools/shape.py` **never rewrites code. It only moves whitespace.** It
tokenises `src/kernel.cpp`, then walks the stencil letterforms cell by cell,
dropping tokens in. Three properties make that always produce legal C++:

1. **Every horizontal stroke is at least 4 cells wide**, and `/**/` is exactly
   4 characters, so any gap that tokens cannot fill exactly can always be
   closed with a comment. Letters are drawn blocky, with diagonals rendered as
   a widening gap rather than a thin stroke, to hold this invariant.
2. **Runs of code are separated by spaces or newlines**, which are token
   separators for free. Two tokens can never illegally paste together across a
   run boundary; only *within* a run does the packer need to insert a
   separator, and it checks every pair that would lex as one longer token.
3. **Adjacent string literals concatenate in C++**, so a phrase too long for a
   stroke gets chopped into as many pieces as the letterform demands:
   `"JU" "ST_" "ON" "E_MORE"`.

Two consequences are worth knowing. No string literal in the program may
contain a space, since a space would survive into the output as a blank cell
and punch a hole in a letter, so pen-up in the font data is `|` and the gap
between words is `_`. And no token may be longer than the widest stroke, 11
characters, which is what `src/veneer.h` is for: every honest name in SDL and
OpenGL is renamed to something short and unreadable so the machinery fits
inside the word it serves.

The filler comments are drawn from the vocabulary of the subject, so the mortar
between the tokens reads `/*onlyone*/`, `/*refresh*/`, `/*lastone*/`,
`/*justone*/`.

## Verifying it is not a trick

Because the shaping pass only moves whitespace, the shaped file and the kernel
must compile to identical machine code:

```sh
make verify
# ok: src/main.cpp and src/kernel.cpp generate identical code
```

That compiles both and diffs their disassembly. The object files themselves
differ only in the recorded source filename.

## Regenerating

```sh
make shape           # src/kernel.cpp -> src/main.cpp
./tools/record.sh    # re-record doc/poem.gif
vhs tools/source.tape # re-record doc/source.gif
```

Edit `src/kernel.cpp`, never `src/main.cpp`. The poster grows on its own: the
shaper repeats the word until the program fits, so adding a stanza adds bands.

A note on the two recordings. VHS drives a terminal through ttyd, so it can
record `doc/source.gif` but cannot see an OpenGL window. `tools/record.sh`
captures the poem itself by asking the compositor where the window is, taking a
burst of frames with `grim`, and assembling them at the rate the burst actually
achieved so the result plays at real speed.
