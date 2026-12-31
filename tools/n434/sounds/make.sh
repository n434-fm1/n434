#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Put the settings and names of this firmware in n434-sounds.html (between DATA BEGIN and DATA END).   sh tools/n434/sounds/make.sh
set -e
cd "$(dirname "$0")/../../.."
S=firmware/src/n434
mkdir -p build/n434
cc -O1 -w -I$S -o build/n434/sounds_gen tools/n434/sounds/gen.c $S/n434_params.c $S/n434_patch.c $S/n434_fx.c $S/n434_tables.c $S/n434_arp_data.c \
    $S/n434_effects.c $S/n434_presets.c -lm
build/n434/sounds_gen > build/n434/sounds.json
[ "$1" = check ] && exit 0                             # (make pages: only the list, the test compares it with the page)
python3 - build/n434/sounds.json n434-sounds.html <<'PY'
import json, re, sys
d = open(sys.argv[1]).read().strip()
json.loads(d)
p = sys.argv[2]
t = open(p, encoding='utf-8').read()
t, n = re.subn(r"(// DATA BEGIN[^\n]*\n).*?(// DATA END)", lambda m: m[1] + "const DATA = " + d + ";\n" + m[2], t, flags=re.S)
assert n == 1, 'no place for it in the page'
open(p, 'w', encoding='utf-8').write(t)
print(f'{p}: {len(d)} bytes of settings and names')
PY
