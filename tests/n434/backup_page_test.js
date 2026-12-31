// Test of n434-backup.html against the fake FM-1 (tests/n434/backup_dev.c), with lost messages.
//   node tests/n434/backup_page_test.js /tmp/backup_dev
const fs = require('fs'), vm = require('vm'), { spawn } = require('child_process'), readline = require('readline');
const html = fs.readFileSync(__dirname + '/../../n434-backup.html', 'utf8');
const code = html.split('// PROTOCOL BEGIN')[1].split('// PROTOCOL END')[0].replace(/^.*\n/, '');
const ctx = { Uint8Array, Date, JSON, Math, Error, Array, String, Promise, btoa: s => Buffer.from(s, 'binary').toString('base64'), atob: s => Buffer.from(s, 'base64').toString('binary') };
vm.createContext(ctx); vm.runInContext(code + '\nthis.api={hello,readAll,writeAll,toFile,fromFile,pack7,unpack7,erasePlan,without,crc32,KINDS};', ctx);
const api = ctx.api;
const dev = spawn(process.argv[2] || '/tmp/backup_dev'); const rl = readline.createInterface({ input: dev.stdout });
const lines = []; let lw = null;
rl.on('line', l => { if (lw) { const f = lw; lw = null; f(l); } else lines.push(l); });
const devLine = s => new Promise(r => { dev.stdin.write(s + '\n'); if (lines.length) r(lines.shift()); else lw = r; });
let drop = 0, sent = 0, lost = 0; const inbox = []; let waiter = null;
function deliver(m) { if (waiter) { const w = waiter; waiter = null; w(m); } else inbox.push(m); }
let chain = Promise.resolve();
const link = {
  send: b => { sent++;
    if (Math.random() < drop) { lost++; return; }                  // request lost (frame buffer in use)
    const hex = Buffer.from(b.slice(1, -1)).toString('hex');
    chain = chain.then(() => devLine(hex)).then(r => {
      if (r === '-') return;
      if (Math.random() < drop) { lost++; return; }                 // answer lost
      const m = Array.from(Buffer.from(r, 'hex'));
      if (Math.random() < 0.05) setTimeout(() => deliver(m), 30); else deliver(m);   // late at times
    });
  },
  wait: ms => new Promise(res => { if (inbox.length) return res(inbox.shift()); const t = setTimeout(() => { waiter = null; res(null); }, Math.max(40, ms / 20)); waiter = m => { clearTimeout(t); res(m); }; }),
};
let fails = 0; const check = (c, t) => { if (!c) { console.log('FAIL', t); fails++; } else console.log('ok  ', t); };
(async () => {
  // pack7 back and forth
  const r = Uint8Array.from({ length: 256 }, (_, i) => (i * 37 + 11) & 255);
  check(Buffer.from(api.unpack7(api.pack7(r))).equals(Buffer.from(r)), 'pack7/unpack7');
  let boots = 0;
  for (const d of [0, 0.1]) {
    drop = d; sent = lost = 0; ctx.TO = 1;
    const info = await api.hello(link);
    check(info.name === 'N434 1.8.0' && info.regions.length === 5, `HELLO (loss ${d * 100}%): ${info.name}`);
    const h0 = await devLine('HASH');
    const regions = await api.readAll(link, info, () => {});
    const file = api.toFile(info, regions);
    const back = api.fromFile(file, info);
    await devLine('SCRAMBLE');
    check((await devLine('HASH')) !== h0, 'flash changed');
    await api.writeAll(link, back.regions, () => {});
    check((await devLine('HASH')) === h0, `restored = original (loss ${d * 100}%, ${lost} of ${sent} messages lost)`);
    const n = +(await devLine('BOOTS')).split(' ')[0];             // (a lost reply to DONE: the page asks again, so once more)
    check(d ? n >= boots + 1 : n === boots + 1, 'DONE restarts the FM-1');
    boots = n;
  }
  // a file of v1.0 - v1.4 (32 sectors of slots, no SETUPs of their own) on this version: all of it back, and the new places empty
  drop = 0;
  const info = await api.hello(link), S = 4096;
  const fill = (n, f) => Uint8Array.from({ length: n * S }, (_, i) => (i * f + (i >> 8)) & 255);
  const old = [[0xFC000, 1, 3], [0xF4000, 8, 5], [0x97000, 32, 7]].map(([at, sectors, f]) => ({ at, sectors, data: fill(sectors, f) }));
  old[2].data.fill(0xFF, 28 * S);                                  // (slot 7 was never used)
  const f14 = api.toFile({ name: 'N434 1.4.0' }, old), r14 = api.fromFile(f14, info);
  await devLine('SCRAMBLE');
  await api.writeAll(link, r14.regions, () => {});
  let same = true;
  for (const g of old) for (let s = 0; s < g.sectors; s++)
    same = same && (await devLine(`PEEK ${(g.at + s * S).toString(16)} 1000`)) === Buffer.from(g.data.subarray(s * S, s * S + S)).toString('hex');
  check(same, 'a backup of v1.4 comes back whole');
  let empty = true;
  for (let a = 0xB3000; a < 0xE0000; a += S) empty = empty && /^f+$/.test(await devLine(`PEEK ${a.toString(16)} 1000`));
  check(empty, 'and the new places are empty, so SETUPs and rhythms are brought over at the start');
  // the other way round: a file of v1.5 on v1.4
  const i14 = { regions: old.map(g => ({ at: g.at, sectors: g.sectors })) };
  const mk = v => api.toFile({ name: 'N434 1.8.0' }, info.regions.map(r => ({ at: r.at, sectors: r.sectors, data: new Uint8Array(r.sectors * S).fill(v) })));
  let e = ''; try { api.fromFile(mk(1), i14); } catch (x) { e = x.message; }
  check(/newer/.test(e), 'a backup of a newer version is refused');
  const why = (app, fm1, v = 1) => { let m = ''; try { api.fromFile(mk(255).replace('N434 1.8.0', app).replace('"version":1', '"version":' + v), { ...info, name: fm1 }); } catch (x) { m = x.message; } return m; };
  check(/install the newer version first/.test(why('N434 1.9.0', 'N434 1.8.0')) && /install the newer/.test(why('N434 1.10.0', 'N434 1.9.3')) && /install the newer/.test(why('N434 2.0.0', 'N434 1.99.0')), 'also when only its version says so');
  check(!why('N434 1.8.4', 'N434 1.8.0') && !why('N434 1.8.0', 'N434 1.9.0') && !why('N434 1.0.0', 'N434 1.8.0'), 'the same or an older version: welcome');
  check(/newer version of this page/.test(why('N434 1.8.0', 'N434 1.8.0', 2)), 'a newer kind of file is refused');
  e = ''; try { api.erasePlan({ ...info, name: 'N434 1.99.0' }, [], ['sounds']); } catch (x) { e = x.message; }
  check(/newer than this page/.test(e), 'this page does not erase in a newer version');
  e = ''; try { api.fromFile(f14.replace(/"data":"..../, '"data":"'), info); } catch (x) { e = x.message; }
  check(/damaged/.test(e), 'a damaged file is refused');
  e = ''; try { api.fromFile(JSON.stringify({ format: 'n434-backup', app: 'DINGHY 0.6', regions: [] })); } catch (x) { e = x.message; }
  check(/DINGHY/.test(e), 'a backup of another firmware is refused');
  // the page itself: its whole script in a page that isn't one, and its four buttons pressed as you would
  drop = 0;
  const el = {}, ids = [...html.matchAll(/id="(\w+)"/g)].map(m => m[1]);
  for (const i of ids) el[i] = { textContent: '', value: '', disabled: new RegExp(`id="${i}"[^>]* disabled`).test(html), files: [], appendChild(o) { if (!this.value) this.value = o.value; }, click() { return this.onclick && this.onclick(); } };
  let made = null, asked = '';
  const port = { id: 'p', name: 'FM-1', send: b => link.send(b) };
  const midi = { outputs: new Map([['p', port]]), inputs: new Map([['p', { id: 'p', name: 'FM-1' }]]) };
  const page = { Uint8Array, Date, JSON, Math, Error, Array, String, Promise, setTimeout, clearTimeout, btoa: ctx.btoa, atob: ctx.atob,
    document: { getElementById: i => { if (!el[i]) throw new Error('no element ' + i); return el[i]; }, createElement: () => ({ click() {} }) },
    navigator: { requestMIDIAccess: async () => midi }, confirm: q => { asked = q; return true; },
    Blob: class { constructor(p) { made = p.join(''); } }, URL: { createObjectURL: () => 'blob:' } };
  const pump = setInterval(() => { while (inbox.length) { const p = midi.inputs.get('p'); const m = inbox.shift(); if (p.onmidimessage) p.onmidimessage({ data: m }); } }, 1);
  try {
    const scripts = [...html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)];
    vm.createContext(page); for (const s of scripts) vm.runInContext(s[1], page);
    check(scripts.length === 1 && el.connect.onclick && !el.connect.disabled && el.make.disabled, 'the whole script of the page runs');
    await el.connect.onclick();
    check(/^Connected: N434 1\.8\.0/.test(el.status.textContent) && !el.make.disabled && !el.choose.disabled, 'Connect: ' + el.status.textContent);
    const h1 = await devLine('HASH');
    await el.make.onclick();
    check(made && /Done in/.test(el.log.textContent), 'Make a backup');
    el.file.files = [{ name: 'test.n434bak', text: async () => made }]; await el.file.onchange();
    check(/Chosen: test/.test(el.log.textContent) && !el.restore.disabled, 'Choose a file');
    await devLine('SCRAMBLE'); await el.restore.onclick();
    check(/unplug/.test(asked) && /restarts/.test(el.status.textContent) && (await devLine('HASH')) === h1, 'Restore');
    // start afresh: a backup first, then the question; no = nothing happens, yes = empty as before the first start, and the backup brings it back
    const isEmpty = async () => { for (const g of info.regions) for (let s = 0; s < g.sectors; s++) if (!/^f+$/.test(await devLine(`PEEK ${(g.at + s * S).toString(16)} 1000`))) return false; return true; };
    const beside = async () => { let o = ''; for (const g of info.regions) for (const a of [g.at - S, g.at + g.sectors * S]) if (!info.regions.some(h => a >= h.at && a < h.at + h.sectors * S)) o += await devLine(`PEEK ${a.toString(16)} 1000`); return o; };
    await el.connect.onclick(); check(el.wipe.disabled, 'nothing picked: no Erase'); el.w_all.checked = true; el.w_all.onchange(); check(!el.wipe.disabled && el.w_arps.checked && el.w_list.disabled, 'Everything picks all');
    page.confirm = q => { asked = q; return false; }; made = null; asked = '';
    await el.wipe.onclick();
    check(made && /Downloads/.test(asked) && /Nothing was erased/.test(el.log.textContent) && (await devLine('HASH')) === h1 && !el.wipe.disabled, 'Erase everything, and then no: a backup, and all is still there');
    const next = await beside();
    page.confirm = q => { asked = q; return true; }; made = null;
    await el.wipe.onclick();
    check(made && await isEmpty() && (await beside()) === next && /restarts/.test(el.status.textContent) && el.wipe.disabled, 'Erase everything: as new, and nothing beside it touched');
    const saved = made;
    // the power goes halfway: what is left can be read, and erasing again finishes it
    await el.connect.onclick(); el.file.files = [{ name: 'b', text: async () => saved }]; await el.file.onchange(); await el.restore.onclick();
    check((await devLine('HASH')) === h1, 'the backup of that brings everything back');
    await el.connect.onclick(); const send = port.send; let n = 0;
    port.send = b => { if (b[4] === 2 && ++n > 30) return; send(b); };
    await el.wipe.onclick();
    check(/Not everything is erased yet/.test(el.log.textContent) && !(await isEmpty()) && (await devLine('HASH')) !== h1, 'cut off halfway: the page says so');
    port.send = send; await el.connect.onclick(); await el.wipe.onclick(); check(await isEmpty(), 'and erasing again finishes it');
    // a choice: only those places change, and the spare one, which N434 would put things back from
    const sectors = async () => { const m = new Map(); for (const g of info.regions) for (let s = 0; s < g.sectors; s++) m.set(g.at + s * S, await devLine(`PEEK ${(g.at + s * S).toString(16)} 1000`)); return m; };
    const range = (a, n) => Array.from({ length: n }, (_, i) => a + i * S);
    const WHERE = { setups: [...range(0x9F000, 20), ...range(0xB3000, 40)], sounds: range(0xF4000, 8), beats: [...range(0x97000, 4), ...range(0xDD000, 3)], arps: range(0x9B000, 4), settings: [0xFC000], kits: [], list: [] };
    for (const pick of [['setups'], ['sounds'], ['beats'], ['arps'], ['settings', 'kits', 'list'], ['setups', 'list'], ['beats', 'arps', 'sounds']]) {
      await devLine('SCRAMBLE'); await el.connect.onclick();
      el.w_all.checked = true; el.w_all.onchange(); el.w_all.checked = false; el.w_all.onchange();
      el['w_' + pick[0]].checked = true; el['w_' + pick[0]].onchange(); for (const k of pick.slice(1)) if (!el['w_' + k].checked) { el['w_' + k].checked = true; el['w_' + k].onchange(); }
      const was = await sectors(); await el.wipe.onclick(); const now = await sectors(), gone = new Set([...range(0xDB000, 2), ...pick.flatMap(k => WHERE[k])]);
      check([...was].every(([a, d]) => gone.has(a) ? /^f+$/.test(now.get(a)) : now.get(a) === d) && /restarts/.test(el.status.textContent), 'erase only ' + pick.join(', '));
    }
  } catch (x) { check(false, 'the page: ' + x); }
  clearInterval(pump);
  dev.stdin.end(); console.log(fails ? fails + ' FAILED' : 'all good'); process.exit(fails ? 1 : 0);
})().catch(e => { console.log('FAILED', e); process.exit(1); });
