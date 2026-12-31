// SPDX-License-Identifier: GPL-3.0-only
// Erasing with n434-backup.html, and then the real firmware on what is left (tests/n434/erase_fw.c): what was picked is gone, all the rest is
// still there, for every choice, and also when the power went after any part of it.
//   node tests/n434/erase_test.js build/n434/erase_fw
const fs = require('fs'), vm = require('vm'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const html = fs.readFileSync(__dirname + '/../../n434-backup.html', 'utf8');
const ctx = { Uint8Array, DataView, Date, Math, Error, Array, String, Promise, JSON }; vm.createContext(ctx);
vm.runInContext(html.split('// PROTOCOL BEGIN')[1].split('// PROTOCOL END')[0].replace(/^.*\n/, '') + '\nthis.api={erasePlan,KINDS};', ctx);
const { erasePlan, KINDS } = ctx.api, S = 4096, fw = path.resolve(process.argv[2]), dir = fs.mkdtempSync(path.join(os.tmpdir(), 'erase-'));
const info = { board: 0, regions: [[0xFC000, 1], [0xF4000, 8], [0x97000, 28], [0xB3000, 42], [0xDD000, 3]].map(([at, sectors]) => ({ at, sectors })) };
const FULL = { setups: 6, sounds: 12, beats: 5, arps: 4, kits: 2, list: 3, settings: 1 };
let fails = 0, n = 0;
const jobs = [];
for (const kind of [0, 1]) {
  const base = path.join(dir, 'full' + kind);
  execFileSync(fw, ['fill', base, String(kind)]);
  const fl = fs.readFileSync(base), regions = info.regions.map(g => ({ ...g, data: Uint8Array.from(fl.subarray(g.at, g.at + g.sectors * S)) }));
  jobs.push({ f: base, pick: [], cut: false });
  for (let m = 1; m < 128; m++) {
    const pick = KINDS.filter((_, i) => m >> i & 1);
    if (pick.includes('settings') && !(pick.includes('kits') && pick.includes('list'))) continue;
    const plan = erasePlan(info, regions, pick), units = plan.flatMap(g => Array.from({ length: g.sectors }, (_, s) => [g.at + s * S, g.data.subarray(s * S, s * S + S)]));
    const ends = [units.length]; if (pick.length === 1 || pick.length === KINDS.length || m === 11) for (let c = 1; c < units.length; c += 1 + (units.length >> 4)) ends.push(c);
    for (const c of ends) {
      const d = Buffer.from(fl), f = path.join(dir, `${kind}-${m}-${c}`);
      units.slice(0, c).forEach(([at, b], i) => { d.fill(0xFF, at, at + S); if (c === units.length || i < c - 1) d.set(b, at); });   // (cut: the last one is only erased)
      fs.writeFileSync(f, d); jobs.push({ f, pick, cut: c < units.length });
    }
  }
}
for (let i = 0; i < jobs.length; i += 40) {
  const part = jobs.slice(i, i + 40), out = execFileSync(fw, ['look', ...part.map(j => j.f)]).toString().trim().split('\n');
  part.forEach((j, k) => {
    const got = Object.fromEntries((out[k] || '').split(' ').map(x => x.split('=')));
    const bad = KINDS.filter(q => j.pick.includes(q) ? !j.cut && +got[q] !== 0 : +got[q] !== FULL[q]);
    n++; if (bad.length) { fails++; if (fails < 10) console.log('FAIL', path.basename(j.f), 'picked', j.pick.join(','), j.cut ? '(cut off)' : '', '->', out[k]); }
  });
}
fs.rmSync(dir, { recursive: true });
console.log(`erase: ${n} starts of the firmware, ${fails} failed`); process.exit(fails ? 1 : 0);
