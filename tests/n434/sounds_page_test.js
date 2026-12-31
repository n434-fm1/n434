// SPDX-License-Identifier: GPL-3.0-only
// n434-sounds.html against the whole firmware on the host (tests/n434/edit_fw.c), also with lost messages.
//   node tests/n434/sounds_page_test.js build/n434/edit_fw build/n434/sounds.json
const fs = require('fs'), vm = require('vm'), { spawn } = require('child_process'), readline = require('readline');
const html = fs.readFileSync(__dirname + '/../../n434-sounds.html', 'utf8');
let fails = 0; const check = (c, t) => { console.log(c ? 'ok  ' : 'FAIL', t); if (!c) fails++; };
const script = html.split('<script>')[1].split('</script>')[0], ctx = { Math, Date, JSON, Promise, Error, Object, Number, String, Map, Array };
new vm.Script(script);                                              // (the whole script of the page is good)
vm.createContext(ctx); vm.runInContext(script + '\nthis.api={DATA,fits,ONLY,INFO,TRY,SWITCH,P,N,PARTS,VAR,getState,getSound,setOne,setAll,setTrack,storeAt,loadSlot,getUsers,sumOf,toFile,fromFile,show,limits};', ctx);
const A = ctx.api, { P, N } = A;
const dev = spawn(process.argv[2], { env: { ...process.env, ASAN_OPTIONS: 'detect_leaks=0' }, stdio: ['pipe', 'pipe', 'inherit'] }), rl = readline.createInterface({ input: dev.stdout });
dev.on('exit', c => { if (c) { console.log('FAIL the firmware stopped with code', c); process.exit(1); } });
const waiting = []; rl.on('line', l => waiting.shift()(l));
const line = s => new Promise(r => { waiting.push(r); dev.stdin.write(s + '\n'); });
let seed = 434; const rnd = () => (seed = Math.imul(seed, 1103515245) + 12345 >>> 0) / 2 ** 32;   // (the same losses each time)
let drop = 0, inbox = [], waiter = null, lost = 0;
const link = {
  send: b => { inbox = []; if (rnd() < drop) { lost++; return; }
    line(Buffer.from(b.slice(1, -1)).toString('hex')).then(r => { if (r === '-') return; if (rnd() < drop) { lost++; return; } const m = [...Buffer.from(r, 'hex')]; if (waiter) waiter(m); else inbox.push(m); }); },
  wait: ms => new Promise(res => { if (inbox.length) return res(inbox.shift()); const t = setTimeout(() => { waiter = null; res(null); }, drop ? 60 : ms); waiter = m => { clearTimeout(t); waiter = null; res(m); }; }),
};
const same = (a, b) => a.every((x, i) => x === b[i] || i === N.P_TEMPO);
(async () => {
  check(JSON.stringify(A.DATA) === JSON.stringify(JSON.parse(fs.readFileSync(process.argv[3], 'utf8'))), 'the settings and names in the page are those of this firmware (else: sh tools/n434/sounds/make.sh)');
  const seen = new Set(A.PARTS.flatMap(p => p[3].map(c => c[0]))), var_ = new Set(A.VAR.flat().filter(x => x != null).map(n => P[n].id));
  check(P.every(p => p.id === 'P_TEMPO' || var_.has(p.id) || seen.has(p.id) || (p.id === 'P_OSC_SW' && seen.has('ON1') && seen.has('ON2'))) && [...seen].every(id => /^VAR\d$/.test(id) || id in N || A.SWITCH[id]), 'every setting is on the page, except the tempo');
  check((await line('PAGES')).trim() === A.ONLY.map(id => N[id]).sort((a, b) => a - b).join(' '), 'marked as only on this page: just the ' + A.ONLY.length + ' settings that the FM-1 has no page for');
  let s = await A.getState(link), g = await A.getSound(link);
  check(s.syn === 2 && s.slot === 0 && !s.edited && s.name === A.DATA.presets[0], 'STATE: LEAD with sound 001 ' + s.name);
  check(A.sumOf(g.v) === s.sum && g.v.every((v, i) => v >= P[i].min && v <= P[i].max), 'GET: all values, and the same sum');
  for (const loss of [0, 0.15]) {
    drop = loss; lost = 0; let bad = 0; const want = g.v.slice();
    for (const p of P) for (const v of [p.min, p.max]) {
      if (p.id === 'P_TEMPO') continue;
      const r = await A.setOne(link, 2, p.n, v); want[p.n] = v; if (r.rc || r.v !== v) bad++;
      if (!loss && +(await line('AUDIO ' + p.n)) !== v) bad++;       // (it is in the sound too)
    }
    g = await A.getSound(link);
    check(!bad && same(g.v, want), `SET: every setting to its lowest and highest value (${lost} messages lost)`);
  }
  drop = 0;
  // the quick starts: good values, no two the same in a list, and each one can be heard
  const loud = async () => (await line('PLAY')).split(' ').map(Number);
  let lists = 0, starts = 0; const odd = [];
  for (const [name, , , , list] of A.PARTS) if (list) {
    lists++;
    for (const [i, [what, r]] of list.entries()) {
      starts++;
      const q = A.DATA.basic.slice(); for (const [n, x] of r) { if (!Number.isInteger(x) || x < P[n].min || x > P[n].max) odd.push(what + ': ' + P[n].id); q[n] = x; }
      if (list.findIndex(z => A.fits(z[1], q)) !== i) odd.push(what + ': looks like another one');
      await A.setAll(link, 2, q); const [rms, peak] = await loud(); if (process.env.SHOW) console.log(name, '|', what, '|', rms, peak);
      if (!(peak > -30 && rms < -8)) odd.push(what + ': ' + rms + ' ' + peak + ' dB');   // (the peak: over a whole second a short tick is quiet)
    }
  }
  // the i of each block: there for all, and what it says to try gives another sound each time
  check(A.PARTS.every(p => A.INFO[p[0]] && A.INFO[p[0]].length === 2) && Object.keys(A.INFO).length === A.PARTS.length, 'every block has its explanation');
  const dull = [];
  for (const [name, steps] of Object.entries(A.TRY)) { const got = []; for (const o of steps) { const q = A.DATA.basic.slice(); for (const id in o) q[N[id]] = o[id]; await A.setAll(link, 2, q); const m = await line('PLAY'); if (process.env.SHOW) console.log(name, JSON.stringify(o), m); if (got.includes(m)) dull.push(name); got.push(m); } }
  check(!dull.length, 'what the explanations say to try can be heard ' + dull.join(', '));
  check(!odd.length, `${starts} quick starts in ${lists} lists ${odd.join(', ')}`);
  check((await A.setOne(link, 0, N.P_CUTOFF, 5)).rc === 1 && (await A.setAll(link, 1, g.v)) === 1 && (await A.storeAt(link, 0, 3)) === 1 && (await A.loadSlot(link, 0, 3)) === 1, 'the wrong track: refused');
  check((await A.setOne(link, 2, N.P_TEMPO, 900)).rc === 2, 'the tempo: refused');
  check((await line('7d4e341202')) === '-' && (await line('7d4e341409')) === '-' && (await line('7d4e341710')) === '-' && (await line('7d4e341302')) === '-' && (await line('7d4e3450')) === '-', 'half and unknown requests: no answer');
  // a sound to a file, back, to another track and to a USER place
  await A.loadSlot(link, 2, 41); g = await A.getSound(link);
  const file = A.toFile('X', g.v);
  check((await A.setTrack(link, 0)) === 0 && (await A.getState(link)).syn === 0, 'TRACK: BASS');
  const b = await A.getSound(link), all = A.fromFile(file, b.v);
  check((await A.setAll(link, 0, all)) === 0 && (g = await A.getSound(link), same(g.v, all) && g.v[N.P_TEMPO] === b.v[N.P_TEMPO]), 'ALL: a sound from a file, the tempo stays');
  check(+(await line('AUDIO ' + N.P_CUTOFF)) === all[N.P_CUTOFF], 'ALL is in the sound too');
  await line('LIVE 1'); check((await A.storeAt(link, 0, 100)) === 3 && (await A.getState(link)).live, 'LIVE: storing is locked'); await line('LIVE 0');
  await line('REC 1'); check((await A.storeAt(link, 0, 100)) === 3 && (await A.setTrack(link, 1)) === 3 && (await A.loadSlot(link, 0, 1)) === 3, 'recording: storing, tracks and sounds are locked'); await line('REC 0');
  check((await A.getUsers(link)).every(x => x === ''), 'no USER sounds yet');
  check((await A.storeAt(link, 0, 100)) === 0 && (s = await A.getState(link), s.slot === 260 && !s.edited), 'STORE: in U101');
  const u = await A.getUsers(link); check(u.length === 128 && u[100] === s.name && u.filter(x => x).length === 1, 'USERS: ' + u[100]);
  await A.loadSlot(link, 0, 7); await A.loadSlot(link, 0, 260); check(same((await A.getSound(link)).v, all), 'U101 comes back as it was stored');
  await line('KNOB ' + N.P_CUTOFF + ' 33'); check((await A.getState(link)).sum !== s.sum && (await A.getSound(link)).v[N.P_CUTOFF] === 33, 'a knob on the FM-1 shows in STATE');
  check((await A.setTrack(link, 3)) === 0 && (s = await A.getState(link), s.trk === 3 && s.syn === 0), 'TRACK: DRUMS, the sound of BASS stays in view');
  let threw = 0; for (const t of ['x', '{}', file.replace('"P_CUTOFF"', '"NO"'), file.replace(/"P_RESO": \d+/, '"P_RESO": 999')]) try { A.fromFile(t, b.v); } catch (e) { threw++; } check(threw === 4, 'files that are no good: refused');
  // a file of the first version (1.8.0) opens in every later one, with the same values
  const old = require('fs').readFileSync(__dirname + '/sound-v1.n434snd', 'utf8'), ov = JSON.parse(old).values, o = A.fromFile(old, b.v);
  check(Object.keys(ov).length === 113 && Object.keys(ov).every(k => k in N && o[N[k]] === ov[k]), 'a sound file of v1.8.0 opens as it was');
  const first = JSON.parse(require('fs').readFileSync(__dirname + '/sound-v1-lists.json', 'utf8'));
  check(Object.entries(first).every(([k, l]) => k in N && l.every((x, i) => (P[N[k]].en || [])[i] === x)), 'the choices in the lists still have the numbers of v1.8.0');
  const more = []; A.fromFile(old.replace('"values": {', '"values": { "P_LATER": 5,'), b.v, more); check(more.join() === 'P_LATER', 'a file of a newer version: opens, and the page can tell');
  let stuck = 0; for (const s of Object.values(A.SWITCH)) for (const sw of [0, 1, 2]) { const v = A.DATA.basic.slice(); v[N.P_OSC_SW] = sw; const was = s[1](v), x = s[2](v); if (x == null) continue; v[N[s[0]]] = x; if (s[1](v) === was) stuck++; }
  check(!stuck, 'every switch goes the other way');
  let holes = 0; for (let t = 0; t < 35; t++) { const v = g.v.slice(); v[N.P_INS_TYPE] = t; v[N.P_REV_TYPE] = t % 10; for (const p of P) { const [a, z] = A.limits(v, p.n); for (const x of [a, z]) { v[p.n] = x; const q = A.show(v, p.n); if (typeof q !== 'string' || /undefined|NaN/.test(q)) holes++; } v[p.n] = g.v[p.n]; v[N.P_INS_TYPE] = t; v[N.P_REV_TYPE] = t % 10; } }
  check(!holes, 'every setting has a text');
  dev.stdin.end(); console.log(`sounds page: ${fails} failed`); process.exit(fails ? 1 : 0);
})().catch(e => { console.log('FAIL', e.stack); process.exit(1); });
