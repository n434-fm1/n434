#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build midi.c to WebAssembly and put it in n434-midi.html (between WASM BEGIN and WASM END), gzipped, as base64.
# Needs clang with wasm32 and wasm-ld (Debian/Ubuntu: clang lld).   sh tools/n434/midi/make.sh
set -e
cd "$(dirname "$0")/../../.."
S=firmware/src/n434
O=$(mktemp -d)
printf '#ifndef MIDI_STRING_H\n#define MIDI_STRING_H\n#include <stddef.h>\nvoid *memset(void *, int, size_t);\nvoid *memcpy(void *, const void *, size_t);\nint memcmp(const void *, const void *, size_t);\n#endif\n' > "$O/string.h"
clang --target=wasm32 -Os -std=c11 -w -DN434_FIRMWARE=1 -include "$O/string.h" -ffreestanding -fno-builtin -nostdlib -I"$O" -I$S -Ifirmware/src -Ifirmware/hal \
    -Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -o "$O/midi.wasm" tools/n434/midi/midi.c \
    $S/n434_params.c $S/n434_patch.c $S/n434_fx.c $S/n434_tables.c $S/n434_arp.c $S/n434_arp_data.c $S/n434_drums.c $S/n434_rhythm.c \
    $S/n434_rhythm_data.c $S/n434_roll.c $S/n434_effects.c $S/n434_presets.c
python3 - "$O/midi.wasm" n434-midi.html <<'PY'
import base64, gzip, re, sys
w = open(sys.argv[1], 'rb').read()
z = base64.b64encode(gzip.compress(w, 9, mtime=0)).decode()
p = sys.argv[2]
t = open(p, encoding='utf-8').read()
t, n = re.subn(r"(// WASM BEGIN[^\n]*\n).*?(// WASM END)", lambda m: m[1] + "const WASM = '" + z + "';\n" + m[2], t, flags=re.S)
assert n == 1, 'no place for it in the page'
open(p, 'w', encoding='utf-8').write(t)
print(f'{p}: {len(w)} bytes of WebAssembly, {len(z)} in the page')
PY
rm -rf "$O"
