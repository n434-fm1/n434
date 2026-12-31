// SPDX-License-Identifier: GPL-3.0-only
// Check of n434.html in a browser: speed, stability, accessibility.   node page_check.js <folder with n434.html> <edit_fw> <backup_dev> [playwright]
// A line that starts with FAIL is over its limit.
const { chromium } = require(process.argv[5] || 'playwright'), { spawn } = require('child_process');
const [, , DIR, EDIT, BACKUP] = process.argv; let fails = 0;
const LIST = JSON.parse(/^const DATA = (.*);$/m.exec(require('fs').readFileSync(DIR + '/n434-sounds.html', 'utf8'))[1]).params, ids = k => LIST.findIndex(x => x[0] === k);
const check = (ok, t) => { if (!ok) fails++; console.log((ok ? 'ok   ' : 'FAIL ') + t); };
const dev = f => { const d = spawn(f, { env: { ...process.env, ASAN_OPTIONS: 'detect_leaks=0' } }), q = []; require('readline').createInterface({ input: d.stdout }).on('line', l => q.shift()(l)); return [d, s => new Promise(r => { q.push(r); d.stdin.write(s + '\n'); })]; };
(async () => {
  const [a, edit] = dev(EDIT), [c, back] = dev(BACKUP), b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1300, height: 950 } }); p.setDefaultTimeout(6000);
  const errors = []; p.on('pageerror', e => errors.push(e.message));
  await p.exposeFunction('fw', s => parseInt(s.slice(6, 8), 16) < 16 ? back(s) : edit(s));
  await p.addInitScript(() => {
    window.sent = []; window.gone = false; window.lost = 0; window.RTT = 3;
        navigator.requestMIDIAccess = async () => { const inp = { id: 'i', name: 'N434' }; all.push(inp); return { inputs: new Map([['i', inp]]), outputs: new Map([['o', { id: 'o', name: 'N434', send: async m => {
      sent.push([performance.now(), m[4], m[6] | m[7] << 7]); if (gone || (lost && sent.length % lost === 0)) return;
      const r = await fw([...m.slice(1, -1)].map(x => x.toString(16).padStart(2, '0')).join('')); if (r !== '-') setTimeout(() => all.forEach(i => i.onmidimessage && i.onmidimessage({ data: Uint8Array.from(r.match(/../g).map(h => parseInt(h, 16))) })), RTT);
    } }]]) }; };
    window.long = []; window.all = []; new PerformanceObserver(l => long.push(...l.getEntries().map(e => Math.round(e.duration)))).observe({ type: 'longtask', buffered: true });
  });
  const w = ms => p.waitForTimeout(ms), state = () => p.textContent('#state');
  await p.goto('file://' + DIR + '/n434.html'); const N = Object.fromEntries(['P_AENV_A', 'P_AENV_D'].map(k => [k, ids(k)]));
  const nav = await p.evaluate(() => Math.round(performance.getEntriesByType('navigation')[0].domContentLoadedEventEnd)); check(nav < 1000, `ready after ${nav} ms`);
  await p.click('#s_connect'); await w(900); check(/^Connected/.test(await state()), 'connect: ' + await state());
  // turning: from the event to the first message, and what the page itself computes
  const turn = await p.evaluate(async () => {
    const e = document.getElementById('c_P_AENV_A'), nap = ms => new Promise(r => setTimeout(r, ms)), cost = [], delay = [];
    for (let i = 0; i < 40; i++) { sent.length = 0; const t = performance.now(); e.value = i * 3 % 120 + 1; e.dispatchEvent(new Event('input', { bubbles: true })); cost.push(performance.now() - t); await nap(35); const s = sent.find(x => x[1] === 0x12); delay.push(s ? s[0] - t : 999); }
    const mid = l => l.sort((x, y) => x - y)[l.length >> 1]; return { cost: [mid(cost), cost.at(-1)], delay: [mid(delay), delay.at(-1)] };
  }), f = x => x.map(v => v.toFixed(1)).join(' / ');
  check(turn.cost[0] < 4, `work in the page per turn, middle / worst: ${f(turn.cost)} ms`); check(turn.delay[0] < 8, `from the slider to the message, middle / worst: ${f(turn.delay)} ms`);
  // fast turning: nothing piles up, and the last value arrives
  const rush = await p.evaluate(async () => { const e = document.getElementById('c_P_AENV_A'); sent.length = 0; for (let i = 0; i < 300; i++) { e.value = i % 100; e.dispatchEvent(new Event('input', { bubbles: true })); if (i % 10 === 9) await new Promise(r => setTimeout(r, 4)); } e.value = 77; e.dispatchEvent(new Event('input', { bubbles: true })); await new Promise(r => setTimeout(r, 250)); return [sent.filter(x => x[1] === 0x12).length]; });
  check(+(await edit('AUDIO ' + N.P_AENV_A)) === 77, `300 fast turns: ${rush[0]} messages, the last value arrived`);
  // idle: little traffic
  await p.evaluate(() => { sent.length = 0; }); await w(3000); const idle = await p.evaluate(() => sent.length / 3); check(idle < 3, `at rest: ${idle.toFixed(1)} messages a second`);
  // memory
  for (const t of ['midi', 'cheat', 'backup', 'sounds']) { await p.click('#b_' + t); await w(t === 'midi' ? 4000 : 500); }
  const cdp = await p.context().newCDPSession(p), heap = async () => { await cdp.send('HeapProfiler.collectGarbage'); const m = await cdp.send('Performance.getMetrics'); const g = n => m.metrics.find(x => x.name === n).value; return [g('JSHeapUsedSize') / 1048576, g('Nodes'), g('JSEventListeners')]; };
  await cdp.send('Performance.enable'); const wear = async () => {
  for (let i = 0; i < 15; i++) { await p.evaluate(async i => { const e = document.getElementById('c_P_AENV_A'); for (let k = 0; k < 40; k++) { e.value = (k * 7 + i) % 127; e.dispatchEvent(new Event('input', { bubbles: true })); } }, i); await p.click('#b_midi'); await p.click('#b_cheat'); await p.click('#b_sounds'); await p.waitForFunction(() => document.getElementById('b_sounds').getAttribute('aria-selected') === 'true' && /^Connected/.test(document.getElementById('state').textContent), null, { timeout: 15000 }).catch(async e => { console.log('stuck at', i, await state(), await p.textContent('[aria-selected=true]'), await p.evaluate(() => [sent.length, sounds_status.textContent, midi_status.textContent, sounds_connect.dataset.busy])); throw e; }); }
  };
  await wear(); await w(300); const h0 = await heap(); await wear();
  await w(500); const h1 = await heap(); check(h1[0] - h0[0] < 2 && h1[1] - h0[1] < 400 && h1[2] - h0[2] < 5, `memory after 600 more turns and 45 more tab changes: ${h0[0].toFixed(1)} -> ${h1[0].toFixed(1)} MB, ${h0[1]} -> ${h1[1]} nodes, ${h0[2]} -> ${h1[2]} listeners`);
  // lost messages, cable out and in
  await p.evaluate(() => { lost = 7; }); await p.$eval('#c_P_AENV_D', e => { e.value = 33; e.dispatchEvent(new Event('input', { bubbles: true })); }); await w(2500); await p.evaluate(() => { lost = 0; });
  check(+(await edit('AUDIO ' + N.P_AENV_D)) === 33, 'one in seven messages lost: the value still arrives');
  await p.evaluate(() => { gone = true; }); let t0 = Date.now(); await p.waitForFunction(() => /error/.test(document.getElementById('state').className), null, { timeout: 15000 }).catch(() => {}); check(/No answer/.test(await state()), `cable out: told after ${((Date.now() - t0) / 1000).toFixed(1)} s: ${(await state()).slice(0, 60)}`);
  await p.evaluate(() => { gone = false; }); await p.click('#s_connect'); await w(900); check(/^Connected/.test(await state()), 'cable in again: ' + await state());
  await p.evaluate(() => { setTimeout(() => { throw new Error('made for the test'); }); }); await w(50); await p.click('#s_ver'); check(!await p.isVisible('#r_dlg'), 'one click on the version does nothing'); await p.dblclick('#s_ver'); const rep = await p.inputValue('#r_text'); check(/build \w{6}/.test(rep) && /FM-1: N434 \d/.test(rep) && /PAGE ERROR.*made for the test/.test(rep) && /No answer/.test(rep), 'problem report: ' + rep.split('\n').length + ' lines'); if (process.env.SHOT) { console.log(rep); await p.screenshot({ path: process.env.SHOT }); } await p.click('#r_close'); errors.splice(errors.findIndex(x => /made for the test/.test(x)), 1);
  const long = await p.evaluate(() => long); check(Math.max(0, ...long.slice(1)) < 100, `tasks over 50 ms: ${long.join(', ') || 'none'}`);
  // accessibility: everything has a name, names are unique in a block, contrast, enlarged
  for (const th of ['light', 'dark']) for (const t of ['cockpit', 'sounds', 'roll', 'grid', 'song', 'setlist', 'backup', 'midi']) {
    await p.evaluate(x => { document.documentElement.dataset.theme = x; }, th); await p.click('#b_' + t); await w(400);
    const r = await p.evaluate(() => {
      const bad = [], P = s => (s.match(/[\d.]+/g) || [0, 0, 0, 0]).map(Number), L = c => { const [r, g, b] = c.slice(0, 3).map(v => (v /= 255) <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4); return .2126 * r + .7152 * g + .0722 * b; }, names = new Set;
      for (const e of document.querySelectorAll('button, input:not([type=file]), select, progress')) { if (!e.offsetParent) continue; const n = (e.ariaLabel || (e.labels && [...e.labels].map(l => l.textContent).join(' ')) || (e.tagName === 'BUTTON' ? e.textContent : '')).trim(); if (!n && !e.disabled) bad.push('no name: ' + (e.id || e.tagName)); const k = (e.closest('[role=group]')?.ariaLabel || '') + '/' + n; if (n && !e.disabled && names.has(k)) bad.push('twice: ' + k); names.add(k); }
      for (const e of document.querySelectorAll('body *')) { if (!e.offsetParent || e.disabled || ![...e.childNodes].some(n => n.nodeType === 3 && n.data.trim())) continue; const s = getComputedStyle(e); let k = e, bg = [255, 255, 255]; while (k) { const q = P(getComputedStyle(k).backgroundColor); if (q.length < 4 || q[3] > 0) { bg = q; break; } k = k.parentElement; } const a = L(P(s.color)), b = L(bg), c = (Math.max(a, b) + .05) / (Math.min(a, b) + .05), big = parseFloat(s.fontSize) >= 24 || (parseFloat(s.fontSize) >= 18.6 && +s.fontWeight >= 700); if (c < (big ? 3 : 4.5)) bad.push('contrast ' + c.toFixed(1) + ': ' + e.textContent.slice(0, 20)); }
      return bad;
    }); check(!r.length, `${th}, ${t}: names and contrast ${r.join('; ')}`);
  }
  await p.setViewportSize({ width: 320, height: 256 }); for (const t of ['cockpit', 'sounds', 'roll', 'grid', 'song', 'setlist', 'backup', 'midi', 'cheat']) { await p.click('#b_' + t); const x = await p.evaluate(() => document.documentElement.scrollWidth); check(x <= 320, `${t} at 400%: ${x} px wide`); }
  check(!errors.length, 'errors in the page: ' + (errors.join('; ') || 'none'));
  a.kill(); c.kill(); await b.close(); console.log(fails ? fails + ' FAILED' : 'all good'); process.exit(fails ? 1 : 0);
})().catch(e => { console.log('FAILED', e.message); process.exit(1); });
