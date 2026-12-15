#include "fabgl.h"
#include "fabui.h"

#include "demo_mod.h"
#include "mod_engine.h"
#include "skins.h"
#include "tracker_ui.h"

fabgl::Display16Controller DisplayController;
fabgl::PS2Controller     PS2Controller;
fabgl::SoundGenerator      SoundGen(modtracker::DEFAULT_RATE, GPIO_AUTO, fabgl::SoundGenMethod::DAC);
modtracker::ModEngine      Engine;

extern "C" void app_main()
{
  PS2Controller.begin(fabgl::PS2Preset::KeyboardPort0_MousePort1, fabgl::KbdMode::GenerateVirtualKeys);

  fabgl::beginDisplay16(&DisplayController, VGA_640x480_60Hz);
  modtracker::applySkinPalette(DisplayController, 0);

  SoundGen.setVolume(127);
  SoundGen.setOversampling(16);
  Engine.begin(&SoundGen);
  modtracker::loadDemoMod(Engine);

  modtracker::TrackerApp app(Engine, DisplayController);
  while (true)
    app.run(&DisplayController);
}
