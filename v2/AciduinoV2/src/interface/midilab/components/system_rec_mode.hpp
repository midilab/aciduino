struct RecMode : PageComponent {

    void view() {
      genericOptionView("mode", String(aciduino.seq.getRecMode() == STEP ? "step" : "real"), line, col, selected);
    }

    void change(int16_t data) {
      data = parseData(data, 0, 1, aciduino.seq.getRecMode());
      aciduino.seq.setRecMode(data ? STEP : REALTIME);
    }

} recModeComponent;
