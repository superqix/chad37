<p align="center">
  <img src="docs/chad37-logo.png" alt="Chad37" width="180">
</p>

<h1 align="center">Chad37</h1>

<p align="center"><b>MIDI controller firmware for the M-Vave SMK-37, with your own chords on the pads</b></p>

Chad37 turns the SMK-37 into a pure MIDI controller with your own chords on the pads. Play any chord on the keys,
put it on a pad, and from then on it's one tap away: a whole progression under your fingers, ready to play, strum or
arpeggiate. Chad37 makes no sound of its own: every key, pad, knob and fader plays your synth, DAW or app, with clean,
predictable MIDI.

- **Your chords on the pads.** Play a chord on the keys and put it on any pad; the screen names it. There are 16
  pads per bank and 16 banks, shared by every preset, with voicings, strum, latch and their own MIDI channel. Easy
  Chord plays full chords from a single key, and keys just left of it make it minor, a 7th, a sus4 or a 9th.
- **Knobs that follow the mode.** K1–K4 set what matters in the mode you're in: the chord's inversion, strum and
  spread in CHORD; the key, scale and pad chords in SCALE; tempo, rate, pattern and gate with the arp on;
  transpose, velocity, the synth's patch and channel in NOTE mode. Each preset can switch them to plain CC knobs.
- **Scale mode.** Pick a key and a scale, and the pads fill themselves with the chords that belong in it: triads on
  the bottom row, 7ths or 9ths on the top. The white keys play only notes in the scale.
- **Arpeggiator.** Hold, swing, tap tempo and a 16-step rhythm of notes, accents and rests, tapped in on the pads.
  It follows MIDI clock.
- **Controls that behave.** The stock firmware's quirks are gone. Knobs K7–K16 sent relative values, which most
  synths read as a two-position switch. The faders sat on the sustain, portamento, sostenuto and soft-pedal CCs, so
  fader 1 held notes like a sustain pedal and wouldn't MIDI-learn. In Chad37 every CC knob sends an absolute 0–127,
  with acceleration as you spin it, and the faders use CCs the MIDI standard leaves free (20–27).
- **Low latency, wired or wireless.** Tested on Windows, macOS and iOS, over a USB cable and Bluetooth MIDI.
  Bluetooth stays connected and keeps up with the cable. The TRS MIDI jack sends the same messages.
- **A screen you can read.** Large text, the chord you're playing in big type, and smooth dials for the knobs. The
  default theme matches the SMK-37 Elite's own grey, white and orange; a dark one is black and orange.
- **More:** 8 saved presets, pad velocity and pressure, two knob and fader banks, and a monitor page with every
  control's value and the raw MIDI.

**Status:** version 0.3 is the current release, in daily use on an SMK-37 Elite. 0.2 was tested by a user on an
SMK-37 Pro. The MKE-P37 build has never been installed.

**Community:** join the [Chad37 Discord](https://discord.gg/nrXHVvR7p) to ask questions, share what you make, and
hear what's coming next.

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp), and forked from
[Erik37](https://github.com/genkigenki/erik37). The name is a nod to Erik37 and short for CHord pAD.

## Main view

The main view shows the last chord or note you played in large type, and four dials for K1–K4 underneath. What they
set follows the mode:

| Mode | K1 | K2 | K3 | K4 |
| :--- | :--- | :--- | :--- | :--- |
| NOTE | TRANSPOSE (±12 semitones) | VELOCITY (curve) | PROGRAM (the synth's patch) | KEY CH |
| CHORD, Easy Chord | VOICING | STRUM (up, down, alternate) | DELAY (strum, off to 120 ms) | SPREAD |
| SCALE | KEY | SCALE | PADS (triads, 7ths, 9ths) | VOICING |
| ARP on | BPM | RATE | MODE | GATE |

VOICING is root position or an inversion; SPREAD is close, open, a bass note below, or the whole chord doubled an
octave down. Each click is one step, and notes already sounding are never cut off. A preset can keep K1–K4 as plain CC
knobs instead (PARA, then K8), for a DAW or a synth you drive by CC.

Turn a knob or move a fader on the main view and it shows big over the screen's middle: a dial or a fader moving with
it, with its name and value (and CC and channel for a CC). It closes 1.5 seconds after the last move. Press **PATCH**
on the main view for the monitor: the last MIDI message and every knob, fader, wheel and pedal value. **THEME**
(GLOBE twice, K4) switches between the light default and the dark look.

![Chad37 0.3 screens: the main view, a knob turning, SCALE, Easy Chord, and the dark theme](docs/chord-ui-review.png)

## Chord mode

Press **CHORD** for a large chord name and a piano keyboard highlighting the sounding notes, including generated
chord tones and voicings. To assign the active chord to a pad, press **SEQ REC**, then tap the pad. Press **SEQ REC**
a second time for ERASE: pads with a chord blink orange, and each pad you tap is cleared. A third press turns it off.

The pads' chords come in **16 banks**, shared by all presets. In CHORD and Easy Chord, **<** and **>** pick the bank.
Press **<** and **>** together to delete the bank's chords; the screen asks first, and pressing both again confirms
(one arrow keeps it). Hold **PATCH** to see pads 1–8 lit by preset: white for the current one, red for presets 1 and 2
and any you've selected, green for one never used.

**CHORD** works as a three-way switch: the first press is CHORD, the second **Easy Chord**, the third turns chord
modes off. Easy Chord plays the chord you press (C is C major, whatever the key), and K1–K4 shape it as in CHORD.
Keys just left of the root change the chord: minor, 7ths, sus4 and more, and the third white key to its left adds the
9th (C with G below it is C Add9; with A and G, C 9). On entering Easy Chord, a quick diagram explains how a root key
and nearby modifier keys choose the chord. The first key or pad press switches to the regular chord display.

## Scale mode

Press **SCALE**, then set the key with K1 and the scale with K2 (major, the minors, the modes and the pentatonics).
The white keys play only notes in the scale, starting from the key on C, and the black keys are muted. The pads fill
with the scale's chords: triads on degrees I to VII and the octave across the bottom row, and 7ths or 9ths across the
top (K4). On the main view K1–K4 set the key, scale, pad flavor and voicing as you play, and the tonic pads light
brighter.

## Arpeggiator

Press **ARP** to arpeggiate held keys or chord pads: Up, Down, Up/Down, Random or Chord (whole chords in turn), at
1/4, 1/8, 1/16 or 1/8T, over one to three octaves, on the internal clock or following MIDI clock. On the ARP page,
K6–K8 set the gate, swing and the pattern's length; on the main view, while the arp runs, K1–K4 are its BPM, rate,
mode and gate.

- **Hold:** press **NOTE REPEAT** and the chord keeps playing after you let go. Play a new chord to replace it.
- **Rhythm:** on the ARP page, press **SEQ REC** and the 16 pads become the pattern's steps. Tap a pad to make its
  step an accent, tap again for a rest, and again for a plain note. The pads light up with the pattern and a white
  playhead.
- **Swing:** from straight to a heavy shuffle, on the internal clock or MIDI clock.
- **Tap tempo:** tap **SEQ** in time, and the arp follows.

## Installing

**[Install from your browser](https://superqix.github.io/chad37/)**: plug the keyboard in by USB, open the page in Chrome or Edge, and press
Install. It finds your model and picks the right package, with nothing to set up. You can go back to M-Vave's firmware
at any time. The [install guide](docs/install.md) has the details, and a command-line installer for those who prefer
it. The [user guide](https://superqix.github.io/chad37/manual/) covers every control, mode, and setting in detail
(also [here on GitHub](docs/manual.md)).

## Building from source

Tests, on a Mac or Linux with a C compiler and Python 3:

```bash
sh app/tests/run_tests.sh
```

Firmware, on Linux or WSL with JieLi's toolchain (`base/tools/get_toolchain.sh`), the AC79 SDK, and Python 3 with Pillow and NumPy:

```bash
./build.sh
```

Each model has its own package in `build/chad37/` (`chad37-smk37.fwsc` for SMK-37 Pro, `chad37-smk37-elite.fwsc` for SMK-37 Elite, `chad37-smk37-mke.fwsc` for MKE-P37). Install the package matching your model with:

```bash
python3 base/tools/fm1_install.py build/chad37/chad37-smk37-elite.fwsc
```

The web installer is `site/index.html`, and the site also carries the user guide as a page. `tools/make_site.py`
builds the site from a release's packages and `docs/manual.md`, and
`.github/workflows/pages.yml` publishes it to GitHub Pages each time a release is published:

```bash
python3 tools/make_site.py build/chad37 0.3 build/site
```

## Licence

MPL-2.0. See [LICENSING.md](LICENSING.md).

## Sponsors

<p align="center">
  <a href="https://chordcade.com/">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="docs/sponsors/chordcade-dark.png">
      <img src="docs/sponsors/chordcade-light.png" alt="Chordcade" height="48">
    </picture>
  </a>
  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
  <a href="https://ponywolf.com/">
    <picture>
      <source media="(prefers-color-scheme: dark)" srcset="docs/sponsors/ponywolf-dark.png">
      <img src="docs/sponsors/ponywolf-light.png" alt="Ponywolf" height="48">
    </picture>
  </a>
</p>

<p align="center">
  <a href="https://chordcade.com/">Chordcade</a>: play chords with the game controller you already own.
  <br>
  <a href="https://ponywolf.com/">Ponywolf</a>: retro gaming, reimagined.
</p>
