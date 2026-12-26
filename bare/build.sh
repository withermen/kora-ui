#!/bin/sh
set -eu
mkdir -p build
roca build bare/demo.rca --freestanding --target arctian-x64 -o build/kernel.o
as --64 bare/entry.S -o build/entry.o
ld -nostdlib -T bare/link.ld -o build/kernel64 build/entry.o build/kernel.o
objcopy -O elf32-i386 build/kernel64 build/kora.elf
