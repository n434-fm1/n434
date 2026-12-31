const get4 = (r, i) => rd2(r, i) + rd2(r, i + 2) * 16384, put4 = v => [...two(v), ...two(v >>> 14)];
const flags = f => ({ live: !!(f & 2), rec: !!(f & 4), saving: !!(f & 16), run: !!(f & 32) });
// the SETUPs: rc, the one you are working on (1..20, 0 = none), which there are, which a newer version made. n: write number n (0..19); without it, only ask
async function setups(link, n = 127) {
  const r = await ask(link, 0x22, [n], undefined, n === 127 ? 500 : 2500, n === 127 ? 6 : 2), bits = i => Array.from({ length: 20 }, (_, k) => !!(r[i + (k / 7 | 0)] >> k % 7 & 1));
  return { rc: r[5], cur: r[6], used: bits(7), newer: bits(10) };
}
