// where the music is, in between the answers of the FM-1: they come some 14 times a second, and later while you draw. seen: what it answered (len: the
// steps of that pattern), at time t in ms; at: the step to show at time t, -1 = nothing plays. It learns the tempo from the answers and never steps back
// for a small difference; a jump, or no answer for a while, and it does as it is told
function makeClock() {
  let play = -1, len = 16, step = 0, last = 0, n = 0, ms = 0, marks = [], ref = null, shown = 0;
  return {
    seen(pl, s, l, t) {
      if (pl < 0) { play = -1; ref = null; ms = 0; marks = []; return; }
      if (pl !== play || l !== len || !ref || t - last > 1500 || (ms && t - last > ms * l * .7)) { play = pl; len = l; step = s; n = shown = s; marks = [[t, n]]; ref = [t, n]; last = t; return; }
      const d = (s - step + l) % l; step = s; n += d;
      if (d) { marks.push([(last + t) / 2, n]); while (t - marks[0][0] > 4000) marks.shift(); const a = marks[0], b = marks.at(-1); if (b[1] - a[1] >= 4) ms = (b[0] - a[0]) / (b[1] - a[1]); }
      last = t;
      if (!ms) { ref = [t, n]; return; }
      const e = ref[1] + (t - ref[0]) / ms, off = e < n ? n - e : e >= n + 1 ? n + 1 - e : 0;   // (the FM-1 is somewhere in step n)
      if (Math.abs(off) > 2) { ref = [t, n]; shown = n; } else ref = [t, e + off * .4];
    },
    at(t) {
      if (play < 0 || !ref) return -1;
      if (ms) shown = Math.max(shown, Math.floor(ref[1] + Math.min(t - ref[0], 1500) / ms)); else shown = Math.max(shown, n);
      return shown % len;
    },
  };
}
