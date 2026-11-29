# HandChord

HandChord is a portable, battery-powered capacitive-touch musical keyboard
developed for ELEN-447 Microcontrollers at Universidad Ana G. Méndez, Gurabo.

**Authors:** Yean G. Bobet Torres and Jovan Medina Canals

**Documentation:** 
https://yeanbobet.github.io/HandChord_ELEN-442/html/

## Project overview

The project combines touch sensing, sound synthesis, motion sensing and
visual feedback in a compact instrument. An Arduino UNO R4 WiFi reads
copper-tape keys and generates sound through its DAC output, connected
to an amplifier and speaker.

## Main features

- Eight note keys: Do, Re, Mi, Fa, Sol, La, Si and Do.
- Two additional touch keys select octaves 3, 4 and 5.
- Up to three simultaneous notes.
- Sawtooth sound with gradual decay while held and faster decay after release.
- Tilt-controlled vibrato.
- A push button that starts and stops a demonstration song.
- An OLED display showing the selected octave and active notes.

The instrument starts in octave 4. The last Do key belongs to the next
octave, giving the keyboard a total range of Do3–Do6.

## Hardware

| Component | Purpose |
|---|---|
| Arduino UNO R4 WiFi | Main controller and audio generation |
| MPR121 | Capacitive sensing for ten touch electrodes |
| Copper-tape electrodes | Eight note keys and two octave controls |
| MPU-6050 | Tilt measurement for vibrato |
| SSD1306 OLED, 128×64 | Octave, note and status display |
| Push button on D2 | Demo playback control |
| PAM8403 amplifier and 4 Ω, 3 W speaker | Audio amplification and output |
| 2S lithium battery pack and MB102 module | Portable power supply |

The touch sensor, motion sensor and OLED share the I2C bus on A4/SDA
and A5/SCL. Audio leaves the board through DAC pin A0 and passes through
a coupling and attenuation circuit before reaching the amplifier.

## Software operation

The firmware uses Mozzi for audio synthesis. Three oscillators generate
the keyboard notes, while a control routine running at 128 Hz handles
touch input, octave changes, vibrato, note decay and display updates.

Tilting the instrument increases vibrato depth between 10° and 40°,
reaching approximately ±50 cents at 5.5 Hz. These thresholds should be
checked with the instrument mounted in its final enclosure.

The OLED updates one changed character per control cycle to keep display
writes short and reduce interference with audio generation.

The demo is an arrangement of Pachelbel's Canon in C major, using bass
and two melody tracks. Keyboard input is suppressed while the demo plays
and its final notes fade.

## Build and upload

Required libraries:

- Mozzi
- Adafruit MPR121
- Adafruit MPU6050
- U8g2

Install these libraries and their dependencies through Arduino Library
Manager. Install the board package for the Arduino UNO R4 WiFi.

1. Keep the project folder named `HandChord`.
2. Open `HandChord.ino` in Arduino IDE.
3. Select Arduino UNO R4 WiFi and the connected port.
4. Verify and upload the sketch.

## Using the instrument

After startup, touch the note electrodes to play. Use E8 to lower the
octave and E9 to raise it. Tilt the instrument to add vibrato.

Press the demo button once to start the song and again to stop it.

If the MPR121 fails to initialize, the program displays an error and stops.
If the MPU-6050 fails, the keyboard continues without vibrato.

## Diagrams

The circuit diagram is available as a PDF:
[HandChord circuit diagram](https://github.com/YeanBobet/HandChord_ELEN-442/blob/main/docs/diagrams/HandChord_CircuitDiagram%20%282%29.pdf).

### Module structure (UML)

![Module UML diagram](docs/diagrams/modules_uml.png)

### Power-on and setup

![Power-on flowchart](docs/diagrams/powerOn.png)

![setup() flowchart](docs/diagrams/setUp.png)

### Control loop

![updateControl() flowchart](docs/diagrams/updateControl.png)

![pickVoice() flowchart](docs/diagrams/pickVoice.png)

### Audio generation

![updateAudio() flowchart](docs/diagrams/updateAudio.png)

### Display and demo

![displayUpdate() flowchart](docs/diagrams/displayUpdate.png)

![demoUpdate() flowchart](docs/diagrams/demoUpdate.png)

## Project files

| File | Description |
|---|---|
| `HandChord.ino` | Main program, keyboard voices and vibrato |
| `touch.h` / `touch.cpp` | Touch sensor configuration and readings |
| `motion.h` / `motion.cpp` | Motion sensor configuration and tilt calculation |
| `demo.h` / `demo.cpp` | Demo song and button handling |
| `display.h` / `display.cpp` | OLED layout and updates |
| `logo_bitmaps.h` | Display graphics |
| `docs/diagrams/` | UML, flowcharts and circuit diagram |

Functions and interfaces are documented directly in the source code.
