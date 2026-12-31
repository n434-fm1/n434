#!/usr/bin/env python3
"""Makes firmware/src/n434/colundi.h from a Scala file with the Colundi series (absolute pitches).
   python3 tools/n434/gen_colundi.py tools/colundi/Colundi-full-everyOne.scl firmware/colundi.h
The file: root 10.8 Hz (0 cents) and 127 steps in cents. MIDI note n plays step n (note 78 = 440 Hz)."""
import math, sys
# The series is not our own work: see HERKOMST.txt
src, dst = sys.argv[1], sys.argv[2]
lines = [l.strip() for l in open(src, encoding='latin-1') if l.strip() and not l.strip().startswith('!')]
n = int(lines[0].split()[0])
cents = [0.0] + [float(l.split()[0]) for l in lines[1:1 + n]]
base = 10.8
freq = [base * 2 ** (c / 1200) for c in cents]
assert len(freq) == 128, len(freq)
off = []
for i, f in enumerate(freq):
    m = 69 + 12 * math.log2(f / 440)
    off.append(max(-32768, min(32767, round((m - i) * 256))))
with open(dst, 'w') as o:
    o.write('/* COLUNDI (SCALE = COLNDI): the full Colundi series "everyOne", 128 absolute pitches from %.1f to %.0f Hz.\n' % (freq[0], freq[-1]))
    o.write(' * MIDI note n plays step n (note 78 = %.1f Hz). Value: the shift from the equal-tempered note, in 1/256 semitone.\n' % freq[78])
    o.write(' * Not our own work: see HERKOMST.txt. Made with tools/n434/gen_colundi.py from %s. */\n' % src.split('/')[-1])
    o.write('static const int16_t N434_COLUNDI_P8[128] = {\n')
    for i in range(0, 128, 16):
        o.write('    ' + ', '.join(str(x) for x in off[i:i + 16]) + ',\n')
    o.write('};\n')
print('step 0 %.2f Hz, 53 %.1f Hz, 78 %.1f Hz, 79 %.1f Hz, 127 %.0f Hz' % (freq[0], freq[53], freq[78], freq[79], freq[127]))
