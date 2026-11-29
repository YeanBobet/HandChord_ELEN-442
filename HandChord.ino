/**
 * @file HandChord.ino
 * @brief Capacitive keyboard with three sawtooth voices, tilt vibrato and an OLED display.
 *
 * E0-E7 play Do-Do. E8 and E9 select octaves 3-5, starting at 4.
 * Notes decay while held and fade faster after release.
 * Tilting the instrument adds vibrato that grows with the tilt (MPU-6050).
 * A push button on D2 plays a demo song; the keys are ignored while it sounds.
 *
 * @authors Yean G. Bobet Torres, Jovan Medina Canals
 */

// Define the control rate before including Mozzi.
#define MOZZI_CONTROL_RATE 128 ///< Control updates per second.

#include <Mozzi.h>
#include <Oscil.h>
#include <tables/saw2048_int8.h>
#include <tables/sin2048_int8.h>
#include "touch.h"
#include "display.h"
#include "motion.h"
#include "demo.h"

const int OctaveMin = 3;   ///< Lowest selectable octave.
const int OctaveMax = 5;   ///< Highest selectable octave.
const int OctaveStart = 4; ///< Initial octave.

/** @brief Frequency multipliers indexed by octave - OctaveMin. */
const float OctaveMult[] = {0.5, 1.0, 2.0};


/** @brief Key frequencies in Hz, from Do4 to Do5. */
const float KeyFreq[NumKeys] = {
  261.63, 293.66, 329.63, 349.23,
  392.00, 440.00, 493.88, 523.25
};


/** @brief Note names for electrodes E0-E7. */
const char *const NoteNames[NumKeys] = {
  "Do", "Re", "Mi", "Fa", "Sol", "La", "Si", "Do"
};

// Vibrato. Tilt values are provisional: tune them once the board is fixed in the case.
const float TiltDeadZone = 10.0f;   ///< Tilt in degrees with no vibrato (covers sensor offset and a relaxed hand)
const float TiltFull = 40.0f;       ///< Tilt in degrees where the vibrato reaches full depth
const float VibratoRate = 5.5f;     ///< LFO frequency in Hz
const float VibratoDepth = 0.029f;  ///< Max frequency deviation: 2^(50/1200) − 1 ≈ ±50 cents

const uint8_t NumVoices = 3; ///< Maximum simultaneous voices.


/** @brief Sawtooth oscillator running at the audio sample rate. */
typedef Oscil<SAW2048_NUM_CELLS, MOZZI_AUDIO_RATE> SawOsc;


/** @brief One sawtooth oscillator per voice. */
SawOsc osc[NumVoices] = {
  SawOsc(SAW2048_DATA),
  SawOsc(SAW2048_DATA),
  SawOsc(SAW2048_DATA)
};


/** @brief Vibrato LFO running at the control rate, shared by all voices. */
Oscil<SIN2048_NUM_CELLS, MOZZI_CONTROL_RATE> lfo{SIN2048_DATA};

const float HoldTau = 1.0;    ///< Held-note decay time constant in seconds.
const float ReleaseTau = 0.1; ///< Released-note decay time constant in seconds.


/** @brief Envelope multiplier per control update while held. */
const float HoldFactor = expf(-1.0 / (HoldTau * MOZZI_CONTROL_RATE));


/** @brief Envelope multiplier per control update after release. */
const float ReleaseFactor = expf(-1.0 / (ReleaseTau * MOZZI_CONTROL_RATE));


int8_t voiceKey[NumVoices] = {-1, -1, -1}; ///< Key assigned to each voice; -1 means free.
bool voiceHeld[NumVoices] = {};            ///< Whether each voice's key is held.
float voiceLevel[NumVoices] = {};          ///< Envelope level from 0.0 to 1.0.
uint8_t voiceGain[NumVoices] = {};         ///< Envelope gain from 0 to 255 for audio mixing.

uint16_t lastStatus = 0;   ///< Touch bitmask from the previous control update.
int octave = OctaveStart; ///< Current selected octave.
bool motionOk = false;    ///< false if the MPU-6050 did not start; notes then play without vibrato.


/**
 * @brief Initializes the display, touch sensor, tilt sensor and audio.
 * @note Stops with an error message if the touch sensor fails. If the tilt
 *       sensor fails it only shows a warning, since vibrato is optional.
 */
void setup() {

  Serial.begin(115200);

  // Initialize the display before configuring the touch sensor and audio.
  displayInit();

  if (!touchInit()) {
    Serial.println("MPR121: init failed");
    displayError("MPR121 error");

    // Stop here if the keyboard is unavailable.
    while (true) {}
  }

  // After touchInit(): motionInit() restarts Wire and leaves it at 400 kHz.
  motionOk = motionInit();

  if (!motionOk) {
    Serial.println("MPU-6050: init failed, no vibrato");
    displayError("MPU: sin vibrato");
  }

  lfo.setFreq(VibratoRate);
  demoInit(MOZZI_CONTROL_RATE);
  startMozzi();
}


/**
 * @brief Finds the held voice assigned to a key.
 * @param key Key index.
 * @return Voice index, or -1 if no held voice matches.
 */
int8_t heldVoice(uint8_t key) {

  for (uint8_t v = 0; v < NumVoices; v++) { // Voice index.
    if (voiceHeld[v] && voiceKey[v] == key) {
      return v;
    }
  }

  return -1;
}


/**
 * @brief Selects an unheld voice for a key.
 * @param key Key index.
 * @return Voice index, or -1 if all voices are held.
 * @note Reuses the key's previous voice, otherwise selects the quietest.
 */
int8_t pickVoice(uint8_t key) {

  int8_t best = -1; // Quietest available voice; -1 if none has been found.

  for (uint8_t v = 0; v < NumVoices; v++) { // Voice index.
    if (voiceHeld[v]) {
      continue;
    }

    // Reuse this key's voice if it is still fading.
    if (voiceKey[v] == key) {
      return v;
    }

    // Free voices have zero level and can be selected here.
    if (best < 0 || voiceLevel[v] < voiceLevel[best]) {
      best = v;
    }
  }

  return best;
}


/**
 * @brief Converts the tilt into vibrato depth.
 * @param tilt Tilt in degrees.
 * @return Relative frequency deviation, from 0 to VibratoDepth.
 * @note 0 inside the dead zone, then grows linearly up to VibratoDepth at TiltFull.
 */
float vibratoDepth(float tilt) {

  if (tilt <= TiltDeadZone) {
    return 0;
  }

  if (tilt >= TiltFull) {
    return VibratoDepth;
  }

  return VibratoDepth * (tilt - TiltDeadZone) / (TiltFull - TiltDeadZone);
}


/**
 * @brief Updates touch input, tilt, octave, voices, envelopes and display.
 * @note Octave changes retune all assigned voices, including fading notes.
 *       All voices share the same vibrato.
 */
void updateControl() {
  // While the demo sounds the keys read as released, so held notes fade out.
  uint16_t touchStatus = demoActive() ? 0 : touchRead(); // Current electrode touch bitmask.

  // Keep only bits that changed from released to touched.
  uint16_t pressed = (touchStatus ^ lastStatus) & touchStatus; // Newly touched electrodes.
  lastStatus = touchStatus;

  // Change the octave once per press, within the allowed range.
  if ((pressed & (1 << E_OctDown)) && octave > OctaveMin) {
    octave--;
  }

  if ((pressed & (1 << E_OctUp)) && octave < OctaveMax) {
    octave++;
  }

  // The LFO advances on every update, playing or not, so its phase never jumps.
  float depth = motionOk ? vibratoDepth(motionReadTilt()) : 0; // Vibrato depth from the tilt.
  float vibrato = 1 + depth * lfo.next() / 128.0f;              // Frequency multiplier for this update.

  // The demo reads its button and plays with the same vibrato.
  demoUpdate(vibrato);

  // Released keys switch to the faster decay.
  for (uint8_t v = 0; v < NumVoices; v++) { // Voice index.
    if (voiceHeld[v] && !(touchStatus & (1 << voiceKey[v]))) {
      voiceHeld[v] = false;
    }
  }

  // Assign voices to touched keys, checking lower keys first.
  for (uint8_t k = 0; k < NumKeys; k++) { // Key index.
    if (!(touchStatus & (1 << k)) || heldVoice(k) >= 0) {
      continue;
    }

    int8_t v = pickVoice(k); // Selected voice; -1 if all voices are held.

    if (v < 0) {
      // Retry remaining touched keys on the next control update.
      break;
    }

    voiceKey[v] = k;
    voiceHeld[v] = true;
    voiceLevel[v] = 1.0;
  }

  // Update each assigned voice's envelope and frequency.
  for (uint8_t v = 0; v < NumVoices; v++) { // Voice index.
    if (voiceKey[v] < 0) {
      continue;
    }

    // Apply the decay factor for the current key state.
    voiceLevel[v] *= voiceHeld[v] ? HoldFactor : ReleaseFactor;
    voiceGain[v] = voiceLevel[v] * 255;

    // Free released voices once their audio gain reaches zero.
    if (!voiceHeld[v] && voiceGain[v] == 0) {
      voiceKey[v] = -1;
      voiceLevel[v] = 0;
      continue;
    }

    osc[v].setFreq(
      KeyFreq[voiceKey[v]] * OctaveMult[octave - OctaveMin] * vibrato
    );
  }

  char text[17] = ""; // Held-note text, up to 16 characters plus the terminator.

  // List held voices from the lowest key to the highest.
  for (uint8_t k = 0; k < NumKeys; k++) { // Key index.
    if (heldVoice(k) < 0) {
      continue;
    }

    char note[6]; // One note label, including a trailing space and terminator.

    // The final Do key belongs to the next octave.
    snprintf(
      note,
      sizeof(note),
      "%s%d ",
      NoteNames[k],
      octave + (k == NumKeys - 1)
    );
    strcat(text, note);
  }

  displaySetOctave(octave);
  displaySetNotes(demoActive() ? "DEMO: CANON" : text);
  displayUpdate();
}


/**
 * @brief Mixes the assigned voices using their envelope gains.
 * @return Next mono audio sample.
 */
AudioOutput updateAudio() {
  int32_t sum = demoNext(); // Accumulated voice samples after gain scaling.

  for (uint8_t v = 0; v < NumVoices; v++) { // Voice index.
    if (voiceKey[v] >= 0) {
      sum += osc[v].next() * voiceGain[v];
    }
  }

  // Three 8-bit samples scaled by gains up to 255 fit in 18 signed bits.
  // Demo and keyboard only overlap while held keys fade at the demo's start,
  // when only the bass sounds: 4 voices x 128 x 255 = 130560 < 2^17.
  return MonoOutput::fromNBit(18, sum);
}


/**
 * @brief Keeps the Mozzi audio buffer filled.
 */
void loop() {
  audioHook();
}