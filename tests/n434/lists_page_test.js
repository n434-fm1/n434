// SPDX-License-Identifier: GPL-3.0-only
// n434-setlist.html and n434-roll.html against the whole firmware on the host (tests/n434/edit_fw.c), also with lost messages and while the music runs.
//   node tests/n434/lists_page_test.js build/n434/edit_fw
const { load, start } = require('./page_link.js');
const { check, line, link, rnd, dice, lossy, end } = start(process.argv[2]);
const L = load('setlist', 'getLists,putList,getNames'), R = load('roll', 'getPatterns,getPattern,putPattern,putNote,sumOf,hearNote,makeClock,getPlace,setRun,choose');
const list = p => p.notes.map(q => q.join()).sort().join(' ');
(async () => {
  // ---- the SET LIST
  let s = await L.getLists(link); check(s.list.length === 0 && s.used.every(x => !x) && !s.waits && !s.live, 'LISTS: nothing yet');
  for (const [n, a, b, c] of [[0, 9, 80, 29], [3, 10, 81, 30], [19, 11, 82, 160]]) await line(`SETUP ${n} ${a} ${b} ${c}`);
  const n = await L.getNames(link); check(n.length === 20 && n.filter(x => x).length === 3 && n[0].every(x => x) && n[3].every(x => x) && n[19][2], 'NAMES: ' + n[0].join(', ') + ' | ' + n[19].join(', '));
  s = await L.getLists(link); check(s.used.map((x, i) => x && i + 1).filter(x => x).join() === '1,4,20', 'LISTS: SETUP 1, 4 and 20');
  check((await L.putList(link, [4, 1, 20, 1])) === 0 && (s = await L.getLists(link), s.list.join() === '4,1,20,1' && s.waits), 'LIST: in that order, and it waits to be stored');
  check((await line('KEEP')) === '0' && !(await L.getLists(link)).waits && (await line('BOOT')).trim() === '4 1 20 1', 'stored, and there again after switching on');
  await R.setRun(link, true); await L.putList(link, [20]); check((await line('KEEP')) === '1' && (await L.getLists(link)).waits, 'while the music runs it waits, so the sound goes on'); await R.setRun(link, false); await line('WAIT 5'); check((await line('KEEP')) === '0', 'and it is stored when the music stands still');
  const bytes = l => Buffer.from([0x7D, 0x4E, 0x34, 0x19, ...l]).toString('hex'), rc = r => parseInt(r.slice(10, 12), 16);
  check(rc(await line(bytes([1, 0, 4, ...Array(29).fill(0)]))) === 2 && rc(await line(bytes([21, ...Array(31).fill(0)]))) === 2 && (await L.getLists(link)).list.join() === '20', 'a hole, or a SETUP that cannot be: refused');
  check((await L.putList(link, Array(32).fill(1))) === 0 && (await L.getLists(link)).list.length === 32, 'all 32 lines');
  await line('LIVE 1'); check((await L.putList(link, [1])) === 3 && (await L.getLists(link)).list.length === 32, 'LIVE: refused'); await line('LIVE 0');
  check((await L.putList(link, [])) === 0 && !(await L.getLists(link)).list.length, 'empty again');
  // ---- the patterns
  let g = await R.getPatterns(link, 2), p = await R.getPattern(link, 2, 0); check(g.syn === 2 && g.pat === 0 && g.list.length === 16 && g.list.every(x => !x.n && !x.sum && x.bars === 1) && p.bars === 1 && p.on && !p.notes.length, 'PATTERNS: all empty');
  await line('NOTE 0 60 4 100'); await line('NOTE 2 60 4 90'); await line('NOTE 4 64 16 127'); p = await R.getPattern(link, 2, 0); g = await R.getPatterns(link, 2);
  check(list(p) === '0,60,2,100,0 2,60,4,90,0 4,64,16,127,0' && R.sumOf(p) === p.sum && g.list[0].sum === p.sum && g.list[0].n === 3, 'drawn on the FM-1, read by the page, with the same sum');
  // notes at random: the page works out the same pattern as the firmware
  let q = { bars: 4, on: true, notes: [] }, r = 0; check((await R.putPattern(link, 2, 0, p.sum, q)) === 0, 'PUT: emptied, 4 bars');
  for (let i = 0; i < 300; i++) { const x = [dice(64), 58 + dice(6), 1 + dice(16), 1 + dice(127), 0], o = R.putNote(q.notes, x); if (!o) { q.notes = q.notes.slice(20); await R.putPattern(link, 2, 0, (await R.getPattern(link, 2, 0)).sum, q); continue; } q = { ...q, notes: o }; await line('NOTE ' + x.slice(0, 4).join(' ')); const f = await R.getPattern(link, 2, 0); if (list(f) !== list(q) || R.sumOf(q) !== f.sum) r++; }
  check(!r, '300 notes at random: the page and the firmware make the same of them');
  for (const loss of [0, .15]) {
    lossy.drop = loss; lossy.lost = 0; let bad = 0;
    for (let i = 0; i < 40; i++) { const k = dice(3), a = dice(16), was = await R.getPattern(link, k, a); let l = []; for (let j = dice(i % 8 ? 64 : 200); j--;) l = R.putNote(l, [dice(64), 24 + dice(85), 1 + dice(64), 1 + dice(127), rnd() < .5 ? dice(15) : 0]) || l; const w = { bars: [1, 2, 4][dice(3)], on: rnd() < .8, notes: l }; if (await R.putPattern(link, k, a, was.sum, w) !== 0) bad++; const f = await R.getPattern(link, k, a); if (list(f) !== list(w) || f.bars !== w.bars || f.on !== w.on) bad++; }
    check(!bad, `40 whole patterns, there and back (${lossy.lost} messages lost)`);
  }
  lossy.drop = 0; p = await R.getPattern(link, 2, 0);
  await line('NOTE 0 100 1 1'); const mine = { ...p, notes: R.putNote(p.notes.slice(0, 30), [5, 70, 1, 1, 0]) }, theirs = await R.getPattern(link, 2, 0); check((await R.putPattern(link, 2, 0, p.sum, mine)) === 1 && list(await R.getPattern(link, 2, 0)) === list(theirs), 'changed on the FM-1 in the meantime: refused, nothing is lost');
  const hex = async b => rc(await line(Buffer.from([0x7D, 0x4E, 0x34, 0x1D, ...b]).toString('hex'))), sum = (await R.getPattern(link, 0, 5)).sum, S = [sum & 127, sum >> 7 & 127, sum >> 14 & 127, sum >> 21 & 127];
  check(await hex([0, 5, ...S, 3, 1, 0]) === 2 && await hex([0, 5, ...S, 1, 1, 1, 0, 60, 0, 0, 0]) === 2 && await hex([0, 5, ...S, 1, 1, 2, 0, 60, 0, 9, 0, 60, 0, 9, 0]) === 2 && await hex([0, 5, ...S, 1, 1, 1, 0, 60, 0, 9, 64]) === 2 && await hex([0, 5, ...S, 1, 1, 1, 68, 60, 0, 9, 2]) === 2 && await hex([0, 5, ...S, 1, 1, 1, 64, 60, 0, 9, 7]) === 2 && await hex([0, 5, ...S, 1, 1, 2, 0, 60, 0, 9]) === 2 && await hex([3, 5, ...S, 1, 1, 0]) === 2, 'patterns that are no good: refused');
  for (const [w, a] of [['LIVE 1', 'LIVE 0'], ['REC 1', 'REC 0']]) { await line(w); check((await R.putPattern(link, 0, 5, sum, mine)) === 3 && (await R.choose(link, 0, 3)) === 3 && (await R.setRun(link, true)) === 3 && (await R.hearNote(link, 0, 60, 100)) === 3, w + ': all refused'); await line(a); }
  // ---- while the music runs
  for (let k = 0; k < 3; k++) for (let a = 0; a < 16; a++) await R.putPattern(link, k, a, (await R.getPattern(link, k, a)).sum, { bars: 1, on: true, notes: [] });
  check((await R.hearNote(link, 1, 60, 100)) === 0 && (await line('WAIT 20'), +(await line('VOICES')) > 0), 'HEAR: a note');
  await line('WAIT 4000'); let a = { bars: 1, on: true, notes: [[0, 48, 16, 100, 0]] }; await R.putPattern(link, 0, 0, 0, a); await R.setRun(link, true); await line('WAIT 30');
  check((await line('DOWN 0')).trim() === '48', 'a long note sounds'); let b = { ...a, notes: [[0, 50, 16, 100, 0]] }; await R.putPattern(link, 0, 0, R.sumOf(a), b); await line('WAIT 200'); check((await line('DOWN 0')).trim() === '', 'moved while it sounds: the old one ends');
  await line('WAIT 2400'); check((await line('DOWN 0')).trim() === '50', 'and the new one is there the next time round');
  check((await R.choose(link, 0, 7)) === 0 && (g = await R.getPlace(link, 0), g.pat === 7 && g.play === 0 && g.run), 'CHOOSE: H, while A still plays'); await line('WAIT 2400'); g = await R.getPlace(link, 0); check(g.play === 7, 'and H from the next bar'); await R.choose(link, 0, 0);
  // the endurance: patterns change all the time, for minutes of music
  let bad = 0, most = 0; const now = [0, 1, 2].map(() => null); const t0 = Date.now(); let ms = 0;
  for (let i = 0; i < 1500; i++) {
    const k = dice(3); if (!now[k]) now[k] = await R.getPattern(link, k, 0);
    let l = now[k].notes; if (rnd() < .4 && l.length) l = l.filter((_, j) => j !== dice(l.length)); else l = R.putNote(l, [dice(64), 36 + dice(40), 1 + dice(16), 1 + dice(127), rnd() < .3 ? dice(10) : 0]) || l.slice(9);
    const w = { bars: rnd() < .05 ? [1, 2, 4][dice(3)] : now[k].bars, on: true, notes: l }; if (await R.putPattern(link, k, 0, R.sumOf(now[k]), w) !== 0) bad++; now[k] = w;
    const m = 1 + dice(200); ms += m; await line('WAIT ' + m); most = Math.max(most, +(await line('VOICES')));
  }
  for (let k = 0; k < 3; k++) if (list(await R.getPattern(link, k, 0)) !== list(now[k])) bad++;
  check(!bad && (await R.getPlace(link, 0)).run, `1500 changes while the music runs (${(ms / 1000).toFixed(0)} s of music in ${((Date.now() - t0) / 1000).toFixed(0)} s, at most ${most} voices)`);
  await R.setRun(link, false); await line('WAIT 50'); const hang = (await line('DOWN 0') + await line('DOWN 1') + await line('DOWN 2')).trim(); await line('WAIT 6000'); check(!hang && (await line('VOICES')) === '0', 'after Stop no note hangs');
  // the line that plays: smooth between answers that come late, never back, never more than a step off
  for (const [bpm, swing, len, late] of [[60, 50, 16, 60], [120, 50, 32, 180], [172, 50, 64, 250], [90, 66, 16, 250], [172, 75, 16, 120]]) {
    const c = R.makeClock(), six = 15000 / bpm, step = t => { const e = Math.floor(t / six / 2), r = t / six / 2 - e; return e * 2 + (r * 100 >= swing ? 1 : 0); };
    let next = 0, was = -1, off = 0, back = 0, jump = 0, raw = 0, n = 0; const from = 3000;
    for (let t = 0; t < 30000; t += 16) {
      if (t >= next) { c.seen(0, step(t) % len, len, t); const x = step(t); if (t > from && x - raw > 1) n++; raw = x; next = t + 60 + rnd() * late; }
      const s = c.at(t); if (t > from) { const d = (s - was + len) % len; if (d > len / 2) back++; else if (d > 1) jump++; const e = Math.abs((s - step(t) % len + len + len / 2) % len - len / 2); if (e > 1) off++; } was = s;
    }
    check(!back && !jump && off < 3, `the line at ${bpm} BPM, swing ${swing}, answers up to ${60 + late} ms apart: ${jump} jumps (${n} without the clock), ${back} back, ${off} times off`);
  }
  end('set list and patterns');
})().catch(e => { console.log('FAIL', e.stack); process.exit(1); });
