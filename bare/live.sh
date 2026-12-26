#!/bin/sh
set -eu
mkdir -p build
roca build bare/live.rca --freestanding --target arctian-x64 -o build/live.o
as --64 bare/entry.S -o build/start.o
as --64 bare/io.S -o build/io.o
ld -nostdlib -T bare/link.ld -o build/live64 build/start.o build/io.o build/live.o
objcopy -O elf32-i386 build/live64 build/desktop.elf
