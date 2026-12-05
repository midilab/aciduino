// SYS page 2 track management: change the selected track type.
// The confirm screen is a blocking modal, same event handling style as the
// sdcard format dialog at boot.

struct TrackTypeSelector : PageComponent {

  uint8_t index = 0;

  explicit TrackTypeSelector(uint8_t type = SEQ_TRACK_MONO) {
    // full row and 2 lines high(one line of padding above it in the dialog)
    line_size = 2;
    grid_size = 2;
    if (type == SEQ_TRACK_DRUM) index = 1;
    else if (type == SEQ_TRACK_POLY) index = 2;
  }

  const char * label() {
    if (index == 0) return "MONO";
    if (index == 1) return "DRUM";
    return "POLY";
  }

  uint8_t type() {
    if (index == 0) return SEQ_TRACK_MONO;
    if (index == 1) return SEQ_TRACK_DRUM;
    return SEQ_TRACK_POLY;
  }

  void view() {
    genericOptionView("type", String(label()), line, col, selected, true);
  }

  void change(int16_t data) {
    index = parseData(data, 0, 2, index);
  }
};

struct TrackManagement : PageComponent {

  TrackManagement() {
    grid_size = 2;
  }

  void view() {
    genericOptionView("track mngmt", String("change type"), line, col, selected, true);
    setF1("");
    setF2("confirm");
  }

  void function2() {
    // a type change clears notes and writes session metadata, never do it
    // while the clock is running
    if (aciduino.isPlaying()) {
      if (!confirm("sequencer is playing", "it will stop. continue?", nullptr)) {
        return;
      }
      aciduino.stop();
    }

    uint8_t track = aciduino.getSelectedTrack();
    uint8_t type = aciduino.seq.trackType(track);
    if (type == SEQ_TRACK_NONE) {
      return;
    }

    if (!confirm("are you sure you want", "to change this track type?", &type)) {
      return;
    }
    if (aciduino.changeTrackType(track, type)) {
      midiControllerComponent.resetTrack(track);
    }
  }

  // blocking yes/no modal. type != nullptr shows the MONO/DRUM/POLY selector,
  // changed by the same inc/dec schema the page components use(also accepts
  // the nav pot and the secondary encoder ports when the build has them).
  bool confirm(const char *line1, const char *line2, uint8_t *type) {
    TrackTypeSelector selector(type != nullptr ? *type : SEQ_TRACK_MONO);
    selector.line = 5;
    selector.col = 1;
    // a modal has no focus flash: blinking would blank the value it draws
    selector.selected = false;

#if defined(USE_TRACK_STRIP)
    // pad releases are swallowed while a modal drains the queues, so release
    // anything held before the strip stops being serviced
    trackStrip.resetKeys();
#endif

    bool answered = false;
    bool yes = false;
    bool redraw = true;

    while (!answered) {
      if (redraw) {
        uCtrl.oled->clearDisplay();
        uCtrl.oled->print(line1, 2, 1);
        uCtrl.oled->print(line2, 3, 1);
        if (type != nullptr) {
          selector.view();
        }
        functionDrawCallback("no", "yes", 0, 0);
        redraw = false;
      }
      // refreshDisplay is rate gated: retry every pass so the dialog is not
      // stuck in the buffer behind the frame sent just before the modal opened
      uCtrl.oled->refreshDisplay();

#if defined(USE_DIN_MODULE)
      if (uCtrl.din != nullptr) {
        while (uCtrl.din->event_queue.head != uCtrl.din->event_queue.tail) {
          uint8_t port = uCtrl.din->event_queue.event[uCtrl.din->event_queue.head].port;
          uint16_t value = uCtrl.din->event_queue.event[uCtrl.din->event_queue.head].value;
          uCtrl.din->event_queue.head = (uCtrl.din->event_queue.head + 1) % uCtrl.din->event_queue.size;
          if (value == LOW) {
            continue;
          }
          if (port == uCtrl.page->_nav_ctrl_port.function1) {
            answered = true;
          } else if (port == uCtrl.page->_nav_ctrl_port.function2) {
            answered = true;
            yes = true;
          } else if (type != nullptr) {
            if (port == uCtrl.page->_nav_ctrl_port.incrementer || port == uCtrl.page->_nav_ctrl_port.incrementer_secondary) {
              selector.change(INCREMENT);
              redraw = true;
            } else if (port == uCtrl.page->_nav_ctrl_port.decrementer || port == uCtrl.page->_nav_ctrl_port.decrementer_secondary) {
              selector.change(DECREMENT);
              redraw = true;
            }
          }
        }
      }
#endif

#if defined(USE_TOUCH_MODULE)
      if (uCtrl.touch != nullptr) {
        uint8_t port_ref = 0;
#if defined(USE_DIN_MODULE)
        if (uCtrl.din != nullptr) {
          port_ref = uCtrl.din->sizeOf();
        }
#endif
        while (uCtrl.touch->event_queue.head != uCtrl.touch->event_queue.tail) {
          uint8_t port = uCtrl.touch->event_queue.event[uCtrl.touch->event_queue.head].port + port_ref;
          uint16_t value = uCtrl.touch->event_queue.event[uCtrl.touch->event_queue.head].value;
          uCtrl.touch->event_queue.head = (uCtrl.touch->event_queue.head + 1) % uCtrl.touch->event_queue.size;
          if (value == LOW) {
            continue;
          }
          if (port == uCtrl.page->_nav_ctrl_port.function1) {
            answered = true;
          } else if (port == uCtrl.page->_nav_ctrl_port.function2) {
            answered = true;
            yes = true;
          } else if (type != nullptr) {
            if (port == uCtrl.page->_nav_ctrl_port.incrementer || port == uCtrl.page->_nav_ctrl_port.incrementer_secondary) {
              selector.change(INCREMENT);
              redraw = true;
            } else if (port == uCtrl.page->_nav_ctrl_port.decrementer || port == uCtrl.page->_nav_ctrl_port.decrementer_secondary) {
              selector.change(DECREMENT);
              redraw = true;
            }
          }
        }
      }
#endif

#if defined(USE_AIN_MODULE)
      // nav pot support: same change schema as the page component system
      if (type != nullptr && uCtrl.page->_use_nav_pot) {
        while (uCtrl._ain_event_queue.head != uCtrl._ain_event_queue.tail) {
          uint16_t port = uCtrl._ain_event_queue.event[uCtrl._ain_event_queue.head].port;
          uint16_t value = uCtrl._ain_event_queue.event[uCtrl._ain_event_queue.head].value;
          uCtrl._ain_event_queue.head = (uCtrl._ain_event_queue.head + 1) % uCtrl._ain_event_queue.size;
          if (port == uCtrl.page->_nav_ctrl_port.pot) {
            selector.change(value);
            redraw = true;
          }
        }
      }
#endif
      delay(1);
    }

    if (yes && type != nullptr) {
      *type = selector.type();
    }
    return yes;
  }
} trackManagementComponent;
