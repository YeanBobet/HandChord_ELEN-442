/**
 * @file demo.cpp
 * @brief Demo song sequencer with its own three sawtooth voices.
 *
 * Pachelbel's Canon, transposed from D to C major. Track 0 repeats the
 * eight-note ground bass. Tracks 1 and 2 play the same melody, the second
 * one entering two bars (8 beats) later, as in the original canon.
 * Every track lasts 60 beats (15 bars).
 */

#include "demo.h"
#include <MozziHeadersOnly.h>   // Mozzi.h may only be included once, in the .ino
#include <Oscil.h>
#include <tables/saw2048_int8.h>
#include <math.h>

const uint8_t TempoBpm = 72;    ///< Beats (quarter notes) per minute
const float HoldTau = 1.0f;     ///< Decay time constant while a note sounds, in seconds
const float ReleaseTau = 0.1f;  ///< Decay time constant after a note ends, in seconds
const uint8_t DebounceMs = 20;  ///< Time the button must stay pressed to count, in ms
const uint8_t NumTracks = 3;    ///< Bass, melody, melody delayed by two bars


/// MIDI note numbers used by the song (Do4 = 60, La4 = 69 = 440 Hz).
enum : uint8_t {
  Rest = 0,
  Do2 = 36, Mi2 = 40, Fa2 = 41, Sol2 = 43, La2 = 45,
  Do3 = 48, La3 = 57,
  Do4 = 60, Re4 = 62, Mi4 = 64, Fa4 = 65, Sol4 = 67, La4 = 69, Si4 = 71,
  Do5 = 72, Re5 = 74, Mi5 = 76
};


/// One note of a track.
struct SongNote {
  uint8_t midi;   ///< MIDI note number, or Rest
  uint8_t beats;  ///< Length in beats
};


/// One track: its notes and how many there are.
struct Track {
  const SongNote *notes;  ///< Notes in order
  uint8_t count;          ///< Number of notes
};


/// Ground bass: the same 8 notes 7 times (bars 1–14), then the final note.
const SongNote Bass[] = {
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 1}, {Sol2, 1}, {La2, 1}, {Mi2, 1}, {Fa2, 1}, {Do2, 1}, {Fa2, 1}, {Sol2, 1},
  {Do3, 4}
};


/// Melody: enters on bar 3, plays the first phrase again at the end.
const SongNote Melody[] = {
  {Rest, 8},                                                                  // bars 1-2
  {Mi5, 2}, {Re5, 2}, {Do5, 2}, {Si4, 2},                                     // bars 3-4
  {La4, 2}, {Sol4, 2}, {La4, 2}, {Si4, 2},                                    // bars 5-6
  {Do5, 1}, {Si4, 1}, {La4, 1}, {Sol4, 1}, {Fa4, 1}, {Mi4, 1}, {Fa4, 1}, {Re4, 1},  // bars 7-8
  {Do4, 1}, {Mi4, 1}, {Sol4, 1}, {Fa4, 1}, {Mi4, 1}, {Do4, 1}, {Mi4, 1}, {Re4, 1},  // bars 9-10
  {Do4, 1}, {La3, 1}, {Do4, 1}, {Sol4, 1}, {Fa4, 1}, {La4, 1}, {Sol4, 1}, {Fa4, 1}, // bars 11-12
  {Mi5, 2}, {Re5, 2}, {Do5, 2}, {Si4, 2},                                     // bars 13-14
  {Do5, 4}                                                                    // bar 15
};


/// Canon: the same melody two bars later, ending on the third of the final chord.
const SongNote Canon[] = {
  {Rest, 16},                                                                 // bars 1-4
  {Mi5, 2}, {Re5, 2}, {Do5, 2}, {Si4, 2},                                     // bars 5-6
  {La4, 2}, {Sol4, 2}, {La4, 2}, {Si4, 2},                                    // bars 7-8
  {Do5, 1}, {Si4, 1}, {La4, 1}, {Sol4, 1}, {Fa4, 1}, {Mi4, 1}, {Fa4, 1}, {Re4, 1},  // bars 9-10
  {Do4, 1}, {Mi4, 1}, {Sol4, 1}, {Fa4, 1}, {Mi4, 1}, {Do4, 1}, {Mi4, 1}, {Re4, 1},  // bars 11-12
  {Do4, 1}, {La3, 1}, {Do4, 1}, {Sol4, 1}, {Fa4, 1}, {La4, 1}, {Sol4, 1}, {Fa4, 1}, // bars 13-14
  {Mi4, 4}                                                                    // bar 15
};


/// The three tracks, one per voice.
const Track Tracks[NumTracks] = {
  {Bass, sizeof(Bass) / sizeof(SongNote)},
  {Melody, sizeof(Melody) / sizeof(SongNote)},
  {Canon, sizeof(Canon) / sizeof(SongNote)}
};


/// Sawtooth oscillator at the audio rate (32768 Hz, the default on the UNO R4).
typedef Oscil<SAW2048_NUM_CELLS, MOZZI_AUDIO_RATE> SawOsc;

static SawOsc osc[NumTracks] = {SawOsc(SAW2048_DATA), SawOsc(SAW2048_DATA), SawOsc(SAW2048_DATA)};  ///< One oscillator per track

static uint8_t pos[NumTracks] = {};        ///< Index of each track's next note
static uint16_t ticksLeft[NumTracks] = {}; ///< Control ticks until each track's next note
static float freq[NumTracks] = {};         ///< Frequency of each track's current note in Hz
static bool held[NumTracks] = {};          ///< Whether each track's note is still sounding
static float level[NumTracks] = {};        ///< Envelope level from 0.0 to 1.0
static uint8_t gain[NumTracks] = {};       ///< Envelope gain from 0 to 255 for audio mixing

static bool playing = false;      ///< Song running (its last notes may still fade after it ends)
static uint16_t beatTicks = 0;    ///< Control ticks per beat
static uint8_t debounceTicks = 0; ///< Control ticks the button must stay pressed
static float holdFactor = 0;      ///< Envelope multiplier per tick while a note sounds
static float releaseFactor = 0;   ///< Envelope multiplier per tick after a note ends

static bool lastDown = false;     ///< Button reading on the previous tick
static uint8_t stableTicks = 0;   ///< Ticks the button reading has stayed the same


/**
 * @brief Converts a MIDI note number into a frequency (equal temperament, La4 = 440 Hz).
 * @param midi MIDI note number.
 * @return Frequency in Hz.
 */
static float midiFreq(uint8_t midi) {

  return 440.0f * powf(2.0f, (midi - 69) / 12.0f);
}


/**
 * @brief Starts the song from the first note of every track.
 */
static void startSong() {

  for (uint8_t t = 0; t < NumTracks; t++) {
    pos[t] = 0;
    ticksLeft[t] = 0;
  }

  playing = true;
}


/**
 * @brief Ends every track; the notes that are sounding fade with the release time.
 */
static void stopSong() {

  for (uint8_t t = 0; t < NumTracks; t++) {
    pos[t] = Tracks[t].count;
    ticksLeft[t] = 0;
  }

  playing = false;
}


// Public functions: documented in demo.h.

void demoInit(uint16_t controlRate) {

  pinMode(DemoPin, INPUT_PULLUP);

  beatTicks = controlRate * 60 / TempoBpm;
  debounceTicks = controlRate * DebounceMs / 1000 + 1;
  holdFactor = expf(-1.0f / (HoldTau * controlRate));
  releaseFactor = expf(-1.0f / (ReleaseTau * controlRate));

  // Start stopped: with pos = 0 the tracks would begin playing on their own.
  stopSong();
}


// The button counts as pressed once the pin has read LOW for debounceTicks
// ticks in a row; any change restarts the count, so contact bounce on press
// or release never toggles the song.
void demoUpdate(float vibrato) {

  bool down = (digitalRead(DemoPin) == LOW);

  if (down != lastDown) {
    lastDown = down;
    stableTicks = 0;
  } else if (stableTicks < debounceTicks) {
    stableTicks++;

    if (stableTicks == debounceTicks && down) {
      if (playing) {
        stopSong();
      } else {
        startSong();
      }
    }
  }

  bool notesLeft = false;

  for (uint8_t t = 0; t < NumTracks; t++) {

    // Time for this track's next note.
    if (ticksLeft[t] == 0 && pos[t] < Tracks[t].count) {
      const SongNote &n = Tracks[t].notes[pos[t]++];

      ticksLeft[t] = n.beats * beatTicks;
      held[t] = (n.midi != Rest);

      if (held[t]) {
        freq[t] = midiFreq(n.midi);
        level[t] = 1.0f;
      }
    }

    if (ticksLeft[t] > 0) {
      ticksLeft[t]--;
      notesLeft = true;
    } else {
      // Track finished or stopped: let its last note fade.
      held[t] = false;
    }

    level[t] *= held[t] ? holdFactor : releaseFactor;
    gain[t] = level[t] * 255;
    osc[t].setFreq(freq[t] * vibrato);
  }

  playing = notesLeft;
}


bool demoActive() {

  return playing || gain[0] > 0 || gain[1] > 0 || gain[2] > 0;
}


int32_t demoNext() {

  int32_t sum = 0;

  for (uint8_t t = 0; t < NumTracks; t++) {
    if (gain[t] > 0) {
      sum += osc[t].next() * gain[t];
    }
  }

  return sum;
}
