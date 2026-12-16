#!/bin/bash
# Linux x86_64. GCC 14, libLLVM-19, GNU ld 2.44, Python 3.
# Rebuild only the VISE overlay. Neither the audio DLL nor the INI is touched.
set -eu
tools=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$tools/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
cp "$tools/kernel.def" "$tools/overlay.def" .
gcc -Wall -Wextra -Werror -O2 -ffreestanding -fshort-wchar -mabi=ms -mno-red-zone -maccumulate-outgoing-args -fPIE -fno-stack-protector -fno-jump-tables -fno-shrink-wrap -fno-shrink-wrap-separate -fno-reorder-blocks-and-partition -fno-ident -mno-sse3 -fno-schedule-insns2 -S "$root/src/overlay.c" -o ui.s
python3 "$tools/coff.py"
ld -mi386pep --no-insert-timestamp --dll --out-implib kernel.lib -o stub.dll exports.obj kernel.def
ld -mi386pep --no-insert-timestamp --dll --subsystem windows --nxcompat --dynamicbase --high-entropy-va --enable-reloc-section -s -e DllMain -o "$root/VI-DualSenseOverlay.asi" overlay.obj overlay.def kernel.lib
