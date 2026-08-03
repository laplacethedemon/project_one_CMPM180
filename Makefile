# ADDICTION -- a visual poem whose source code is the shape of its subject.
#
#   make            build the shaped program (src/main.cpp)
#   make run        build and run it
#   make readable   build the de-obfuscated twin (doc/readable.cpp)
#   make shape      regenerate src/main.cpp from src/kernel.cpp
#   make verify     prove the shaped source compiles to the same code
#   make clean

CXX      ?= g++
CXXFLAGS ?= -O2 -w
LIBS     := $(shell pkg-config --libs sdl2) -lGL -lm
INCS     := $(shell pkg-config --cflags sdl2)

.PHONY: all run readable shape verify clean

all: addiction

addiction: src/main.cpp src/veneer.h
	$(CXX) $(CXXFLAGS) $(INCS) src/main.cpp -o $@ $(LIBS)

run: addiction
	./addiction

readable: doc/readable.cpp
	$(CXX) $(CXXFLAGS) $(INCS) doc/readable.cpp -o $@ $(LIBS)

# Re-pour the kernel's tokens into the letterforms.
shape: src/kernel.cpp tools/shape.py
	python3 tools/shape.py src/kernel.cpp > src/main.cpp

# The shaping pass only moves whitespace, so the shaped file and the kernel
# must compile to byte-identical machine code. This target checks that.
verify: src/main.cpp src/kernel.cpp
	@$(CXX) $(CXXFLAGS) $(INCS) -c src/main.cpp   -o .verify-shaped.o
	@$(CXX) $(CXXFLAGS) $(INCS) -c src/kernel.cpp -o .verify-kernel.o
	@objdump -d --no-show-raw-insn .verify-shaped.o | tail -n +3 > .verify-shaped.asm
	@objdump -d --no-show-raw-insn .verify-kernel.o | tail -n +3 > .verify-kernel.asm
	@cmp .verify-shaped.asm .verify-kernel.asm \
	  && echo "ok: src/main.cpp and src/kernel.cpp generate identical code"
	@rm -f .verify-*.o .verify-*.asm

clean:
	rm -f addiction readable .verify-*
