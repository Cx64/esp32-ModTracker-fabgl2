#pragma once

#include "fabgl.h"
#include "fabui.h"
#include "mod_engine.h"
#include "skins.h"

namespace modtracker {

class TrackerApp : public fabgl::uiApp {
public:
  TrackerApp(ModEngine & engine, fabgl::Display16Controller & dc)
    : m_engine(engine), m_dc(dc) {}
  void init() override;

private:
  ModEngine &                  m_engine;
  fabgl::Display16Controller & m_dc;
};

} // namespace modtracker
