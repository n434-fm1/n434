// SPDX-License-Identifier: GPL-3.0-only
// What someone made with v1.8.0 must load in every later version, exactly as it was. tests/n434/keep/ has a backup of v1.8.0 that uses all there is to
// store (SETUPs with songs, 16 patterns, CHANCE per note, TIE, GROOVE, locks and MOTION; sounds, rhythms, arpeggios, drum kits, SET LIST, settings) and every value in it.
// Never make those files again to get this test to pass: they are v1.8.0. A version that stores something new adds files of its own.
// And the other way round: what a later version may leave behind, this one refuses and never writes over (erase_fw newer).
//   node tests/n434/keep_test.js build/n434/erase_fw          node tests/n434/keep_test.js build/n434/erase_fw make <version>   (new files, once per version)
const fs = require('fs'), vm = require('vm'), os = require('os'), path = require('path'), zlib = require('zlib'), { execFileSync } = require('child_process');
const root = __dirname + '/../../', keep = __dirname + '/keep/', fw = path.resolve(process.argv[2]), S = 4096;
const part = (page, api, more = {}) => { const c = { Uint8Array, DataView, Int32Array, Date, Math, Error, Array, String, Promise, JSON, Map, Number, atob, btoa, WebAssembly, ...more }; vm.createContext(c); vm.runInContext(fs.readFileSync(root + page, 'utf8').split('// PROTOCOL BEGIN')[1].split('// PROTOCOL END')[0].replace(/^.*\n/, '') + `\nthis.api={${api}};`, c); return c.api; };
const { toFile, fromFile } = part('n434-backup.html', 'toFile,fromFile');
const VER = fs.readFileSync(root + 'firmware/src/n434.c', 'utf8').match(/#define N434_VER "(.*?)"/)[1];
const info = { name: 'N434 ' + VER, board: 0, regions: [[0xFC000, 1], [0xF4000, 8], [0x97000, 28], [0xB3000, 42], [0xDD000, 3]].map(([at, sectors]) => ({ at, sectors })) };
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'keep-')), run = (...a) => execFileSync(fw, a, { maxBuffer: 1 << 26 }).toString();
let fails = 0; const check = (ok, t) => { if (!ok) fails++; console.log((ok ? 'ok   ' : 'FAIL ') + t); };
if (process.argv[3] === 'make') {
  const f = keep + 'v' + process.argv[4], bin = path.join(dir, 'work');
  if (fs.existsSync(f + '.txt')) throw new Error(f + ' is there already, and stays as it is');
  run('work', bin); const fl = fs.readFileSync(bin);
  fs.writeFileSync(f + '.n434bak.gz', zlib.gzipSync(toFile({ name: 'N434 ' + process.argv[4] }, info.regions.map(g => ({ ...g, data: Uint8Array.from(fl.subarray(g.at, g.at + g.sectors * S)) }))), { level: 9 }));
  fs.writeFileSync(f + '.txt', run('dump', bin));
}
for (const f of fs.readdirSync(keep).filter(x => x.endsWith('.n434bak.gz')).sort()) {
  const v = f.replace('.n434bak.gz', ''), bin = path.join(dir, v), fl = Buffer.alloc(0x100000, 0xFF);
  for (const g of fromFile(zlib.gunzipSync(fs.readFileSync(keep + f)).toString(), info).regions) fl.set(g.data, g.at);
  fs.writeFileSync(bin, fl);
  const got = run('dump', bin).split('\n'), want = fs.readFileSync(keep + v + '.txt', 'utf8').split('\n'), i = want.findIndex((l, k) => l !== got[k]);
  check(i < 0 && got.length === want.length, `the work of ${v}: ${want.length - 1} lines, all as they were` + (i < 0 ? '' : `\n  line ${i + 1} was  ${want[i].slice(0, 160)}\n  and is now  ${(got[i] || '').slice(0, 160)}`));
  const late = run('newer', bin); check(/newer: 0 failed/.test(late), 'and what a later version could have made of it is refused, and stays' + (/newer: 0/.test(late) ? '' : '\n' + late));
}
fs.rmSync(dir, { recursive: true }); console.log(`keep: ${fails} failed`); process.exit(fails ? 1 : 0);
