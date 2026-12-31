# N434: what is stored must stay readable

From v1.8.0 on N434 is out in the world. These rules hold for every version after it.

## The promise

1. **Backward.** Everything that v1.8.0 or later stored loads in every later version, exactly as it was: SETUPs, USER sounds, rhythms and arpeggios of
   your own, drum kits, the SET LIST, settings, backup files (`.n434bak`) and sound files (`.n434snd`).
2. **Forward.** An older version that meets something newer says so, leaves it alone and never writes over it. On the FM-1 that is `NEEDS NEWER N434`.
3. A version that only changes the last number (1.8.0 to 1.8.1) never changes what is stored. The backup page counts on it.

Versions before 1.8.0 are not supported.

## Where a version shows

| What | Where | What an older version does |
|---|---|---|
| SETUP | `ver` (2), and `need` in `spare[6]`: 0 = v1.8.0 can play it (setup_read.h) | refuses that SETUP, for loading and for writing over |
| USER sound | `need` per sound, and the length of the sector (app_data.inc) | refuses that place, or those 16 places |
| own rhythms | byte 1 after `'B'` (1) | plays the built-in ones, stores none |
| own arpeggios | byte 1 (0); the length stays | plays the built-in ones, stores none |
| settings, K1, K2, SET LIST | `ver` (5); a new version only adds at the end | reads the part that it knows |
| backup file | `version` (1), and `app`: the version of the firmware | the page refuses a file of a newer version than the FM-1 has |
| erasing | the version of the page against that of the FM-1 | an older page doesn't erase in a newer version |
| sound file | `version` (1); values by name | refuses a newer kind, or a value that it doesn't have |
| page and FM-1 | the protocol number in HELLO (0) and in STATE (10, 18, 1B, 23 and 27 hex) | "does not fit": nothing is changed |

## Adding something

- Give it a place where 0 means "as before". Never move, reuse or give another meaning to what is there; new choices go at the end of a list.
- Would v1.8.0 play it wrong, or lose it when it stores the SETUP again? Then write `need` = 1 or more, only in the SETUPs and sounds that use it.
- Another layout gets another version number, and the reader of the old one stays.
- Does a USB message change, or mean something else? Then raise its protocol number, so that an older page stops at once. A new message next to the old
  ones needs no other number: a page that gets no answer says which version it needs.
- A new setting of a sound goes behind the others, and in `ADDED` in n434-sounds.html with the value at which a sound stays as it was.
- A place in flash that older pages don't know: add it to `PLACE` in n434-backup.html.

## The guard

`make pages` runs tests/n434/keep_test.js. In tests/n434/keep/ is a backup of v1.8.0 that uses all there is to store, with every value written out. It must
load without one difference. Those files never change. A version that stores something new adds files of its own:
`node tests/n434/keep_test.js build/n434/erase_fw make <version>`. The same test makes "newer" data of each kind and checks that not a byte of it is written over.
