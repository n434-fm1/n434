  // ---- everything into a SETUP, as SAVE on the FM-1
  let store = null, sure = -1, quiet = 0;             // quiet: until then the line at the top stays as it is
  function shelf() {                                 // the list, with the one you are working on (or the first empty one) chosen
    const s = $('to'), keep = store.cur ? store.cur - 1 : Math.max(0, store.used.findIndex((x, i) => !x && !store.newer[i]));
    s.replaceChildren(...store.used.map((x, i) => el('option', { value: i, disabled: store.newer[i], textContent: 'SETUP ' + (i + 1) + (store.newer[i] ? ' (newer version)' : i + 1 === store.cur ? ' (you are here)' : x ? ' (used)' : ' (empty)') })));
    s.value = keep; ask2(-1);
  }
  async function look() { const x = await setups(link); if (JSON.stringify([x.cur, x.used, x.newer]) !== JSON.stringify([store.cur, store.used, store.newer])) { store = x; shelf(); } }
  const ask2 = n => { sure = n; $('save').textContent = n < 0 ? 'Save' : 'Write over SETUP ' + (n + 1) + '?'; };
  $('to').onchange = $('save').onblur = () => ask2(-1);
  $('save').onclick = () => {
    const n = +$('to').value, yes = sure === n; if (!can() || !store) return;
    job(async () => {
      await look();                                  // (another SETUP may have been loaded on the FM-1 since)
      if (store.used[n] && n + 1 !== store.cur && !yes) { $('to').value = n; ask2(n); speak('SETUP ' + (n + 1) + ' is in use. Click again to write over it.'); return; }
      await settle(); store = await setups(link, n); const rc = store.rc; shelf();
      const t = rc === OK ? 'Saved in SETUP ' + (n + 1) + ' on the FM-1.' : rc === LOCKED ? 'Not saved: the FM-1 is in LIVE, records or stores something.' : rc === 5 ? 'Not saved: SETUP ' + (n + 1) + ' was made with a newer version of N434.' : rc === 2 ? 'Not saved: there are too many notes for one SETUP.' : 'Not saved: the FM-1 could not write it.';
      say(t, rc === OK ? 'ok' : 'error'); speak(t); quiet = Date.now() + 4000; setTimeout(tell, 4100);
    });
  };
