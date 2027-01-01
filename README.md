# N434

A synthesizer and groovebox firmware for the **M-VAVE FM-1**: bass, chords, lead and drums, made into whole songs on the device
itself. Built on [Dinghy](https://github.com/zvenson/dinghy) (zvenson, GPL-3.0).

<p align="center">
<img src="docs/screen.png" width="240" alt="The MIX page of N434: four sliders for bass, chords, lead and drums, with meters">
<img src="docs/screen-grid.png" width="240" alt="The GRID page: a drum rhythm step by step">
<img src="docs/screen-song.png" width="240" alt="The SONG page: a list of lines with a pattern per track">
</p>

- Four tracks: BASS, CHORDS, LEAD and DRUMS, up to 8 voices together
- Two oscillators with sub, ring and sync, a multimode filter, envelopes, two LFOs
- 160 sounds, grouped by kind, and 128 places for your own
- 64 arpeggio styles and 64 chords
- 88 drum rhythms and 88 places for your own, with 4 drum kits (all synthesised, no samples)
- A piano roll, a step grid, recording and a song mode; 20 SETUPs, each with a complete song
- LIVE: songs one after the other without a gap, in the order of your own set list
- 35 insert effects, plus reverb and delay
- MIDI over USB and TRS, with a channel per track if you like (1 BASS, 2 CHORDS, 3 LEAD, 10 DRUMS), and MIDI clock in and out
- One web page for sounds, patterns, rhythms, songs, the set list, backups and MIDI files

## Start here

- **[The web page](https://n434-fm1.github.io/n434/n434.html)**, in Chrome or Edge on a computer. It also works without internet: download
  [n434.html](n434.html) and open it.
- **[Cheat sheet](docs/n434-cheat-sheet.pdf)**, two pages to print
- **Manual:** [English](MANUAL.md), [Dutch](LEESMIJ.md)
- **Videos:** [what it is](https://youtu.be/ewa54676DbQ), a song from scratch in [five minutes](https://youtu.be/utnjAHeBHiI) or
  [eight, with more explanation](https://youtu.be/7iN7Hm019iA)
- **What changed:** [CHANGELOG.md](CHANGELOG.md)

## Installing

**Make a backup first**, with the tool of the firmware that is on your FM-1 now. N434 uses the same storage as other firmware for the
FM-1. It can't read their sounds, songs or samples, and it may write over them.

**Coming from the official firmware? Save the whole flash as well**, with [M-Flasher](https://github.com/jvitkauskas/m-flasher). N434, like
Dinghy, keeps some of its data where the official firmware has its factory sounds. Installing the official firmware again doesn't bring
those back (you get garbled names), and only a full backup from before does.

The easiest way is from the [Firmware Hub](https://thefirmwarehub.com/firmware/n434/), in Chrome or Edge. Or download the `.fwsc` file from
[Releases](https://github.com/n434-fm1/n434/releases) and install it over USB with

```sh
pip3 install mido python-rtmidi                 # once
python3 tools/fm1_install.py n434-1.10.1.fwsc   # asks before it writes
```

Another firmware can be installed over N434 in the same way. If N434 doesn't start, hold **OCT-** while switching on: that is Dinghy's
USB rescue, from which you can install any firmware. Installing is at your own risk.

**UPDATE FAILED when you go back to the official V15?** That happens when your FM-1 has
[m-bootloader](https://github.com/jvitkauskas/m-bootloader). The official package also writes the boot area, so N434, like other firmware
based on Dinghy or Felucca, first compares it with yours and refuses when it is different. Nothing has been written then: switch off and on, and
N434 is back. Install V15 with [M-Flasher](https://github.com/jvitkauskas/m-flasher) instead; that leaves the boot area alone.

The cockpit on the web page is a beta. It works on a computer, but not on an Android tablet yet.

## Building

```sh
./build.sh                                     # -> build/n434.fwsc
make test && make check && make pages          # the engine's tests, on your computer
tests/run_host.sh                              # the whole app on your computer: sound as WAV, screens as images
```

`build.sh` needs the JieLi toolchain (`tools/get_toolchain.sh`), the JieLi AC79 SDK and Pillow. Only the FM-1 build has been tried on a
real device; the SMK-37 build has not. The files in `docs/` are mostly Dinghy's own developer documentation. Where they say `dinghy.c`,
read `n434.c`.

## Licence and contact

GPL-3.0-only. Who made what: [HERKOMST.txt](HERKOMST.txt) and [LICENSING.md](LICENSING.md). N434 is not made or endorsed by M-VAVE, Dinghy
or Felucca.

Found a bug? Open an [issue](https://github.com/n434-fm1/n434/issues), or write to n434@automatischepiloot.nl. A double click on the version
at the top left of the web page gives a report that you can add.
