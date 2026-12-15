#pragma once

#include "fabgl.h"

namespace modtracker {

// 16 semantic VGA palette slots (RGB222-aligned; slot 0 stays Black and slot 15 stays White for mouse pointer)
enum class Ink : uint8_t {
  Black = 0,
  BevelDark,
  PanelBg,
  PanelText,
  CursorBar,
  ScopeWave,
  Accent,
  BeatBg,
  HeaderBg,
  Effect,
  BevelLight,
  Sample,
  EditCursor,
  Alert,
  NoteDim,
  White = 15,
};

enum class BevelStyle : uint8_t {
  Amiga3D,
  Double,
  Flat,
};

enum class ScopeStyle : uint8_t {
  Line,
  Filled,
  Dots,
};

enum class VuStyle : uint8_t {
  Continuous,
  Segments,
};

struct TrackerSkin {
  char const * name;
  RGB888       palette[16];
  BevelStyle   bevel;
  ScopeStyle   scope;
  VuStyle      vu;
};

static constexpr int SKIN_COUNT = 5;

TrackerSkin const & getSkin(int index);
void applySkinPalette(fabgl::Display16Controller & dc, int index);

static inline RGB888 ink(Ink c)
{
  return RGB888((fabgl::Color) c);
}

} // namespace modtracker
