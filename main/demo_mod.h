#pragma once

#include "mod_engine.h"

namespace modtracker {

// Generates and loads a built-in 4-channel Amiga ProTracker demo module
// (synthesizes classic 8-bit instruments directly into ModEngine's arena).
bool loadDemoMod(ModEngine & engine);

} // namespace modtracker
