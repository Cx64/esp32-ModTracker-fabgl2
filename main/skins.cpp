#include "skins.h"

namespace modtracker {

// All colors stay strictly on the VGA RGB222 grid {0, 85, 170, 255}
// Slot order matches enum Ink:
//   0:Black, 1:BevelDark, 2:PanelBg, 3:PanelText, 4:CursorBar, 5:ScopeWave, 6:Accent, 7:BeatBg,
//   8:HeaderBg, 9:Effect, 10:BevelLight, 11:Sample, 12:EditCursor, 13:Alert, 14:NoteDim, 15:White

static const TrackerSkin BUILTIN_SKINS[SKIN_COUNT] = {
  {
    "PROTRACKER 2",
    "PROTRK 2",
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
    ButtonStyle::Amiga3D,
    LogoKind::BoingBall,
    ScopeStyle::Line,
    VuStyle::Continuous,
  },
  {
    "FASTTRACKER II",
    "FT2 // II",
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
    ButtonStyle::FT2Steel,
    LogoKind::FT2Bars,
    ScopeStyle::Line,
    VuStyle::Segments,
  },
  {
    "OCTAMED",
    "OCTAMED",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888( 85,  85,  85),  // BevelDark
      RGB888(170, 170, 170),  // PanelBg (Workbench 2.0 silver-gray)
      RGB888(  0,   0,   0),  // PanelText
      RGB888(170,  85,   0),  // CursorBar (OctaMED copper-orange)
      RGB888(255, 170,   0),  // ScopeWave (Amiga orange)
      RGB888(255, 170,   0),  // Accent (Amiga orange)
      RGB888(  0,   0,  85),  // BeatBg
      RGB888(  0,  85, 170),  // HeaderBg (Workbench royal blue)
      RGB888(  0, 255,   0),  // Effect / VU green
      RGB888(255, 255, 255),  // BevelLight
      RGB888(255, 255,  85),  // Sample / VU yellow
      RGB888(  0, 255, 255),  // EditCursor (pops over copper bar)
      RGB888(255,   0,   0),  // Alert / VU red
      RGB888(170, 170, 170),  // NoteDim
      RGB888(255, 255, 255),  // White
    },
    BevelStyle::Amiga3D,
    ButtonStyle::OctaMedWB,
    LogoKind::OctaMed,
    ScopeStyle::Filled,
    VuStyle::Segments,
  },
  {
    "DARK STUDIO",
    "MODSTUDIO",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,   0),  // BevelDark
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
    ButtonStyle::ModernLed,
    LogoKind::StudioEq,
    ScopeStyle::Filled,
    VuStyle::Segments,
  },
  {
    "CRT GREEN",
    "CRT>MOD",
    {
      RGB888(  0,   0,   0),  // Black
      RGB888(  0,   0,   0),  // BevelDark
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
    ButtonStyle::Terminal,
    LogoKind::CrtMonitor,
    ScopeStyle::Dots,
    VuStyle::Segments,
  },
  {
    "C64 SID",
    "C64 TRACK",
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
    ButtonStyle::C64Keycap,
    LogoKind::C64Emblem,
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

void drawSkinLogo(fabgl::Canvas * cv, int x, int y, LogoKind kind)
{
  switch (kind) {
    case LogoKind::BoingBall: {
      // Classic 14x14 red/white checkered Amiga Boing ball
      static const int8_t halfW[14] = { 2, 4, 5, 6, 6, 7, 7, 7, 7, 6, 6, 5, 4, 2 };
      for (int row = 0; row < 14; ++row) {
        int hw = halfW[row];
        int cx = x + 7;
        for (int dx = -hw; dx < hw; ++dx) {
          bool edge = (row == 0 || row == 13 || dx == -hw || dx == hw - 1);
          Ink c = edge ? Ink::BevelDark : ((((row / 3) + ((dx + 7) / 3)) & 1) ? Ink::Alert : Ink::White);
          cv->setPenColor(ink(c));
          cv->setPixel(cx + dx, y + row);
        }
      }
      break;
    }

    case LogoKind::FT2Bars: {
      // Stepped 3D FT2 prism bars
      cv->setBrushColor(ink(Ink::Black));
      cv->fillRectangle(x, y, x + 13, y + 13);
      cv->setBrushColor(ink(Ink::Accent));
      cv->fillRectangle(x + 1, y + 8, x + 4, y + 12);
      cv->setBrushColor(ink(Ink::Sample));
      cv->fillRectangle(x + 5, y + 5, x + 8, y + 12);
      cv->setBrushColor(ink(Ink::White));
      cv->fillRectangle(x + 9, y + 2, x + 12, y + 12);
      cv->setPenColor(ink(Ink::BevelLight));
      cv->drawRectangle(x, y, x + 13, y + 13);
      break;
    }

    case LogoKind::OctaMed: {
      // Workbench blue badge with orange '8' / eighth-note emblem
      cv->setBrushColor(ink(Ink::HeaderBg));
      cv->fillRectangle(x, y, x + 13, y + 13);
      cv->setPenColor(ink(Ink::BevelLight));
      cv->drawLine(x, y, x + 13, y);
      cv->drawLine(x, y, x, y + 13);
      cv->setPenColor(ink(Ink::Black));
      cv->drawLine(x, y + 13, x + 13, y + 13);
      cv->drawLine(x + 13, y, x + 13, y + 13);
      // Orange double-loop '8' / beamed note motif inside
      cv->setBrushColor(ink(Ink::Accent));
      cv->fillRectangle(x + 4, y + 2, x + 9, y + 4);
      cv->fillRectangle(x + 3, y + 4, x + 4, y + 10);
      cv->fillRectangle(x + 9, y + 4, x + 10, y + 10);
      cv->fillRectangle(x + 4, y + 6, x + 9, y + 7);
      cv->fillRectangle(x + 4, y + 10, x + 9, y + 11);
      break;
    }

    case LogoKind::StudioEq: {
      // Glowing 4-bar studio equalizer icon
      cv->setBrushColor(ink(Ink::Black));
      cv->fillRectangle(x, y, x + 13, y + 13);
      static const int heights[4] = { 10, 6, 12, 8 };
      static const Ink cols[4]    = { Ink::Effect, Ink::ScopeWave, Ink::Accent, Ink::Sample };
      for (int i = 0; i < 4; ++i) {
        int bx  = x + 2 + i * 3;
        int top = y + 13 - heights[i];
        cv->setBrushColor(ink(cols[i]));
        cv->fillRectangle(bx, top, bx + 1, y + 12);
      }
      break;
    }

    case LogoKind::CrtMonitor: {
      // Mini green-phosphor CRT with waveform line
      cv->setPenColor(ink(Ink::BevelLight));
      cv->drawRectangle(x, y + 1, x + 13, y + 11);
      cv->setBrushColor(ink(Ink::Black));
      cv->fillRectangle(x + 1, y + 2, x + 12, y + 10);
      cv->setPenColor(ink(Ink::Effect));
      cv->drawLine(x + 2, y + 6, x + 4, y + 4);
      cv->drawLine(x + 4, y + 4, x + 7, y + 8);
      cv->drawLine(x + 7, y + 8, x + 10, y + 5);
      cv->drawLine(x + 10, y + 5, x + 11, y + 6);
      cv->setPenColor(ink(Ink::BevelLight));
      cv->drawLine(x + 4, y + 13, x + 9, y + 13);
      cv->drawLine(x + 6, y + 12, x + 7, y + 12);
      break;
    }

    case LogoKind::C64Emblem: {
      // Classic Commodore C= emblem
      cv->setBrushColor(ink(Ink::BevelLight));
      cv->fillRectangle(x + 2, y + 1, x + 8, y + 3);
      cv->fillRectangle(x + 1, y + 3, x + 3, y + 10);
      cv->fillRectangle(x + 2, y + 10, x + 8, y + 12);
      // Red upper wing + cyan lower wing
      cv->setBrushColor(ink(Ink::Alert));
      cv->fillRectangle(x + 7, y + 4, x + 13, y + 6);
      cv->setBrushColor(ink(Ink::Accent));
      cv->fillRectangle(x + 7, y + 7, x + 13, y + 9);
      break;
    }
  }
}

} // namespace modtracker
