# Trombone Emulator

A MIDI-controlled trombone built on an Infineon **XMC4700 Relax Kit**. Play a note on a MIDI keyboard and the board:

- **plays a sampled trombone sound** through the on-chip DAC,
- **moves a stepper-motor "slide"** to the matching trombone slide position, and
- **draws the note on a bass-clef staff** on an ILI9488 TFT display, with the right duration (sixteenth to whole note, dotted or not).

It also has six built-in songs you can start from the keyboard, including *The Victors*, *Ode to Joy* and the *Imperial March*.

---

## Features

| Subsystem | What it does |
|---|---|
| **MIDI input** | Reads MIDI at 31,250 baud over UART. Handles Note On, Note Off, Note On with velocity 0, and running status. Ignores real-time and system messages. Any MIDI channel works. |
| **Note tracking** | Keeps track of up to 5 held keys. The most recently pressed key is the one that sounds, like a monophonic synth. If you let go of it, the previous held key takes over. |
| **Audio** | 12-bit, 22.05 kHz trombone samples (attack → looped sustain → release) sent to the DAC by DMA. A cosine crossfade between notes avoids clicks. |
| **Slide (stepper)** | Moves the slide to positions 1–7 for each note, using a trapezoidal speed profile (based on David Austin's stepper speed-profile method). |
| **Display** | 480×320 ILI9488 over SPI. Shows a scrolling 6-note staff with bass clef, stems, flags, dots, flats and ledger lines. The note being played is blue. A banner shows the current song title. |
| **Song player** | Six preloaded songs. Pressing any normal note stops the song that is playing. |

### Playable range

Chromatic from **F2 to F4** (MIDI notes 41–65), which is roughly the range of a tenor trombone. Notes outside this range are ignored, except for the song keys below.

### Song keys

| Key (MIDI #) | Song |
|---|---|
| F5 (77) | C major scale |
| G5 (79) | Ode to Joy |
| A5 (81) | The Victors |
| B5 (83) | Jingle Bells |
| C6 (84) | Tripping Upstairs |
| D6 (86) | Imperial March |

A song only starts if no other keys are held. There is a 1-second wait before another song can start.

### Slide positions

| Position | Notes |
|---|---|
| 1st | B♭2, F3, B♭3, D4, F4 |
| 2nd | A2, E3, A3, D♭4, E4 |
| 3rd | A♭2, E♭3, A♭3, C4, E♭4 |
| 4th | G2, D3, G3, B3 |
| 5th | G♭2, D♭3, G♭3 |
| 6th | F2, C3 |
| 7th | B2 |

The full slide travel is `SLIDE_RANGE` (7400 steps) in `src/stepper.c`. Change it if your mechanism is a different length.

---

## Hardware

- [Infineon XMC4700 Relax Kit](https://www.infineon.com/cms/en/product/evaluation-boards/kit_xmc47_relax_v1/) (`APP_KIT_XMC47_RELAX_V1`)
- ILI9488 3.5" SPI TFT display (480×320)
- Stepper motor and step/dir driver with an enable pin (e.g. A4988 / DRV8825) driving the slide
- MIDI keyboard and a MIDI-IN circuit (optocoupler) connected to the UART RX pin
- Amplifier and speaker on the DAC output

### Pinout

**LCD (SPI: USIC1_CH1)**

| Signal | Pin | Wire color |
|---|---|---|
| CS | P0.2 | orange |
| RESET | P0.4 | gray |
| DC/RS | P0.3 | blue |
| MOSI | P0.1 | yellow |
| SCK | P0.10 | purple |

Header order on the display: VCC, GND, CS, RESET, DC/RS, MOSI, CLOCK.

**Stepper motor (Timer: CCU40_CC40)**

| Signal | Pin |
|---|---|
| EN (active low) | P0.12 |
| DIR | P0.14 |
| STEP | P0.15 |

**MIDI (UART, 31,250 baud)**

| Signal | Pin |
|---|---|
| RX | P3.13 |
| TX | P2.5 |

**Audio**

| Signal | Pin |
|---|---|
| DAC0 CH1 out | P14.9 |

**Other timers**

- CCU40_CC41: 1 ms system tick (`TimeHandler`)

---

## Building and flashing

This is a [ModusToolbox](https://www.infineon.com/modustoolbox) application. It uses the GCC_ARM toolchain and CMSIS-DSP.

```bash
# 1. Fetch library dependencies (CMSIS-DSP, mtb-xmclib-cat3, core-lib, ...)
make getlibs

# 2. Build
make build

# 3. Build and flash to a connected Relax Kit over the on-board J-Link
make program
```

You can also open `mtb-example-xmc-empty-app.code-workspace` in VS Code with the ModusToolbox extension, or import the project into Eclipse IDE for ModusToolbox.

To change the peripheral setup (pins, UART, DAC, CCU4 timers, DMA), open `bsps/TARGET_APP_KIT_XMC47_RELAX_V1/config/design.modus` in the ModusToolbox Device Configurator.

---

## Project layout

```
main.c                 Init + main loop (NoteTracker → SongHandler → LCD update)
include/               Public headers
src/
  NoteTracker.c        MIDI UART ISR, event queue, held-key tracking
  SongHandler.c        Built-in songs and playback timing
  audio.c              DMA-driven DAC playback with crossfade
  trombone_samples.c   Generated 12-bit trombone sample tables, one per note
  stepper.c            Slide positions and accel/decel stepper control
  TimerHandler.c       1 ms timestamp tick
  LCD.c                ILI9488 SPI driver (init, fill, lines, bitmaps)
  LCD_music.c          Staff, notes, stems, flags, ledger lines, scrolling
  LCD_control.c        Turns note length into a note value at the set tempo
  LCD_UI.c             5×7 bitmap font and title banner
  LCD_bitmaps.c        Clef, note head, flag, dot and flat bitmaps
  audio_test.c         Standalone audio + stepper test songs (not used by default)
bsps/                  Board support package for the XMC4700 Relax Kit
deps/                  ModusToolbox library dependency files
```

### How a note flows through the system

1. A MIDI byte arrives → `USIC0_0_IRQHandler` parses it and adds a press/release event to a ring buffer.
2. `NoteTracker_update()` in the main loop reads the events and updates the list of held keys.
3. When the main note changes, it calls:
   - `play_note()`: the audio engine crossfades to the new sample
   - `stepper_move_note()`: the slide moves to its position
   - `startNote()`: the display starts timing the note
4. On release, `note_off()` plays the sample's release, and `endNote()` turns the elapsed time into a note value at the current tempo (`setTempo()`, 155 BPM by default) and draws it on the staff.

`SongHandler` uses the same callbacks, so songs look and sound the same as live playing.

---

## Customizing

- **Tempo used for notation**: `setTempo(155)` in `main.c`
- **Add a song**: add a `SongNote` array in `src/SongHandler.c` with the `SONG_NOTE(note, HALF|QUART|EIGHT|SIXTN|DOTQUART|DOTEIGHT)` macro (scale every song's speed with `TEMPO_MODIFIER`), add an entry to the `SONG` enum, then map it to a key in `SongHandler_is_song_key()`, `SongHandler_note_to_song()` and `get_song_name()`
- **Stepper speed/accel**: `STEP_ACCEL`, `MIN_PERIOD` and `MAX_PERIOD` in `src/stepper.c`
- **Number of notes on screen**: `NOTE_SLOTS` and `NOTE_X_SPACING` in `include/LCD_music.h`