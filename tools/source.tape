# source.tape -- record the shaped source revealing itself.
#
#   vhs tools/source.tape
#
# VHS records a terminal, so this is the half of the project a terminal can
# show: src/main.cpp arriving one line at a time until the word is legible.
# The running poem is an OpenGL window and is captured by tools/record.sh.

Output doc/source.gif

Set Shell bash
Set FontSize 10
Set Width 920
Set Height 700
Set Padding 12
Set Framerate 24
Set TypingSpeed 45ms
Set Theme { "background": "#05050b", "foreground": "#d8dcf0", "cursor": "#c8324b", "selection": "#243", "black": "#05050b", "red": "#c8324b", "green": "#7f8fa6", "yellow": "#b0b6c8", "blue": "#5a6b8c", "magenta": "#8c5a7a", "cyan": "#6f8fa0", "white": "#d8dcf0", "brightBlack": "#3a3f52", "brightRed": "#e04a63", "brightGreen": "#9aa8bd", "brightYellow": "#c9cfe0", "brightBlue": "#7189ad", "brightMagenta": "#a87090", "brightCyan": "#8aa8bb", "brightWhite": "#ffffff" }

Type "./tools/reveal.sh 48"
Enter
Sleep 4s
