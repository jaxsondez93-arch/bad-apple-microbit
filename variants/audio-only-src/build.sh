#!/usr/bin/env bash
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$root"
src="$root/variants/audio-only-src"
out="$root/variants"
build="$src/build"
mkdir -p "$build"
python3 "$src/encode.py" "$root/build/badapple.mp4" "$build"
printf '.ident "%s"\n' "$(sha256sum "$build/audio.bin" | cut -d' ' -f1)" > "$build/media.S"
cat >> "$build/media.S" <<'EOF'
.section .audio,"a",%progbits
.global audio_data
audio_data:
.incbin "variants/audio-only-src/build/audio.bin"
EOF
zig cc -target thumb-freestanding-eabi -mcpu=cortex_m4 -Oz -ffreestanding -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -Werror -I"$build" -nostdlib -Wl,-T,"$src/flash.ld" -Wl,-e,reset_handler -Wl,--gc-sections "$src/player.c" "$build/media.S" -o "$build/player.elf"
python3 "$root/elf2hex.py" "$build/player.elf" "$out/bad-apple-audio-only.hex"
python3 "$src/verify.py" "$build/player.elf" "$out/bad-apple-audio-only.hex" "$build/audio.bin" "$build/media.h"
