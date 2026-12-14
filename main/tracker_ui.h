#pragma once

#include "fabgl.h"
#include "fabui.h"
#include "mod_engine.h"

namespace modtracker {

void setupPalette(fabgl::Display16Controller & dc);

class TrackerApp : public fabgl::uiApp {
public:
  explicit TrackerApp(ModEngine & engine) : m_engine(engine) {}
  void init() override;

private:
  ModEngine & m_engine;
};

} // namespace modtracker
