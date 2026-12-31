  const $ = id => document.getElementById(id), el = (t, a = {}, ...kids) => { const e = Object.assign(document.createElement(t), a); e.append(...kids); return e; };
  let midi = null, waiter = null, chain = Promise.resolve(), jobs = 0;   // one thing at a time goes to the FM-1
  const inbox = [];
  const say = (t, cls) => { if ($('status').textContent !== t) $('status').textContent = t; $('status').className = cls || 'small'; };   // (a screen reader reads it at every change)
  const speak = t => { $('spoken').textContent = ''; setTimeout(() => { $('spoken').textContent = t; }, 60); };
  const link = {
    send: b => { inbox.length = 0; const o = midi.outputs.get($('out').value); if (!o) throw new Error('The FM-1 is gone. Connect it again.'); o.send(b); },
    wait: ms => new Promise(res => {
      if (inbox.length) return res(inbox.shift());
      const t = setTimeout(() => { waiter = null; res(null); }, ms);
      waiter = m => { clearTimeout(t); waiter = null; res(m); };
    }),
  };
  function onMsg(e) { const d = Array.from(e.data); if (d[0] !== 0xF0) return; if (d[2] !== 0x4E) { if (link.rows) link.rows(d); return; } if (waiter) waiter(d); else inbox.push(d); }
  function fill() {
    for (const [sel, ports] of [[$('out'), midi.outputs], [$('in'), midi.inputs]]) {
      const keep = sel.value; sel.replaceChildren();
      for (const p of ports.values()) { sel.append(el('option', { value: p.id, textContent: p.name })); if (p.id === keep || (!keep && /fm-?1|m-?vave|dinghy|n434/i.test(p.name))) sel.value = p.id; }
    }
    for (const p of midi.inputs.values()) p.onmidimessage = p.id === $('in').value ? onMsg : null;
  }
  async function open() {
    try {
      if (!navigator.requestMIDIAccess) throw new Error(globalThis.isSecureContext === false ? 'The browser gives no MIDI to a page that is opened this way (' + location.protocol + '). Open it in another way, or on a computer.' : 'This browser has no Web MIDI: use Chrome or Edge.');
      if (!midi) { midi = await navigator.requestMIDIAccess({ sysex: true }); midi.onstatechange = fill; }
      fill(); say('Connecting…'); await Promise.all([midi.inputs.get($('in').value), midi.outputs.get($('out').value)].map(p => p && p.open && p.open().catch(() => {})));   // (the browser opens a port by itself too, but maybe after the first answer)
      return true;
    } catch (e) { say(e.message, 'error'); return false; }
  }
