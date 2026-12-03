/*!
 *  @file       sequencer.h
 *  Project     Acid Sequencer
 *  @brief      Generic MIDI note based multi-track step sequencer engine
 *
 *  Memory model: one pre-allocated note pool(alloc once and forever) shared by
 *  all tracks. Each track owns a packed range of the pool and its events are
 *  sorted by step. Playback walks each track with a slice-relative cursor, so
 *  reading is O(1) amortized in the clock callback while inserts/delete are
 *  O(pool) and only happen in main loop context.
 *
 *  The engine is transport only: it stores MIDI notes, fires them on the uClock
 *  step/pulse callbacks and handles track level parameters(mute, shift,
 *  transpose, gate), drum style parts(with fast note mute mask) and poly
 *  chords. Per track type flag processing, 96PPQN behavior and generative
 *  engines live in the SeqTrackHandler implementations(seq_track_handler.h).
 *
 *  @version    1.0.0
 *  @author     Romulo Silva
 *  @license    MIT - (c) 2026 - Romulo Silva - contact@midilab.co
 */

#ifndef __SEQ_SEQUENCER_H__
#define __SEQ_SEQUENCER_H__

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "setup.h"
#include "seq_helpers.h"

//
// note event flags
//
#define SEQ_EV_ACCENT  0x01
#define SEQ_EV_SLIDE   0x02
#define SEQ_EV_TIE     0x04
#define SEQ_EV_ROLL    0x08
#define SEQ_EV_REST    0x10    // step off(keeps step data alive for mono/drum step grids)

//
// track types
//
typedef enum {
  SEQ_TRACK_NONE = 0,
  SEQ_TRACK_MONO,
  SEQ_TRACK_DRUM,
  SEQ_TRACK_POLY,
  SEQ_TRACK_COUNT   // number of built in types, handler table size
} SEQ_TRACK_TYPE;

//
// drum roll/flam types: pulse location of the sub hit within a 24 pulse step
//
typedef enum {
  FLAM_1 = 1,
  FLAM_2 = 3,
  FLAM_3 = 6,
  FLAM_4 = 9,
  FLAM_5 = 13,
  SUB_STEP_1,
  SUB_STEP_2,
} ROLL_TYPE;

typedef struct
{
  uint8_t step;    // 0..SEQ_MAX_STEP-1
  uint8_t note;    // 0..127
  uint8_t flags;   // SEQ_EV_*
} SEQ_EVENT;      // 3 bytes per note

// drum part. The name is not stored: it is a constant per part index,
// see _part_names_drum(handler_drum.h), and was never editable at runtime.
typedef struct
{
  uint8_t note:7;
  uint8_t mute:1;
} SEQ_PART;       // 1 byte per part

// Bit packed to the real value ranges: 90 bits of state in 12 bytes.
// Fields are ordered so no field straddles a 16 bit unit, which makes the
// layout identical on every little endian GCC target(avr, arm, x86) instead
// of implementation defined, and costs no extra space.
typedef struct
{
  // config
  int16_t  shift:8;       // step offset (-SEQ_MAX_STEP..SEQ_MAX_STEP)
  int16_t  transpose:5;   // -12..12
  uint16_t type:2;        // SEQ_TRACK_TYPE
  uint16_t mute:1;
  uint16_t length:7;      // pattern length in steps (2..SEQ_MAX_STEP)
  uint16_t gate:5;        // default note length in 96PPQN pulses (1..24)
  uint16_t tune:4;        // mono harmonizer tune (0 = off, max 12)
  uint16_t note_vel:7;
  uint16_t accent_vel:7;
  uint16_t last_note:7;   // last note touched on this track (off step editing)
  uint16_t start:9;       // first pool index of this track events
  uint16_t cur_step:6;    // current local step(playback position)
  uint16_t count:9;       // number of events in range
  uint16_t cursor:9;      // slice relative read cursor
  uint16_t roll_type:4;   // ROLL_TYPE (max SUB_STEP_2 == 15)
  // drum
  SEQ_PART parts[PARTS_DRUM];
  // pad: AVR aligns to 1 byte, ARM/x86 to 2, so without it the same struct
  // is 23 bytes on avr-gcc and 24 on arm-gcc. A stored image must have one
  // stride on every board(SD card moves between them). The byte doubles as
  // the track generation: stored notes are dead when it disagrees with the
  // session layout, so a type change never has to rewrite every pattern.
  uint8_t  epoch;
} SEQ_TRACK;

// the whole sequencer state is one contiguous image: save/load it as a block
typedef struct
{
  SEQ_TRACK tracks[SEQ_MAX_TRACKS];
  SEQ_EVENT pool[SEQ_MAX_NOTES];
} SEQ_IMAGE;

// runtime active notes(not part of the image)
typedef struct
{
  uint16_t track:3;  // 0..SEQ_MAX_TRACKS-1 (max 8 slots)
  uint16_t note:7;   // note that actually fired(after hook/transpose)
  uint16_t keep:1;   // 1 = suppress note off(mono same pitch gate)
  uint16_t roll:5;   // pulses left in roll window (0 = none, max 24)
  int16_t  len:12;   // gate countdown, -1 = slot empty
} SEQ_ACTIVE;

// the widths above are load bearing: a stored image depends on them, so a
// toolchain that packs differently must fail the build
static_assert(sizeof(SEQ_PART) == 1, "SEQ_PART must stay 1 byte");
static_assert(offsetof(SEQ_TRACK, parts) == 12, "SEQ_TRACK bit word layout drifted");
static_assert(sizeof(SEQ_TRACK) == 24, "SEQ_TRACK must stay 24 bytes");
static_assert(sizeof(SEQ_EVENT) == 3, "SEQ_EVENT must stay 3 bytes");
static_assert(sizeof(SEQ_ACTIVE) == 4, "SEQ_ACTIVE must stay 4 bytes");
static_assert(SEQ_MAX_NOTES <= 512, "start/count/cursor are 9 bit");
static_assert(SEQ_MAX_TRACKS <= 8, "SEQ_ACTIVE track is 3 bit");
static_assert(SEQ_MAX_STEP <= 64, "cur_step is 6 bit");
static_assert(SEQ_TRACK_COUNT <= 4, "type is 2 bit");

// note transform hook: return transformed note or 0xFF to suppress the note
typedef uint8_t (*SEQ_NOTE_HOOK)(uint8_t note, uint8_t track);

class NoteSequencer
{
  public:
    NoteSequencer();

    //
    // lifecycle
    //
    void init();                  // default layout: 2x mono, 1x poly, 1x drum
    void factoryReset();          // all slots empty

    //
    // track management (input side, can be slow)
    //
    uint8_t createTrack(SEQ_TRACK_TYPE type);   // slot index or 0xFF
    bool    deleteTrack(uint8_t track);
    bool    changeTrackType(uint8_t track, SEQ_TRACK_TYPE type);
    SEQ_TRACK_TYPE trackType(uint8_t track);
    uint8_t trackCount();
    void    initTrack(uint8_t track);          // factory state, keeps type

    //
    // transport (uClock callbacks, ISR context, fast path)
    //
    void onStep(uint32_t step, int8_t shuffle_len);
    void onPulse(uint32_t tick);
    uint8_t getCurrentStep(uint8_t track);
    void    clearActiveNotes(int8_t track = -1);

    //
    // note data (input side, can be slow)
    //
    bool insertNote(uint8_t track, uint8_t step, uint8_t note, uint8_t flags = 0);
    bool deleteNote(uint8_t track, uint8_t step, uint8_t note = 0xFF); // 0xFF = any
    bool updateNote(uint8_t track, uint8_t step, uint8_t note);        // create REST event if missing
    bool upsertNoteOn(uint8_t track, uint8_t step, uint8_t note, uint8_t extra_flags, bool poly = false);
    void clearNotes(uint8_t track);
    void clearPartNotes(uint8_t track, uint8_t part);

    uint8_t  noteCount(uint8_t track);
    bool     hasNoteAtStep(uint8_t track, uint8_t step, uint8_t note = 0xFF);
    uint8_t  noteAtStep(uint8_t track, uint8_t step, uint8_t idx = 0);   // 0xFF when missing
    uint8_t  flagsAtStep(uint8_t track, uint8_t step, uint8_t note = 0xFF); // 0 when missing
    bool     setRestAtStep(uint8_t track, uint8_t step, bool state, uint8_t default_note, uint8_t target_note = 0xFF);
    bool     setFlagAtStep(uint8_t track, uint8_t step, uint8_t flag, bool state, uint8_t default_note, uint8_t target_note = 0xFF);

    uint16_t notesUsed();
    uint16_t notesFree();

    //
    // track parameters
    //
    uint8_t getLength(uint8_t track);
    void    setLength(uint8_t track, uint8_t length);
    int8_t  getShift(uint8_t track);
    void    setShift(uint8_t track, int8_t shift);
    uint8_t getMute(uint8_t track);
    void    setMute(uint8_t track, uint8_t mute);
    int8_t  getTranspose(uint8_t track);
    void    setTranspose(uint8_t track, int8_t transpose);
    uint8_t getGate(uint8_t track);
    void    setGate(uint8_t track, uint8_t gate);
    uint8_t getNoteVel(uint8_t track);
    void    setNoteVel(uint8_t track, uint8_t vel);
    uint8_t getAccentVel(uint8_t track);
    void    setAccentVel(uint8_t track, uint8_t vel);
    uint8_t getTune(uint8_t track);
    void    setTune(uint8_t track, uint8_t tune);
    uint8_t getLastNote(uint8_t track);

    //
    // drum parts (voice)
    //
    int8_t  partByNote(uint8_t track, uint8_t note);
    uint8_t partNote(uint8_t track, uint8_t part);
    bool    setPartNote(uint8_t track, uint8_t part, uint8_t note); // remaps track events
    void    setPartMute(uint8_t track, uint8_t part, uint8_t mute); // rebuilds fast mute mask
    uint8_t partMute(uint8_t track, uint8_t part);
    // names are const per part index(handler_drum.h), nothing to set
    const char * partName(uint8_t track, uint8_t part);
    uint8_t getRollType(uint8_t track);
    void    setRollType(uint8_t track, uint8_t type);

    //
    // storage (whole image is contiguous)
    //
    void *    image();
    uint16_t  imageSize();
    bool      saveTrackImage(uint8_t track, void *buf);     // blob: [u16 size][SEQ_TRACK][events]
    bool      loadTrackImage(uint8_t track, const void *buf);
    bool      saveTrackImageFrom(const SEQ_IMAGE *img, uint8_t track, void *buf);
    bool      loadTrackImageTo(SEQ_IMAGE *img, uint8_t track, const void *buf);

    //
    // session track layout (configs, no events)
    //
    void      copyTrackConfigs(SEQ_TRACK *out) const;
    void      applyTrackLayout(const SEQ_TRACK *layout, uint16_t reset_mask = 0); // session wins, keeps matching notes
    void      applyTrackSetup(uint8_t track, const SEQ_TRACK &setup);
    void      applyLayoutToImage(SEQ_IMAGE *img, const SEQ_TRACK *layout, uint16_t reset_mask = 0);
    void      resetImage(SEQ_IMAGE *img);                    // live configs, no events
    bool      exportTrackImage(uint8_t track, SEQ_IMAGE *img);

    //
    // generative engines(dispatched to the track type handler)
    //
    bool generate(uint8_t track, uint8_t voice, const uint8_t *params);

    //
    // handler support(read only, used by SeqTrackHandler implementations)
    //
    const SEQ_TRACK * trackConfig(uint8_t track) const;
    const SEQ_EVENT * events(uint8_t track) const;
    bool isNoteActive(uint8_t track, uint8_t note) const;
    bool isNoteMuted(uint8_t track, uint8_t note) const;

    //
    // output
    //
    void setOutputCallback(void (*cb)(uint8_t msg, uint8_t note, uint8_t vel, uint8_t track));
    void setNoteHook(SEQ_NOTE_HOOK hook);

  private:
    SEQ_IMAGE   _img;
    SEQ_ACTIVE  _active[SEQ_MAX_ACTIVE];
    void (*_out)(uint8_t msg, uint8_t note, uint8_t vel, uint8_t track);
    SEQ_NOTE_HOOK _hook;

    uint16_t poolTotal();
    void     rebuildStarts();
    SEQ_EVENT * slice(uint8_t track);
    int16_t  findEvent(uint8_t track, uint8_t step, uint8_t note); // slice relative, -1 when missing
    void     removeEventAt(uint8_t track, uint16_t slice_pos);
    void     fireEvent(uint8_t track, uint16_t pos, int8_t shuffle_len);
    bool     allocActive(uint8_t track, uint8_t note, int16_t len, uint8_t roll, uint8_t keep);
};

#endif
