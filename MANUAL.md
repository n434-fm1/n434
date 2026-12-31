# N434 v1.10.1 - manual

Synthesizer firmware for the M-VAVE FM-1, built on Dinghy. This manual in Dutch: [LEESMIJ.md](LEESMIJ.md). What changed in each
version: [CHANGELOG.md](CHANGELOG.md).

## What is in it

- 160 built-in sounds (001-160), grouped by kind, and 128 USER places (U001-U128) for sounds of your own
- 64 arpeggio styles and 64 chords
- 88 rhythms and 88 places for rhythms of your own, with four drum kits: 808, MIX, 909 and HARD
- a grid, recording, a song with lines per track, LIVE with a set list of your own, live pads and 35 insert effects, plus reverb and delay
- four demo songs, to play and to take apart

## The screen

At the top are the track, the number and the name of the sound. The four blocks at the top right are BASS, CHORDS, LEAD and
DRUMS: red is the chosen track, a white dot means that the track runs by itself, a flat block that it is on MUTE. Below that is the page,
with four values that you turn with KNOB 1 to 4. At the bottom you see among other things whether ARP, HOLD, CHORD, RHY (rhythm) and FX are on.

## Knobs

| Knob | What |
|---|---|
| PRESETS | pick a sound, or the rhythm on the DRUMS track; turning very fast jumps by 8 |
| ALGORITHM | tempo, on any page |
| SELECT | next or previous page within the same section |
| KNOB 1-4 | the four values on the screen |

## Buttons

Press the same button again for the next section.

| Button | What |
|---|---|
| HOME | always back to HOME (SELECT: SEND, TRACKS, MIX). Held on an edited sound it plays the stored sound; press SAVE as well to throw your edits away |
| EDIT | oscillator 1, oscillator 2, mix |
| ENV | filter, volume |
| LFO | LFO 1, LFO 2 |
| FX | insert effect, reverb and delay |
| SEQ | ROLL (piano roll), RECORD, SONG, RHYTHM, GRID; on DRUMS: GRID, RECORD, SONG, RHYTHM. Held for 0.5 s: straight to SONG |
| GLO | PERFORM (SELECT: PADS, GROOVE); again: SOLO + GLIDE, PAN + BEND and SETTINGS (voices, light, clock). SELECT goes on to MONITOR there, the page with measurements. Held for 0.5 s: LIVE on or off |
| ARP | arpeggiator on or off; hold it to open the arpeggio page |
| PLAY | start and stop rhythm and patterns; on SONG the song. Held for 0.5 s: HOLD, the arpeggiator goes on when you let go of the keys |
| REC | to the RECORD page; there it starts and stops the recording. In LIVE: LOOP |
| SAVE | store what is on the page. Held for 0.5 s: store everything in a SETUP, or load a SETUP |
| SEL | next track; held: MIX, MUTE, pick a track, TAP TEMPO (see Tracks) |
| OCT- / OCT+ | an octave lower or higher; on ROLL the view moves by an octave |

## Tracks

SEL picks the next track: LEAD, DRUMS, BASS, CHORDS. Keys, MIDI and all sound pages belong to the chosen track.
Faster: hold SEL and press key 1, 2, 3 or 4 of the upper row for BASS, CHORDS, LEAD or DRUMS. OP1, OP2, OP3 and OP4 are printed on them.
The other keys of the upper row have names too: OP5, OP6, PIT, GLO, MONO, POLY, and one without a name. N434 doesn't use those names. Where this
manual says GLO, it means the button GLO, never the key.
Each synth track has its own sound, arpeggiator, chord setting, HOLD and octave. What sounds goes on when you change tracks.

1. Pick BASS, switch ARP on, hold PLAY for half a second (HOLD) and play a key. The bass line goes on.
2. Pick CHORDS and do the same with a chord.
3. Pick LEAD and play over it. PLAY starts the rhythm.

- **DRUMS:** PRESETS picks the rhythm and the keys play the drum kit. HOME shows SET, STYLE, GRID and LEVEL. EDIT opens
  the tones of the drum kit. ARP, HOLD, ENV, LFO and FX do nothing here.
- **MIX (hold SEL on any page, or HOME and then SELECT):** KNOB 1-4 are the volumes. Let go of SEL and you are
  back where you were. The lights next to each slider show how loud that track sounds now, so you can see which one to mute: green, yellow
  when it gets loud, red when that track by itself makes the limiter push the others away. Reverb and delay are not in it. On the MIX page under HOME the keys just play; hold SEL there too for MUTE.
  100 is the sound as it is, 127 is a bit louder.
  On a new device DRUMS is at 75: that mixes well with the sounds. If you set them much louder, the limiter pushes the rest away at every hit.
- **MUTE (hold SEL):** the first four keys of the lower row, F G A B, mute BASS, CHORDS, LEAD and DRUMS or bring them back. A
  key that is lit is a track that you hear. The track does run on. After switching the FM-1 on, everything sounds again.
  The title bar shows the left end of the keyboard: 1-4 on the upper row picks the track (blue), F G A B below it is MUTE (red = you hear it).
- **TAP TEMPO (hold SEL):** tap the last key of the lower row, at least twice.
- **SEND (HOME, then SELECT):** KNOB 1-3 set how much of BASS, CHORDS and LEAD goes to the reverb or delay. AUTO (all the way left) is as
  the sound itself says.
- **TRACKS (HOME, then SELECT):** KNOB 1 picks the track with the insert effect (FX TRK), KNOB 2 the MIDI setting, KNOB 3 a SETUP. KNOB 4 to
  the right loads that SETUP.
- **Voices:** the tracks share 8 voices. BASS and LEAD always keep one. When a combination is too heavy, CHORDS is the first
  to lose voices.
- **Effects:** the insert effect works on one track (LEAD at first). Go to FX on another track and turn KNOB 1 to the
  right: the effect comes to that track. It is also FX TRK on TRACKS. The kind of reverb or delay comes from
  that track too.
- **Per step:** knob recordings, sound locks and the chance per arp step belong to that track too.
- Tempo, swing, scale and transpose go for all tracks together. BASS and CHORDS keep the tempo there is; a
  new sound on LEAD brings its own tempo when nothing runs.

## ROLL: drawing notes

The FM-1 has two rows of keys. The lower row has 16 (F, G, A, B and so on), the upper row 11 (the semitones).

Pick BASS, CHORDS or LEAD with SEL and press SEQ. You see ROLL. On the left are 8 pitches, the highest at the top. The 16 columns are the
sixteenths of one bar. The chosen pitch is red, other notes are blue. Soft notes (below 100) are open.

| Control | What |
|---|---|
| lower row | steps 1 to 16: put a note on the chosen pitch, or take it away |
| upper row, keys 1-8 | pick one of the 8 pitches on screen, from low to high |
| OCT- / OCT+ | an octave lower or higher |
| KNOB 1 | NOTE: the pitch, the view moves along |
| KNOB 2, KNOB 3 | LEN and VELO: length (in sixteenths) and strength of new notes |
| KNOB 4 | the bar on screen; past the last bar you get to the next pattern (A to P). Turn fast: a whole pattern at a time |
| hold a key of the lower row + KNOB 1, 2 or 3 | move only that note, make it longer or shorter, louder or softer |
| hold a key of the lower row + PRESETS | CHANCE of that note, 100% to 10%, also 75, 67, 33 and 25%: see CHANCE. On step 1, past 100%: TIE |
| SELECT | second page PATTERN: BARS (1, 2 or 4 bars), PLAY (plays along or not), CLEAR (see below), COPY (to the right = the bar on screen to the next bar). Third page COPY PATTERN: see below |
| SAVE | store everything in a SETUP |
| PLAY | start and stop everything |
| REC | play notes in: see below |

- When the rhythm stands still, you hear every note you pick or place. When it runs, you hear the pattern.
- A pattern plays as if you press the keys. When ARP or CHORD is on, the notes go through that.
- Without a song the pattern on screen plays. Pick another one and it changes at the next bar.
- Only the patterns? Set DRUMS to MUTE.
- DRUMS has no ROLL. When you go past DRUMS with SEL, you see GRID there and ROLL again after it.
- Notes of the same pitch never overlap: a note stops where the next one begins.
- Shorter BARS throw nothing away. Make it longer again and the notes are back.
- COPY writes over the next bar and makes the pattern longer when needed. You see the copy after that.
- ED in the title means that the pattern isn't stored yet.
- Clearing a pattern takes two steps. Turn KNOB 3 (CLEAR) to the right: you see for example `CLEAR A? SAVE = YES` and
  SAVE blinks fast. Press SAVE to clear. Any other button, or waiting five seconds, leaves everything as it is.
- Copying a whole pattern: on COPY PATTERN pick FROM with KNOB 1, TO with KNOB 2, and turn KNOB 3 to the right. USED means
  that there is something in that place already; the copy goes over it. A letter between brackets is a pattern without notes.

## ROLL: playing notes in

1. Pick a track with SEL and press REC. You see RECORD ROLL and the name of the track.
2. Pick with KNOB 2 how many bars you want (BARS).
3. Press REC. You hear four ticks, then the rhythm and the patterns begin.
4. Play. Every note goes to the nearest sixteenth. The pattern goes round and new notes are added.
5. Press REC. The recording stops and the music goes on. PLAY stops everything. The notes are on ROLL.

When the rhythm runs already, REC records at once, without a count-in. When you go to another page while recording, the
recording stops and the music goes on. CLEAR (KNOB 3, then SAVE) empties the pattern.

## SONG: building a song

A song is a list of at most 32 lines. Every line has a box for DRUMS, BASS, CHRD (CHORDS) and LEAD. Make
a few patterns on ROLL first and then hold SEQ for half a second.

| Control | What |
|---|---|
| KNOB 1 | LINE: the line |
| SEL | the track, so the column |
| KNOB 2 | PATT: `-` (silent), or a pattern A to P; for DRUMS a rhythm |
| KNOB 3 | MODE: to the left the pattern goes round, to the right it plays once (1x) |
| KNOB 4 | TIMES: how often the line plays, 1 to 16 times |
| PLAY | start the song from the chosen line, and stop it |

- Adding a line: go to END with KNOB 1 and turn KNOB 2, 3 or 4 to the right. The new line is a copy of the one above it
  (the first one gets pattern A of every track with notes); turn on to change it.
- Taking the last line away: turn TIMES to the left past x1. Other lines: see SONG EDIT.
- A line lasts as long as its longest pattern. A shorter pattern goes round; with 1x it plays once and is
  silent after that until the next line. A rhythm of two bars counts too.
- An empty line lasts one bar. A pattern without notes is rust brown and between brackets, such as (B).
- After the last line the song starts again, everything stops, or in LIVE the next number comes (END on SONG EDIT). The line that plays is red.
- With CLOCK on MIDI and SONG on screen, START of your other device starts the song from the chosen line.
- ED in the title means that the song isn't stored yet. SAVE stores it in a SETUP.
- When the rhythm runs already, the song begins at the next bar (NEXT BAR).
- PLAY on PATTERN doesn't count in the song: a pattern on a line always plays. MUTE does work.
- Sounds, volumes and effects are the same for the whole song. You can just play along.
- When you record on ROLL while the song plays, the song stops and the patterns go on.

SELECT opens the second page, SONG EDIT:

| Control | What |
|---|---|
| KNOB 1 | LINE: the line |
| KNOB 2 to the right | COPY: a copy of this line below it |
| KNOB 3 to the right | DEL: this line goes |
| KNOB 4 | END: LOOP (start again), STOP, or NEXT (in LIVE: on to the next number; outside LIVE the same as LOOP) |

COPY and DEL work once per turn: wait a moment before you do it again.

The third page is SET LIST: see LIVE.

## LIVE: playing numbers one after the other

A number is a SETUP. In LIVE you get the next one ready while this one plays. It takes over on the beat, without a gap.

**The order: SET LIST.** Hold SEQ (SONG) and turn SELECT two clicks to the right.

| Control | What |
|---|---|
| KNOB 1 | LINE: the line |
| KNOB 2 | SETUP: which SETUP plays here. On END, to the right adds a line |
| KNOB 3 | MOVE: the line up or down |
| KNOB 4 to the right | DEL: this line goes |

It has room for 32 lines, and a SETUP can be in it more than once. The list is stored by itself once the music stands still and you go to another
page. Leave it empty and LIVE plays your SETUPs as numbered.

**On and off.** Hold GLO for half a second. When there is work that isn't stored, N434 shows `YOUR EDITS ARE NOT SAVED`. SAVE
stores them first (hold GLO again after that), KNOB 4 one click to the right goes on to LIVE without storing, HOME goes back. Holding GLO again switches LIVE off; the music goes on.

The screen shows NOW (what plays, with the line of the song; D1 to D4 is a demo song) and NEXT (what comes). HOME always brings you back here.

| Control | What |
|---|---|
| PLAY | start. To stop: hold it for 0.5 s, so that it doesn't happen by accident |
| PRESETS | pick another number for NEXT, also one that isn't in the list |
| KNOB 4 to the right | ready: the number comes in at the end of the song line, or without a song at the end of the longest pattern |
| KNOB 4 to the right again | it comes in at the next bar already |
| KNOB 4 to the left | call it off |
| KNOB 1, KNOB 2 | CUTOFF and RESO of the chosen track; on DRUMS LEVEL |
| KNOB 3 | SOUND: another sound for the chosen track; on DRUMS KIT: another drum kit. Pattern and rhythm play on |
| REC | LOOP: the song line goes round until you press REC again. Hold REC for 0.5 s: only this bar goes round |
| upper row | the pads, from left to right: FILL, STUTTER, KICK, SNARE, HATS, PERC, RANDOM, ORIGINAL, < PATT, PATT > and RESTART |
| SEL | the track; held it is MIX, MUTE and TAP TEMPO, as always |
| SELECT | second page LIVE FX: see below |

- **RANDOM, < PATT and PATT >** are a side step here. Tapped it lasts one bar; held it lasts until you let go. After that your SETUP takes over
  again on the beat. They are about the drums: RANDOM shuffles the rhythm, PATT plays the previous or next rhythm. BASS, CHORDS and LEAD play on.
- **LIVE FX** (SELECT) has other knobs; the rest stays the same. KNOB 1 is FILTER, over everything you hear: in the middle it is off, to the
  left the music gets duller, to the right thinner. KNOB 2 is RESO: how sharp that sounds. KNOB 3 to the right is THROW: the chosen track goes
  all the way into the reverb or delay for one bar and comes back by itself. Again before that: a bar from then on. The drums have no reverb.
- **HOME** on the LIVE pages puts FILTER back in the middle, so you never get stuck in a dull sound.
- **LOOP** is in red next to NOW. A number that you get ready goes first: it simply comes in.
- One bar going round: a long note that began before it isn't struck again.
- END on SONG EDIT says what happens after the last line. LOOP: again. STOP: silence, and PLAY starts the next number. NEXT: the next number
  comes in by itself; you see AFTER THE SONG. At the last number it says END OF SET; with LOOP and NEXT that one plays on.
- Locked: SEQ, SAVE, picking another rhythm and recording knob movements (`LIVE: LOCKED`). You can change sounds, effects, MIX and the tempo. That
  lasts until the next number; the stored SETUP stays as it was.
- When the number changes, HOLD goes off and notes of the old number are let go. Reverb and delay ring out, unless the new number uses another effect.

## Storing a SETUP

A SETUP is everything of the tracks together: the three sounds with your edits, all patterns, the song, the drum kit, the rhythm, MIX, MUTE, SEND,
FX TRK, tempo, swing, scale, transpose and octaves. There are 20.

1. Hold SAVE for half a second. On SEND, TRACKS, MIX, ROLL and SONG a short press is enough. You see SETUP and a number.
2. Pick another number with PRESETS if you like. USED in red means that there is something already.
3. Press SAVE again to write. You see SETUP with the number and WRITTEN. KNOB 4 to the right loads instead, HOME goes back.

When SAVE blinks slowly, there is work that isn't stored yet. That is only a reminder; it stops when you store.

A SETUP holds about 1900 notes: eight full patterns (64 notes) per track, or all sixteen with up to 40 notes each. When there are more, you see
for example `57 NOTES TOO MANY`. Nothing is stored then, and what was there stays. Clear or thin out a pattern and try again.

Loading: hold SAVE, pick the number with PRESETS and turn KNOB 4 to the right. On TRACKS it works with KNOB 3 and 4. HOLD goes off then.
When there is work that isn't stored anywhere, you first see for example `LOAD 3?` and YOUR EDITS ARE NOT SAVED. Turn KNOB 4 to the right once
more to load anyway (let go for a moment first, the rest of the same turn doesn't count). SAVE goes to the SETUP you were working on, to
store first. HOME, any other button or waiting ten seconds leaves everything as it is.

Starting empty: pick a number that says EMPTY in the same way and turn KNOB 4 to the right. All patterns and the song are empty
then; the sounds, MIX and the tempo stay.

When the music runs, you see `SETUP 3 IS READY` and the SETUP comes in at the end of the song line or the longest pattern. Load it again: at
the next bar. KNOB 4 to the left on the same page calls it off.

An edited drum kit from a SETUP goes to the place SU, so that your own K1 and K2 stay. A rhythm or arpeggio is in the SETUP as a number. When
you have edited one and not stored it by itself, that edit goes along. There is room for one edit at a time: when you go and change another
rhythm or arpeggio on GRID, N434 first shows `d01 HAS EDITS, NOT SAVED`. KNOB 4 to the right goes on, and those edits are gone. To keep them: HOME, pick d01, and SAVE on GRID. What you set per step (knob movements, sound locks, chance, ratchets) goes along too.

When the power goes while a SETUP is being stored, you have the old one or the new one after that. Nothing gets lost. The same goes for
your own rhythms and, from v1.7.1 on, for USER sounds, the settings with K1 and K2, and your own arpeggios.

## Demo songs

N434 comes with four songs. They are in the firmware itself, so they take none of your 20 SETUPs, and they are whole SETUPs: look into them, change them, make them yours.

1. Hold SAVE for half a second and turn PRESETS to the left, past SETUP 1. You see DEMO 4, DEMO 3, DEMO 2 and DEMO 1.
2. Turn KNOB 4 to the right. The demo is loaded and you are on SONG.
3. Press PLAY. SEQ takes you to the patterns, GRID and the rest while it plays.
4. Changed something? Hold SAVE: N434 offers the first empty SETUP. Press SAVE again to store it there. The demo itself stays as it was (`DEMO: READ ONLY`).

| Demo | Style | Look at |
|---|---|---|
| 1 | ambient, 60 BPM, five minutes | GRID ARP on LEAD: every step has a CHANCE of its own. Lines with x2 play the same thing twice and still differ. Rain: a rhythm with small chances |
| 2 | drum and bass, 172 BPM | MOTION moves the filter of the bass per step. The chords on CHORDS are held and ARP plays them |
| 3 | hip hop, 90 BPM | GROOVE: STUM, with BASS a little late. MOTION on the electric piano, small drum hits with a CHANCE |
| 4 | lost satellite, 100 BPM | GRID: other sounds on some steps of one track. ARP on BASS moves the filter, not the pitch, five steps against four. Drums with 3, 5, 7 and 9 hits spread over 16 steps |

A demo has to be stored as a SETUP first before LIVE, the SET LIST, the backup or a MIDI file can use it.

## Storing a rhythm of your own

1. On DRUMS pick a rhythm with PRESETS and change it on GRID, or record one with RECORD. You can also start from nothing: pick a U number that says EMPTY.
2. On GRID or RECORD press SAVE. You see WRITE RHYTHM STYLE, COPY and the first empty number, for example U01.
3. Press SAVE again. You see WRITTEN TO U01.

Emptying a number: pick it, press SAVE on GRID, turn KNOB 1 to the right (NEW: EMPTY) and press SAVE.
A rhythm from a d number to a U number: SAVE on GRID, KNOB 2 to the right until MOVE, then SAVE. A song or SETUP that uses the
d number plays the built-in rhythm again after that. There is room for 88 rhythms of your own; those on d numbers count too. With up to 6
instruments per rhythm all 88 always fit (the built-in ones have 4 or 5 on average). Very full rhythms take more room: with 10 instruments
each, about 59 fit. FREE shows how many more fit for certain. When it doesn't fit, you see `NO ROOM: NOT SAVED` and everything stays as it was.
There is always room for 24 arpeggios of your own (up to 9 notes each).
A SETUP remembers the number: when you change U01 later, every SETUP with U01 sounds different.

## Storing a sound

1. Press SAVE. You see WRITE and a USER place.
2. Pick another place with PRESETS if you like.
3. Press SAVE again. You see WRITTEN TO with the number. HOME cancels.

The name of a USER sound follows from its settings, for example SAW LPF. The built-in sounds are never
written over.

## Chords and arpeggios

On the page ARP + CHORD (hold ARP, then SELECT) you switch CHORD on and pick a chord with FORM. The key you play is
always the root. The title shows the name of the chord, for example CHORD 18 MIN7.

| Chord | Kind | | Arpeggio | Kind |
|---|---|---|---|---|
| 01-08 | basic | | 01-08 | runs |
| 09-16 | with bass or wide | | 09-16 | broken chords |
| 17-24 | seventh chords | | 17-24 | syncopated |
| 25-32 | ninth chords | | 25-32 | bass with chord |
| 33-40 | colours | | 33-40 | chord rhythms |
| 41-48 | stabs and bare voicings | | 41-48 | triplets and odd bars |
| 49-56 | fourths, fifths, clusters | | 49-56 | long patterns |
| 57-64 | heavy with low bass | | 57-64 | rhythmic and calm |

## Effects

On the INS-FX page (FX) you pick an effect with TYPE. It switches itself on, with settings that let you hear it well. Turn
back and you get the settings back that you had for that effect.

## Rhythm, grid and pads

- RHYTHM (on DRUMS: HOME): SET picks the drum kit K1-K4, STYLE the rhythm: 01-88 built in, U01-U88 your own. You can change and store K1 and K2.
- GRID: the keys of the lower row are the steps. Hold a step and turn a knob to give it a value of its own.
- What you see on GRID: a full red block is a hard hit (VELO 100 or more), a red block with a light heart a softer one.
  A dot is an empty step and grey blocks belong to an instrument that is muted. The light bar is the step that plays now.
  A blue mark above a step: it has a value, chance or ratchet of its own.
- PADS (GLO, then SELECT): the upper row of keys are live buttons, such as FILL, STUTTER and mutes. The lower row plays the sound.
- On GRID, a step that you hold: KNOB 1-4 lock a value, PRESETS is CHANCE, ALGORITHM RATCHET and SELECT another sound for that step.
- On GRID of DRUMS, the first eight keys of the upper row are the drums, in the order of the rows. Tap one: that drum is muted, or back. Hold it for half a second and let go:
  SOLO, only that drum. Once more and all are back.
- **EUCLID, hits spread evenly:** hold such a key and turn PRESETS for the number of hits. With 4 over 16 steps they are on 1, 5, 9 and 13. Still holding it, ALGORITHM
  moves them all a step. The title bar shows it, for example `EUCLID 5/16 +2`. It takes the place of what was on that row. On the computer it is Spread evenly.
- PERFORM (GLO): transpose, swing and a scale. SCALE = COLNDI plays the Colundi series.

## GROOVE: off the grid

GLO, then SELECT two clicks to the right. Your patterns stay as they are; only the moment that the notes sound moves a little. That is what
makes a beat lean back or stumble, for example for hip hop.

| Control | What |
|---|---|
| KNOB 1 | FEEL. OFF: straight. LAID: laid back, everything but the kick hangs back a little. LAZY: the snare comes late. STUM: stumble, uneven, kick and snare don't agree |
| KNOB 2 | AMOUNT: how much of that FEEL |
| KNOB 3 | LATE: how far the chosen track hangs behind, 0 to 12. A sixteenth is 24 of these. SEL picks the track, DRUMS too |
| KNOB 4 | HUMAN: small differences in time and in how hard each note is, never twice the same |

- **A beat that nods:** FEEL on STUM, AMOUNT 100%, LATE 5 on BASS, a bit of HUMAN and SWING off.
- SWING works together with FEEL. It goes for the drums, the patterns and the arpeggios; what you play yourself sounds at once.
- GROOVE goes along in a SETUP and in a MIDI file. SETUPs of before v1.8.0 play straight, as they did.

## TIE: a note that rings on into the next pattern

A note stops where its pattern ends. With TIE it goes on into the next pattern, or into the next round of the same one.

The quick way: hold the step of the note and turn KNOB 2 to the right. At the end of the pattern the note stops for a moment. Turn on and it goes into
the next letter: the title says `TIE > B LEN 1`, and turning further makes it longer there. Turn back and B is as it was when you pressed the step.
The next letter is only what follows when you put it there: on SONG, or by choosing it yourself.

By hand, for any other pattern or for one that repeats:

1. Draw the note up to the end of the first pattern.
2. Put the same pitch on step 1 of the pattern that follows. In a pattern that repeats, that is its own step 1.
3. Hold step 1 there and turn PRESETS to the right, past 100%. The title says `STEP 1 TIE` and the note gets a small tail on its left.

The note is then not struck again: it goes on as one long note, also over the lines of a song. If the pitch doesn't sound at that moment, for example the
first time round, it starts as usual. For a chord, give each note its own TIE; to do that at once, use the tab Piano roll of `n434.html`: choose the notes
and click Tie, or press T. TIE exists for the first step only: anywhere else in a pattern you simply draw a longer note.

## CHANCE: never quite the same

A note or a step can have a chance: how often it plays when its turn comes. 100% is always, 30% about three times in ten. N434 throws the
dice again each time round, so a short pattern keeps changing by itself. This is called generative music, and much ambient is made that way.

- **A note on ROLL:** hold its step on the lower row and turn PRESETS. The title says for example `STEP 5 CHANCE 60%`. It is for the chosen pitch only, so
  every note of a chord can have a chance of its own. A note with a chance is drawn in slices.
- **A step of the drums on GRID:** the same way. It goes for all drums on that step. A blue mark above the step shows it.
- **A step of the arpeggio on GRID ARP:** the same way, only on the track that is FX TRK.
- **On the computer:** the tab Piano roll of `n434.html` has it for the notes you choose, with an example to load.
- Next to the tens there are 75, 67, 33 and 25%: three in four, two in three, one in three, one in four.

Try this for ambient: one or two long, low notes at 100%, the ground. Above them more notes than you need, from one scale, at 20 to 60%. A slow sound
with a long release and a lot of reverb. You choose which notes may come, chance chooses when. For a beat, leave the notes that carry it at 100% and
give only the small ones in between a chance.

## Sounds
The sounds are grouped by kind. To change one, store it with SAVE on a USER place: the built-in sound stays as it is.

**001-011 Arpeggios and runs**

- 001 CHORD ARP, 002 ARP+CHORD, 003 TRIPLET ARP, 004 ARP FILTER, 005 BASS ARP, 006 GLINT ARP, 007 DUSK ARP, 008 BELL LOOP, 009 HAPPY ARP, 010 RUSH ARP, 011 MAD ARP

**012-046 Basses**

- Deep and round: 012 SUB BASS, 013 SUB PLUCK, 014 JUNGLE SUB, 015 BOOM BASS, 016 ECHO BASS, 017 ROUND BASS, 018 FRETLESS, 019 DUSTY BASS
- Plucked and danceable: 020 PICK BASS, 021 RUBBER BASS, 022 FM SLAP, 023 CHIME BASS, 024 PROG BASS, 025 OCTAVE BASS, 026 OFFBEAT BASS, 027 BOUNCE BASS, 028 TRIBE BASS, 029 DONK
- Rough: 030 HOLLOW BASS, 031 DIRTY REESE, 032 FUZZ BASS, 033 CRUNCH BASS, 034 GLITCH BASS
- Wobble and growl: 035 SINE WOBBLE, 036 HALF WOBBLE, 037 TRIPLET WOB, 038 NEURO WOB, 039 SNARL BASS, 040 MID GROWL, 041 FM GROWL
- Acid: 042 SOFT ACID, 043 SQUELCH BASS, 044 WAH ACID, 045 ACID JUMP, 046 ACID DIST

**047-072 Leads**

- Soft: 047 WHISTLE, 048 AIR FLUTE, 049 HAZE LEAD, 050 NIGHT LEAD, 051 GLIDE SQUARE, 052 SOLO BRASS
- Quirky and talking: 053 LOFI LEAD, 054 TRACKER LD, 055 CHIP LEAD, 056 QUIRK LEAD, 057 WAH LEAD, 058 TALK WAH, 059 ROBOT VOWEL
- Acid: 060 SQUELCH LD, 061 ACID SCREAM
- Big: 062 FAT MONO LD, 063 FIFTH LEAD, 064 SYNC LEAD, 065 TRANCE LEAD, 066 CHEER LEAD
- Rave: 067 BREAK RIFF, 068 TOY RAVE, 069 ALARM LEAD, 070 HOOVER, 071 HOOVER HOOT, 072 GABBER LEAD

**073-101 Pads and strings**

- Strings: 073 WARM STRING, 074 PWM STRINGS, 075 TAPE STRING, 076 SAD STRINGS, 077 DX STRINGS, 078 RAVE STRINGS
- Warm: 079 CALM SQUARE, 080 TWIN SQUARE, 081 SLOW PAD, 082 BALLOON PAD, 083 SUNDOWN PAD, 084 PHASE PAD, 085 BRASS SWELL, 086 DEEP SWELL, 087 DEEP DARK
- Wide and choir: 088 SUPERSAW, 089 RAVE PAD, 090 CHOIR AAH, 091 VHS CHOIR
- Thin: 092 SPECTRUM, 093 SHIMMER, 094 CLOUDS PAD, 095 GLASS PAD, 096 FROZEN PAD
- Moving: 097 FLUTTER PAD, 098 REVERSE PAD, 099 STEP PAD, 100 SLICE PAD, 101 PUMP PAD

**102-111 Keys and organs**

- Piano: 102 JAZZ EP, 103 REED EP, 104 SOFT KEYS, 105 HOUSE PIANO, 106 RAVE PIANO
- Organ: 107 RICHARD, 108 DRAWBAR, 109 REED ORGAN, 110 FUZZ ORGAN, 111 PIPE ORGAN

**112-131 Plucks and bells**

- Strings and bars: 112 NYLON, 113 HARP, 114 KALIMBA, 115 MARIMBA, 116 VIBES
- Bells: 117 MUSIC BOX, 118 GLASS KEYS, 119 GLIMMER, 120 RAIN BELL, 121 RING BELL, 122 CRUSH BELL, 123 WIRE BELL, 124 CUT GLASS, 125 CLOCKWORK
- Plucks: 126 FM PLUCK, 127 TRANCE PLUCK, 128 BROKEN PLUCK, 129 DRILL PLUCK, 130 BLEEP, 131 DUB BLIP

**132-147 Stabs and chords**

- Soft and house: 132 ORGAN STAB, 133 GARAGE CHORD, 134 DETROIT CHRD, 135 DUB STAB, 136 MIST CHORD, 137 DISCO STAB, 138 BRASS STAB, 139 CHIP STAB
- Hard and rave: 140 TECHNO STAB, 141 CHOP CHORD, 142 MINOR HIT, 143 BIGBEAT STAB, 144 RAVE STAB, 145 HOOVER STAB, 146 HARDCORE SAW, 147 HARD STAB

**148-160 Drums, effects and drones**

- Percussion: 148 GABBER KICK, 149 SYNTH TOM, 150 NOISE SNARE, 151 ZAP
- Effects: 152 SUB DROP, 153 DOWN SWEEP, 154 RISE SWEEP, 155 FILTERSWEEP, 156 SIREN, 157 BUBBLES
- Drones: 158 WIND, 159 OCEAN, 160 CLIFF DRONE

## MIDI

N434 works over USB and over the TRS input. Bank select 0/0 with a program change picks the sounds 001-128, 0/2 picks
129-160 and 0/1 the USER places.

On TRACKS, MIDI is normally on SEL: everything goes to the chosen track. With MULTI every track has its own channel:
1 BASS, 2 CHORDS, 3 LEAD and 10 DRUMS (notes only). Notes, pedal, bend, mod wheel, controllers and program change then go
per channel, and CC 7 is the volume on MIX. The keys of the FM-1 send on the channel of the chosen track; on DRUMS they send nothing.

## Making MIDI files

`n434-midi.html` makes a MIDI file of a SETUP, to go on with it in your music program. The page only reads: nothing on the FM-1 changes.

1. Store your number in a SETUP and stop the music.
2. Open `n434-midi.html` in Chrome or Edge, connect the FM-1 with USB and click Connect. You can also choose a backup file of v1.5 or later.
3. Click MIDI file next to the SETUP. The file is in your Downloads folder.
4. Drag it into your music program.

- The file has the tempo and a track for DRUMS (channel 10), BASS (1), CHORDS (2) and LEAD (3). Arpeggios and chords are in it as separate notes.
- A song is in it once, with a marker per line. Without a song all patterns come one after the other.
- When a track plays with knob movements, they are in it as controllers.
- A sound or an effect doesn't go into a MIDI file: pick those in your music program.
- With SCALE on COLNDI every note becomes the nearest ordinary one, so it sounds a little different there.
- An arpeggio with duration Ft1 or Ft2 moves the filter; only its held notes are in the file.
- Notes and steps with a chance fall differently in every file, as on the FM-1. GROOVE is in the file too; Without swing and groove leaves both out.

## Patterns, rhythms, the song and the set list on the computer

`n434.html` has a big ROLL, GRID, SONG and SET LIST. Connect the FM-1 with USB, open the page in Chrome or Edge and click Connect.

**Piano roll.** Choose BASS, CHORDS or LEAD, and a pattern A-P. Click for a note and drag to make it longer; drag a note to move it, or its right end
for the length; right click takes it out. Hold Shift and drag to choose more notes at once. Undo goes back a hundred steps. Each change is on the FM-1
at once, also while the music runs: a note that you take out while it sounds ends at the next sixteenth. The Play button is the PLAY of the FM-1.

- Chance sets how often the chosen notes play; the **i** next to it explains it, with an ambient example that you can load and Undo.
- To keep the patterns, choose a SETUP under the grid and click Save. Everything goes into it: sounds, patterns, song and mix, as with SAVE on the FM-1,
  which works too. A SETUP that is in use asks for a second click. The sound is silent for a moment while the FM-1 stores, so stop the music first when that matters.
- If you change the same pattern on the FM-1, the page shows that. It never writes over a change that it hasn't seen.
- While a song runs, the song chooses the patterns. You can change the one in view, but not choose another.

**Drum grid.** Choose a rhythm: a built-in one, one of your own, or an empty U-number to start from nothing. Click for a hit, once more to take it out,
and drag along a row for more. Velocity sets how hard the chosen hit is. New row adds a drum, Spread evenly divides a number of hits over the row.

- A built-in rhythm is never lost: you work on a copy. Store puts it on a number, U01 to U88. The FM-1 has room for one rhythm with changes that isn't
  stored yet, so store it before you go on with the next one. If you forget, the page asks what should happen to it.
- Chance and Hits, the two rows at the bottom, are for the whole step, as CHANCE and RATCHET on GRID. They stay when you choose another rhythm.
- While a song plays, the song chooses what sounds. You can change any rhythm, and hear it when the song gets there.

**Song.** Each line says which rhythm and which patterns play together, and how many times. Click a place in the table and choose above it what plays
there, or type A to P. Drag a line by its number to move it. Loop lets a shorter pattern go round, 1x plays it once. The bars and the starting time of
each line are next to it. A double click on a number plays from there; while the music runs it comes in at the next bar.

- A change counts from the next time that a line is reached; the line that plays goes on.
- Under both pages is the same Save as under the piano roll.

**Set list.** Click a SETUP to add it, drag the lines in the order you want, or use Up, Down and Remove. The list is stored when the music stands still
and SET LIST is not on the screen of the FM-1.

In LIVE you can only look at these four. While recording only the set list can be changed.
They all work with the keyboard alone and are made with screen readers in mind; the keys are on the page, under How it works.

## Playing live with a big screen: Cockpit (beta)

The tab Cockpit of `n434.html` shows the live side of N434 on one screen. You click or tap there and turn the knobs of the FM-1 at the same time: what
you do on one side shows on the other, and the last one that moves something wins. With a touch screen you can use more fingers at once.

- **The black bar** has the number that plays, with its line or pattern and the sixteenths as lights, and the number that comes next. LIVE switches LIVE on
  or off. Play starts; in LIVE you hold it for half a second to stop, as on the FM-1. Ready is KNOB 4 to the right: once for the end of the line or the
  pattern, once more for the next bar. Call off takes it back. Loop line and Loop bar are REC in LIVE.
- **Mix:** a fader, a meter and MUTE for each track. A fader goes along with your finger from where it stands, so touching it doesn't make it jump. The name
  of a track chooses it for the knobs and keys of the FM-1. - and + change the tempo by one BPM.
- **Pads:** the top row of PADS and LIVE. FILL and STUTTER work as long as you hold them; in LIVE so do RANDOM and PATT.
- **Next number:** in LIVE, the numbers in the order of the set list. Red plays now, orange comes next.
- **Live FX:** drag the red dot. To the left the sound gets duller, to the right thinner, and higher up the filter is sharper. Filter off is the middle. Throw
  sends a track into the reverb or delay for a bar. As on the FM-1 the filter only works in LIVE.
- **Groove:** the feel, how much of it, how late each track is, and HUMAN.
- **FM-1 screen** opens the screen of the FM-1, as it is now. It sends a lot of data; close it when the rest reacts slowly.
- **Full screen** leaves out everything else, for a tablet or a small laptop.

When your work isn't stored and you switch LIVE on, the question comes on the FM-1: SAVE stores it, KNOB 4 to the right goes on without.
If the cable comes out or the page closes, the music goes on, and a pad that you held on the page is let go after a second.
The volumes, MUTE, GROOVE and the tempo stay as you leave them, as when you turn the knobs. SAVE is only on the FM-1.

CPU at the top of Mix is the highest value of the last three seconds. Above 96% N434 drops a voice so that the sound doesn't crackle.

You need a browser with Web MIDI: Chrome or Edge on a computer. Safari on an iPad doesn't have it. On an Android tablet it doesn't work yet:
Chrome there has Web MIDI, but refused it in our test.

## Making sounds on the computer

`n434.html` has all pages in one: Sounds, Piano roll, Drum grid, Song, Set list, Backup, MIDI files, Cheat sheet and Cockpit (beta), with one Connect. Dark mode or Light mode at the top changes the look. The version stands next to the name; a double click on it opens a problem report that you can copy. It also says how fast the FM-1 answers. Nothing is sent. The separate pages below work the same.

A saved sound file also opens in later versions of N434, with the same settings.

The page works with only the keyboard, and it is made with screen readers in mind. Tab goes from setting to setting and skips the texts. `[` and `]` go to another block, the arrows change a setting, Delete puts it back and `?` reads the tip out.

`n434-sounds.html` shows all settings of a sound on one page.

1. Open `n434-sounds.html` in Chrome or Edge, connect the FM-1 with USB and click Connect.
2. Click BASS, CHORDS or LEAD. The page shows the sound that is there now. With the list next to its name you pick another one to start from.
3. Play on the FM-1 or start a pattern, and turn the settings. Point at a setting to read what it does; the **i** of a
   block explains the block from the beginning, with something to try. **Quick start** in a block sets it to
   something common, such as acid for the filter or a pluck for the volume; go on from there. BASIC SOUND at the top of the list of sounds is one plain saw.
4. **Hear the start** plays the sound as it was, one more click plays yours again. A blue dot marks what you changed (the red light of a switch only means that it is on); double-click a name to put that one back.
5. **Save** keeps it: in a USER place on the FM-1 (the music is silent for a moment), or as a file on your computer. The built-in sounds stay as they are.

- What you turn on the FM-1 itself shows on the page within a second.
- When you pick another sound or open a file while there are changes that you didn't save, the page asks first: Save, Don't save or Cancel. The FM-1
  itself remembers the last changed sound of each track: go back to its number and your changes are there again, until you change another one or switch off.
- Blocks that can be off have a switch at the top. It is the same setting as on the FM-1: Filter is Type OFF, Filter envelope is Envelope 0.
- The block From a keyboard says "Only from this page": the FM-1 has no knobs for it, but it stores these settings with the sound.
- The tempo isn't on the page: it belongs to the music, not to the sound.
- In LIVE and while recording, saving on the FM-1 is locked; a file is possible. LIVE also keeps its own rule that arpeggio, chord and tempo stay when you pick another sound.

## Backup

Open `n434-backup.html` in Chrome or Edge, connect the FM-1 with USB and click Connect. After that you make a backup
or restore one. USER sounds, your own patterns, SETUPs and the SET LIST all go along. The page of this version also restores backups of earlier versions.

**Erase** on that page takes away what you pick: SETUPs, USER sounds, your own rhythms, your own arpeggios, K1 and K2, the SET LIST or the settings.
**Everything** makes N434 as new. When something that stays uses what you erase, the page says so. It saves a backup first (look in your Downloads
folder) and then asks if you are sure. The settings take K1, K2 and the SET LIST along. The built-in sounds and rhythms always stay. When the
cable or the power goes halfway, switch the FM-1 off and on and do it again. Restore the backup to get everything back.

## Older and newer versions

What you make with v1.8.0 or later keeps working in every later version, exactly as it was. The other way round, an older version leaves what it can't read
alone: the FM-1 says `NEEDS NEWER N434`, doesn't load it and never writes over it. The backup page refuses a backup of a newer version than the one on
the FM-1. Install the newer version and it is all there. The settings are the exception: an older version uses the part that it knows.
Versions before 1.8.0 are not supported: they play a SETUP of v1.8.0 without GROOVE and TIE, and notes with a CHANCE always, and lose all three when you store it there.

## Installing

1. First make a backup of what is on your FM-1 now, with the tool of that firmware. N434 uses the same
   storage as other firmware based on Dinghy, and also a part of the place where the official firmware has its factory
   sounds. Those come back only from a backup of the whole flash (with M-Flasher), made before.
2. Get the `.fwsc` file: a release, or build it yourself with `./build.sh` (the result is `build/n434.fwsc`).
3. Connect the FM-1 with USB and install N434 from the Firmware Hub (thefirmwarehub.com), or with
   `python3 tools/fm1_install.py` and the name of the file.
4. The FM-1 restarts and shows N434 with the version number.

If it doesn't start, hold OCT- while switching on. Only the update program starts then and you can install
again. Installing is at your own risk.

## House rules

- Text on the device is in English, and so are the code and its comments.
- Our own work and the work of others are kept apart; HERKOMST.txt is updated with every version.
- Drums are computed. There are no samples of others in it.
- After every change `make test`, `make check`, `make pages` (the web pages) and the fixed test set `sh tools/n434/ijk.sh vergelijk` are run.
