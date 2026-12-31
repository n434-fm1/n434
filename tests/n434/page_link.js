// SPDX-License-Identifier: GPL-3.0-only
// For lists_page_test.js and beats_page_test.js: the protocol part of a page, and a USB cable to the whole firmware on the host (edit_fw.c) that can lose messages.
const fs = require('fs'), vm = require('vm'), { spawn } = require('child_process'), readline = require('readline');
// the functions of n434-<f>.html: names, with commas between them
exports.load = (f, names) => {
  const js = fs.readFileSync(`${__dirname}/../../n434-${f}.html`, 'utf8').split('<script>')[1].split('</script>')[0], ctx = { Math, Date, JSON, Promise, Error, Object, Number, String, Map, Set, Array, Uint32Array };
  vm.createContext(ctx); vm.runInContext(js + `\nthis.api={${names}};`, ctx); return ctx.api;
};
exports.start = exe => {
  let fails = 0; const check = (c, t) => { console.log(c ? 'ok  ' : 'FAIL', t); if (!c) fails++; };
  const dev = spawn(exe, { env: { ...process.env, ASAN_OPTIONS: 'detect_leaks=0' }, stdio: ['pipe', 'pipe', 'inherit'] }), rl = readline.createInterface({ input: dev.stdout });
  dev.on('exit', c => { if (c) { console.log('FAIL the firmware stopped with code', c); process.exit(1); } });
  const waiting = []; rl.on('line', l => waiting.shift()(l));
  const line = s => new Promise(r => { waiting.push(r); dev.stdin.write(s + '\n'); });
  let seed = 434; const rnd = () => (seed = Math.imul(seed, 1103515245) + 12345 >>> 0) / 2 ** 32, dice = n => Math.floor(rnd() * n);
  const lossy = { drop: 0, lost: 0 }; let inbox = [], waiter = null;   // drop: the part of the messages that gets lost
  const gone = () => rnd() < lossy.drop && !!++lossy.lost;
  const link = {
    send: b => { inbox = []; if (gone()) return;
      line(Buffer.from(b.slice(1, -1)).toString('hex')).then(r => { if (r === '-' || gone()) return; const m = [...Buffer.from(r, 'hex')]; if (m.slice(1, -1).some(x => x > 127)) check(false, 'an answer with a byte over 127'); if (waiter) waiter(m); else inbox.push(m); }); },
    wait: ms => new Promise(res => { if (inbox.length) return res(inbox.shift()); const t = setTimeout(() => { waiter = null; res(null); }, lossy.drop ? 60 : ms); waiter = m => { clearTimeout(t); waiter = null; res(m); }; }),
  };
  const end = name => { dev.stdin.end(); console.log(`${name}: ${fails} failed`); process.exit(fails ? 1 : 0); };
  return { check, line, link, rnd, dice, lossy, end };
};
