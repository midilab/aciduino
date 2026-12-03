#ifndef __ACID_SEQUENCER_SETUP_H__
#define __ACID_SEQUENCER_SETUP_H__

//
// User interface config
//
#define SEQUENCER_MIN_BPM       1
#define SEQUENCER_MAX_BPM       300

//
// Note based sequencer config (shared note pool, alloc once and forever)
//
// SEQ_MAX_TRACKS: compile-time track config slots. The session layout fills
//                 the slots; the UI changes track types but does not delete.
// SEQ_MAX_NOTES:  total notes shared by ALL tracks. Memory is measured per
//                 note(3 bytes), not per step: a track only costs the notes
//                 it actually holds.
// Port headers may override before including setup.h to fit low RAM boards.
//
#ifndef SEQ_MAX_TRACKS
#define SEQ_MAX_TRACKS          8
#endif
#ifndef SEQ_MAX_NOTES
// 8 track slots hold up to 8*64 events: a smaller pool silently drops every
// new step/accent/slide once it is full(the insert path has no free slot)
#if defined(__AVR__)
#define SEQ_MAX_NOTES           128   // 8 KB RAM boards
#else
#define SEQ_MAX_NOTES           64
#endif
#endif
#ifndef SEQ_MAX_ACTIVE
#define SEQ_MAX_ACTIVE          24    // simultaneous sounding notes(all tracks)
#endif

// pattern length per track is stored as a single step byte
#define SEQ_MAX_STEP            32

// drum parts per drum track
#define PARTS_DRUM               11
#define MAX_PART_NAME_CHARS     3

// default note gate in 96PPQN pulses(24 pulses per step)
#define SEQ_DEFAULT_GATE        12    // 50% of a step, same as original hardware
#define SEQ_DEFAULT_NOTE_VEL    70
#define SEQ_DEFAULT_ACCENT_VEL  127

// default pattern lengths when a track is created
#define STEP_DEFAULT_LENGTH_MONO   16
#define STEP_DEFAULT_LENGTH_DRUM   32
#define STEP_DEFAULT_LENGTH_POLY  32

//
// Default layout counts(see NoteSequencer::init).
//
#define TRACK_NUMBER_MONO        4
#define TRACK_NUMBER_DRUM        2
#define TRACK_NUMBER_POLY       2
#define VOICE_MAX_SIZE_DRUM      PARTS_DRUM
#define STEP_MAX_SIZE_MONO       STEP_DEFAULT_LENGTH_MONO
#define STEP_MAX_SIZE_DRUM       STEP_DEFAULT_LENGTH_DRUM
#define NOTE_LENGTH_MONO         SEQ_DEFAULT_GATE
#define NOTE_LENGTH_DRUM         SEQ_DEFAULT_GATE
#define NOTE_VELOCITY_MONO       SEQ_DEFAULT_NOTE_VEL
#define NOTE_VELOCITY_DRUM       SEQ_DEFAULT_NOTE_VEL
#define ACCENT_VELOCITY_MONO     SEQ_DEFAULT_ACCENT_VEL
#define ACCENT_VELOCITY_DRUM     SEQ_DEFAULT_ACCENT_VEL
#define NOTE_STACK_SIZE_MONO     SEQ_MAX_ACTIVE
#define MAX_VOICE_NAME_CHARS    MAX_PART_NAME_CHARS

#endif
