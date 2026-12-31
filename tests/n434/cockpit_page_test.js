// SPDX-License-Identifier: GPL-3.0-only
// n434-cockpit.html against the whole firmware on the host (tests/n434/edit_fw.c): what it reads, every control, with lost messages, and with the FM-1 played at the same time.
//   node tests/n434/cockpit_page_test.js build/n434/edit_fw
const { load, start } = require('./page_link.js');
const { check, line, link, rnd, dice, lossy, end } = start(process.argv[2]);
const C = load('cockpit', 'getState,move,pad,act,getOrder,getNames,getRhythms,putRow,LEVEL,MUTE,FILTER,RESO,THROW,FEEL,AMOUNT,HUMAN,LATE,TEMPO,DO_LIVE,DO_PLAY,DO_READY,DO_NEXT,DO_LOOP'), S = load('song', 'getSong,putSong');
const raw = async (...b) => [...Buffer.from((await line(Buffer.from([0x7D, 0x4E, 0x34, ...b]).toString('hex'))).replace('-', ''), 'hex')];
let seq = 0; const st = s => C.getState(link, s), act = (what, v) => C.act(link, seq = seq % 127 + 1, what, v), pad = (i, d) => C.pad(link, seq = seq % 127 + 1, i, d), run = async ms => { for (; ms > 0; ms -= 200) { await st(); await line('LOOP ' + Math.min(ms, 200)); } };
const store = async n => (await raw(0x22, n))[5];
(async () => {
  let q, s = await st(); check(!s.live && !s.run && !s.now && s.step === 127 && s.tempo > 400 && s.level.every(v => v > 0) && s.filter === 0 && !(await C.getOrder(link)).all.length, 'STATE: ' + JSON.stringify(s));
  check((await raw(0x31)).length === 0 && (await raw(0x32, 0, 0, 1)).length === 0 && (await raw(0x33, 0, 1, 1)).length === 0 && (await raw(0x33, 1, 11, 1)).length === 0 && (await raw(0x34, 0, 0, 0)).length === 0, 'messages that are no good: no answer');
  check((await act(C.DO_LIVE, 1)) === 2 && !(await st()).live, 'LIVE without a SETUP: refused');
  // every control outside LIVE: its ends arrive, one further is refused
  let bad = [];
  for (const [n, k, max, get] of [['LEVEL', 4, 127, (s, k) => s.level[k]], ['MUTE', 4, 1, (s, k) => +s.mute[k]], ['FEEL', 1, 3, s => s.feel], ['AMOUNT', 1, 100, s => s.amount], ['HUMAN', 1, 10, s => s.human], ['LATE', 4, 12, (s, k) => s.late[k]]])
    for (let t = 0; t < k; t++) for (const v of [max, 0, max >> 1]) { const rc = await C.move(link, C[n], t, v); s = await st(); if (rc || get(s, t) !== v) bad.push([n, t, v, rc, get(s, t)]); if (await C.move(link, C[n], t, max + 1) !== 2) bad.push([n, 'over']); }
  check(!bad.length, 'volume, mute, groove: all values ' + JSON.stringify(bad)); check((await C.move(link, C.TEMPO, 0, 1234)) === 0 && (await st()).tempo === 1234 && (await C.move(link, C.TEMPO, 0, 100)) === 2, 'tempo'); check((await C.move(link, 10, 0, 0)) === 2 && (await C.move(link, 0, 4, 0)) === 2, 'what does not exist: refused');
  check((await line('CK')).split(' ')[4] === '63', 'the player has the volume too');
  for (const w of [C.FILTER, C.RESO, C.THROW]) if (await C.move(link, w, 0, 1) !== 3) bad.push(w); check(!bad.length && (await act(C.DO_READY, 1)) === 3 && (await act(C.DO_LOOP, 1)) === 3 && (await act(C.DO_NEXT, 0)) === 3, 'filter, throw, next and loop outside LIVE: refused');
  await line('REC 1'); check((await C.move(link, 0, 0, 9)) === 3 && (await pad(0, true)) === 3 && (await act(C.DO_PLAY, 1)) === 3 && (await st()).rec, 'while recording: refused'); await line('REC 0'); await pad(0, false);
  for (let t = 0; t < 4; t++) await C.move(link, C.LEVEL, t, 100), await C.move(link, C.LATE, t, 0); for (const w of ['FEEL', 'AMOUNT', 'HUMAN']) await C.move(link, C[w], 0, 0); for (let t = 0; t < 4; t++) await C.move(link, C.MUTE, t, 0);
  // the pads, each one, and let go when the page goes away
  await act(C.DO_PLAY, 1); await run(300); s = await st(); check(s.run && s.step < 64 && s.runs[3] && s.meter[3] > 0, 'PLAY: step ' + s.step + ', meters ' + s.meter);
  for (let i = 0; i < 11; i++) { await pad(i, true); await run(40); const on = (await st()).pads[i]; await pad(i, false); await run(40); const off = (await st()).pads[i]; if (!on || (off && !(i > 1 && i < 6))) bad.push([i, on, off]); if (i > 1 && i < 6) { await pad(i, true); await pad(i, false); if ((await st()).pads[i]) bad.push(i); } }
  check(!bad.length, 'all 11 pads: on and off ' + JSON.stringify(bad));
  await pad(0, true); await line('LOOP 900'); const h1 = await line('CK'); await line('LOOP 300'); const h2 = await line('CK'); check(h1.startsWith('1 1 1') && h2.startsWith('0 0 0'), `the page goes away with FILL held: let go and the meters off (${h1} / ${h2})`); await pad(0, false);
  await pad(0, true); await run(2000); check((await line('CK')).startsWith('1 1 1'), 'held for 2 s while the page is there: stays'); await pad(0, false);
  // the same action asked twice does nothing the second time
  await raw(0x33, 99, 2, 1); await raw(0x33, 99, 2, 1); check((await st()).pads[2], 'a pad asked twice: once'); await raw(0x33, 100, 2, 0); await pad(2, true); await pad(2, false);
  const one = await raw(0x34, 101, 5, 0), again = await raw(0x34, 101, 5, 0); check(one[6] === 3 && again[6] === 3 && one[5] === 101, 'refused, and asked again: refused'); await act(C.DO_PLAY, 0); await run(20); check(!(await st()).run, 'stop');
  // four SETUPs, the second with a song
  await C.move(link, C.TEMPO, 0, 1200); await store(0); await C.move(link, C.TEMPO, 0, 1300); await S.putSong(link, (await S.getSong(link)).sum, { stop: 0, lines: [[0, 0, 0, 1, 0, 2], [0, 0, 0, 2, 0, 1]] }); await store(1); await S.putSong(link, (await S.getSong(link)).sum, { stop: 0, lines: [] }); await C.move(link, C.TEMPO, 0, 1400); await store(2); await C.move(link, C.TEMPO, 0, 1500); await store(5);
  const names = await C.getNames(link); check(names.length === 20 && names[0] && names[0].every(x => x) && names[5] && !names[3], 'NAMES: ' + names[0]); let o = await C.getOrder(link); check(o.all.join() === '1,2,3,6', 'ORDER: ' + o.all); check((await C.getRhythms(link, 0)).length === 8 && (await C.getRhythms(link, 0))[0].length > 2, 'rhythm names: ' + (await C.getRhythms(link, 0))[0]);
  check((await act(C.DO_LIVE, 1)) === 0 && (s = await st(), s.live && s.now === 6), 'LIVE on, SETUP 6'); check((await act(C.DO_NEXT, 0)) === 0 && (s = await st(), s.next === 1 && s.when === 0) && (await act(C.DO_NEXT, 4)) === 2, 'NEXT is SETUP 1');
  await act(C.DO_PLAY, 1); await run(200); check((await act(C.DO_READY, 1)) === 0 && (await st()).when === 2, 'ready'); await act(C.DO_READY, 0); check((await st()).when === 0, 'called off'); await act(C.DO_READY, 1); await act(C.DO_READY, 2); check((await st()).when === 3, 'at the next bar'); await run(2000); s = await st(); check(s.now === 1 && s.next === 2 && s.pos === 1 && s.tempo === 1200 && s.when === 0 && s.run, `it came in: SETUP ${s.now}, next is place ${s.next}, ${s.tempo / 10} BPM`);
  await act(C.DO_READY, 1); await run(4200); s = await st(); check(s.now === 2 && s.song && s.lines === 2 && s.times === 2, 'SETUP 2 with its song: line ' + s.line + ', ' + s.pass + ' of ' + s.times); check((await act(C.DO_LOOP, 1)) === 0 && (await run(100), await st()).loop === 1, 'LOOP line'); await run(6000); check((await st()).line === s.line, 'the line goes round'); await act(C.DO_LOOP, 2); await run(20); check((await st()).loop === 2, 'LOOP bar'); await act(C.DO_LOOP, 0); await run(20); check((await st()).loop === 0, 'LOOP off');
  // filter, resonance, throw; the FM-1 is played at the same time
  for (const v of [0, 128, 64, 30]) { await C.move(link, C.FILTER, 0, v); await line('LOOP 5'); if ((await st()).filter !== v - 64 || +(await line('CK')).split(' ')[3] !== v - 64) bad.push(['filter', v, await line('CK')]); } await C.move(link, C.RESO, 0, 99); check(!bad.length && (await st()).reso === 99 && (await C.move(link, C.FILTER, 0, 129)) === 2 && (await C.move(link, C.THROW, 3, 0)) === 2, 'FILTER and RESO ' + JSON.stringify(bad));
  await C.move(link, C.THROW, 1, 0); await line('LOOP 5'); check((await st()).throws.join() === 'false,true,false', 'THROW CHORDS'); await C.move(link, C.FILTER, 0, 10); await act(C.DO_LIVE, 0); await line('LOOP 5'); s = await st(); check(!s.live && s.filter === 0 && s.run && !s.now, 'LIVE off: the filter is off, the music plays on'); await act(C.DO_PLAY, 0);
  // work that is not stored: the FM-1 asks
  await line('KNOB 20 9'); await line('KNOB 21 77'); await line('LOOP 20'); check((q = await act(C.DO_LIVE, 1)) === 0 && (s = await st(), !s.live && s.asks) && (await C.move(link, C.LEVEL, 0, 5)) === 3 && (await pad(0, true)) === 3, `LIVE with work that is not stored: the FM-1 asks, the page waits: rc ${q}, ${s.live} ${s.asks}`);
  await line('SAVING0'); s = await st(); check(!s.asks, 'the question is gone'); await pad(0, false); await store(0); check((await act(C.DO_LIVE, 1)) === 0 && (await st()).live, 'stored: LIVE goes on');
  // lost messages: every tap once, every last value there
  for (const loss of [.1, .25]) { lossy.drop = loss; lossy.lost = 0; bad = []; let m = (await st()).pads[2];
    for (let i = 0; i < 60; i++) { const k = dice(4), v = dice(128); await C.move(link, C.LEVEL, k, v); await pad(2, true); await pad(2, false); m = !m; const f = await st(); if (f.level[k] !== v || f.pads[2] !== m) bad.push(i); if (f.pads[0]) bad.push('fill'); }
    check(!bad.length, `60 pads and 60 volumes with ${lossy.lost} messages lost ${bad}`); }
  lossy.drop = 0; await line('WAIT 5');
  // a long and wild show: everything at random, numbers come in, never stuck
  await act(C.DO_PLAY, 1); bad = []; let nums = new Set, t0 = Date.now(), held = [];
  for (let i = 0; i < 1500; i++) { const x = dice(12); if (x < 4) await C.move(link, dice(9), dice(3), dice(4)); else if (x < 6) { const k = [0, 1, 6, 7, 8, 9, 10][dice(7)]; await pad(k, !held[k]); held[k] = !held[k]; } else if (x < 7) await act(C.DO_NEXT, dice(4)); else if (x < 9) await act(C.DO_READY, dice(3)); else if (x < 10) await act(C.DO_LOOP, dice(3)); else if (rnd() < .1) await act(C.DO_PLAY, dice(2)); else await act(C.DO_PLAY, 1); await run(dice(300)); const f = await st(); nums.add(f.now); if (!f.live || f.now > 6 || f.next > 4 || f.when > 3 || f.meter.some(v => v > 14) || (f.run && f.step > 63)) bad.push(JSON.stringify(f)); }
  for (const k of [0, 1, 6, 7, 8, 9, 10]) await pad(k, false); await run(50); check(!bad.length && nums.size === 4 && !(await st()).pads.some((v, i) => v && (i < 2 || i > 5)), `1500 things at random, ${nums.size} numbers played (${((Date.now() - t0) / 1000).toFixed(0)} s) ${bad.slice(0, 2)}`);
  // the screen
  check((await line('SCREEN')) === '-', 'the screen is not sent when nobody asks'); await st(2); const rows = (await line('SCREEN')).split(' ').slice(0, -1), px = new Uint32Array(57600); let no = 0; for (const r of rows) if (!C.putRow([...Buffer.from(r, 'hex')], px)) no++;
  const fb = await line('FB'); let diff = 0; for (let i = 0; i < 57600; i++) { const c = parseInt(fb.slice(4 * i, 4 * i + 4), 16), r = c >> 11, g = c >> 5 & 63, b = c & 31, w = (0xFF000000 | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)) >>> 0; if (w !== px[i]) diff++; }
  check(rows.length > 240 && !no && !diff, `the screen of the FM-1: ${rows.length} messages, ${rows.join('').length / 2} bytes, ${diff} pixels differ`); check(!C.putRow([0xF0, 0x7D, 0x4E, 0x34, 1, 0, 0, 0, 0, 0, 0xF7], px) && !C.putRow([0xF0, 0x7D, 0x46, 0x53, 1, 127, 1, 0, 0, 9, 1, 1, 1, 0xF7], px), 'other messages: not drawn');
  await st(0); await line('WAIT 3100'); check((await line('SCREEN')) === '-', 'closed: it stops');
  end('cockpit');
})().catch(e => { console.log('FAIL', e.stack); process.exit(1); });
