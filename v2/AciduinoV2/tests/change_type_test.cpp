/*
 * Host test for track type changes and their lazy generation invalidation.
 *
 * Build & run (from v2/AciduinoV2):
 *   g++ -std=c++11 -Wall -O1 -DSEQ_MAX_NOTES=64 -Isrc -Isrc/sequencer \
 *       tests/change_type_test.cpp src/sequencer/sequencer.cpp \
 *       src/sequencer/seq_track_handler.cpp src/sequencer/handler_mono.cpp \
 *       src/sequencer/handler_drum.cpp src/sequencer/handler_poly.cpp \
 *       -o /tmp/opencode/change_type_test && /tmp/opencode/change_type_test
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sequencer.h"
#include "seq_track_handler.h"

static void test_change_type()
{
  NoteSequencer seq;
  seq.init();
  assert(seq.trackType(0) == SEQ_TRACK_MONO);
  assert(seq.trackType(4) == SEQ_TRACK_POLY);
  assert(seq.trackType(6) == SEQ_TRACK_DRUM);

  seq.setLength(0, 16);
  seq.setShift(0, 2);
  seq.setTranspose(0, 3);
  seq.setGate(0, 10);
  seq.setNoteVel(0, 90);
  seq.setAccentVel(0, 120);
  seq.setTune(0, 5);
  seq.setMute(0, 1);
  seq.insertNote(0, 0, 60, 0);
  seq.insertNote(2, 0, 64, 0);

  // shared setup survives mono -> poly, the old notes do not
  assert(seq.changeTrackType(0, SEQ_TRACK_POLY));
  assert(seq.trackType(0) == SEQ_TRACK_POLY);
  assert(seq.noteCount(0) == 0);
  assert(seq.noteCount(2) == 1);
  assert(seq.getLength(0) == 16);
  assert(seq.getShift(0) == 2);
  assert(seq.getTranspose(0) == 3);
  assert(seq.getGate(0) == 10);
  assert(seq.getNoteVel(0) == 90);
  assert(seq.getAccentVel(0) == 120);
  assert(seq.getTune(0) == 5);
  assert(seq.getMute(0) == 1);

  // same type and invalid type are no-ops
  seq.insertNote(0, 0, 62, 0);
  assert(!seq.changeTrackType(0, SEQ_TRACK_POLY));
  assert(seq.noteCount(0) == 1);
  assert(!seq.changeTrackType(0, SEQ_TRACK_NONE));

  // drum resets tune and installs the default drum parts
  assert(seq.changeTrackType(0, SEQ_TRACK_DRUM));
  assert(seq.trackType(0) == SEQ_TRACK_DRUM);
  assert(seq.getTune(0) == 0);
  assert(seq.noteCount(0) == 0);
  assert(seq.partNote(0, 0) == 36);
  assert(seq.getLength(0) == 16); // shared setup kept
  assert(seq.getShift(0) == 2);

  // back to mono: the old parts do not leak into the new type
  assert(seq.changeTrackType(0, SEQ_TRACK_MONO));
  assert(seq.getTune(0) == 0);
  assert(seq.noteCount(0) == 0);
  assert(seq.noteCount(2) == 1);
}

static void test_epoch_invalidation()
{
  NoteSequencer seq;
  seq.init();
  seq.setLength(0, 16);
  seq.insertNote(0, 0, 60, 0);
  seq.insertNote(2, 0, 64, 0);

  uint8_t buf[3 + sizeof(SEQ_TRACK) + SEQ_MAX_NOTES * sizeof(SEQ_EVENT)];
  assert(seq.saveTrackImage(0, buf));

  SEQ_IMAGE img;
  seq.resetImage(&img);
  assert(seq.exportTrackImage(0, &img));
  assert(seq.exportTrackImage(2, &img));

  uint8_t old_epoch = seq.trackConfig(0)->epoch;
  assert(seq.changeTrackType(0, SEQ_TRACK_DRUM));
  assert(seq.changeTrackType(0, SEQ_TRACK_MONO));
  assert(seq.trackConfig(0)->epoch != old_epoch);

  // the blob and the stored image still say mono, but the generation is dead
  assert(!seq.loadTrackImage(0, buf));

  SEQ_TRACK layout[SEQ_MAX_TRACKS];
  seq.copyTrackConfigs(layout);
  seq.applyLayoutToImage(&img, layout);
  assert(img.tracks[0].type == SEQ_TRACK_MONO);
  assert(img.tracks[0].count == 0);
  assert(img.tracks[2].count == 1);
}

int main()
{
  test_change_type();
  test_epoch_invalidation();
  printf("change_type_test: all checks passed\n");
  return 0;
}
