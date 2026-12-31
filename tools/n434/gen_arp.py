#!/usr/bin/env python3
"""
gen_arp.py — maakt firmware/src/n434/n434_arp_data.c/.h:

  * 64 chords (01..64), at key C4
  * 64 arpeggiostijlen (01..64)

Rasternotatie per rij: '.' rust, '-' tie, cijfer 1-9 = velocity
(1 zacht .. 9 = 127), 'x' = 100.
"""
import os, re, sys

# Chords: name and semitones from the key (the key is always the root).
CHORDS = """
MAJOR 0 4 7|MINOR 0 3 7|SUS2 0 2 7|SUS4 0 5 7|DIM 0 3 6|AUG 0 4 8|POWER 0 7 12|OCTAVES -12 0 12|
MAJ BASS -12 0 4 7|MIN BASS -12 0 3 7|MAJ OPEN 0 7 16|MIN OPEN 0 7 15|MIN WIDE 0 7 12 15 19|MAJ WIDE 0 7 12 16 19|SUS2 WIDE 0 7 14 19|SUS4 WIDE -12 0 7 17|
MAJ7 0 4 7 11|MIN7 0 3 7 10|DOM7 0 4 7 10|MINMAJ7 0 3 7 11|MIN7B5 0 3 6 10|DIM7 0 3 6 9|7SUS4 0 5 7 10|MAJ7#5 0 4 8 11|
MAJ9 0 4 7 11 14|MIN9 0 3 10 14 19|DOM9 0 4 7 10 14|ADD9 0 4 7 14|MIN ADD9 0 3 7 14|SIX NINE 0 4 7 9 14|MIN 6/9 0 3 7 9 14|9SUS4 0 5 10 14|
MAJ6 0 4 7 9|MIN6 0 3 7 9|MIN11 0 3 7 10 17|MAJ7#11 0 4 7 11 18|7B9 0 4 7 10 13|7#9 0 4 7 10 15|7#5 0 4 8 10|MINMAJ9 0 3 7 11 14|
M7 SHELL 0 10 15|MJ7 SHELL 0 11 16|D7 SHELL 0 10 16|M7 STAB 0 7 10 15|MJ7 STAB 0 7 11 16|M9 TOP 3 7 10 14|MJ9 TOP 4 7 11 14|M11 TOP 3 10 14 17|
FOURTHS 0 5 10|FOURTHS5 0 5 10 15 20|FIFTHS 0 7 14|FIFTHS4 0 7 14 21|MODAL 0 5 10 15 19|WHOLE 0 2 4 6|CLUSTER 0 2 3 7|TRITONES 0 6 12 18|
MAJ7 LOW -20 -8 0 4 7 11|M7 BASS -12 0 3 7 10|M9 BASS -12 3 7 10 14|MJ9 BASS -12 4 7 11 14|MIN RAVE -12 0 7 12 15|MAJ RAVE -12 0 7 12 16|SUB FIFTH -24 -12 0 7|BIG OCT -24 -12 0 12
"""

# Arpeggio styles: per step the rows that sound (1 = lowest note, "234" = three at a time).
# '!' = accent, ',' = soft, '.' = rest, '-' = the previous step sounds on. '@' = basic shape from SHAPES.
ARPS = """
@UP
5! 4 3 2 1! 2 3 4
@UPDOWN
1! 2 3 1 2! 3 4 2 3! 4 5 3 4! 5 3 2
1! 1 2 2 3! 3 4 4
1! 3 2 4 3! 5 4 2
4! 1 3 1 2! 1 3 1
1! 2 3 4 5! - 3 -
1! 3 1 4 1! 3 1 2
1! 5 3 5 1! 5 3 5
1! 4 2 4 3! 4 2 4
1! . 4 . 2! . 4 3
1! 2, 4 2, 1! 3, 4 3,
1! 3 4 . 1! 3 4 2 1! 3 5 . 4! 3 2 .
12! . 3 . 12! . 4 .
1! 23 1 23 1! 34 1 34
@UPTIE
1! . . 2 . . 3 . 4! . . 3 . . 2 .
1! - - 2 - - 3 - 1! - 4 - 3 - 2 -
1! . 2 . . 3 . . 4! . 3 . . 2 . 2,
. 1 . 2! . 3 . 4! . 3 . 2! . 1 2 3
1! 1, . 3 . 1 4! . 1 . 3 1, . 5! . 2
1! . . 4! . . 3 . . 2! . . 3 . 4 .
1! 2 . 3 4! . 2 3 . 1! 2 . 4 3! . 2
1! . 234 . 1! . 234 234,
1! . . 234! . . 1 . 1 . 234! . . 1 234 .
1! 1, 234 1, 1! 1, 234! .
1! - . 2 34! . 2 . 1! - . 2 34! . 3 4
1 . 1 234! . 1 . 234
1! . 1 . 234! - . 1 . 1 1 . 234! - 2, .
1! 234, . 234 1! . 234! 234,
1! - - - 234! - . . 1 - 1 - 234! - 345 -
1234! - . 1234 . . 1234! .
1234! . 1234, . 1234! . 1234, 1234,
1234! - - 1234 - - 1234 -
1234! . . 1234 . . 1234! . . . 1234 . 1234! . . .
. . 1234! - . . 1234! -
1234! 1234, 1234, 1234 1234, 1234, 1234! 1234,
12! 34 12 34! 12 34 12! 34
1234! - - - - - . . 1234 - 1234 - . . 1234! -
1! 2 3 2! 3 4
1! 3 2! 4 3! 5
1! 2 3 4! 3 2 1! 3 5 4! 3 2
1! . 2 3! . 2 4! . 3 2! . 1
1! 2 3 4 5
1! 3 2 4 1! 2 3
1! 234, 234, 1 234! 234,
1! 4 2 5 3! 4 2 3 1
@LONG
@UPDOWN7
1! 2 3 . 2! 3 4 . 3! 4 5 . 4! 3 2 . 1! 3 2 . 3! 5 4 . 5! 4 3 2 1! . 1 .
1! . 1 3 . 4 . 3 1! . 1 5 . 4 . 3 1! . 1 3 . 4 . 5 6! . 5 4 . 3 2 .
1! - 3 - 2 - 4 - 3! - 5 - 4 - 2 - 1! - 4 - 3 - 5 - 6! - - - 5 - 3 -
1! 1 4 1 1 3 1 1 2! 1 1 4 1 1 5 1 1! 1 3 1 1 4 1 1 5! 1 4 1 3 1 2 1
1! . . . 3 . . 2 . . 4! . . . 3 . 1 . . . 5! . . 4 . . 3 . 2! . . .
5! 3 1 4 2 5 3 1 4! 2 5 3 1 4 2 5 3! 1 4 2 5 3 1 4 2! 5 3 1 4 3 2 1
1! . 1 1, . 1! . 1
1! 1, 1, 1 1, 1, 1! 1, 1, 1 1, 1, 1! 1, 1 1,
1 1, 1! 1,
1! - - - 2 - - - 3! - - - 4 - - -
1! . . . . . 5 . . . 3! . . . . 4,
1! 5! . 1 5 . 1! 5
12! 23 34 45 34! 23 12 23
1234! - - - - - - - 2 3 4 5 4! 3 2 1
"""

VEL = {str(i): round(i * 127 / 9) for i in range(1, 10)}
VEL["x"] = 100
def cell(c):
    if c == ".": return 0
    if c == "-": return 128
    return VEL[c]

def shape(kind):
    """the basic shapes: rows, steps and the line per step"""
    acc = lambda s: "9" if s % 4 == 0 else ("6" if s % 2 == 0 else "5")
    n, L = {"UP": (5, 8), "UPDOWN": (4, 8), "UPTIE": (9, 16), "LONG": (6, 32), "UPDOWN7": (7, 24)}[kind]
    rows = [["."] * L for _ in range(n)]
    updown = list(range(n)) + list(range(n - 2, 0, -1))
    for s in range(L):
        if kind == "UP": rows[s % n][s] = acc(s)
        elif kind.startswith("UPDOWN"): rows[updown[s % len(updown)]][s] = acc(s)
        elif kind == "UPTIE":                    # up, with a held note every three steps
            if s % 3 == 2: continue
            r = (s - s // 3) % n
            rows[r][s] = acc(s)
            if s % 3 == 1 and s + 1 < L: rows[r][s + 1] = "-"
        elif s % 2 == 0: rows[0][s] = acc(s)     # LONG: grondtoon om en om
        else: rows[1 + (s // 2) % (n - 1)][s] = "6"
    return rows

def style(line):
    if line[0] == "@": rows = shape(line[1:])
    else:
        steps = line.split(); n = max(int(ch) for ch in line if ch.isdigit())
        rows = [["."] * len(steps) for _ in range(n)]; last = []
        for s, st in enumerate(steps):
            if st == "-":
                for r in last: rows[r][s] = "-"
                continue
            vel = "9" if "!" in st else "4" if "," in st else "7"
            last = [int(ch) - 1 for ch in st if ch.isdigit()]
            for r in last: rows[r][s] = vel
    # original notes: rising in C major, for Ft2 and the order
    scale = [0, 4, 7, 12, 16, 19, 24, 28, 31, 36, 40, 43, 48, 52, 55, 60]
    return len(rows[0]), [48 + scale[r] for r in range(len(rows))], ["".join(r) for r in rows]

def emit(outdir):
    chords = []
    for i, item in enumerate(CHORDS.replace("\n", "").split("|")):
        name, offs = re.fullmatch(r"(.+?)((?: -?\d+)+)", item.strip()).groups()
        chords.append((f"{i + 1:02d}", list(map(int, offs.split())), name))
    styles = [style(l) for l in ARPS.strip().splitlines()]
    assert len(chords) == 64 and len(styles) == 64
    assert len({tuple(o) for _, o, _ in chords}) == 64 and len({(L, tuple(r)) for L, _, r in styles}) == 64

    h = ["/* n434_arp_data.h - GENERATED by tools/n434/gen_arp.py. */",
         "#ifndef N434_ARP_DATA_H", "#define N434_ARP_DATA_H", '#include "n434_arp.h"', "",
         "extern const N434ArpStyle n434_arp_styles[64];",
         "extern const N434ChordForm n434_chord_forms[64];",
         "extern const char *const n434_chord_names[64];", "", "#endif", ""]
    c = ["/* n434_arp_data.c - GENERATED by tools/n434/gen_arp.py. Don't edit by hand.",
         " * Chords and arpeggio styles. */",
         '#include "n434_arp_data.h"', "", "const N434ArpStyle n434_arp_styles[64] = {"]
    for i, (L, orig, rows) in enumerate(styles):
        n = len(rows)
        c.append(f"    /* {i + 1:02d}: {n} notes, {L} steps */")
        c.append(f"    {{ {L}, {n}, {{ {', '.join(map(str, orig + [128] * (16 - n)))} }}, {{")
        for r in rows:
            c.append("        { " + ", ".join(str(cell(ch)) for ch in r) + " },")
        c.append("    } },")
    c.append("};\n")
    c.append("const N434ChordForm n434_chord_forms[64] = {")
    for num, offs, name in chords:
        c.append(f"    {{ {len(offs)}, {{ {', '.join(map(str, offs))} }} }},   /* {num} {name} */")
    c.append("};\n")
    c.append("const char *const n434_chord_names[64] = {")
    for num, offs, name in chords:
        c.append(f'    "{num} {name}",')
    c.append("};\n")
    open(os.path.join(outdir, "n434_arp_data.h"), "w").write("\n".join(h))
    open(os.path.join(outdir, "n434_arp_data.c"), "w").write("\n".join(c))

if __name__ == "__main__":
    emit(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "src"))
