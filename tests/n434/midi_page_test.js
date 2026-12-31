// Test of n434-midi.html: the notes it makes are those that the whole firmware plays (tests/n434/midi_ref.c), the files are good
// MIDI, reading from a fake FM-1 with lost messages, and the page itself with its buttons.
//   node tests/n434/midi_page_test.js REF.n434bak REF.txt
const fs = require('fs'), vm = require('vm'), zlib = require('zlib');
const html = fs.readFileSync(__dirname + '/../../n434-midi.html', 'utf8');
const between = (a, z) => html.split(a)[1].split(z)[0].replace(/^.*\n/, '');
const bak = fs.readFileSync(process.argv[2], 'utf8'), ref = fs.readFileSync(process.argv[3], 'utf8').split('\n');
let fails = 0; const check = (c, t) => { console.log((c ? 'ok   ' : 'FAIL ') + t); if (!c) fails++; };
const base = { crypto: require('crypto').webcrypto, Uint8Array, Int32Array, DataView, Date, JSON, Math, Error, Array, String, Promise, Map, Set, WebAssembly, setTimeout, clearTimeout, console, atob: s => Buffer.from(s, 'base64').toString('binary') };

function parse(u) {                                     // a MIDI file, read strictly
  let p = 0; const s = n => { const t = Buffer.from(u.subarray(p, p + n)).toString('latin1'); p += n; return t; }, be = n => { let v = 0; while (n--) v = v * 256 + u[p++]; return v; };
  if (s(4) !== 'MThd' || be(4) !== 6 || be(2) !== 1) throw new Error('header');
  const n = be(2), div = be(2), tracks = [];
  for (let i = 0; i < n; i++) {
    if (s(4) !== 'MTrk') throw new Error('track ' + i);
    const end = be(4) + p, t = { name: '', notes: [], cc: [], markers: [], len: 0 }, on = new Map(); let at = 0, done = false;
    const vl = () => { let v = 0, b; do { b = u[p++]; v = v * 128 + (b & 127); } while (b & 128); return v; };
    while (p < end) {
      at += vl(); const st = u[p++];
      if (done) throw new Error('something after the end');
      if (st === 0xFF) { const k = u[p++], len = vl(), d = u.subarray(p, p + len); p += len;
        if (k === 3) t.name = Buffer.from(d).toString(); if (k === 0x51) t.us = d[0] << 16 | d[1] << 8 | d[2]; if (k === 6) t.markers.push([at, Buffer.from(d).toString()]); if (k === 0x2F) { done = true; t.len = at; } continue; }
      const a = u[p++], b = u[p++]; t.ch = st & 15;
      if (a > 127 || b > 127) throw new Error('data byte');
      if (st >> 4 === 9 && b) { if (on.has(a)) throw new Error('note ' + a + ' twice'); on.set(a, at); t.notes.push([at, a, b]); }
      else if (st >> 4 === 8) { if (!on.has(a) || at <= on.get(a)) throw new Error('note off ' + a + ' at ' + at); on.delete(a); }
      else if (st >> 4 === 11) t.cc.push([at, a, b]);
      else throw new Error('status ' + st.toString(16));
    }
    if (on.size || !done || p !== end) throw new Error('open end in ' + t.name);
    tracks.push(t);
  }
  if (p !== u.length) throw new Error('length');
  return { div, tracks };
}

(async () => {
  const ctx = vm.createContext({ ...base });
  vm.runInContext(between('// CORE BEGIN', '// CORE END') + between('// WASM BEGIN', '// WASM END') + '\nthis.api={readFM1,readFile,openPlayer,makeMidi,hello,unb64,WASM,CHUNK};', ctx);
  const api = ctx.api, wasm = zlib.gunzipSync(Buffer.from(api.WASM, 'base64'));
  check(WebAssembly.Module.imports(new WebAssembly.Module(wasm)).length === 1, 'the player needs nothing but the page');
  const pl = await api.openPlayer(wasm);
  check(/^N434 /.test(api.readFile(bak, pl.put)), 'a backup file is read');

  // note for note what the firmware plays
  let n = -1, want = []; const all = [];
  for (const l of ref) if (l.startsWith('SETUP')) { want = []; const [, i, bpm, sw] = l.split(' ').map(Number); all.push({ n: i, bpm, sw, want }); } else if (l) want.push(l);
  let same = 0, total = 0, files = 0, cc = 0;
  for (const s of all) {
    const got = pl.play(s.n, false).events.filter(e => e[0] <= 3).map(e => e.join(' '));
    const cut = a => { const k = a.findIndex(x => x.split(' ')[1] === '-1'); return k < 0 ? a : a.slice(0, k); };   // (after the end only what still sounded is let go)
    const g = cut(got), w = cut(s.want).slice(0, g.length), end = pl.play(s.n, false).bars * 384;
    if (cut(s.want).slice(g.length).some(x => +x.split(' ')[1] < end)) check(false, 'SETUP ' + (s.n + 1) + ' ends too soon');
    total += w.length;
    if (g.join('\n') === w.join('\n')) same++; else { const k = g.findIndex((x, i) => x !== w[i]); console.log(`  SETUP ${s.n + 1}: event ${k} of ${w.length}: ${g[k]}, not ${w[k]}`); }
    const info = pl.setup(s.n);
    if (Math.round(info.bpm * 10) !== s.bpm || info.swing !== s.sw) check(false, 'tempo and swing of SETUP ' + (s.n + 1));
    // and the file has them all: the beginnings of the notes, per track
    for (const opt of [{}, { split: true, straight: true }]) {
      const m = api.makeMidi(pl, s.n, opt), tn = k => x => info.colundi && k < 3 ? pl.colundi(x) : x, f = parse(m.bytes), t0 = f.tracks[0];
      if (f.div !== 96 || Math.abs(6e8 / t0.us - s.bpm) > 0.1 || f.tracks.some(t => t.len !== m.bars * 384) || (info.lines && t0.markers.length !== info.lines) || t0.markers.some(x => x[0] >= m.bars * 384)) check(false, 'file of SETUP ' + (s.n + 1));
      if (!opt.split) for (let k = 0; k < 4; k++) {
        const starts = new Set(w.map(x => x.split(' ').map(Number)).filter(e => e[0] === k && e[3] && e[1] < end).map(e => e[1] + ' ' + tn(k)(e[2])));
        const tr = f.tracks.slice(1).find(t => t.ch === [0, 1, 2, 9][k]), have = new Set(tr ? tr.notes.map(x => x[0] + ' ' + x[1]) : []);
        if (starts.size !== have.size || [...starts].some(x => !have.has(x))) check(false, `SETUP ${s.n + 1}, track ${k}: ${have.size} notes in the file, not ${starts.size}`);
      }
      cc += f.tracks.reduce((q, t) => q + t.cc.length, 0); files++;
      if (info.steps && f.tracks.some(t => t.ch === info.fx && t.notes.length) && f.tracks.some(t => t.cc.length) !== info.motion) check(false, 'knob movements of SETUP ' + (s.n + 1));
    }
  }
  check(same === 20 && total > 2000, `${same} of ${all.length} SETUPs note for note as the firmware plays them (${total} events)`);
  check(files === 40, `${files} MIDI files read back without a fault, ${cc} controllers`);

  // from a fake FM-1, where messages get lost: the same files
  const flash = new Uint8Array(0x100000).fill(0xFF), j = JSON.parse(bak);
  for (const g of j.regions) flash.set(Buffer.from(g.data, 'base64'), g.at);
  const pack7 = d => { const o = []; for (let i = 0; i < d.length; i += 7) { const q = d.slice(i, i + 7); o.push(q.reduce((h, b, k) => h | (b >> 7) << k, 0), ...[...q].map(b => b & 127)); } return o; };
  const a3 = a => [a & 127, a >> 7 & 127, a >> 14 & 127];
  let asked = 0, writes = 0;
  const device = (drop, deliver) => b => {
    asked++;
    if (b[4] > 1) writes++;
    if (Math.random() < drop) return;
    if (b[4] === 0) deliver([0xF0, 0x7D, 0x4E, 0x34, 0, 1, 0, j.regions.length, ...j.regions.flatMap(g => [...a3(g.at), g.sectors]), ...Buffer.from('N434 1.8.0'), 0, 0xF7]);
    else { const at = b[5] | b[6] << 7 | b[7] << 14, len = b[8] | b[9] << 7; if (Math.random() >= drop) deliver([0xF0, 0x7D, 0x4E, 0x34, 1, ...a3(at), 0, ...pack7(flash.subarray(at, at + len)), 0xF7]); }
  };
  const inbox = []; let waiter = null;
  const link = { send: device(0.05, m => { if (waiter) { const w = waiter; waiter = null; w(m); } else inbox.push(m); }), wait: ms => new Promise(r => { if (inbox.length) return r(inbox.shift()); const t = setTimeout(() => { waiter = null; r(null); }, 5); waiter = m => { clearTimeout(t); r(m); }; }) };
  const p2 = await api.openPlayer(wasm); let seen = 0;
  const info = await api.hello(link); await api.readFM1(link, info, p2.put, f => { seen = f; });
  check(seen === 1 && all.every(s => Buffer.from(api.makeMidi(p2, s.n, {}).bytes).equals(Buffer.from(api.makeMidi(pl, s.n, {}).bytes))), `read over SysEx with lost messages: the same files (${asked} messages)`);
  check(writes === 0, 'nothing is ever written');
  const err = f => { try { f(); return ''; } catch (e) { return e.message; } };
  check(/v1.5 or later/.test(err(() => api.readFile('{"format":"n434-backup","app":"N434 1.3.0","regions":[{"at":618496,"sectors":32,"data":""}]}', () => {}))), 'a backup of before v1.5 is refused, with a reason');
  check(/not an N434/.test(err(() => api.readFile('hello', () => {}))), 'another file is refused');

  // the page itself, with its buttons
  const el = {}, clicks = []; let blob = null, name = '';
  const mk = () => ({ textContent: '', value: '', className: '', innerHTML: '', disabled: false, checked: false, files: [], kids: [], appendChild(o) { this.kids.push(o); if (!this.value && o.value) this.value = o.value; }, insertRow() { const r = mk(); r.insertCell = () => { const c = mk(); r.kids.push(c); return c; }; this.kids.push(r); return r; }, click() { if (this.download) name = this.download; return this.onclick && this.onclick(); } });
  for (const m of html.matchAll(/id="(\w+)"/g)) el[m[1]] = mk();
  const port = { id: 'p', name: 'FM-1' }, inp = { id: 'p', name: 'FM-1' };
  port.send = device(0, m => setTimeout(() => inp.onmidimessage && inp.onmidimessage({ data: m }), 0));
  const page = vm.createContext({ ...base, Blob: class { constructor(p) { this.p = p; blob = this; } stream() { return { pipeThrough: () => this.p[0] }; } }, DecompressionStream: class {}, Response: class { constructor(b) { this.b = b; } async arrayBuffer() { return zlib.gunzipSync(Buffer.from(this.b)); } }, URL: { createObjectURL: () => 'blob:' },
    document: { getElementById: i => { if (!el[i]) throw new Error('no element ' + i); return el[i]; }, createElement: mk }, navigator: { requestMIDIAccess: async () => ({ outputs: new Map([['p', port]]), inputs: new Map([['p', inp]]) }) } });
  const scripts = [...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)];
  for (const s of scripts) vm.runInContext(s[1], page);
  await el.connect.onclick();
  check(scripts.length === 1 && /^Read from N434 1\.8\.0/.test(el.status.textContent) && el.list.kids.length === 20, 'Connect: ' + el.status.textContent);
  el.list.kids[4].kids[2].kids[0].onclick();
  check(name === 'n434-setup-05.mid' && parse(blob.p[0]).tracks.length > 1 && /Downloads/.test(el.made.textContent), 'MIDI file: ' + el.made.textContent);
  el.list.kids.length = 0; el.file.files = [{ name: 'x.n434bak', text: async () => bak }]; await el.file.onchange();
  check(/x\.n434bak/.test(el.status.textContent) && el.list.kids.length === 20, 'Choose a file: ' + el.status.textContent);
  console.log(fails ? fails + ' FAILED' : 'all good'); process.exit(fails ? 1 : 0);
})().catch(e => { console.log('FAILED', e); process.exit(1); });
