#include "skins.h"

namespace modtracker {

// All colors stay strictly on the VGA RGB222 grid {0, 85, 170, 255}
// Slot order matches enum Ink:
//   0:Black, 1:BevelDark, 2:PanelBg, 3:PanelText, 4:CursorBar, 5:ScopeWave, 6:Accent, 7:BeatBg,
//   8:HeaderBg, 9:Effect, 10:BevelLight, 11:Sample, 12:EditCursor, 13:Alert, 14:NoteDim, 15:White

static const TrackerSkin BUILTIN_SKINS[SKIN_COUNT] = {
  {
    "AMIGA 2.3D",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888( 85,  85,  85),  // BevelDark
      RGB888(170, 170, 170),  // PanelBg (classic Workbench gray)
      RGB888(  0,   0,   0),  // PanelText
      RGB888(  0,  85, 170),  // CursorBar (ProTracker blue)
      RGB888( 85, 170, 255),  // ScopeWave
      RGB888(  0, 255, 255),  // Accent
      RGB888(  0,   0,  85),  // BeatBg
      RGB888(  0,   0, 170),  // HeaderBg
      RGB888(  0, 255,   0),  // Effect / VU green
      RGB888(255, 255, 255),  // BevelLight
      RGB888(255, 255,  85),  // Sample / VU yellow
      RGB888(255, 170,   0),  // EditCursor
      RGB888(255,   0,   0),  // Alert / VU red
      RGB888(170, 170, 170),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Amiga3D,
    ScopeStyle::Line,
    VuStyle::Continuous,
  },
  {
    "FASTTRACKER 2",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,  85),  // BevelDark
      RGB888( 85,  85, 170),  // PanelBg (FT2 slate steel-blue)
      RGB888(255, 255, 255),  // PanelText
      RGB888(  0,  85, 170),  // CursorBar
      RGB888(255, 255,  85),  // ScopeWave (golden trace)
      RGB888( 85, 170, 255),  // Accent
      RGB888(  0,   0,  85),  // BeatBg
      RGB888(  0,  85, 170),  // HeaderBg
      RGB888(  0, 255,   0),  // Effect / VU green
      RGB888( 85, 170, 255),  // BevelLight (icy blue)
      RGB888(255, 255,  85),  // Sample / VU yellow
      RGB888(255, 170,   0),  // EditCursor
      RGB888(255,   0,   0),  // Alert / VU red
      RGB888(170, 170, 170),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Double,
    ScopeStyle::Line,
    VuStyle::Segments,
  },
  {
    "DARK STUDIO",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,   0),  // BevelDark (crisp dark edge)
      RGB888( 85,  85,  85),  // PanelBg (dark charcoal)
      RGB888(255, 255, 255),  // PanelText
      RGB888(  0,  85, 170),  // CursorBar
      RGB888(  0, 255, 255),  // ScopeWave (cyan)
      RGB888(255, 170,   0),  // Accent (amber)
      RGB888(  0,  85,  85),  // BeatBg
      RGB888(  0,   0,  85),  // HeaderBg
      RGB888(  0, 255,   0),  // Effect / VU green
      RGB888(170, 170, 170),  // BevelLight
      RGB888(255, 255,  85),  // Sample / VU yellow
      RGB888(255, 170,   0),  // EditCursor
      RGB888(255,   0,   0),  // Alert / VU red
      RGB888(170, 170, 170),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Flat,
    ScopeStyle::Filled,
    VuStyle::Segments,
  },
  {
    "CRT GREEN",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,   0),  // BevelDark (crisp dark edge)
      RGB888(  0,  85,   0),  // PanelBg
      RGB888(  0, 255,   0),  // PanelText
      RGB888(  0, 170,   0),  // CursorBar
      RGB888(  0, 255,   0),  // ScopeWave
      RGB888( 85, 255,  85),  // Accent
      RGB888(  0,  85,   0),  // BeatBg
      RGB888(  0,  85,   0),  // HeaderBg
      RGB888( 85, 255,  85),  // Effect / VU green
      RGB888(  0, 255,   0),  // BevelLight
      RGB888(170, 255,  85),  // Sample / VU yellow-green
      RGB888(255, 255,  85),  // EditCursor
      RGB888(255,  85,   0),  // Alert / VU peak
      RGB888(  0, 170,   0),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Flat,
    ScopeStyle::Dots,
    VuStyle::Segments,
  },
  {
    "C64 SID",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,  85),  // BevelDark
      RGB888(  0,   0, 170),  // PanelBg (C64 blue)
      RGB888( 85, 170, 255),  // PanelText (C64 light blue)
      RGB888( 85,  85, 170),  // CursorBar
      RGB888( 85, 170, 255),  // ScopeWave
      RGB888(  0, 255, 255),  // Accent (cyan)
      RGB888(  0,   0,  85),  // BeatBg
      RGB888( 85,  85, 170),  // HeaderBg
      RGB888( 85, 255,  85),  // Effect / VU green
      RGB888( 85, 170, 255),  // BevelLight
      RGB888(255, 255,  85),  // Sample / VU yellow
      RGB888(255, 170,  85),  // EditCursor (C64 orange)
      RGB888(255,  85,  85),  // Alert / VU red
      RGB888(170, 170, 170),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Amiga3D,
    ScopeStyle::Filled,
    VuStyle::Segments,
  },
};

TrackerSkin const & getSkin(int index)
{
  if (index < 0 || index >= SKIN_COUNT)
    index = 0;
  return BUILTIN_SKINS[index];
}

void applySkinPalette(fabgl::Display16Controller & dc, int index)
{
  TrackerSkin const & skin = getSkin(index);
  for (int i = 0; i < 16; ++i)
    dc.setPaletteItem(i, skin.palette[i]);
}

} // namespace modtracker
