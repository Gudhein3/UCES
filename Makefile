.PHONY: test test_record all clear install

source_files := $(shell find src/ -iname "*.c" ! -iname "emu.c" ! -iname "asm.c")
dependency_files := $(source_files:src/%.c=bin/build/%.d)
all: bin/build/uces-emu bin/build/uces-asm

install: all dist/*
# TODO: Add ability to change the installation prefix
# ~/.local/bin is just my favorite path for my user binaries
	cp bin/build/uces-emu ~/.local/bin/uemu
	cp bin/build/uces-asm ~/.local/bin/uasm
	cp dist/ujrun ~/.local/bin/ujrun

test: all
	cd tests && ../bin/build/uces-asm asm test.ubc test.bin
	./bin/build/uces-emu tests/test.bin > tests/results.txt
	diff -u tests/correct.txt tests/results.txt

test_record: all
	cd tests && ../bin/build/uces-asm asm test.ubc test.bin
	./bin/build/uces-emu tests/test.bin > tests/correct.txt

CC := gcc
CFLAGS := -ggdb -std=c99 -pedantic -Wswitch-enum -O3
CLIBS := -lSDL3 -lm

OBJECTS4EMU := bin/build/cpu.o bin/build/dev.o bin/build/libasm.o bin/build/mmu.o bin/build/strings.o bin/build/uces.o
OBJECTS4ASM := bin/build/libasm.o bin/build/uces.o bin/build/strings.o

# Works on my machine
OBJECTS4EMU += iprof-nogl/prof_draw.c iprof-nogl/prof_gather.c \
               iprof-nogl/prof_linux.c iprof-nogl/prof_process.c
OBJECTS4ASM += iprof-nogl/prof_draw.c iprof-nogl/prof_gather.c \
               iprof-nogl/prof_linux.c iprof-nogl/prof_process.c

bin/build/%.o: src/%.c bin/.gitignore
	$(CC) $(CFLAGS) -c -o $@ $<

bin/build/%.d: src/%.c bin/.gitignore
	$(CC) $(CFLAGS) -c -MD -MF $@ -o bin/build/$*.o $<

bin/build/uces-emu: bin/.gitignore src/emu.c $(OBJECTS4EMU)
	$(CC) $(CFLAGS) -o bin/build/uces-emu src/emu.c $(OBJECTS4EMU) $(CLIBS)

bin/build/uces-asm: bin/.gitignore src/asm.c $(OBJECTS4ASM)
	$(CC) $(CFLAGS) -o bin/build/uces-asm src/asm.c $(OBJECTS4ASM) $(CLIBS)

bin/.gitignore:
	mkdir -p bin/build/
	echo "*" > bin/.gitignore

clear:
	rm -rf bin/

include $(dependency_files)
