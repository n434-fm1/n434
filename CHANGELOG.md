# Changelog

## 1.10.1

- New pictures at start-up. Sounds, patterns and storage are the same as in 1.10.0.
- A package number of its own, FM-1_9434. Until now N434 said FM-1_940, which belongs to sloopDX.
- Fixed: with UNISON on, layers of a note could go on sounding when another track had just taken a voice. Rare, and only when many voices played.
- Fixed: a note went on sounding when you held a key of the upper row while you went to PADS or LIVE, or any key while you stopped a recording during its count-in.
- Fixed: a note went on sounding when VOICES or the safety net took a UNISON layer at the wrong moment.
- Fixed: a long title on the screen (an insert effect with (OFF) behind it, CLEAR MOTION?) used a few bytes of memory too many.
- The tab Cockpit (beta) of n434.html is the last one now.
- The manual says that the cockpit doesn't work on an Android tablet yet; the origin of the Colundi scale is described better.

## 1.10.0

- New, as a beta: the tab Cockpit of n434.html (n434-cockpit.html), to play live from a big screen, with mouse, keyboard or several fingers on a touch
  screen, while you also turn the knobs of the FM-1. It shows what plays and what comes next, the four tracks with their meters, the pads, the filter,
  THROW and GROOVE, the tempo and the numbers of the set. The screen of the FM-1 can be opened under it. It works in LIVE and outside it, with the same locks as on the FM-1.
- For it the firmware answers five more SysEx messages (app_cockpit.inc, 31 to 35 hex). The messages that were there didn't change. When the page goes
  away, the pads that it holds are let go after a second. Nothing new is stored, and the sound is the same.
- The problem report also counts the answers of the cockpit, and apart from those the ones with the screen of the FM-1 open, and has the highest CPU.
- The cockpit fits an 11 inch tablet; with little height Full screen is at the top. A page that gets no MIDI because of how it was opened says so.
- Fixed: a double click on the number of a line on the tab Song did nothing. The song plays from there now, as the manual says.
- The pages ignore SysEx that isn't theirs, so FM-1 Mirror can be used next to them.

## 1.9.0

- New: the drum grid and the song on the computer, as the tabs Drum grid and Song of n434.html (n434-grid.html and n434-song.html). All 176 rhythms,
  step by step with mouse or keyboard, with velocity, the chance and the hits per step, and storing on a number of your own; the lines of the song
  with the rhythm and the patterns, in any order by dragging. Heard on the FM-1 at once, also while the music runs. Not in LIVE, and not while recording.
- For it the firmware answers fourteen more SysEx messages (app_beats.inc, 23 to 30 hex). The messages that were there didn't change. Changed lines of
  a song come in while it plays, and the line that plays goes on, also when it is the one that you drag (n434_player_song_load). Nothing new is stored, and the sound is the same.
- The problem report of n434.html (double click on the version) also shows how fast the FM-1 answers, with the music off and while it plays.
- The parts that the pages share are in tools/n434/page/common/; make.py puts them in and checks that they are the same everywhere.
- Fixed: a question from the page got lost when it came in at the wrong moment (between backup_poll and platform_poll, which threw it away). The page asked
  again after half a second, but not when it stored something: then it stood still for six seconds and nothing was stored.
- Storing while the music plays gives a short silence instead of a crackle (hush.h): the sound fades out before the flash is written and comes back after
  it. Rhythms and SETUPs erase only the sectors that they need, so it is shorter too.
- LIVE, and GRID on another rhythm, with work that isn't stored: the same screen as for LOAD. SAVE stores first, or goes back; it no longer means that the work may go. KNOB 4 goes on.
- The manual and the cheat sheet explain EUCLID and SOLO on GRID.
- HERKOMST.txt and LICENSING.md say more about where the Colundi series comes from.

## 1.8.0

- New: n434-sounds.html, to make sounds on the computer. All settings of the sound of BASS, CHORDS or LEAD on one page, with drawings of the filter
  and the envelopes; you hear each change on the FM-1 at once. Compare with the start, store in a USER place, or save as a file and open it again.
  Each block has a list of common settings to start from, and a switch when it can be off.
  In LIVE and while recording nothing can be stored from the page either.
- New: a piano roll and a set list on the computer (n434-roll.html and n434-setlist.html). The patterns of BASS, CHORDS and LEAD with mouse or
  keyboard, heard on the FM-1 at once, also while the music runs; the SET LIST in any order by dragging. Not in LIVE, and for patterns not while recording.
  The firmware answers eight more SysEx messages for it, and three for the set list (app_pages.inc). Sound, timing and memory stay the same.
- New: GROOVE (GLO, third page). FEEL (straight, laid back, lazy snare, stumble), AMOUNT, LATE per track and HUMAN move the moment that notes
  sound, in ticks of 1/24 of a sixteenth, for the drums, the patterns and the arpeggios (n434_player_groove). With all of it off the sound is the
  same to the last bit. It is kept in 26 bits: in a SETUP in spare[2] to spare[5], in the settings above bit 0 of rkeys. Earlier versions play straight.
- New: CHANCE for each note on ROLL (hold a step, turn PRESETS) and in the piano roll on the computer. The notes in a SETUP stay as they were; the
  chances are behind them, only for patterns that have any (setup_read.h). Earlier versions play such notes always.
- New: TIE, for a note on the first step of a pattern (ROLL: hold step 1, PRESETS past 100%; Tie in the piano roll on the computer). It goes on with
  that pitch when the pattern before left it sounding, instead of being struck again. Kept as value 10 of CHANCE; earlier versions strike the note.
  Quick way on ROLL: hold a step and turn KNOB 2 past the end of the pattern, and the note goes on into the next letter.
- New: LIVE FX, the second page of LIVE. FILTER and RESO over the whole mix (nothing is computed while it is off) and THROW, a track into the reverb or delay for a bar.
- New: four demo songs in the firmware (demo_data.h), as SETUPs that can only be read: ambient, drum and bass, hip hop and a lost satellite. Hold SAVE,
  PRESETS to the left past SETUP 1, KNOB 4 to the right. They take none of the 20 SETUPs; stored as one they can be changed.
- From this version on, what you store keeps working in every later version, and an older version refuses what it can't read: `NEEDS NEWER N434`. It never
  writes over it. The backup page refuses a backup of a newer version than the FM-1 has, and doesn't erase in a newer one. The rules: docs/N434-DATA.md;
  the guard: tests/n434/keep_test.js, with a backup of v1.8.0 and every value in it.
- Fixed: the locks and the other sound of a step began one block of 16 samples after its first note. With a SOLO sound on a track that isn't SOLO
  that note was let go right away and the step was nearly silent. They now come before the note (perform_block).
- Fixed: n434-midi.html hung on a drum hit less than an eighth of a beat before the end. Chances now really fall differently in every MIDI file.
- One page for everything: `n434.html`, with tabs for sounds, patterns, the set list, backup, MIDI files and the cheat sheet, one Connect, and a dark or a light look. It is made from the separate pages by `tools/n434/page/make.py`.
- The page shows its version, its build and the version on the FM-1. A double click on it opens a problem report to copy.
- The pages can be used with only the keyboard and are made with screen readers in mind: every block, setting and value has a name, tips are read out only with the `?` key.
- The pages for backup, MIDI files and sounds all have the colours of the screen of the FM-1. What backup and MIDI do didn't change.
- MIX (hold SEL): a meter next to each slider shows how loud each track sounds, also in LIVE. It is measured after the insert effect, the volume and
  MUTE, before reverb and delay, and only while MIX is on the screen. The sound is the same to the last bit.
- MIX: a small drawing of the keys on the title bar shows where 1-4 of the upper row (track) and F G A B (MUTE) are. A key is lit there as it is
  on the FM-1. The hints that took turns there are gone; TAP TEMPO still works and shows its full name on the screen.
- The screen behind SAVE (held) is called SETUP instead of WRITE SETUP, and shows WRITE and LOAD next to each other. LOAD with work that isn't
  stored has a screen of its own: KNOB 4 once more loads, SAVE goes to store first (it meant yes before), HOME goes back.
- The rest of the turn of KNOB 4 that loads a SETUP no longer moves a knob of the page behind it.
- For that page the firmware answers a few more SysEx messages (app_edit.inc), next to those of the backup. Nothing else changed for it.
- New test: tests/n434/sounds_page_test.js, the page against the whole firmware, also with lost messages.

## 1.7.1

A clean-up: no new functions on the FM-1, the same sound to the last bit. SETUPs, sounds and rhythms are stored as in 1.7.0.
- The sound takes less computing: about a quarter fewer instructions per sample, counted over all 160 sounds in a simulator (RAVE PAD
  with 8 voices 3136 -> 2367). Multiplying by a constant takes one instruction instead of a 64-bit product (n434_mul.h), and what doesn't
  change within a block of 16 samples is computed once. MONITOR's clock is only read while that page is on screen.
- The settings (with K1, K2 and the SET LIST) go round eight sectors of flash instead of over the same one each time (app_data.inc, rg_store).
  Flash wears out by erasing, and nothing is stored as often as these. When the power goes while they are written, the ones before are still
  there. The same settings once more aren't written. The sectors are those where 1.1 - 1.4 kept their SETUPs; first all of those are brought over.
  Version 1.7.0 doesn't look there: after going back you see the settings, K1, K2 and SET LIST from before 1.7.1. What you store then counts when
  you come back to 1.7.1.
- A sector of USER sounds and your own arpeggios are written to a second spare place first. When the power goes while their own place is being
  written, the next start puts them back (sp_put, sp_boot). The sound drops out a little longer while these are stored. SETUPs use that second
  place too, when the first one is worn out. Very large sets of arpeggios (more than 8 KB) don't fit there and are stored as before.
- A SETUP that comes in at the very moment that you press SAVE is no longer written over the chosen place, and it doesn't come in twice when
  you load it again at that moment.
- A message from the controls to the sound waits when the queue is full, instead of getting lost (a note could hang).
- Storing a drum kit says WRITE ERROR when that is what happened.
- n434-backup.html: Erase takes away what you pick (SETUPs, sounds, rhythms, arpeggios, drum kits, SET LIST, settings) or everything, which makes
  N434 as new. It saves a backup first and then asks. The firmware itself didn't change for it.
- New test: tests/n434/erase_test.js starts the whole firmware after each choice of what to erase, also when that was cut off.
- Functions that nothing used are gone, and the last comments are in English.

## 1.7.0

- PLAY starts and stops the music, held it is HOLD. REC goes to RECORD and records; when the recording stops, the music goes on.
- LIVE (hold GLO): SETUPs one after the other without a gap. The next one is read while the music plays and comes in at the end of the song line
  or at the next bar. Sounds and drum kits can be changed while the patterns play on; notes and SAVE are locked. RANDOM and PATT on the pads
  last one bar, or as long as they are held. REC = LOOP: the song line or one bar goes round.
- SET LIST, the third page of SONG: the order for LIVE, 32 lines. SONG EDIT has END: NEXT.
- A SETUP that you load while the music runs comes in on the beat, instead of at once.
- A SETUP also holds the locks, sound locks, chance and ratchets per step, and whether they play. SETUPs of earlier versions load as before.
- New: n434-midi.html makes a MIDI file of a SETUP, from the FM-1 or from a backup file (v1.5 or later). It has the player of the firmware in it
  as WebAssembly, so the file has the notes that the FM-1 plays (tools/n434/midi/).
- MONITOR is the last page of GLO.
- The settings have version 5. An earlier version doesn't read those and starts with its own defaults, also for K1 and K2.
- New tests: test_next.c, test_gig.c and `make pages`.

## 1.6.0

- Sixteen patterns per synth track, A to P, instead of four. KNOB 4 on ROLL goes on past the last bar as before; turned fast it
  goes a whole pattern at a time.
- COPY PATTERN shows FROM and TO as sliders; a pattern without notes is between brackets, as on SONG.
- A SETUP holds about 1900 notes for the three tracks together: eight full patterns per track always fit, and all sixteen with up to 40
  notes each. When there are more, you see for example 57 NOTES TOO MANY, and nothing is written over.
- SETUPs of earlier versions load as before. An earlier version shows a SETUP stored by 1.6.0 as EMPTY.
- The patterns are in a part of the RAM that wasn't used until now (.lowram in app.ld). The build reports it as low RAM.
- New: tests/n434/test_setups.c (storing and loading in the whole firmware).

## 1.5.1

A clean-up: no new functions, the same sound and the same storage as 1.5.0.
- FX NOW ON stays for 4 s after the last turn, and goes at once when the effect is switched off again.
- About 5.8 KB of RAM is free again: a stored sector is checked in flash and then read straight to its place, without a buffer
  in between, and scratch copies of a sound and of the settings are shared.
- Comments, tests and tools are in English. New: an English manual (MANUAL.md). The backup page is in English.

## 1.5.0

- 20 setups instead of 12. Those of earlier versions move to their new place at the first start (UPDATE, up to about 2 seconds, with 12 setups), under
  the same number. The old data is only read, never erased: if the power goes in between, it starts again at the next start.
- Saving a setup can't lose one any more: it is written to a spare place first. If the power goes, you have the old one or the new one.
- A setup has room for later additions (3 KB each), so its place and layout stay as they are from now on.
- Your own rhythms have their own numbers: U01-U88, after d88: room for 88 instead of 24. SAVE on an edited built-in rhythm suggests the first empty one.
  Rhythms already stored on d01-d88 stay there; MOVE brings them to a U number.
- PREV and NEXT on PADS skip empty U numbers.
- Backup page: restores files of earlier versions too, and refuses a file of a newer version before it erases anything.
- Rhythms take only the room they need: 88 of up to 6 instruments (the built-in ones have 4 or 5 on average), about 59 of 10. 24 arpeggios of up to 9 notes always fit.
  When it is full: NO ROOM: NOT SAVED, and nothing changes. (That message was longer than its buffer before.)
- Your rhythms are saved in two places in turns: if the power goes, the last ones are still there.
- An earlier version doesn't see setups stored by 1.5.0.
- FX NOW ON stays for 2 s after the last turn, not after the first one.

## 1.4.0

Shorter routes
- SEQ opens the page to draw on: ROLL, or GRID on DRUMS. Again: RECORD, SONG, RHYTHM and (synth tracks) GRID. It always opens
  the first page of a section. ARPEGGIO is no longer under SEQ: hold ARP.
- GLO opens PERFORM; again for SOLO + GLIDE, PAN + BEND and SETTINGS.
- SEL held + the first four keys of the upper row: BASS, CHORDS, LEAD, DRUMS. SEL past DRUMS returns to the page you were on.
- SEL now always picks the track, on PERFORM too. TAP: SEL held + the last key of the lower row, on any page.
- FX on a track without the insert effect: KNOB 1 to the right brings the effect to this track. FX NOW ON shows for 2 s,
  also while you keep turning.
- SAVE held (0.5 s) opens the SETUP screen on any page: SAVE writes, KNOB 4 loads, or starts empty on an unused number.

No work lost
- PRESETS away from an edited sound and back: the edit is back. HOME held + SAVE throws the edits away.
- An edited rhythm or arpeggio waits while another number is chosen, and is stored in the setup. Editing another one asks first.
- Loading a setup asks first when there is work that isn't stored anywhere. Loading an unused number starts empty.
- Only looking at GRID no longer changes anything.
- The first turn on END in SONG only makes the line; it no longer jumps from pattern A to B.
- SAVE no longer blinks for a sound that is in the setup you saved.
- Setups of earlier versions load as before. An earlier version can't read the patterns of a setup saved by 1.4.0.

Sound
- Turning TIME or L-R of a delay (or the tempo of a synced one) no longer ticks: the new time fades in over 23 ms.
- MIX: the volume of the track with the insert effect now comes after that effect. With a compressor or distortion the track
  hardly got softer before (034, 046 and ten more sounds).

## 1.3.1

- Fixed: changing the insert effect or REV/DELAY (type or ON/OFF) while a note sounds made a click. The old effect now fades
  out in 12 ms (REV/DELAY 23 ms) and the new one fades in.
- Fixed: changing the insert effect to REVERB or GATED REVERB, or turning REVERB's TYPE, let a burst of the old effect through.
- Fixed: STEP FLANGER and STEP FLG SYNC clicked at every step.
- Fixed: the tempo of an incoming MIDI clock wavered by about 0.5 % (139.2-140.6 at 140 BPM). It is now measured finer and
  over more beats, also when a computer sends the clock unevenly (a browser on Windows: steps of 16 ms). A new tempo is still
  followed within a few beats.
- MONITOR shows how unevenly an incoming MIDI clock arrives (CLK, in ms).
- Fixed: a rare crackle near 100 % CPU. An audio block that takes a little too long no longer starts playing half finished.
- MONITOR: two-digit KEYS counts fit on the screen.
- MOTION > CLR asks first: SAVE clears the recorded knob moves, anything else keeps them. MOTION then stays on REC.
- RECORD on DRUMS shows only RHY for PART, as there is nothing else to record there.

## 1.3.0

- SONG (last page under SEQ, or hold SEQ): a song of up to 32 lines. A line holds a pattern for BASS, CHORDS and LEAD and a
  rhythm for DRUMS, each looped or played once (1x), and repeats 1 to 16 times. SEL picks the column, REC plays from the line.
- SONG EDIT (SELECT): copy and delete lines; the end of the song loops or stops.
- Four patterns per synth track, A to D: KNOB 4 on ROLL goes on past the last bar. COPY PATTERN copies a whole pattern.
- Each setup stores all twelve patterns and its own song. Older setups load as before, their pattern as A.
- The old rhythm-only SONG and SONG EDIT pages are gone from PERFORM; a stored song becomes lines with only drums.
- CLEAR on PATTERN and RECORD ROLL asks first: SAVE clears the pattern, anything else keeps it.
- START of the MIDI clock plays the song while SONG is on screen.
- Easier to read: the light grey text on the panel is now rust brown; an empty pattern on SONG is in brackets, as in (B).
- Fixed: turning the volume knob added a soft hum to the sound (the volume moved in steps; now it glides).
- Fixed: a drum hit again while it was still ringing (a double 808 kick) made a click; the old hit now fades out in a few ms.
- The setup you saved last comes back even if you switch off right after saving.

## 1.2.1

- 61 new sounds, 160 in total: basses, keys, organs, mallets, plucks, bells, leads, pads, stabs and effects.
- All built-in sounds are regrouped by kind: arps, basses, leads, pads and strings, keys and organs, plucks and bells, stabs,
  drums and effects. Most numbers changed. Settings, setups and backups of earlier versions are converted, and USER slots
  keep their number. An earlier version can't read setups saved by 1.2.1.
- Louder: about 6 dB more output, with a look-ahead limiter that turns peaks down instead of distorting them.
- Built-in sounds are level-matched per kind (measured); RAVE PIANO and GARAGE CHORD are bigger.
- Fixed: a sound on a track without the insert effect lost the volume that its effect adds, so many sounds were 6-20 dB too
  soft on BASS and CHORDS.
- MIDI: bank select 0/2 with program change picks sounds 129-160.
- Fixed: sounds with a PWM wave could tick softly while the pulse width moved.

## 1.2.0

- ROLL (under SEQ): a piano roll for BASS, CHORDS and LEAD. One pattern per track: 1, 2 or 4 bars, up to 64 notes with their
  own pitch, length and velocity. White keys = steps, black keys 1-8 = pitch, hold a step and turn KNOB 1-3 to edit that note.
- Patterns start and stop with the rhythm (REC) and follow swing, TRANSP, MUTE and MIDI clock. They play through the track's
  ARP and CHORD, and you can play along.
- Record into a pattern on the RECORD page (PART = ROLL): count-in, sixteenth-note quantise, overdub, also from MIDI.
- Setups store the three patterns too. COPY duplicates a bar.
- MIX is also the fourth page of HOME; holding SEL still opens it from any page.
- Fixed: starting the rhythm after the MIDI clock had been running for a while made it race ahead.

## 1.1.0

- Tracks: BASS, CHORDS, LEAD and DRUMS play at the same time. Each synth track has its own sound, arpeggiator, chord
  memory, HOLD and octave; the 8 voices are shared. SEL picks the next track.
- MIX with MUTE from any page: hold SEL (knobs = volume, keys F G A B = mute). SEND and TRACKS pages (HOME, then SELECT):
  reverb/delay send of each track, the track that has the insert effect, MIDI mode and setups.
- HOME always goes to HOME; PERFORM, SONG and PADS moved to GLO (press twice), the monitor page to holding GLO.
- 12 setups: all tracks saved together (SAVE on SEND or TRACKS), loaded from TRACKS.
- MIDI MULTI: channel 1 BASS, 2 CHORDS, 3 LEAD, 10 DRUMS, each with its own controllers, pedal, bend and volume (CC 7).
- CPU limit recalibrated, and a guard that drops a voice when the measured load gets too high.
- Reverb, chorus and silent tracks take less CPU, with exactly the same sound.
- English names for all built-in sounds.
- Fixed: TRANSP moved the FM-1's own keys twice as far as shown.
- Fixed: a note struck twice (panel and MIDI) could hang on a SOLO sound.
- Fixed: hanging or ghost notes after switching ARP or the sound while keys were held; ARP now takes over a held chord.
- Fixed: lowering VOICES while notes were ringing could leave voices occupied.
- Settings of 1.0.0 are kept; the last sound goes to LEAD.

## 1.0.0

First version.
