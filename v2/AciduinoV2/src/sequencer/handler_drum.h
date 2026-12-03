/*!
 *  @file       handler_drum.h
 *  Project     Acid Sequencer
 *  @brief      Drum track handler: parts, part mute mask, roll and generator
 *  @version    1.0.0
 *  @author     Romulo Silva
 *  @license    MIT - (c) 2026 - Romulo Silva - contact@midilab.co
 */

#ifndef __SEQ_HANDLER_DRUM_H__
#define __SEQ_HANDLER_DRUM_H__

#include "seq_track_handler.h"

// default drum part names(general midi drum map), const per part index.
// Lives here instead of inside SEQ_PART: it was never editable at runtime,
// so keeping 3 bytes per part in the saved image was pure waste.
extern const char _part_names_drum[PARTS_DRUM][MAX_PART_NAME_CHARS];

class SeqHandlerDrum : public SeqTrackHandler
{
  public:
    uint8_t type() const;
    void resetTrack(SEQ_TRACK &tr) const;
    void play(NoteSequencer &seq, uint8_t track, uint16_t pos,
              uint8_t note, int8_t shuffle_len, SEQ_PLAY &out) const;
    // roll window countdown and flam/sub step retrigger on 96PPQN
    void onPulse(NoteSequencer &seq, uint8_t track,
                 const SEQ_ACTIVE &active, SEQ_PULSE &out) const;
    // params: fill, accent, roll
    void generate(NoteSequencer &seq, uint8_t track, uint8_t voice,
                  const uint8_t *params) const;
};

#endif
