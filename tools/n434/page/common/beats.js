// the sum over the bytes of a song or a rhythm, as bt_hash in app_beats.inc
const hash = bytes => { let h = 2166136261; for (const b of bytes) h = Math.imul(h ^ b, 16777619); return (h >>> 0) % 2 ** 28; };
const NRHY = 176, NBUILT = 88, NONE = 16383, OTHER = 6, noFit = () => new Error('This page does not fit the version of N434 on the FM-1.');
const rhyName = n => n < NBUILT ? 'd' + String(n + 1).padStart(2, '0') : 'U' + String(n - NBUILT + 1).padStart(2, '0');
async function getNames(link) {                      // of each rhythm: { own, name }
  const o = [];
  for (let k = 0; k * 8 < NRHY; k++) { const r = await ask(link, 0x2F, [k], r => r[5] === k); for (let i = 6, j = 0; j < 8; j++) { const own = !!r[i]; let s; [s, i] = text(r, i + 1); o.push({ own, name: s }); } }
  return o;
}
// where GRID is on the FM-1. n: also the sum of that rhythm
async function getAt(link, n = 0) {
  const r = await ask(link, 0x29, two(n)); if (r.length !== 27) throw noFit();
  return { ...flags(r[5]), chosen: rd2(r, 6), play: rd2(r, 8) === NONE ? -1 : rd2(r, 8), step: r[10], len: r[11], sum: get4(r, 12), steps: get4(r, 16), kit: r[20], song: !!r[21], own: get4(r, 22) };
}
