#!/bin/bash
cd "$(dirname "$0")" || exit 1
set -eu
opts="-O2 -Wall -Wextra -Werror -mabi=ms -mno-red-zone -maccumulate-outgoing-args -ffreestanding -fshort-wchar -fno-stack-protector -fno-jump-tables -fno-shrink-wrap -fno-shrink-wrap-separate -fno-reorder-blocks-and-partition -fno-schedule-insns2"
gcc $opts ui_test.c -o ui_test
./ui_test
gcc $opts -DPREVIEW ui_test.c -o preview_test
./preview_test > hud.svg
for name in survey sync; do gcc -O2 ${name}_test.c -o math_test; ./math_test; done
