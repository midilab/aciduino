
void midi_page_create()
{
  // lets hook the components f1 anf f2 functions for generative page only
  //
  //uCtrl.page->setFunctionHook(f1_page, f2_page, generativeFunction1, generativeFunction2);
}

void midi_page_destroy()
{
  // clear our hook
  //uCtrl.page->clearFunctionHook();
}

// called each cycle interaction of interface object for UI refresh
void midi_page_refresh(uint8_t subpage)
{
  uCtrl.page->component(topBarComponent, 1, 1);

  if (subpage == 0) {
    uCtrl.page->component(midiControllerComponent, 3, 1, true);
  } else if (subpage == 1) {
    // midi efx subpage. LFOs and other goodies. soon...
  }
}

void midi_page_digital_input(uint8_t control_id, uint16_t value, uint8_t subpage)
{
  // the 16+8 pads belong to the track strip module
}

void midi_page_analog_input(uint8_t control_id, uint16_t value, uint8_t subpage)
{
  // special fixed pots for interaction like generative ones
}

void midi_page_init()
{
  //uCtrl.page->set("midi", midi_page_create, midi_page_destroy, midi_page_refresh, midi_page_digital_input, midi_page_analog_input, 2);   
  uCtrl.page->set("midi", midi_page_create, midi_page_destroy, midi_page_refresh, midi_page_digital_input, nullptr, 1);       

  // register midi controller options per track type
  // always register all maps: tracks can be created dynamically at runtime
  {
    // mono controls, max 16 controls!
    midiControllerComponent.setMonoControl("filter", 74);
    midiControllerComponent.setMonoControl("reso.", 71);
    midiControllerComponent.setMonoControl("env mod", 12);
    midiControllerComponent.setMonoControl("decay", 75);
    midiControllerComponent.setMonoControl("accent", 16);
    midiControllerComponent.setMonoControl("vcf bd.", 1);
    midiControllerComponent.setMonoControl("drive", 17);
    midiControllerComponent.setMonoControl("volume", 11);

    midiControllerComponent.setMonoControl("delay t.", 18);
    midiControllerComponent.setMonoControl("delay l.", 19);
    midiControllerComponent.setMonoControl("tuning", 104);
    midiControllerComponent.setMonoControl("efx 1", 105);
    midiControllerComponent.setMonoControl("efx 2", 106);
    midiControllerComponent.setMonoControl("efx 3", 107);
    midiControllerComponent.setMonoControl("efx 4", 108);
    midiControllerComponent.setMonoControl("efx 5", 109);
  }
  {
    // drum controls, max 16 controls!
    midiControllerComponent.setDrumControl("bd decay", 23);
    midiControllerComponent.setDrumControl("bd tone", 21);
    midiControllerComponent.setDrumControl("sd snap", 26);
    midiControllerComponent.setDrumControl("sd tone", 25);
    midiControllerComponent.setDrumControl("lt tune", 46);
    midiControllerComponent.setDrumControl("mt tune", 49);
    midiControllerComponent.setDrumControl("ht tune", 52);
    midiControllerComponent.setDrumControl("rs tune", 55);

    midiControllerComponent.setDrumControl("bd level", 24);
    midiControllerComponent.setDrumControl("sd level", 29);
    midiControllerComponent.setDrumControl("ch level", 63);
    midiControllerComponent.setDrumControl("oh level", 82);
    midiControllerComponent.setDrumControl("lt level", 48);
    midiControllerComponent.setDrumControl("mt level", 51);
    midiControllerComponent.setDrumControl("ht level", 54);
    midiControllerComponent.setDrumControl("rs level", 57);
  }  
  {
    // generic poly controls: rename/remap per device later
    static const char * poly_ctrl_names[16] = {
      "ctrl1", "ctrl2", "ctrl3", "ctrl4", "ctrl5", "ctrl6", "ctrl7", "ctrl8",
      "ctrl9", "ctrl10", "ctrl11", "ctrl12", "ctrl13", "ctrl14", "ctrl15", "ctrl16"
    };
    for (uint8_t i=0; i < 16; i++) {
      midiControllerComponent.setPolyControl(poly_ctrl_names[i], i+1);
    }
  }
}
