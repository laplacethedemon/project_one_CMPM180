#!/usr/bin/env bash
# reveal.sh -- print the shaped source a line at a time, so the word appears.
# Used by tools/source.tape to record doc/source.gif.
n=${1:-33}
head -n "$n" src/main.cpp | while IFS= read -r l; do
    printf '%s\n' "$l"
    sleep 0.05
done
