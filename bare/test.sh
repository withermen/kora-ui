#!/bin/sh
set -eu
sh bare/build.sh
rc=0
timeout 45 "${QEMU:-qemu-system-x86_64}" -m 128 -vga vmware -nic none -display none -no-reboot -kernel build/kora.elf -debugcon file:build/boot.log -device isa-debug-exit,iobase=0xf4,iosize=4 || rc=$?
cat build/boot.log
echo
test "$rc" = 33
grep -q 'FILL_OK COPY_OK FORMA_OK PASS' build/boot.log
