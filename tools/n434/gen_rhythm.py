#!/usr/bin/env python3
"""gen_rhythm.py — the drum kits (K1..K4) and the 88 rhythm patterns (01..88).

Our own work: which instrument is under which key, and all patterns.

    python3 tools/n434/gen_rhythm.py firmware/src/n434   ->  n434_rhythm_data.c / .h
"""
import sys, os

LO = 35
N = 64

# ---- instruments per key: (model, tune, decay, tone)
TOMS = {41: -7, 43: -4, 45: -1, 47: 2, 48: 5, 50: 8, 65: -7, 67: -4, 69: -1, 71: 2, 72: 5, 74: 8}

def kit_a():
    k = {}
    for n, t in TOMS.items(): k[n] = ("DM_TOM", t, 64, 64)
    k.update({
        35: ("DM_KICKA", 0, 64, 64), 36: ("DM_KICKA", -2, 80, 70), 37: ("DM_RIMA", 0, 64, 64),
        38: ("DM_SNRA", 0, 64, 64), 39: ("DM_CLAP", 0, 64, 64), 40: ("DM_SNRA", 3, 60, 70),
        42: ("DM_HHCA", 0, 64, 64), 44: ("DM_HHPA", 0, 64, 64), 46: ("DM_HHOA", 0, 64, 64),
        49: ("DM_CRASH", 0, 64, 64), 51: ("DM_RIDE", 0, 64, 64), 52: ("DM_CRASH", -2, 70, 60),
        53: ("DM_CRASHREV", 0, 64, 64), 54: ("DM_TAMB", 0, 64, 64), 55: ("DM_BONGOHI", 0, 64, 64),
        56: ("DM_COWBELL", 0, 64, 64), 57: ("DM_BONGOLO", 0, 64, 64), 58: ("DM_SHAKER", 0, 64, 64),
        59: ("DM_KICKTIGHT", 0, 64, 64), 60: ("DM_KICKC", 0, 64, 64), 61: ("DM_RIMA", 0, 90, 64),
        62: ("DM_SNRB", 0, 64, 64), 63: ("DM_SNRB", 0, 64, 90), 64: ("DM_SNRA", 0, 64, 64),
        66: ("DM_HHCA", 0, 64, 72), 68: ("DM_HHCA", 0, 80, 64), 70: ("DM_HHOA", 0, 64, 64),
        73: ("DM_CRASH", 0, 64, 64), 75: ("DM_RIDE", 2, 64, 70), 76: ("DM_CRASH", 0, 64, 64),
        77: ("DM_CRASHREV", 0, 64, 64), 78: ("DM_BEAT", 0, 64, 64), 79: ("DM_BONGOHI", 2, 64, 64),
        80: ("DM_COWBELL", 0, 64, 64), 81: ("DM_BONGOLO", 0, 64, 64), 82: ("DM_SHAKER", 0, 64, 80),
        83: ("DM_KICKB", 0, 64, 64), 84: ("DM_KICKB", 0, 64, 90), 85: ("DM_RIMB", 0, 64, 64),
        86: ("DM_SNRBREAK", 0, 64, 64), 87: ("DM_SNRB", 0, 64, 90), 88: ("DM_SNRBREAK", 3, 64, 64),
        89: ("DM_BLIP", 0, 64, 64), 90: ("DM_HHCB", 0, 64, 64), 91: ("DM_BLIP", -5, 64, 64),
        92: ("DM_HHPB", 0, 64, 64), 93: ("DM_ZAP", 0, 64, 64), 94: ("DM_HHOB", 0, 64, 64),
        95: ("DM_ZAP", -7, 64, 64), 96: ("DM_ZING", 0, 64, 64), 97: ("DM_CRASH", 0, 64, 64), 98: ("DM_BEAT", 0, 64, 64),
    })
    return k

def kit_b():
    k = kit_a()
    k.update({
        35: ("DM_KICKB", 0, 70, 64), 36: ("DM_KICKC", 0, 64, 64), 37: ("DM_RIMB", 0, 64, 64),
        38: ("DM_SNRB", 0, 64, 64), 39: ("DM_CLAP", 0, 64, 60), 40: ("DM_SNRB", 2, 64, 64),
        42: ("DM_HHCB", 0, 64, 64), 44: ("DM_HHPB", 0, 64, 64), 46: ("DM_HHOB", 0, 64, 64),
        59: ("DM_KICKB", 0, 80, 64), 60: ("DM_KICKTIGHT", 3, 64, 64), 61: ("DM_RIMB", 0, 64, 64),
        62: ("DM_SNRB", 0, 64, 80), 63: ("DM_SNRBREAK", 0, 64, 80), 64: ("DM_SNRB", 0, 64, 50),
        66: ("DM_HHCB", 0, 64, 80), 68: ("DM_HHPB", 0, 64, 64), 70: ("DM_HHOB", 0, 64, 64),
    })
    return k

def kit_mix():
    k = kit_b()
    k.update({
        35: ("DM_KICKB", -1, 90, 64), 38: ("DM_SNRBREAK", 0, 64, 64), 39: ("DM_CLAP", 0, 64, 70),
        40: ("DM_SNRBREAK", 2, 64, 64), 42: ("DM_HHCB", 0, 64, 72), 46: ("DM_HHOB", 0, 80, 64),
    })
    return k

def kit_b2():
    k = kit_b()
    k.update({35: ("DM_KICKGAB", 0, 64, 64), 59: ("DM_KICKB", 0, 60, 100), 84: ("DM_KICKB", 0, 64, 64)})   # 35 = gabberkick
    return k

KITS = [("808", kit_a()), ("MIX", kit_mix()), ("909", kit_b()), ("HARD", kit_b2())]

# ---- patterns: a line per instrument; x accent, o normal, g soft, . rest (16 steps a bar)
KICK, SNARE, CLAP, RIM, CHH, PHH, OHH, CRASH, RIDE, COW, TAMB, SHAK, BHI, BLO, TLO, TMID, THI = \
    36, 38, 39, 37, 42, 44, 46, 49, 51, 56, 54, 58, 55, 57, 41, 45, 48
VEL = {"x": 127, "o": 100, "g": 60, ".": 0}

def bars(*parts):
    """'x...x...' (16) or two bars (32); a single bar is repeated"""
    s = "".join(parts).replace(" ", "")
    return s if len(s) == 32 else (s * 2)[:32] if len(s) == 16 else s

def style(name, rows, length=32):
    out = []
    for note, pat in rows:
        p = bars(pat) if length == 32 else pat.replace(" ", "")[:16]
        out.append((note, [VEL[c] for c in p.ljust(32, ".")]))
    return (name, length, out)

FOUR = "x...x...x...x..."
STYLES = {}

# BASIC
STYLES[11] = style("HOUSE 1", [(KICK, FOUR), (CLAP, "....x.......x..."), (OHH, "..o...o...o...o."), (CHH, "o.g.o.g.o.g.o.g.")])
STYLES[12] = style("HOUSE 2", [(KICK, FOUR), (CLAP, "....x.......x..."), (CHH, "..o...o...o...o.")], length=16)
STYLES[13] = style("HOUSE 3", [(KICK, FOUR), (CLAP, "....x.......x..."), (CHH, "gogogogogogogogo"), (OHH, "..o...o...o...o."), (SHAK, "g.g.g.g.g.g.g.g.")])
STYLES[14] = style("HIPHOP 1", [(KICK, "x.....x...x....." + "x.....x..x..x..."), (SNARE, "....x.......x..."), (CHH, "o.o.o.o.o.o.o.o.")])
STYLES[15] = style("HIPHOP 2", [(KICK, "x..x......x....." + "x..x....x.x....."), (SNARE, "....x.......x..g"), (CHH, "o.goo.goo.goo.go")])
STYLES[16] = style("REGGAE 1", [(KICK, "........x......."), (RIM, "........x......."), (CHH, "..o...o...o...o."), (OHH, "..............o.")])
STYLES[17] = style("REGGAE 2", [(KICK, FOUR), (RIM, "....x.......x..."), (CHH, "o.o.o.o.o.o.o.o."), (OHH, "..o...o...o...o.")])
STYLES[18] = style("POP", [(KICK, "x.......x.x....." + "x.......x.x..x.."), (SNARE, "....x.......x..."), (CHH, "o.o.o.o.o.o.o.o."), (TAMB, "....o.......o...")])

# ROCK
ROCK_K = ["x.......x.x.....", "x.x.....x.x.....", "x......xx.......", "x.......xx..x...", "x...x...x...x...",
          "x.....x.x.......", "x.x...x.x.x.....", "x.......x...x.x."]
for i in range(8):
    hat = [(CHH, "o.o.o.o.o.o.o.o.")] if i % 3 == 0 else [(RIDE, "o.o.o.o.o.o.o.o.")] if i % 3 == 1 else [(OHH, "o.o.o.o.o.o.o.o.")]
    fill = "............" + ("oooo" if i % 2 else "xxxx")
    rows = [(KICK, ROCK_K[i]), (SNARE, "....x.......x..." + "....x.......x" + ("ooo" if i % 2 else "...")), (CRASH, "x" + "." * 31)] + hat
    if i >= 4: rows.append((TMID, "." * 16 + fill[:12] + ("oo.." if i % 2 else "..oo")))
    STYLES[21 + i] = style(f"ROCK {i + 1}", rows)

# TECHNO/HOUSE 1-24: combinations of kick, clap, hi-hat and percussion
TK = ["x...x...x...x...", "x...x...x...x.x.", "x...x...x..xx...", "x..x..x...x...x.", "x...x...x...x..o"]
TC = [(CLAP, "....x.......x..."), (SNARE, "....x.......x..."), (CLAP, "............x..."), (RIM, "..x..x....x..x..")]
TH = [[(OHH, "..o...o...o...o.")], [(CHH, "gogogogogogogogo")], [(CHH, "o.o.o.o.o.o.o.o."), (OHH, "..o...o...o...o.")],
      [(RIDE, "..o...o...o...o."), (CHH, "o.g.o.g.o.g.o.g.")], [(SHAK, "gogogogogogogogo"), (OHH, "..o...o...o...o.")]]
TP = [[], [(COW, "..o..o...o..o...")], [(RIM, "...o..o....o..o.")], [(TAMB, "....o.......o...")],
      [(TLO, "." * 26 + "o.o..."), (THI, "." * 24 + "o.o.....")], [(BHI, "...o...o..o....."), (BLO, ".o......o...o...")]]
for i in range(24):
    rows = [(KICK, TK[i % 5])] + [TC[(i // 5 + i) % 4]] + TH[(i * 2 + i // 5) % 5] + TP[(i * 7) % 6]
    if i % 8 == 7: rows.append((CRASH, "x" + "." * 31))
    STYLES[31 + i + (i // 8) * 2] = style(f"TECHNO {i + 1}", rows)

# HIPHOP/R&B 1-16
HK = ["x.....x...x.....", "x..x......x.....", "x......x..x.....", "x.x.......x..x..", "x.....xx....x...",
      "x..x..x...x.....", "x.......x.x..x..", "x...........x..."]
for i in range(16):
    snare = "....x.......x..." if i % 4 != 3 else "....x..g....x.g."
    hat = "o.o.o.o.o.o.o.o." if i % 2 == 0 else "ogoooogoogooooog"
    rows = [(KICK, HK[i % 8] + HK[(i + 3) % 8]), (SNARE if i % 3 else CLAP, snare), (CHH, hat)]
    if i >= 8: rows.append((OHH, "..............o."))
    if i % 5 == 2: rows.append((RIM, "..g...g...g...g."))
    if i % 4 == 1: rows.append((SHAK, "g.g.g.g.g.g.g.g."))
    STYLES[61 + i + (i // 8) * 2] = style(f"HIPHOP {i + 1}", rows)

# DNB/2STEP
DNB = [
    [(KICK, "x.........x....."), (SNARE, "....x.......x..."), (CHH, "o.o.o.o.o.o.o.o.")],
    [(KICK, "x.x.......x....."), (SNARE, "....x.......x..g"), (CHH, "gogogogogogogogo")],
    [(KICK, "x.........xx...."), (SNARE, "....x..g....x..."), (RIDE, "o.o.o.o.o.o.o.o.")],
    [(KICK, "x......x..x....."), (SNARE, "....x.......x.g."), (CHH, "o.goo.goo.goo.go"), (OHH, "..........o.....")],
    [(KICK, "x.....x..x......"), (CLAP, "....x.......x..."), (CHH, "..o...o...o...o."), (SHAK, "gogogogogogogogo")],
    [(KICK, "x.......x.x..x.."), (SNARE, "....x.......x..."), (CHH, "o.o.o.o.o.o.o.o."), (RIM, "...g..g....g..g.")],
    [(KICK, "x..x......x....."), (CLAP, "....x.......x..."), (OHH, "..o...o...o...o."), (CHH, "o...o...o...o...")],
    [(KICK, "x.........x..x.."), (SNARE, "....x..x.x..x..x"), (CHH, "gogogogogogogogo"), (CRASH, "x" + "." * 31)],
]
for i, rows in enumerate(DNB):
    STYLES[81 + i] = style(f"DNB 2STP {i + 1}", rows)

# glitch hop, lo-fi, drill, ambient
BRK, BRK2, BLIP, BLIP2, ZAP, ZAP2, ZING, SNR40, KSH = 86, 88, 89, 91, 93, 95, 96, 40, 60
TLO, TMID, THI, COW = 41, 45, 48, 56
B9 = [   # (name, intended tempo × 10, rows)
 ("GLITCH HOP 1", 1000, [(KICK, "x......x..x....." + "x.x....x.....x.."), (BRK, "........x......."), (CHH, "o.goo.g.o.googog"),
                          (OHH, "......o........."), (ZAP, "................" + "...............g"), (BLIP, "...g............" + "...........g....")]),
 ("GLITCH HOP 2", 1000, [(KICK, "x..x...x..x...x." + "x......x.x......"), (BRK, "........x.....g." + "........x..g.ggg"),
                          (CHH, "oo.o..oooo.o...o" + "o.oo..o.oooo.o.."), (ZING, "x..............." + "................"), (ZAP2, "....g.......g...")]),
 ("GLITCH HOP 3", 1050, [(KICK, "x.....x...x....." + "x.....x.x...x..."), (CLAP, "........x......."), (CHH, "o.gog.g.o.gog.go"),
                          (ZAP, "..............gg" + "..............g."), (BLIP2, "......g........." + "..g.......g.....")]),
 ("GLITCH HOP 4",  950, [(KICK, "x.x.......x..x.." + "x.x......x......"), (BRK, "........x......." + "........x...g.g."), (OHH, "..o.......o....."),
                          (CHH, "g...ggg.g...gggg"), (ZING, "................" + "............x..."), (BLIP, "....g.....g.....")]),
 ("LO-FI 1",      880, [(KICK, "x.......x.x....." + "x..x....x......."), (SNARE, "....x.......x..."), (CHH, "o.g.o.goo.g.o.go"),
                          (SHAK, "..g...g...g...g."), (RIM, "................" + "...........g....")]),
 ("LO-FI 2",      860, [(KICK, "x......x.x......" + "x.......x..x...."), (RIM, "....x.......x..."), (CHH, "g.o.g.o.g.o.g.og"),
                          (OHH, "..............o." + "................"), (TAMB, "............g...")]),
 ("LO-FI 3",      900, [(KICK, "x.........x....." + "x......x..x....."), (SNARE, "....x.......x..."), (RIDE, "o..go..go..go..g"),
                          (RIM, "..........g....." + "......g........."), (OHH, "................" + "..............g.")]),
 ("LO-FI 4",      840, [(KICK, "x..g....x.g....." + "x.......x..g.x.."), (SNARE, "....x.......x..g"), (SHAK, "gogogogogogogogo"),
                          (CHH, "o...o...o...o.o."), (TAMB, "................" + "............o...")]),
 ("DRILL 1",     1700, [(KICK, "x.........x....." + "x.x.......x..x.."), (BRK, "....x....x..x..." + "....x....x..x..."),
                          (BRK2, ".......g.......g" + "......g..g...ggg"), (CHH, "ogogogogogogogog")]),
 ("DRILL 2",     1700, [(KICK, "x..x.x....x.x..." + "xx......x..x.xx."), (BRK, "....x.....x....." + "....x...x...gogx"),
                          (BRK2, "......gg.....gxg" + "..g....g.ggg...."), (CHH, "o.go.gogo.g.gogo"),
                          (ZAP, "..........g....g" + "..........g.g..."), (BLIP, ".g.......g......")]),
 ("DRILL 3",     1650, [(KICK, "x.x.......xx...." + "x.x.......x....."), (BRK, "....x..g.g..x..g" + "....x..g.g..xgxg"), (RIDE, "o.o.o.o.o.o.o.o."),
                          (BRK2, ".g.....g........" + "...........g..g."), (OHH, "................" + "..........o.....")]),
 ("DRILL 4",     1750, [(KICK, "x....x..x..x...." + "x.x..x....x....."), (BRK, "....x.......x..." + "....x...x.x.x..."), (CHH, "ogogogogogogogog"),
                          (TLO, "................" + "..............go"), (TMID, "................" + "............go.."), (THI, "................" + "..........go...."), (ZAP2, ".......g.......g")]),
 ("AMBIENT 1",    800, [(KICK, "x..............." + "........x......."), (RIM, "......g........." + "......g.....g..."),
                          (SHAK, "g...g...g...g..."), (BLIP2, ".............g.." + "................")]),
 ("AMBIENT 2",    800, [(KICK, "x..............." + "................"), (CHH, "o.....g...o....." + "o.....g...o...g."), (RIM, "....o.......o..."),
                          (BHI, "..........o....." + "...o............"), (TAMB, "........g.......")]),
 ("AMBIENT 3",    700, [(KICK, "x..x............" + "x..x............"), (BLO, "........g......." + "........g...g..."), (BHI, "...........g...." + "......g........."),
                          (SHAK, "..g...g...g...g.")]),
 ("AMBIENT 4",    760, [(BLIP2, "g.......g......." + "g.......g...g..."), (COW, "................" + ".....g.........."), (RIM, "......g.........."[:16]),
                          (CHH, "....g.......g..." + "....g.......g.g."), (KICK, "x..............." + "................")]),
]
for i, (name, tempo, rows) in enumerate(B9):
    STYLES[91 + i if i < 8 else 101 + (i - 8)] = style(name, rows)

# rave, ambient house, dubstep, gabber, happy hardcore
BB = [   # (name, intended tempo × 10, rows)
 ("BIG BEAT 1",  1300, [(KICK, "x.....x...x....." + "x.....x..xx....."), (BRK, "....x.......x..." + "....x.......x.g."), (BRK2, ".......g......g." + "..g....g........"),
                        (CHH, "o.o.o.o.o.o.o.o."), (OHH, "..............o." + "......o.......o.")]),
 ("BIG BEAT 2",  1350, [(KICK, "x.x.......x....." + "x.x.....x.x....."), (BRK, "....x.......x..." + "....x.....g.x..."), (RIDE, "o.go.go.o.go.go."),
                        (TAMB, "....o.......o..."), (CLAP, "................" + "............x...")]),
 ("AMB HOUSE", 1120, [(KICK, "x...x...x...x..."), (RIM, "..g...g...g...g."), (SHAK, "gogogogogogogogo"), (OHH, "..o...o...o...o."),
                        (BLO, "................" + "...........g....")]),
 ("DUBSTEP 1",   1400, [(KICK, "x..............." + "x.........x....."), (BRK, "........x......."), (CHH, "o..o..o...o..o.." + "o..o..o...o.o.o."),
                        (RIM, "...........g...." + "..g.........g...")]),
 ("DUBSTEP 2",   1400, [(KICK, "x.........x....." + "x..x............"), (CLAP, "........x......."), (BRK2, "........x......."),
                        (SHAK, "..g...g...g..g.g"), (OHH, "................" + "......o.........")]),
 ("GABBER",      1800, [(35, "x...x...x...x..."), (OHH, "..o...o...o...o."), (CLAP, "................" + "....x.......x...")]),
 ("HAPPY HC", 1700, [(KICK, "x...x...x...x..."), (OHH, "..o...o...o...o."), (CLAP, "....x.......x..."), (CHH, "g.g.g.g.g.g.g.g."),
                        (SNARE, "................" + "............gogx")]),
 ("RAVE BREAK",  1400, [(KICK, "x.........x....." + "x.x.......x....."), (BRK, "....x..g.x..x..g" + "....x..g.g..x.gx"), (CHH, "o.o.o.o.o.o.o.o."),
                        (OHH, "..............o." + "......o.........")]),
]
for i, (name, tempo, rows) in enumerate(BB):
    STYLES[111 + i] = style(name, rows)

NUMS = [10 * a + b for a in range(1, 9) for b in range(1, 9)] + list(range(91, 99)) + list(range(101, 109)) + list(range(111, 119))
assert sorted(STYLES) == NUMS, set(NUMS) ^ set(STYLES)

def emit(outdir):
    c = ["/* n434_rhythm_data.c - GENERATED by tools/n434/gen_rhythm.py. Don't edit by hand.",
         " * Our own drum kits and rhythm patterns. */",
         '#include "n434_rhythm_data.h"', ""]
    c.append("const N434DrumKit n434_drum_kits[] = {")
    for name, k in KITS:
        c.append(f'    {{ "{name}", {{')
        row = []
        for n in range(LO, LO + N):
            m, t, d, tn = k.get(n, ("DM_NONE", 0, 64, 64))
            row.append(f"{{ {m}, {t}, {d}, {tn} }}")
        for i in range(0, N, 4):
            c.append("        " + ", ".join(row[i:i + 4]) + ",")
        c.append("    } },")
    c.append("};")
    c.append(f"const int n434_drum_nkits = {len(KITS)};")
    c.append("")
    c.append("const N434ArpStyle n434_rhythm_styles[N434_NRSTY] = {")
    names = []
    for nr, num in enumerate(NUMS, 1):
        name, length, rows = STYLES[num]
        names.append(name)
        orig = [r[0] for r in rows] + [128] * (16 - len(rows))
        c.append(f"    {{ {length}, {len(rows)}, {{ {', '.join(map(str, orig))} }}, {{   /* {nr:02d} {name} */")
        for _, v in rows:
            c.append("        { " + ", ".join(map(str, v)) + " },")
        c.append("    } },")
    c.append("};")
    c.append("const char *const n434_rhythm_names[N434_NRSTY] = {")
    for i in range(0, len(names), 4):
        c.append("    " + ", ".join(f'"{n}"' for n in names[i:i + 4]) + ",")
    c.append("};")
    h = ["/* n434_rhythm_data.h - GENERATED by tools/n434/gen_rhythm.py. */",
         "#ifndef N434_RHYTHM_DATA_H", "#define N434_RHYTHM_DATA_H",
         '#include "n434_drums.h"', '#include "n434_arp.h"', "",
         f"#define N434_NRSTY {len(NUMS)}                                /* rhythm patterns 01..{len(NUMS)} */",
         "extern const N434ArpStyle n434_rhythm_styles[N434_NRSTY];   /* row note = drum key */",
         "extern const char *const n434_rhythm_names[N434_NRSTY];", "", "#endif", ""]
    open(os.path.join(outdir, "n434_rhythm_data.c"), "w").write("\n".join(c) + "\n")
    open(os.path.join(outdir, "n434_rhythm_data.h"), "w").write("\n".join(h))

if __name__ == "__main__":
    emit(sys.argv[1] if len(sys.argv) > 1 else "src")
