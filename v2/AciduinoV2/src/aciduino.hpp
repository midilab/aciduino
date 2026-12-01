
#ifndef __ACIDUINO_H__
#define __ACIDUINO_H__

#include <Arduino.h>

//
// BPM Clock support
//
#include "uClock/src/uClock.h"

//
// Controlling interfaces support
//
#include "uCtrl/uCtrl.h"

//
// Acid step sequencer
//
#include "sequencer/acid_sequencer.h"

//
// memory data structures for user data
//
// generative engine ui data(indexed by track slot)
typedef struct
{
  uint8_t generative_fill = 80;
  uint8_t accent_probability = 50;
  uint8_t slide_probability = 30;
  uint8_t tie_probability = 100;
  uint8_t lower_octave = 2;
  uint8_t range_octave = 3;
  uint8_t number_of_tones = 5;
} GENERATIVE_303_DATA;

typedef struct
{
  uint8_t generative_fill = 80;
  uint8_t accent_probability = 50;
  uint8_t roll_probability = 0;
} GENERATIVE_808_DATA;

// to be used with generativeParam accessors
typedef enum {
  GENERATIVE_FILL,
  GENERATIVE_ACCENT,
  GENERATIVE_SLIDE,
  GENERATIVE_TIE,
  GENERATIVE_LOWER_OCTAVE,
  GENERATIVE_RANGE_OCTAVE,
  GENERATIVE_NUM_TONES,
  GENERATIVE_ROLL,
} GENERATIVE_PARAM;

// for global learn feature to keep track of controls setup by user
typedef struct
{
  int8_t ctrl = -1;
  uint8_t track;
} MIDI_CTRL_GLOBAL_MAP;

typedef enum {
  MIDI_CTRL,
  MIDI_TRACK,
} MIDI_CTRL_PARAM;

// track output setup: midi/cv/gate/osc
typedef enum {
  MIDI_OUTPUT,
  CV_OUTPUT,
  GATE_OUTPUT,
} SEQUENCER_OUTPUT;

typedef struct
{
  uint8_t output;
  uint8_t channel;
  uint8_t port;
} TRACK_OUTPUT_DATA;

typedef enum {
  TRACK_OUTPUT,
  TRACK_CHANNEL,
  TRACK_PORT,
} TRACK_OUTPUT_PARAM;

// pattern and mute automation grid
typedef struct
{
  uint16_t map = 0xFFFF;                     // track level mute bits(1 = unmuted)
  uint16_t map_parts[SEQ_MAX_TRACKS] = {0xFFFF}; // 808 part level mute bits
} MUTE_PATTERN;

// session track layout: track count/types and the full per track setup.
// The session is the source of truth; stored patterns are sanitized to it.
#define TRACK_LAYOUT_MAGIC   0xA5C3
#define TRACK_LAYOUT_VERSION 1

typedef struct
{
  uint16_t magic;
  uint8_t  version;
  SEQ_TRACK tracks[SEQ_MAX_TRACKS];
} TRACK_LAYOUT;

// sdcard session sidecar data: state that lives with the session but
// is not part of the epprom compatible pattern image
typedef struct
{
  float tempo = 126.0f;
  uint8_t shuffle_on = 0;
  uint8_t shuffle_sig = 0;
  int8_t shuffle_template[2] = {0, 0};
  uint8_t pattern_grid[SEQ_MAX_TRACKS] = {0};
  TRACK_LAYOUT track_layout;
} SESSION_EXTRAS;


class Aciduino
{
public:

  void init();
  void run();

  // public interface
  static void recToggle();
  static void playStop();
  static void previousTrack();
  static void nextTrack();
  void play();
  void stop();
  void pause();
  uint8_t getSelectedTrack() { return _selected_track; };
  void setSelectedTrack(uint8_t selected_track) { _selected_track = selected_track; };
  uint8_t isPlaying() { return _playing; };
  void generatePattern(int8_t track = -1);

  // session
  void loadSession();
  void saveSession();
  bool selectSession(uint16_t index);
  bool newSession();
  uint16_t getNumOfSessions();
  uint16_t getActiveSession();
  void loadPattern(uint8_t pattern, int8_t track = -1, int8_t to_track = -1);
  void savePattern(uint8_t pattern, int8_t track = -1, int8_t from_track = -1);
  void saveMuteGrid(uint8_t pattern);
  void copyPattern(uint8_t pattern, int8_t track = -1);
  bool pastePattern(uint8_t pattern, int8_t track = -1);
  // dynamic track list: these wrappers keep the session layout and the stored
  // pattern data in sync(use them instead of seq.createTrack/deleteTrack)
  uint8_t addTrack(uint8_t type);
  bool deleteTrack(uint8_t track);
  // sdcard grows patterns on demand: one pending empty slot past the last saved pattern
  bool hasPendingPatternSlot();

  // midi
  void sendMidiCC(uint8_t cc, uint8_t value, uint8_t channel, uint8_t port, uint8_t interrupted = 0);
  void sendNote(uint8_t note, uint8_t channel, uint8_t port, uint8_t velocity);
  inline void sendMidiClock();
  void sendMidiStart();
  void sendMidiStop();

  uint8_t getMidiClockPort() { return _midi_clock_port; }
  void setMidiClockPort(uint8_t port) { ATOMIC(_midi_clock_port = port) }
  uint8_t getMidiRecPort() { return _midi_rec_port; }
  void setMidiRecPort(uint8_t port) { ATOMIC(_midi_rec_port = port) }

  // pattern grids
  // mute
  uint8_t getMuteGridState(uint8_t mute_pattern, uint8_t track, uint8_t voice = 0);
  void setMuteGridState(uint8_t mute_pattern, uint8_t state, uint8_t track, uint8_t voice = 0);
  // mute automation pattern driven by the mute grid(page and track strip share it)
  uint8_t getMutePattern() { return _mute_pattern; }
  void setMutePattern(uint8_t pattern) { _mute_pattern = pattern; }
  // pattern
  uint8_t getPatternGrid(uint8_t track);
  void setPatternGrid(uint8_t track, uint8_t pattern);

  // generative data accessors
  uint8_t getGenerativeParam(uint8_t param, int8_t track = -1);
  void setGenerativeParam(uint8_t param, uint8_t data, int8_t track = -1);

  // midi controller data accessors
  int8_t getMidiControlParam(uint8_t param, uint8_t idx);
  void setMidiControlParam(uint8_t param, int8_t data, uint8_t idx);

  // track output setup data accessors
  uint8_t getTrackOutputParam(uint8_t param, int8_t track = -1);
  void setTrackOutputParam(uint8_t param, uint8_t data, int8_t track = -1);

  // system
  uint16_t getNumOfPatterns();
  uint16_t getSessionSize();
  uint16_t getStorageSize();
  // shuffle signature(session data driven)
  uint8_t getShuffleSig();
  void setShuffleSig(uint8_t sig, int8_t * shuff);

  // utils
  int freeRam();

  // midi input handles(mainly to be used as callback by external midi hanlders)
  static void midiInputHandler(uctrl::protocol::midi::MIDI_MESSAGE * msg, uint8_t port, uint8_t interrupted);
  static void midiHandle(); // sync handle
  static void midiHandleSync(); // note input handle

  // check sequencer/acid_sequencer.h for interface
  AcidSequencerClass seq;

  // optional observer of every played note(playback, live input, preview)
  static void setNoteOutCallback(void (*callback)(uint8_t msg_type, uint8_t note, uint8_t velocity, uint8_t track));

private:
  void initSequencer();
  void uClockSetup();
  void storageSetup();

  // output handlers
  static void (*_note_out)(uint8_t msg_type, uint8_t note, uint8_t velocity, uint8_t track);
  static void sequencerOutHandler(uint8_t msg_type, uint8_t note, uint8_t velocity, uint8_t track);
  void midiSequencerOutHandler(uint8_t msg_type, uint8_t byte1, uint8_t byte2, uint8_t channel, uint8_t port);

  // uclock callback handlers
  void handle_bpm_led(uint32_t tick);
  static void onSync24Callback(uint32_t tick);
  static void onPPQNCallback(uint32_t tick);
  static void onStepCallback(uint32_t step);
  static void onClockStart();
  static void onClockStop();

  // session and storage
  void eppromInit();
  void storageInit();
  void applySessionExtras();
  void fixSelectedTrack();
  void captureTrackLayout();
  void writeTrackLayout();
  uint16_t layoutChanged();
  void syncTrackLayout();
  void resetTrackSessionData(uint8_t track);
  bool layoutRecordValid();
  void sanitizePatterns();
  void loadDefaultPattern(int8_t track = -1);
  uint32_t getPatternEppromAddress(uint8_t pattern);
  bool checkEppromDataLayoutChange();
#if defined(USE_SDCARD_MODULE) && defined(USE_PAGE_MODULE) && (defined(USE_DIN_MODULE) || defined(USE_TOUCH_MODULE))
  bool formatSdCardDialog();
#endif

  GENERATIVE_303_DATA _generative_303[SEQ_MAX_TRACKS];
  GENERATIVE_808_DATA _generative_808[SEQ_MAX_TRACKS];

  volatile MIDI_CTRL_GLOBAL_MAP _control_map_global[16];
  volatile TRACK_OUTPUT_DATA _track_output_setup[SEQ_MAX_TRACKS];
  MUTE_PATTERN _mute_grid[4];
  uint8_t _mute_pattern = 0;
  uint8_t _pattern_grid[SEQ_MAX_TRACKS];
  // scratch blob for single track save/load(covers the biggest possible track slice)
  uint8_t _track_image_buf[3 + sizeof(SEQ_TRACK) + SEQ_MAX_NOTES * sizeof(SEQ_EVENT)];
  // scratch whole pattern image for per track read/modify/write
  SEQ_IMAGE _pattern_scratch;
  // sdcard session extras(tempo/shuffle/pattern grid live here and travel with the session)
  SESSION_EXTRAS _session_extras;
  uint8_t _shuffle_sig = 0;
  int8_t _shuffle_template[2] = {0, 0};

  // helpers for copy and paste pattern
  uint8_t _copy_pattern = 0;
  int8_t _copy_track = -1;

  // state
  uint8_t _playing = 0;
  uint8_t _selected_track = 0;

  // uclock
  uint8_t _bpm_port = 0;
  uint8_t _bpm_blink_timer = 1;

  //
  // midi handling
  //
  // ussing 3 midi_messages data structure to
  // keep interrupted and non interrupted memory area safe
  uctrl::protocol::midi::MIDI_MESSAGE msg;
  uctrl::protocol::midi::MIDI_MESSAGE msg_interrupt;
  uctrl::protocol::midi::MIDI_MESSAGE msg_interrupt_pots;

  volatile uint8_t _midi_clock_port = 0; // 0 = internal
  volatile uint8_t _midi_rec_port = 1;

  //
  // storage schema
  //

  //
  // epprom memory layout setup
  //
  uint16_t _epprom_size;
  uint16_t _epprom_check_data_address;
  uint16_t _epprom_session_address;
  uint16_t _epprom_session_size;
  // session track layout record, stored in the epprom tail free space
  uint16_t _epprom_track_layout_address;
  bool _layout_valid = false;
  // slots whose stored pattern data must be dropped at the next save
  uint16_t _layout_reset_mask = 0;
  //
  // common pattern data definitions
  //
  uint16_t _pattern_image_size;
  uint16_t _pattern_total_mem_size;
  uint16_t _eprrom_pattern_address;
  uint16_t _eprrom_pattern_available;

};


extern Aciduino aciduino;

#endif // __ACIDUINO_H__
