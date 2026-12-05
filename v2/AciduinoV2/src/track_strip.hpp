#ifndef __TRACK_STRIP_HPP__
#define __TRACK_STRIP_HPP__

#include <Arduino.h>

#if defined(USE_TRACK_STRIP)

#include "aciduino.hpp"

// 16+8 pad surface, independent from the page/UI layer.
//
//   8 selector pads  : note | step | mute | pattern, dec, inc, rec, play
//   16 section pads  : the active section surface
//   16 pads on shift : global track select overlay
//
// It only drives uCtrl(input/LED modules) and the aciduino/sequencer API, so a
// port without pages or a display gets the same instrument surface. Pages may
// read this state for their own views, never command it.
//
// the 24 pads are the touch channels right after the unused ones in the uCtrl
// port space(din pins first, then touch channels)
#ifndef TRACK_STRIP_PAD_SKIP
#define TRACK_STRIP_PAD_SKIP 8
#endif
// first dout port of the 24 pad leds
#ifndef TRACK_STRIP_LED_BASE
#define TRACK_STRIP_LED_BASE 0
#endif
// shift is the din pin plugged after the changer encoder pair
#ifndef TRACK_STRIP_SHIFT_PORT
#if defined(USE_CHANGER_ENCODER)
#define TRACK_STRIP_SHIFT_PORT 2
#else
#define TRACK_STRIP_SHIFT_PORT 0
#endif
#endif
// note section octave range: 0..108 keeps all 16 pads inside MIDI 0..127
#ifndef TRACK_STRIP_NOTE_MIN
#define TRACK_STRIP_NOTE_MIN 0
#endif
#ifndef TRACK_STRIP_NOTE_MAX
#define TRACK_STRIP_NOTE_MAX 108
#endif
static_assert(TRACK_STRIP_NOTE_MIN >= 0 && TRACK_STRIP_NOTE_MAX % 12 == 0 &&
              TRACK_STRIP_NOTE_MAX + 15 <= 127,
              "note octave range must keep the 16 pads inside MIDI 0..127");

typedef enum {
  TRACK_STRIP_NOTE,
  TRACK_STRIP_STEP,
  TRACK_STRIP_MUTE,
  TRACK_STRIP_PATTERN,
  TRACK_STRIP_SECTIONS
} TRACK_STRIP_SECTION;

typedef enum {
  TRACK_STRIP_MUTE_TRACKS,
  TRACK_STRIP_MUTE_PARTS,
} TRACK_STRIP_MUTE_MODE;

struct TrackStrip
{
  // live state, read by the page views
  uint8_t section = TRACK_STRIP_NOTE;
  uint8_t selected_step = 0;      // shared step cursor: step section + step record
  uint8_t bar_window = 0;         // step section: first of the 16 steps shown
  uint8_t note_base = 36;         // mono/poly: note of pad 1
  uint8_t part_selected = 0;      // drum: last part triggered on the note section
  uint8_t mute_mode = TRACK_STRIP_MUTE_TRACKS;
  uint8_t pattern_window = 0;     // pattern section: first of the 16 patterns shown
  // one bit per pad: 16 pads need 16 bits, an 8 bit mask drops pads 9-16
  uint16_t keys_active = 0;
  uint8_t keys_note[16] = {0};
  uint8_t keys_track = 0;
  // notes being played by the instrument(sequencer or midi input) on the
  // selected track, shown on the note section leds
  uint16_t gate_active = 0;
  uint8_t gate_track = 0xFF;

  void init();

  // uCtrl module callbacks
  void input(uint8_t port, uint16_t value);
  void render();
  // 1ms tick: paint note leds from the gate mask right after the midi read
  void tick();
  // every played note(channel/track routed elsewhere)
  void noteOut(uint8_t msg_type, uint8_t note, uint8_t velocity, uint8_t track);
  // release any note still held on the pads(modal dialogs swallow pad events)
  void resetKeys();

  private:
  bool gate_dirty = false;
  void writeNoteLeds(uint8_t interrupted = 0);
  uint8_t padBase();
  bool shiftHeld();
  uint8_t track();
  uint16_t lastPattern();

  void setSection(uint8_t section);
  void selectTrack(uint8_t number);
  void padPress(uint8_t number);
  void padRelease(uint8_t number);
  void decInc(int8_t dir);
  // bit0 = DEC led on, bit1 = INC led on: first/last position of the section
  uint8_t moveLeds();

  void keyOn(uint8_t number);
  void keyOff(uint8_t number);
  void advanceStep();
  void noteChange(int8_t dir);

  void stepPad(uint8_t number);
  void mutePad(uint8_t number);
  void patternPad(uint8_t number);
};

TrackStrip trackStrip;


inline void trackStripInput(uint8_t port, uint16_t value)
{
  trackStrip.input(port, value);
}

inline void trackStripRender()
{
  trackStrip.render();
}

inline void trackStripNoteOut(uint8_t msg_type, uint8_t note, uint8_t velocity, uint8_t track)
{
  trackStrip.noteOut(msg_type, note, velocity, track);
}

// 1ms uCtrl callback: midi read + note led paint
inline void trackStripTick()
{
  Aciduino::midiHandle();
  trackStrip.tick();
}

inline void TrackStrip::init()
{
  // one handler for every input module so the pads can come from din or touch
  if (uCtrl.din != nullptr) uCtrl.din->setCallback(trackStripInput);
  if (uCtrl.touch != nullptr) uCtrl.touch->setCallback(trackStripInput);
  uCtrl.setLoopCallback(trackStripRender);
  Aciduino::setNoteOutCallback(trackStripNoteOut);
}

inline uint8_t TrackStrip::padBase()
{
  return (uCtrl.din != nullptr ? uCtrl.din->sizeOf() : 0) + TRACK_STRIP_PAD_SKIP;
}

inline bool TrackStrip::shiftHeld()
{
  if (uCtrl.din == nullptr) return false;
  return uCtrl.din->getDataRaw(TRACK_STRIP_SHIFT_PORT) == 1;
}

inline uint8_t TrackStrip::track()
{
  return aciduino.getSelectedTrack();
}

inline uint16_t TrackStrip::lastPattern()
{
  uint16_t saved = aciduino.getNumOfPatterns();
  return aciduino.hasPendingPatternSlot() ? saved : (saved > 0 ? saved - 1 : 0);
}

//
// input
//
inline void TrackStrip::input(uint8_t port, uint16_t value)
{
  uint8_t base = padBase();

  if (port >= base && port < (uint16_t)base + 24) {
    uint8_t pad = port - base;
    if (pad < 8) {
      // selector row acts on press only; the shift overlay owns the surface
      if (value == LOW || shiftHeld()) return;
      switch (pad) {
        case 0: setSection(TRACK_STRIP_NOTE); break;
        case 1: setSection(TRACK_STRIP_STEP); break;
        case 2: setSection(TRACK_STRIP_MUTE); break;
        case 3: setSection(TRACK_STRIP_PATTERN); break;
        case 4: decInc(-1); break;
        case 5: decInc(1); break;
        case 6: Aciduino::recToggle(); break;
        case 7: Aciduino::playStop(); break;
      }
      return;
    }

    pad -= 8;
    if (value == LOW) {
      padRelease(pad);
      return;
    }
    // shift is a global overlay: the 16 pads select a track while it is held
    if (shiftHeld()) {
      selectTrack(pad);
      return;
    }
    padPress(pad);
    return;
  }
}

inline void TrackStrip::selectTrack(uint8_t number)
{
  if (number >= SEQ_MAX_TRACKS) return;
  if (aciduino.seq.trackType(number) == SEQ_TRACK_NONE) return;
  resetKeys();
  part_selected = 0;
  mute_mode = TRACK_STRIP_MUTE_TRACKS;
  aciduino.setSelectedTrack(number);
}

inline void TrackStrip::setSection(uint8_t new_section)
{
  if (section == new_section) return;
  // never leave notes hanging on the old section surface
  resetKeys();
  section = new_section;
}

inline void TrackStrip::padPress(uint8_t number)
{
  switch (section) {
    case TRACK_STRIP_NOTE: keyOn(number); break;
    case TRACK_STRIP_STEP: stepPad(number); break;
    case TRACK_STRIP_MUTE: mutePad(number); break;
    case TRACK_STRIP_PATTERN: patternPad(number); break;
  }
}

inline void TrackStrip::padRelease(uint8_t number)
{
  // only the note section holds pads, the others act on press
  if (section == TRACK_STRIP_NOTE) keyOff(number);
}

inline void TrackStrip::decInc(int8_t dir)
{
  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);

  switch (section) {
    case TRACK_STRIP_NOTE:
      noteChange(dir);
      break;

    case TRACK_STRIP_STEP: {
      if (type == SEQ_TRACK_NONE) return;
      uint16_t size = aciduino.seq.getTrackLength(sel);
      uint8_t bars = (size + 15) / 16;
      if (bars <= 1) return;
      int16_t window = (int16_t)bar_window + dir;
      if (window < 0) window = 0;
      else if (window >= bars) window = bars - 1;
      bar_window = window;
      break;
    }

    case TRACK_STRIP_MUTE:
      // drum: swap the 16 pads between global track mute and part mute
      if (type != SEQ_TRACK_DRUM) return;
      mute_mode = dir < 0 ? TRACK_STRIP_MUTE_TRACKS : TRACK_STRIP_MUTE_PARTS;
      break;

    case TRACK_STRIP_PATTERN: {
      int16_t window = (int16_t)pattern_window + (int16_t)dir * 16;
      int16_t last_bank = (int16_t)((lastPattern() / 16) * 16);
      if (window < 0) window = 0;
      else if (window > last_bank) window = last_bank;
      pattern_window = window;
      break;
    }
  }
}

inline uint8_t TrackStrip::moveLeds()
{
  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);

  switch (section) {
    case TRACK_STRIP_NOTE:
      if (type == SEQ_TRACK_NONE) return 0;
      if (type == SEQ_TRACK_DRUM) {
        uint8_t note = aciduino.seq.getPartNote(sel, part_selected);
        return (note == 0 ? 1 : 0) | (note >= 127 ? 2 : 0);
      }
      return (note_base <= TRACK_STRIP_NOTE_MIN ? 1 : 0) | (note_base >= TRACK_STRIP_NOTE_MAX ? 2 : 0);

    case TRACK_STRIP_STEP: {
      uint16_t size = type == SEQ_TRACK_NONE ? 0 : aciduino.seq.getTrackLength(sel);
      uint8_t bars = (size + 15) / 16;
      // a single bar has no previous/next, show both ends
      if (bars <= 1) return 3;
      return (bar_window == 0 ? 1 : 0) | (bar_window >= (uint8_t)(bars - 1) ? 2 : 0);
    }

    case TRACK_STRIP_MUTE:
      if (type != SEQ_TRACK_DRUM) return 3;
      return mute_mode == TRACK_STRIP_MUTE_TRACKS ? 1 : 2;

    case TRACK_STRIP_PATTERN: {
      uint16_t last = lastPattern();
      if (last / 16 == 0) return 3;
      return (pattern_window == 0 ? 1 : 0) | (pattern_window >= (uint8_t)((last / 16) * 16) ? 2 : 0);
    }
  }
  return 0;
}

//
// note section
//
inline void TrackStrip::keyOn(uint8_t number)
{
  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);
  if (type == SEQ_TRACK_NONE) return;
  if (keys_active & (1 << number)) return;

  bool is_drum = type == SEQ_TRACK_DRUM;
  uint8_t note;

  if (is_drum) {
    if (number >= PARTS_DRUM) return;
    // the triggered part becomes the selected element(encoder transposes it)
    aciduino.seq.setTrackVoice(sel, number);
    part_selected = number;
    note = aciduino.seq.getPartNote(sel, number);
  } else {
    if (note_base + number > 127) return;
    note = note_base + number;
  }

  if (keys_active == 0) keys_track = sel;
  keys_active |= 1 << number;
  keys_note[number] = note;

  aciduino.seq.input(sel, NOTE_ON, note, is_drum ? NOTE_VELOCITY_DRUM : NOTE_VELOCITY_MONO);

  // step record: write on the shared cursor and advance it
  if (aciduino.seq.getRecStatus() && aciduino.seq.getRecMode() == STEP && !aciduino.isPlaying()) {
    uint16_t size = aciduino.seq.getTrackLength(sel);
    if (size != 0 && selected_step >= size) selected_step = size - 1;
    aciduino.seq.noteOnAtStep(sel, selected_step, note, 0, is_drum || aciduino.seq.isPoly(sel));
    advanceStep();
  }
}

inline void TrackStrip::keyOff(uint8_t number)
{
  if (!(keys_active & (1 << number))) return;
  aciduino.seq.input(keys_track, NOTE_OFF, keys_note[number], 0);
  keys_active &= ~(1 << number);
}

inline void TrackStrip::resetKeys()
{
  for (uint8_t i=0; i < 16; i++) {
    if (keys_active & (1 << i)) {
      aciduino.seq.input(keys_track, NOTE_OFF, keys_note[i], 0);
      keys_active &= ~(1 << i);
    }
  }
}

//
// played notes(sequencer playback, midi input on rec port, pad preview)
//
inline void TrackStrip::noteOut(uint8_t msg_type, uint8_t note, uint8_t, uint8_t trk)
{
  // only the selected track owns the note section leds
  if (trk != track()) return;

  int8_t bit;
  if (aciduino.seq.trackType(trk) == SEQ_TRACK_DRUM) {
    // drum: one led per drum element
    bit = aciduino.seq.getTrackVoiceByNote(trk, note);
  } else {
    // mono/poly: only notes inside the pad octave light a led
    bit = (int16_t)note - note_base;
    if (bit < 0 || bit >= 16) return;
  }
  if (bit < 0) return;

  // the uClock callback and the 1ms callback can both get here
  ATOMIC(
    if (gate_track != trk) { gate_track = trk; gate_active = 0; }
    if (msg_type == NOTE_ON) gate_active |= (uint16_t)(1 << bit);
    else gate_active &= (uint16_t)~(1 << bit);
    gate_dirty = true;
  )
}

inline void TrackStrip::tick()
{
  if (!gate_dirty) return;
  gate_dirty = false;
  // the shift overlay owns the 16 leds while it is held
  if (section != TRACK_STRIP_NOTE || shiftHeld() || uCtrl.dout == nullptr) return;
  // interrupt context: stage the buffer now, the dout task clocks it out <=5ms
  writeNoteLeds(1);
}

inline void TrackStrip::writeNoteLeds(uint8_t interrupted)
{
  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);
  // a mask from another track is stale, dropped on its next note
  uint16_t mask = keys_active | (gate_track == sel ? gate_active : 0);
  for (uint8_t i=0; i < 16; i++) {
    bool playable = type != SEQ_TRACK_NONE && !(type == SEQ_TRACK_DRUM && i >= PARTS_DRUM);
    bool on = playable && (mask & (1 << i));
    uCtrl.dout->write(TRACK_STRIP_LED_BASE + 8 + i, on ? HIGH : LOW, interrupted);
  }
}

inline void TrackStrip::advanceStep()
{
  uint16_t size = aciduino.seq.getTrackLength(track());
  if (size == 0) return;
  selected_step = (selected_step + 1) % size;
}

inline void TrackStrip::noteChange(int8_t dir)
{
  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);
  if (type == SEQ_TRACK_NONE) return;

  if (type == SEQ_TRACK_DRUM) {
    // transpose the last triggered part one semitone
    if (part_selected >= PARTS_DRUM) return;
    aciduino.seq.setTrackVoice(sel, part_selected);
    int16_t note = (int16_t)aciduino.seq.getTrackVoiceConfig(sel) + dir;
    if (note < 0 || note > 127) return;
    aciduino.seq.setTrackVoiceConfig(sel, note);
    aciduino.sendNote(note, aciduino.getTrackOutputParam(TRACK_CHANNEL), aciduino.getTrackOutputParam(TRACK_PORT), NOTE_VELOCITY_DRUM);
    aciduino.sendNote(note, aciduino.getTrackOutputParam(TRACK_CHANNEL), aciduino.getTrackOutputParam(TRACK_PORT), 0);
    return;
  }

  note_base = constrain((int16_t)note_base + (int16_t)dir * 12, TRACK_STRIP_NOTE_MIN, TRACK_STRIP_NOTE_MAX);
}

//
// step section
//
inline void TrackStrip::stepPad(uint8_t number)
{
  uint8_t sel = track();
  if (aciduino.seq.trackType(sel) == SEQ_TRACK_NONE) return;
  uint16_t step = (uint16_t)bar_window * 16 + number;
  if (step >= aciduino.seq.getTrackLength(sel)) return;
  aciduino.seq.rest(sel, step, aciduino.seq.stepOn(sel, step));
  selected_step = step;
}

//
// mute section
//
inline void TrackStrip::mutePad(uint8_t number)
{
  uint8_t sel = track();

  if (mute_mode == TRACK_STRIP_MUTE_PARTS && aciduino.seq.trackType(sel) == SEQ_TRACK_DRUM) {
    if (number >= PARTS_DRUM) return;
    bool muted = aciduino.seq.getMute(sel, number);
    aciduino.seq.setMute(sel, number, !muted);
    aciduino.setMuteGridState(aciduino.getMutePattern(), muted ? 1 : 0, sel, number);
    return;
  }

  if (number >= SEQ_MAX_TRACKS || aciduino.seq.trackType(number) == SEQ_TRACK_NONE) return;
  bool muted = aciduino.seq.getMute(number);
  aciduino.seq.setMute(number, !muted);
  // drum track mute is independent from the per part mute grid
  if (!aciduino.seq.isDrum(number)) {
    aciduino.setMuteGridState(aciduino.getMutePattern(), muted ? 1 : 0, number);
  }
}

//
// pattern section: a tap loads the scene on every track
//
inline void TrackStrip::patternPad(uint8_t number)
{
  uint16_t pattern = (uint16_t)pattern_window + number;
  if (pattern > lastPattern()) return;
  aciduino.loadPattern(pattern);
  for (uint8_t i=0; i < SEQ_MAX_TRACKS; i++) {
    if (aciduino.seq.trackType(i) != SEQ_TRACK_NONE) {
      aciduino.setPatternGrid(i, pattern);
    }
  }
}

//
// led view
//
inline void TrackStrip::render()
{
  if (uCtrl.dout == nullptr) return;

  // a track change while pads are held must not hang notes on the old track
  if (keys_active != 0 && aciduino.getSelectedTrack() != keys_track) {
    resetKeys();
  }

  uint8_t led = TRACK_STRIP_LED_BASE;
  bool blink = uCtrl.dout->blink();
  uint8_t nav = moveLeds();

  // selector row
  for (uint8_t i=0; i < 8; i++) {
    bool on = false;
    if (i < TRACK_STRIP_SECTIONS) {
      on = section == i;
    } else if (i == 4) {
      on = nav & 1;
    } else if (i == 5) {
      on = nav & 2;
    } else if (i == 6) {
      on = aciduino.seq.getRecStatus();
    } else if (i == 7) {
      on = aciduino.isPlaying();
    }
    uCtrl.dout->write(led + i, on ? HIGH : LOW);
  }
  led += 8;

  uint8_t sel = track();
  uint8_t type = aciduino.seq.trackType(sel);

  // global track select overlay while shift is held
  if (shiftHeld()) {
    for (uint8_t i=0; i < 16; i++) {
      bool exists = i < SEQ_MAX_TRACKS && aciduino.seq.trackType(i) != SEQ_TRACK_NONE;
      bool on = exists && (i != aciduino.getSelectedTrack() || blink);
      uCtrl.dout->write(led + i, on ? HIGH : LOW);
    }
    return;
  }

  switch (section) {
    case TRACK_STRIP_NOTE:
      writeNoteLeds();
      break;

    case TRACK_STRIP_STEP: {
      uint16_t size = type == SEQ_TRACK_NONE ? 0 : aciduino.seq.getTrackLength(sel);
      uint8_t bars = size == 0 ? 1 : (size + 15) / 16;
      // a shorter track must not leave the view on an empty bar
      if (bar_window >= bars) bar_window = bars - 1;
      uint8_t current = type == SEQ_TRACK_NONE ? 0xFF : aciduino.seq.getCurrentStep(sel);
      for (uint8_t i=0; i < 16; i++) {
        uint16_t step = (uint16_t)bar_window * 16 + i;
        bool on = false;
        if (step < size) {
          on = aciduino.seq.stepOn(sel, step);
          if (aciduino.isPlaying() && step == current) on = !on;
          if (step == selected_step) on = !blink;
        }
        uCtrl.dout->write(led + i, on ? HIGH : LOW);
      }
      break;
    }

    case TRACK_STRIP_MUTE:
      if (mute_mode == TRACK_STRIP_MUTE_PARTS && type == SEQ_TRACK_DRUM) {
        for (uint8_t i=0; i < 16; i++) {
          // led on = unmuted(plays), blinking = muted, same as the mute page
          bool on = i < PARTS_DRUM && (aciduino.seq.getMute(sel, i) ? blink : true);
          uCtrl.dout->write(led + i, on ? HIGH : LOW);
        }
      } else {
        for (uint8_t i=0; i < 16; i++) {
          bool exists = i < SEQ_MAX_TRACKS && aciduino.seq.trackType(i) != SEQ_TRACK_NONE;
          // led on = unmuted(plays), blinking = muted, same as the mute page
          bool on = exists && (aciduino.seq.getMute(i) ? blink : true);
          uCtrl.dout->write(led + i, on ? HIGH : LOW);
        }
      }
      break;

    case TRACK_STRIP_PATTERN: {
      uint16_t last = lastPattern();
      // patterns may have been deleted since the window moved
      uint8_t last_bank = (last / 16) * 16;
      if (pattern_window > last_bank) pattern_window = last_bank;
      uint8_t current = type == SEQ_TRACK_NONE ? 0xFF : aciduino.getPatternGrid(sel);
      for (uint8_t i=0; i < 16; i++) {
        uint16_t pattern = (uint16_t)pattern_window + i;
        bool on = pattern <= last && (pattern == current ? blink : true);
        uCtrl.dout->write(led + i, on ? HIGH : LOW);
      }
      break;
    }
  }
}


#endif // USE_TRACK_STRIP

#endif // __TRACK_STRIP_HPP__
