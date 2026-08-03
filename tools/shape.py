#!/usr/bin/env python3
"""
shape.py -- pour a C++ token stream into the shape of the word ADDICTION.

    python3 tools/shape.py src/kernel.cpp > src/main.cpp

The tool never rewrites code, it only re-flows whitespace: it tokenises the
kernel, then lays those tokens out cell by cell inside stencil letterforms.
Because the only thing that changes is where the whitespace falls, the shaped
file is guaranteed to compile to the same program as the kernel.

Three properties make this work:

  * Every horizontal run of "on" cells is at least 4 wide, and a C++ comment
    /**/ is exactly 4 characters so any leftover gap can always be filled
    with something legal.
  * Runs are separated by spaces or newlines, which are token separators for
    free; two tokens can never illegally paste together across a run boundary.
  * Adjacent string literals concatenate in C++, so a long string can be
    chopped into as many pieces as the letterforms require.

Filler comments are drawn from the vocabulary of the thing the piece is about.
"""

import random
import re
import sys

# --- Stencil letterforms ---
# 11 columns x 13 rows. Every run of '#' is >= 4 wide so that a comment always
# fits; diagonals are rendered as a widening gap rather than a thin stroke.

GLYPHS = {
    'A': [
        "..#######..",
        "###########",
        "###########",
        "####...####",
        "####...####",
        "####...####",
        "###########",
        "###########",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
    ],
    'D': [
        "#########..",
        "###########",
        "###########",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "###########",
        "###########",
        "#########..",
    ],
    'I': [
        "###########",
        "###########",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "###########",
        "###########",
    ],
    'C': [
        "..#######..",
        "###########",
        "###########",
        "####.......",
        "####.......",
        "####.......",
        "####.......",
        "####.......",
        "####.......",
        "####.......",
        "###########",
        "###########",
        "..#######..",
    ],
    'T': [
        "###########",
        "###########",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
        "....####...",
    ],
    'O': [
        "..#######..",
        "###########",
        "###########",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "####...####",
        "###########",
        "###########",
        "..#######..",
    ],
    'N': [
        "####...####",
        "#####..####",
        "#####..####",
        "######.####",
        "######.####",
        "###########",
        "###########",
        "####.######",
        "####.######",
        "####..#####",
        "####..#####",
        "####...####",
        "####...####",
    ],
}

WORD = "ADDICTION"
GLYPH_H = 13
LETTER_GAP = 2          # blank columns between letters
BAND_GAP = 2            # blank rows between repetitions of the word

# Words the filler comments are built from: the noise the piece is about.
VOCAB = [
    "more", "just", "one", "scroll", "feed", "again", "later", "skip",
    "refresh", "streak", "tap", "swipe", "infinite", "now", "never", "end",
    "dopamine", "reward", "loop", "hook", "dark", "pattern", "nudge", "stay",
    "dont", "miss", "out", "keep", "going", "unread", "badge", "ping",
    "5min", "onlyone", "lastone", "almost", "soon", "next", "up", "still",
    "here", "awake", "late", "again", "why", "stop", "cant", "wont",
]


def band_rows():
    """One repetition of ADDICTION as a list of row strings."""
    rows = []
    for r in range(GLYPH_H):
        parts = [GLYPHS[ch][r] for ch in WORD]
        rows.append((" " * LETTER_GAP).join(parts).replace('.', ' '))
    return rows


def mask_rows(bands):
    """`bands` repetitions of the word, separated by blank rows."""
    out = []
    one = band_rows()
    for b in range(bands):
        if b:
            out.extend([""] * BAND_GAP)
        out.extend(one)
    return out


def runs_of(row):
    """[(start, length)] for each maximal run of '#' in a mask row."""
    return [(m.start(), len(m.group(0))) for m in re.finditer(r"#+", row)]


# --- C++ tokenising ---

OPERATORS = sorted(
    [
        "<<=", ">>=", "...", "->*", "<=>",
        "==", "!=", "<=", ">=", "&&", "||", "++", "--", "->", "::", "<<",
        ">>", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", ".*",
    ],
    key=len,
    reverse=True,
)

ID_CHARS = set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")

# Two adjacent characters that would lex as the start of a single longer
# token, so a separator has to go between them. "//" and "/*" are in here
# because our separator and our filler are both comments.
PASTE = {op[:2] for op in OPERATORS if len(op) >= 2} | {
    "//", "/*", "<:", ":>", "<%", "%>", "%:", "..",
}


def split_source(text):
    """Separate preprocessor lines (kept verbatim) from ordinary code."""
    directives, code = [], []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.lstrip().startswith("#"):
            directives.append(line.rstrip())
            while line.rstrip().endswith("\\") and i + 1 < len(lines):
                i += 1
                line = lines[i]
                directives.append(line.rstrip())
        else:
            code.append(line)
        i += 1
    return directives, "\n".join(code)


def tokenize(src):
    """Split C++ source into indivisible tokens. Comments are dropped."""
    toks = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if c in " \t\r\n":
            i += 1
        elif src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j < 0 else j
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            if j < 0:
                raise SystemExit("unterminated /* comment")
            i = j + 2
        elif c in "\"'":
            j = i + 1
            while j < n:
                if src[j] == "\\":
                    j += 2
                    continue
                if src[j] == c:
                    break
                j += 1
            if j >= n:
                raise SystemExit("unterminated literal at offset %d" % i)
            toks.append(src[i:j + 1])
            i = j + 1
        elif c.isdigit() or (c == "." and i + 1 < n and src[i + 1].isdigit()):
            j = i
            while j < n and (src[j] in ID_CHARS or src[j] == "."):
                # exponent sign is part of the number
                if src[j] in "eEpP" and j + 1 < n and src[j + 1] in "+-":
                    j += 2
                    continue
                j += 1
            toks.append(src[i:j])
            i = j
        elif c in ID_CHARS:
            j = i
            while j < n and src[j] in ID_CHARS:
                j += 1
            toks.append(src[i:j])
            i = j
        else:
            for op in OPERATORS:
                if src.startswith(op, i):
                    toks.append(op)
                    i += len(op)
                    break
            else:
                toks.append(c)
                i += 1
    return toks


def needs_sep(a, b):
    """True if tokens a and b would paste into something else when adjacent."""
    la, fb = a[-1], b[0]
    if la in ID_CHARS and fb in ID_CHARS:
        return True                       # int x  /  0 f
    if la in ID_CHARS and fb in "\"'":
        return True                       # would read as a literal prefix
    if la in "\"'" and fb in ID_CHARS:
        return True                       # would read as a ud-suffix
    if la.isdigit() and fb == ".":
        return True                       # 1 . -> the float literal 1.
    return (la + fb) in PASTE             # adjacent "" is concatenation, fine


def comment_ok_after(text):
    """A comment may follow this token without pasting into it.

    Only '/' is dangerous: '/' + '/*...*/' opens a line comment that would
    swallow the rest of the row.
    """
    return not text.endswith("/")


# --- Filler ---

def pad(k, rnd):
    """Exactly k characters of themed filler."""
    if k <= 0:
        return ""
    exact = [w for w in VOCAB if len(w) == k]
    if exact:
        return rnd.choice(exact)
    if k <= 2:
        return "." * k
    short = [w for w in VOCAB if len(w) <= k - 2]
    if not short:
        return "." * k
    w = rnd.choice(short)
    return w + "." + pad(k - len(w) - 1, rnd)


def filler(k, rnd):
    """A comment occupying exactly k >= 4 characters."""
    assert k >= 4, k
    return "/*" + pad(k - 4, rnd) + "*/"


def split_string(tok, budget):
    """Split a string literal so the head occupies exactly `budget` chars.

    Returns (head, tail) or None when it cannot be done. Never splits in the
    middle of an escape sequence.
    """
    if budget < 3:
        return None
    body = tok[1:-1]
    take = budget - 2
    if take >= len(body):
        return None
    # don't land between a backslash and what it escapes
    while take > 0 and (len(body[:take]) - len(body[:take].rstrip("\\"))) % 2:
        take -= 1
    if take < 1:
        return None
    return '"' + body[:take] + '"', '"' + body[take:] + '"'


# --- Packing ---

def pack(tokens, rows, rnd):
    """Lay tokens into the mask. Returns (lines, leftover_token_count)."""
    toks = list(tokens)
    idx = 0
    out = []

    for row in rows:
        if not row.strip():
            out.append("")
            continue
        line = [" "] * len(row)
        for start, length in runs_of(row):
            # Each entry is (text, kind, payload); payload restores the token
            # stream when the entry has to be handed back.
            placed = []
            used = 0
            while idx < len(toks):
                t = toks[idx]
                sep = ""
                if placed and needs_sep(placed[-1][0], t):
                    if not comment_ok_after(placed[-1][0]):
                        break            # can't separate these here; new run
                    sep = "/**/"
                room = length - used - len(sep)
                if room < len(t):
                    if t.startswith('"') and room >= 3:
                        piece = split_string(t, room)
                        if piece:
                            head, tail = piece
                            placed.append((sep + head, "split", t))
                            used += len(sep) + len(head)
                            toks[idx] = tail
                            continue
                    break
                placed.append((sep + t, "tok", None))
                used += len(sep) + len(t)
                idx += 1

            # Whatever is left must be able to hold a comment: at least 4
            # characters, and not sitting immediately after a '/'. Hand tokens
            # back until it can. Runs are >= 4 wide, so this terminates.
            rem = length - used
            while placed and rem > 0 and (
                    rem < 4 or not comment_ok_after(placed[-1][0])):
                text, kind, payload = placed.pop()
                used -= len(text)
                if kind == "split":
                    toks[idx] = payload      # re-join head and tail
                else:
                    idx -= 1
                rem = length - used

            chunk = "".join(text for text, _, _ in placed)
            if rem:
                chunk += filler(rem, rnd)
            line[start:start + length] = list(chunk)
        out.append("".join(line).rstrip())

    return out, len(toks) - idx


def main():
    if len(sys.argv) < 2:
        raise SystemExit("usage: shape.py <kernel.cpp>")

    src = open(sys.argv[1]).read()
    directives, code = split_source(src)
    tokens = tokenize(code)

    widest_run = max(len(m) for g in GLYPHS.values() for row in g
                     for m in re.findall(r"#+", row))
    toolong = sorted({t for t in tokens
                      if len(t) > widest_run and not t.startswith('"')},
                     key=len, reverse=True)
    if toolong:
        raise SystemExit(
            "these tokens are wider than the widest stroke (%d chars); "
            "give them shorter #define aliases:\n  %s"
            % (widest_run, "\n  ".join(toolong)))

    # Grow the poster until the whole program fits.
    rnd = random.Random(1031)
    for bands in range(1, 64):
        rnd.seed(1031)
        lines, leftover = pack(tokens, mask_rows(bands), rnd)
        if not leftover:
            break
    else:
        raise SystemExit("program does not fit in 64 bands")

    sys.stdout.write("\n".join(directives) + "\n\n")
    sys.stdout.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
