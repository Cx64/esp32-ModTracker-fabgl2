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

enum class ButtonStyle : uint8_t {
  Amiga3D,
  FT2Steel,
  OctaMedWB,
  ModernLed,
  Terminal,
  C64Keycap,
};

enum class LogoKind : uint8_t {
  BoingBall,
  FT2Bars,
  OctaMed,
  StudioEq,
  CrtMonitor,
  C64Emblem,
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
  char const * title;
  RGB888       palette[16];
  BevelStyle   bevel;
  ButtonStyle  button;
  LogoKind     logo;
  ScopeStyle   scope;
  VuStyle      vu;
};

static constexpr int SKIN_COUNT = 6;

TrackerSkin const & getSkin(int index);
void applySkinPalette(fabgl::Display16Controller & dc, int index);
void drawSkinLogo(fabgl::Canvas * cv, int x, int y, LogoKind kind);

static inline RGB888 ink(Ink c)
{
  return RGB888((fabgl::Color) c);
}

} // namespace modtracker
