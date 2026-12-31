const TAG = [0x7D, 0x4E, 0x34];            // 7D 'N' '4'
const OK = 0, OTHER_TRACK = 1, LOCKED = 3;
const two = v => [v & 127, v >> 7 & 127], rd2 = (r, i) => r[i] | r[i + 1] << 7;
const text = (r, i) => { let s = ''; while (r[i]) s += String.fromCharCode(r[i++]); return [s, i + 1]; };

// link: { send(bytes), wait(ms) -> Promise<bytes|null> } ; every question gets one answer with the same cmd, and the next one waits for it
async function ask(link, cmd, body = [], good = () => true, timeout = 500, tries = 6) {
  for (let t = 0; t < tries; t++) {
    link.send([0xF0, ...TAG, cmd, ...body, 0xF7]);
    const end = Date.now() + timeout;
    for (let left; (left = end - Date.now()) > 0;) {
      const r = await link.wait(left);
      if (!r) { if (globalThis.TRIPS) TRIPS(cmd); break; }
      if (r[0] === 0xF0 && TAG.every((b, i) => r[1 + i] === b) && r[4] === cmd && good(r)) { if (globalThis.TRIPS) TRIPS(cmd, r, Date.now() + timeout - end); return r; }   // (else a late answer to an earlier try)
    }
  }
  throw new Error('No answer from the FM-1.');
}
// the name and version of the firmware (as n434-backup.html asks it); '' when it does not say
async function getVersion(link) {
  try { const r = await ask(link, 0, [], undefined, 500, 3); let i = 8 + 4 * r[7], s = ''; while (r[i] && r[i] !== 0xF7) s += String.fromCharCode(r[i++]); return s; } catch (e) { return ''; }
}
