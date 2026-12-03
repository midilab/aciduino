# ACIDUINO V2 — uONE 16+8 Track Strip User Manual

## Introduction

The **track strip** turns the uONE pad grid into an instrument surface. The 8 pads
above the 16 pads become strip controls, and the 16 pads below become the active
**section**: notes, steps, mutes or patterns.

It is not part of a page. The strip behaves the same on every page of the OLED
interface, and it also runs on an aciduino without any page or display at all.
Pages only show what the strip is doing; they never take the pads back.

The strip is enabled per port with:

```c
#define USE_TRACK_STRIP           // 8 selector pads + 16 section pads
```

```
  [1] [2] [3] [4] [5] [6] [7] [8]      <- 8 selector pads
 [ 1][ 2][ 3][ 4][ 5][ 6][ 7][ 8][ 9][10][11][12][13][14][15][16]   <- 16 section pads
```

---

## 1. The 8 selector pads

| Pad | Function | LED |
|-----|----------|-----|
| 1 | **note** section | on while it is the active section |
| 2 | **step** section | on while it is the active section |
| 3 | **mute** section | on while it is the active section |
| 4 | **pattern** section | on while it is the active section |
| 5 | **DEC** (previous / lower) | on at the first position of the section |
| 6 | **INC** (next / upper) | on at the last position of the section |
| 7 | **rec** toggle | on while recording is armed |
| 8 | **play / stop** toggle | on while the sequencer is playing |

- At boot the **note** section is selected.
- Tapping a section pad switches the 16 pads to that section immediately.
- Only one section LED is lit at a time.
- The section choice is not saved; a fresh boot starts on **note** again.
- **DEC/INC do not wrap:** at the first position DEC stays there, at the last
  position INC stays there. When a section has only one position (one bar, one
  pattern bank, a mono/poly mute grid) both LEDs are on.

---

## 2. The track select overlay (hold shift)

Hold **shift** and the 16 section pads become the **global track select**,
whatever section is currently active:

| Pad state | Meaning |
|-----------|---------|
| lit | a track exists in that slot |
| blinking | the currently selected track |
| dark | empty slot |

- Tap a lit pad to select that track.
- Release shift and the pads return to the section that was active before.
  Nothing is lost, because the section never changed.

While shift is held:

- the **DEC/INC pads are locked** (nothing moves the section data),
- the **8 selector pads are locked** (no accidental section change),
- holding a note and then pressing shift still releases the note correctly.

Shift keeps its normal OLED duties as well: `shift + up/down` changes page,
`shift + left/right` changes subpage.

---

## 3. Sections

### 3.1 Note

The 16 pads play notes on the selected track.

**MONO and poly tracks**

- Pad 1 is **C2** (note 36) by default, each following pad is one semitone:
  pads 1–16 = 16 semitones.
- **DEC / INC** = octave down / up (±12 semitones), over note bases 0–108 so
  every pad still lands inside MIDI 0–127.
- LED: pad lit while it is held; DEC lit at the lowest octave, INC at the
  highest.

**DRUM tracks**

- Pads 1–11 play drum parts 1–11. Pads 12–16 are inactive (dark).
- The **last triggered part becomes the selected element**. It is the part shown
  on the OLED and the part DEC/INC act on.
- **DEC / INC** = transpose the selected element one semitone down / up.
  All events of that part are remapped to the new note.
- LED: pad lit while it is held; DEC lit at note 0, INC at note 127.

**Recording from the note section**

- **Rec armed, mode `step`, stopped:** every pad press writes a note at the
  step cursor and advances it one step. Use the **step** section to place the
  cursor or change the bar.
- **Rec armed, mode `real`:** pads record in realtime like a normal MIDI
  keyboard.
- **Rec off:** pads simply play the track.

### 3.2 Step

A step editor for the selected track.

- The 16 pads always show **one 16-step bar** of the sequence.
- Tap a pad to toggle that step on/off and make it the **step cursor**.
- **DEC / INC** = move to the previous / next 16-step bar. They only move when
  the track is longer than 16 steps (max bar count comes from the track length).
- DEC lit on the first bar, INC on the last; both lit when the track is one bar
  or shorter.
- The bar shown does **not** follow the playhead. It stays where you put it, so
  editing is never pulled away under your finger.
- On a **DRUM** track the step pads edit the currently selected drum part.

LEDs:

| LED | Meaning |
|-----|---------|
| on | step is active |
| off | step is a rest |
| blinking | the step cursor |
| inverted while playing | the step currently playing |

The step cursor is shared with the note section: step rec writes there, and
selecting a step here moves the record position. The OLED sequencer page
highlights the same step and bar.

### 3.3 Mute

Live track mutes.

| LED | Meaning |
|-----|---------|
| on | track exists and is unmuted |
| blinking | track is muted |
| dark | empty slot |

- Tap a pad to mute/unmute that track.
- Only the tracks that exist are shown; empty slots stay dark.
- Mono/poly track mutes and drum **part** mutes are written into the active
  **mute automation pattern**, so they are kept with the pattern. An drum
  track-level mute is live only (as on the mute page).

**DRUM tracks: track mute vs. part mute**

With a drum track selected, DEC/INC swap the 16 pads between two modes:

1. **Track mute** (default): pads mute/unmute whole tracks, like above.
2. **Part mute**: pads 1–11 mute/unmute the drum parts of the selected drum
   track. Pads 12–16 are dark.

Tap **INC** for part mute, **DEC** to go back to track mute. DEC is lit in track
mute, INC in part mute. On MONO and poly tracks there is only the track mute grid:
both DEC and INC LEDs are on and the two pads do nothing in this section.

### 3.4 Pattern

Pattern and scene selection.

- Tap a pad to load that **pattern on every track** (a scene).
- The pads show the visible 16 patterns of the pattern bank.
- **DEC / INC** = move backward / forward by 16 patterns, when more patterns
  exist. DEC lit on the first bank, INC on the last; both lit when only one bank
  exists.

LEDs:

| LED | Meaning |
|-----|---------|
| on | saved pattern |
| blinking | the current pattern of the selected track |
| dark | no pattern in that slot |

The OLED pattern page still shows the same state, including copy/paste and
save; the strip only does live scene loading.

---

## 4. LED quick reference

| Area | LED | Meaning |
|------|-----|---------|
| selector | 1–4 | active section |
| selector | 5 | DEC: section at its first position |
| selector | 6 | INC: section at its last position |
| selector | 7 | rec armed |
| selector | 8 | playing |
| shift held | 16 pads | lit = track exists, blink = selected track |
| note | 16 pads | note held |
| step | 16 pads | step active / cursor blink / playhead inverted |
| mute | 16 pads | unmuted / muted blink / empty dark |
| mute (drum parts) | 1–11 | part unmuted / part muted blink |
| pattern | 16 pads | pattern exists / current pattern blink |

---

## 5. DEC / INC quick reference

| Section | DEC / INC tap |
|---------|--------------|
| note, mono/poly | octave down / up |
| note, drum | transpose the last triggered part one semitone down / up |
| step | previous / next 16-step bar |
| mute, drum | track mute / part mute |
| mute, mono/poly | no function (both LEDs on) |
| pattern | previous / next 16 patterns |
| shift held | locked in every section |

---

## 6. Workflows

### Record a mono line

1. Hold **shift**, tap the pad of the mono track, release shift.
2. Select the **note** section (selector pad 1).
3. Turn **rec** on (selector pad 7) and make sure the sequencer is stopped.
4. Tap the 16 pads: each press writes a note at the cursor and advances it.
5. Select the **step** section to review the bar, toggle steps, or move to the
   next bar with INC.
6. Rec off, play, and the line runs.

### Mute a drum part on a drum track

1. Hold **shift**, select the drum track.
2. Select the **mute** section (selector pad 3).
3. Tap **INC** once: the pads switch from track mute to part mute.
4. Tap pad 1–11 to mute/unmute that drum part.
5. Tap **DEC** to return to track mutes.

### Change a scene

1. Select the **pattern** section (selector pad 4).
2. Tap a lit pad: that pattern loads on every track at once.
3. Use **INC** to reach patterns 17–32, 33–48, and so on.

### Live play from the pads

1. Hold **shift** to pick the track.
2. Select the **note** section.
3. Play. On mono/poly tap DEC/INC for octaves; on drum trigger a part then tap
   DEC/INC to transpose it.

---

## 7. Notes and limits

- **Accent is not available from the pads.** Shift is the track select overlay,
  so a pad press cannot carry shift. Use the OLED sequencer page function
  button to set accent on the selected step.
- **The step bar does not auto-follow** the playhead; it is a manual edit view.
- **All tracks share one note budget.** uONE holds 512 events (AVR ports 128),
  enough for 8 tracks of up to 64 steps. When that budget is full, new
  step/accent/slide writes are ignored without a warning, so if a section stops
  reacting, clear or shorten a track to free notes.
- **Updating from an older build:** the pattern image layout changed (track
  configs are now bit packed, and the drum part names are no longer stored), so
  the stored stride is smaller. The firmware detects the old format and starts a
  fresh pattern space, but patterns already on the SD card can load garbled
  once. Re-save them after the update. Keep the SD card inserted — even the
  smaller full image does not fit the on-chip EEPROM, so EEPROM-only units
  cannot hold patterns.
- **Pattern scene loading** loads all tracks at once. Loading a single track is
  done on the OLED pattern page.
- **Section and track-selection state are not persisted.** A boot starts on the
  note section with the track the session loaded.
- The strip works on ports with or without the page/OLED layer; the page module
  is never required.

---

## 8. Support

- Project documentation: [v2/README](https://github.com/midilab/aciduino/tree/master/v2)
- Issues and feature requests: [github.com/midilab/aciduino/issues](https://github.com/midilab/aciduino/issues)
