# gen_intro.py - makes firmware/src/n434/intro_data.h: the pictures at start-up (a loudspeaker of 16 blocks a side, drawn here,
# and a picture of 8, 4 and 2 blocks a side, RGB565) and the voice as IMA-ADPCM (4 bits, 22050 Hz).
#   python3 tools/n434/gen_intro.py picture.png voice.wav firmware/src/n434/intro_data.h
import sys, wave
import numpy as np
from PIL import Image

pic_fn, wav_fn, out_fn = sys.argv[1:4]

def rgb565(r, g, b): return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

img = Image.open(pic_fn).convert('RGB').resize((240, 240), Image.LANCZOS)
p16 = img.resize((16, 16), Image.BOX).quantize(10, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).convert('RGB')
p4 = p16.resize((4, 4), Image.BOX)
RINGS = [(1.3, (214, 150, 112)), (2.6, (160, 108, 128)), (4.1, (60, 48, 64)), (5.4, (124, 80, 112)), (6.7, (60, 26, 74)),
         (7.9, (104, 48, 104)), (9.2, (30, 20, 34)), (99, (0, 4, 16))]            # the loudspeaker: radius in blocks, colour
speaker = Image.new('RGB', (16, 16))
speaker.putdata([next(c for lim, c in RINGS if ((i - 7.5) ** 2 + (j - 7.5) ** 2) ** .5 < lim) for j in range(16) for i in range(16)])
levels = {16: speaker, 8: p16.resize((8, 8), Image.BOX), 4: p4, 2: p4.resize((2, 2), Image.BOX)}

# voice: mono, 22050 Hz, silence at the start and end taken off, normalised
w = wave.open(wav_fn); sr = w.getframerate(); ch = w.getnchannels()
x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(float)
if ch == 2: x = x.reshape(-1, 2).mean(axis=1)
if sr != 22050:
    n = int(len(x) * 22050 / sr)
    x = np.interp(np.arange(n) * sr / 22050, np.arange(len(x)), x)
a = np.abs(x) / (np.abs(x).max() + 1e-9)
nz = np.nonzero(a > 0.01)[0]
x = x[max(0, nz[0] - 200):nz[-1] + 2000]
fade = min(400, len(x) // 4)
x[-fade:] *= np.linspace(1, 0, fade)
x = x / np.abs(x).max() * 30000

STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
        130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166,
        1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845,
        8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]

def adpcm_encode(s):                                   # standard IMA ADPCM (the same arithmetic as the decoder in the app)
    pred, idx, out = 0, 0, []
    for v in s:
        step = STEP[idx]; diff = int(v) - pred; code = 0
        if diff < 0: code = 8; diff = -diff
        d = step >> 3
        if diff >= step: code |= 4; diff -= step; d += step
        step >>= 1
        if diff >= step: code |= 2; diff -= step; d += step
        step >>= 1
        if diff >= step: code |= 1; d += step
        pred = pred - d if code & 8 else pred + d
        pred = max(-32768, min(32767, pred))
        idx = max(0, min(88, idx + IDX[code & 7]))
        out.append(code)
    if len(out) & 1: out.append(0)
    return bytes(out[i] | (out[i + 1] << 4) for i in range(0, len(out), 2))

data = adpcm_encode(x)
with open(out_fn, 'w') as f:
    f.write('/* intro_data.h - made by tools/n434/gen_intro.py: the pictures and the voice at start-up, our own. */\n')
    for n, im in levels.items():
        px = [rgb565(*im.getpixel((i, j))) for j in range(n) for i in range(n)]
        f.write(f'static const uint16_t INTRO_P{n}[{n * n}] = {{\n')
        for i in range(0, len(px), 16): f.write('    ' + ', '.join(f'0x{v:04X}' for v in px[i:i + 16]) + ',\n')
        f.write('};\n')
    f.write(f'#define INTRO_VOICE_N {len(x)}            /* samples at 22050 Hz ({len(x) / 22050:.2f} s) */\n')
    f.write(f'static const uint8_t INTRO_VOICE[{len(data)}] = {{\n')
    for i in range(0, len(data), 24): f.write('    ' + ', '.join(f'{b}' for b in data[i:i + 24]) + ',\n')
    f.write('};\n')
print(f'pictures 16/8/4/2, voice {len(x) / 22050:.2f} s = {len(data)} bytes')
