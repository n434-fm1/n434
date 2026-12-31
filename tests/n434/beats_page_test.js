// SPDX-License-Identifier: GPL-3.0-only
// n434-song.html and n434-grid.html against the whole firmware on the host (tests/n434/edit_fw.c), also with lost messages and while the music runs.
//   node tests/n434/beats_page_test.js build/n434/edit_fw
const { load, start } = require('./page_link.js');
const { check, line, link, rnd, dice, lossy, end } = start(process.argv[2]);
const S = load('song', 'getSong,putSong,songSum,songAt,songFrom,setRun,getAt,getNames'), G = load('grid', 'getGrid,putGrid,gridSum,getSteps,putSteps,stepsSum,chooseRhythm,hearDrum,keepRhythm,getKit,getAt,getNames,setRun,spread');
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b), rc = r => parseInt(r.slice(10, 12), 16), raw = async b => rc(await line(Buffer.from([0x7D, 0x4E, 0x34, ...b]).toString('hex')));
const u4 = v => [v & 127, v >> 7 & 127, v >> 14 & 127, v >> 21 & 127], bare = g => ({ len: g.len, rows: g.rows });
const anyLine = () => [dice(17), dice(17), dice(17), dice(177), dice(16), 1 + dice(16)], anySong = n => ({ stop: dice(3), lines: Array.from({ length: n }, anyLine) });
const anyGrid = rows => { const k = Array.from({ length: 64 }, (_, i) => 35 + i).sort(() => rnd() - .5).slice(0, rows); return { len: 1 + dice(32), rows: k.map(x => [x, Array.from({ length: 32 }, () => rnd() < .4 ? 1 + dice(127) : 0)]) }; };
(async () => {
  // ---- the song
  let s = await S.getSong(link), q; check(!s.song.lines.length && s.song.stop === 0 && s.tempo > 40 && s.notes.flat().every(x => !x) && (await S.songAt(link)).state === 0, 'SONG: nothing yet');
  check((await line('LINE')) === '1' && (await line('LINE')) === '2' && (s = await S.getSong(link), s.song.lines.length === 2 && s.bars.length === 2), 'made on the FM-1, read by the page: ' + JSON.stringify(s.song.lines));
  for (const loss of [0, .15]) {
    lossy.drop = loss; lossy.lost = 0; let bad = 0;
    for (let i = 0; i < 40; i++) { const was = await S.getSong(link), w = anySong([32, 0, 1][i] ?? dice(33)); if (await S.putSong(link, was.sum, w) !== 0) bad++; const f = await S.getSong(link); if (!same(f.song, w) || f.sum !== S.songSum(w)) bad++; }
    check(!bad, `40 whole songs, there and back (${lossy.lost} messages lost)`);
  }
  lossy.drop = 0; await line('WAIT 5'); s = await S.getSong(link); const ln = [1, 2, 3, 4, 5, 6], body = l => [1, 1, l[0], l[1], l[2], l[3] & 127, l[3] >> 7, l[4], l[5]];
  let bad = 0; for (const l of [[17, 0, 0, 0, 0, 1], [0, 0, 0, 177, 0, 1], [0, 0, 0, 0, 16, 1], [0, 0, 0, 0, 0, 0], [0, 0, 0, 0, 0, 17]]) if (await raw([0x24, ...u4(s.sum), ...body(l)]) !== 2) bad++;
  if (await raw([0x24, ...u4(s.sum), 3, 0]) !== 2 || await raw([0x24, ...u4(s.sum), 0, 2, ...ln, 1]) !== 2 || await raw([0x24, 1]) !== 2) bad++;
  check(!bad && same((await S.getSong(link)).song, s.song), 'songs that are no good: refused, nothing changed');
  q = { stop: 0, lines: [[1, 1, 1, 1, 0, 1]] }; await S.putSong(link, s.sum, q); await line('LINE'); check((await S.putSong(link, S.songSum(q), { stop: 0, lines: [] })) === 1 && (await S.getSong(link)).song.lines.length === 2, 'changed on the FM-1 in the meantime: refused');
  for (const [w, a] of [['LIVE 1', 'LIVE 0'], ['REC 1', 'REC 0']]) { await line(w); s = await S.getSong(link); check((await S.putSong(link, s.sum, q)) === 3 && (await S.songFrom(link, 0)) === 3 && (await G.chooseRhythm(link, 3)) === 3 && (await G.putGrid(link, 0, (await G.getGrid(link, 0)).sum, anyGrid(3))).rc === 3 && (await G.putSteps(link, { ch: Array(32).fill(50), rt: Array(32).fill(2) })) === 3 && (await G.keepRhythm(link, 0, 90)) === 3, w + ': all refused'); await line(a); }
  // while it plays: 120 BPM, so a bar is 2 s. Lines come and go around the one that plays
  const one = []; for (let i = 0; one.length < 9; i++) if ((await G.getGrid(link, i)).len <= 16) one.push(i + 1);   // (rhythms of one bar)
  const L = n => [0, 0, 0, one[n - 1], 0, 1], put = async lines => { const a = (await S.getSong(link)).sum; return S.putSong(link, a, { stop: 0, lines }); }, at = async () => { const a = await S.songAt(link); return a.state + ':' + a.line; };
  await put([L(1), L(2), L(3), L(4)]); check((await S.songFrom(link, 2)) === 0 && (await line('WAIT 100'), await at()) === '2:2', 'from line 3'); const bar = Math.round(240000 / (await S.getSong(link)).tempo);
  await put([L(1), L(2), L(4), L(3)]); const m1 = await at(); await put([L(3), L(1), L(2), L(4)]); const m2 = await at(); await put([L(1), L(2), L(3), L(4)]); check(m1 === '2:3' && m2 === '2:0' && (await at()) === '2:2', `the line that plays is dragged: the music goes along (${m1} ${m2})`);
  await put([L(9), L(1), L(2), L(3), L(4)]); const a1 = await at(); await put([L(2), L(3), L(4)]); const a2 = await at(); await put([L(2), L(3)]); check(a1 === '2:3' && a2 === '2:1' && (await at()) === '2:1', `lines before and after it come and go: it stays on its own line (${a1} ${a2})`);
  await put([L(2), L(7), L(8)]); await line('WAIT ' + bar); check((await at()) === '2:2', 'its line changed: on to the next one: ' + await at()); await put([L(2), L(7)]); check((await at()) === '3:2', 'its line taken out: it plays to its end'); await line('WAIT ' + bar); check((await at()) === '2:0', 'and then on from the top');
  await put([]); await line('WAIT ' + bar); check((await S.songAt(link)).state === 0 && (await S.songAt(link)).run, 'all lines gone while it plays: the music goes on without a song'); await S.setRun(link, false); check((await S.songFrom(link, 0)) === 2, 'an empty song: refused');
  bad = 0; await put([L(1), L(2)]); await S.songFrom(link, 0); for (let i = 0; i < 300; i++) { const c = await S.getSong(link), l = c.song.lines.slice(); if (rnd() < .5 && l.length < 32) l.splice(dice(l.length + 1), 0, anyLine()); else l.splice(dice(l.length), 1 + dice(3)); if (!l.length) l.push(L(5)); if (await S.putSong(link, c.sum, { stop: 0, lines: l }) !== 0) bad++; await line('WAIT ' + dice(900)); const a = await S.songAt(link); if (!a.run || !a.state || (a.state === 2 && a.line >= l.length)) bad++; }
  check(!bad, '300 changes at random while the song plays'); await S.setRun(link, false); await line('WAIT 50');
  await S.putSong(link, (await S.getSong(link)).sum, { stop: 0, lines: [] });
  // ---- the rhythms
  const names = await G.getNames(link), kit = await G.getKit(link); check(names.length === 176 && names.slice(0, 88).every(x => x.name && !x.own) && names.slice(88).every(x => !x.name && !x.own) && kit.length === 64 && kit[1].startsWith('KICK'), 'NAMES: ' + names[0].name + ', ' + names[87].name + ' | ' + kit.slice(1, 5).join(', '));
  bad = 0; for (let i = 0; i < 176; i++) { const g = await G.getGrid(link, i); if (g.n !== i || g.ed || g.own || g.len < 1 || g.len > 32) bad++; } check(!bad, 'GRID: all 176 read, none changed');
  await G.chooseRhythm(link, 11); let g = await G.getGrid(link); check(g.n === 11 && (await line('RHYTHM?')) === '11 11 0 -1', 'RHYTHM: d12, looked at and still the stored one');
  await line('HIT 3 36 77'); g = await G.getGrid(link, 11); check(g.ed && g.rows.find(r => r[0] === 36)[1][3] === 77 && (await G.getAt(link, 11)).sum === g.sum, 'a hit drawn on the FM-1 comes in view');
  for (const loss of [0, .1]) {
    lossy.drop = loss; lossy.lost = 0; bad = 0;
    for (let i = 0; i < 40; i++) { const was = await G.getGrid(link, 11), w = anyGrid([0, 16, 8, 9][i] ?? dice(17)), r = await G.putGrid(link, 11, was.sum, w), f = await G.getGrid(link, 11); if (r.rc || r.sum !== f.sum || !same(bare(f), w)) bad++; }
    check(!bad, `40 whole rhythms, there and back (${lossy.lost} messages lost)`);
  }
  lossy.drop = 0; await line('WAIT 5'); g = await G.getGrid(link, 11); const mine = anyGrid(4); await line('HIT 0 36 1'); await line('HIT 0 36 2'); check((await G.putGrid(link, 11, g.sum, mine)).rc === 1, 'changed on the FM-1 in the meantime: refused');
  g = await G.getGrid(link, 11); const head = (n, part, len, rows, sum = g.sum, want = 0) => [0x28, n & 127, n >> 7, part, 0, ...u4(sum), ...u4(want), len, rows], r33 = k => [k, ...Array(32).fill(1)], two = { len: 16, rows: [[36, Array(32).fill(1)], [36, Array(32).fill(1)]] };
  check(await raw([...head(176, 0, 16, 0)]) === 2 && await raw(head(11, 0, 0, 0)) === 2 && await raw(head(11, 0, 33, 0)) === 2 && await raw(head(11, 0, 16, 17)) === 2 && await raw([...head(11, 0, 16, 1), 36]) === 2 && await raw([...head(11, 0, 16, 1), ...r33(36)]) === 2 && await raw([...head(11, 0, 16, 2, g.sum, G.gridSum(two)), ...r33(36), ...r33(36)]) === 2 && await raw([...head(11, 1, 16, 9), ...r33(40)]) === 2 && (await G.getGrid(link, 11)).sum === g.sum, 'rhythms that are no good: refused, nothing changed');
  // one edited rhythm at a time
  await G.putGrid(link, 11, g.sum, mine); let o = await G.getGrid(link, 20), r = await G.putGrid(link, 20, o.sum, anyGrid(3)); check(r.rc === 6 && r.kind === 1 && r.no === 11 && same(bare(await G.getGrid(link, 11)), mine), 'another one has changes: asks first, and nothing is lost');
  check((await G.keepRhythm(link, 11, 90)) === 0 && same(bare(await G.getGrid(link, 90)), mine) && !(await G.getGrid(link, 11)).ed && (await line('RHYTHM?')) === '90 90 0 -1' && (await G.getNames(link))[90].own, 'KEEP: on U03, and d12 is as it was');
  {                                                  // messages get lost: stored once, never the built-in one in its place
    let good = 0; lossy.drop = .08; const from = lossy.lost;
    for (let i = 0; i < 40; i++) { const n = i % 11, to = 120 + i, g = await G.getGrid(link, n), q = { len: g.len, rows: [[36, Array.from({ length: 32 }, (_, s) => s < g.len && s % (i % 5 + 2) === 0 ? 1 + dice(127) : 0)], ...g.rows.slice(1)] }; const r = await G.putGrid(link, n, g.sum, q, true); if (r.rc) continue; const rc = await G.keepRhythm(link, n, to), b = await G.getGrid(link, to); if (rc === 0 && b.own && !b.ed && same(bare(b), q) && !(await G.getGrid(link, n)).ed) good++; }
    lossy.drop = 0; check(good === 40, `KEEP with ${lossy.lost - from} messages lost: ${good} of 40`);
  }
  const w20 = anyGrid(3); check((await G.putGrid(link, 20, o.sum, w20)).rc === 0 && (await line('RHYTHM?')) === '90 90 0 20' && same(bare(await G.getGrid(link, 20)), w20), 'one that is not chosen: it waits'); await G.chooseRhythm(link, 20); check((await line('RHYTHM?')) === '20 20 1 -1', 'and is there when you choose it');
  o = await G.getGrid(link, 30); check((await G.putGrid(link, 30, o.sum, mine, true)).rc === 0 && !(await G.getGrid(link, 20)).ed && same(bare(await G.getGrid(link, 30)), mine), 'force: the other one goes back to what is stored');
  check((await line('REBOOT 90')) === '1' && same(bare(await G.getGrid(link, 90)), { len: mine.len, rows: mine.rows.map(([k, v]) => [k, v.map((x, i) => i < mine.len ? x : 0)]) }), 'U03 is in flash');
  await G.putGrid(link, 30, (await G.getGrid(link, 30)).sum, bare(o)); check(!(await G.getGrid(link, 30)).ed, 'back to what is stored: no longer changed'); await line('ARPHIT 2 60 99'); o = await G.getGrid(link, 5); r = await G.putGrid(link, 5, o.sum, mine); check(r.rc === 6 && r.kind >= 2 && r.kind <= 4, 'an arpeggio with changes: asks first too'); check((await G.putGrid(link, 5, o.sum, mine, true)).rc === 0, 'force: that goes');
  // the steps
  let t = await G.getSteps(link); check(t.ch.every(x => x === 100) && t.rt.every(x => x === 1) && t.locks.every(x => !x), 'STEPS: all as usual ' + JSON.stringify(t)); t = { ch: t.ch.map(() => dice(101)), rt: t.rt.map(() => 1 + dice(4)) }; check((await G.putSteps(link, t)) === 0 && (o = await G.getSteps(link), same(o.ch, t.ch) && same(o.rt, t.rt)) && (await G.getAt(link)).steps === G.stepsSum(t), 'PUT STEPS');
  check(await raw([0x2B, ...Array(32).fill(101), ...Array(32).fill(1)]) === 2 && await raw([0x2B, ...Array(32).fill(1), ...Array(32).fill(5)]) === 2, 'steps that are no good: refused'); await G.putSteps(link, { ch: Array(32).fill(100), rt: Array(32).fill(1) });
  check((await G.hearDrum(link, 36, 100)) === 0 && (await G.hearDrum(link, 99, 100)) === 3, 'HIT: a drum'); check(G.spread(3, 8).map(Number).join('') === '10010010' && G.spread(0, 4).every(x => !x) && G.spread(5, 5).every(x => x), 'spread evenly');
  // while the music runs, for minutes: rhythms change, others are chosen, and stored
  await G.setRun(link, true); bad = 0; let ms = 0; const t0 = Date.now();
  for (let i = 0; i < 600; i++) {
    const n = (await G.getAt(link)).chosen, was = await G.getGrid(link, n), w = rnd() < .1 ? anyGrid(dice(17)) : { len: rnd() < .1 ? 1 + dice(32) : was.len, rows: was.rows.map(([k, v]) => [k, v.map(x => rnd() < .05 ? (x ? 0 : 1 + dice(127)) : x)]) };
    r = await G.putGrid(link, n, was.sum, w, rnd() < .5); if (r.rc && r.rc !== 6) bad++; else if (r.rc === 6 && await G.keepRhythm(link, r.no, 88 + dice(20)) !== 0) bad++; else if (!r.rc && !same(bare(await G.getGrid(link, n)), w)) bad++;
    if (rnd() < .1) await G.chooseRhythm(link, dice(176)); const m = dice(400); ms += m; await line('WAIT ' + m); const a = await G.getAt(link); if (!a.run || a.step >= a.len) bad++;
  }
  check(!bad, `600 changes while the rhythm runs (${(ms / 1000).toFixed(0)} s of music in ${((Date.now() - t0) / 1000).toFixed(0)} s)`); await G.setRun(link, false);
  // the song goes on while its rhythm is edited, and one that it doesn't play
  await S.putSong(link, (await S.getSong(link)).sum, { stop: 0, lines: [[0, 0, 0, 41, 0, 2], [0, 0, 0, 51, 0, 2]] }); await S.songFrom(link, 0); await line('WAIT 100'); check((await G.chooseRhythm(link, 3)) === 3, 'a song plays: no other rhythm can be chosen');
  for (const n of [40, 50]) { const f = await G.getGrid(link, n); check((await G.putGrid(link, n, f.sum, mine, true)).rc === 0 && same(bare(await G.getGrid(link, n)), mine) && (await G.getAt(link)).play === 40, `rhythm ${n + 1} changed while the song plays 41`); }
  await line('WAIT ' + 2 * bar * 2); check((await G.getAt(link)).song && (await S.songAt(link)).run, 'and it goes on'); await S.setRun(link, false);
  end('song and drum grid');
})().catch(e => { console.log('FAIL', e.stack); process.exit(1); });
