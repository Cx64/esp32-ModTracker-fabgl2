#include "tracker_ui.h"

#include <ctype.h>
#include <functional>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "demo_mod.h"

namespace modtracker {

////////////////////////////////////////////////////////////////////////////////////////////////////
// 16-color Amiga ProTracker Palette (all colors aligned to RGB222 grid: 0, 85, 170, 255)

enum class Ink {
  Black = 0,   // mouse pointer uses slot 0
  DarkGray,    // bevel shadow, grid lines
  AmigaGray,   // panel surface
  Slate,       // recessed accents
  AmigaBlue,   // active row bar
  SkyBlue,     // oscilloscope waveform
  Cyan,        // bright highlights
  Navy,        // pattern beat row background
  Blue,        // pattern header
  Green,       // effect text / VU / PLAY active
  DarkGreen,   // dim LED
  Yellow,      // sample numbers / VU mid
  Orange,      // edit cursor / EDIT mode active
  Red,         // MUTE badge / VU peak
  Maroon,      // dialog title bar
  White = 15,  // mouse pointer uses slot 15
};

static const RGB888 InkColors[16] = {
  RGB888(  0,   0,   0),  // Black
  RGB888( 85,  85,  85),  // DarkGray
  RGB888(170, 170, 170),  // AmigaGray
  RGB888( 85,  85, 170),  // Slate
  RGB888(  0,  85, 170),  // AmigaBlue
  RGB888( 85, 170, 255),  // SkyBlue
  RGB888(  0, 255, 255),  // Cyan
  RGB888(  0,   0,  85),  // Navy
  RGB888(  0,   0, 170),  // Blue
  RGB888(  0, 255,   0),  // Green
  RGB888(  0,  85,   0),  // DarkGreen
  RGB888(255, 255,  85),  // Yellow
  RGB888(255, 170,   0),  // Orange
  RGB888(255,   0,   0),  // Red
  RGB888(170,   0,   0),  // Maroon
  RGB888(255, 255, 255),  // White
};

static inline RGB888 ink(Ink c)
{
  return RGB888((fabgl::Color) c);
}

void setupPalette(fabgl::Display16Controller & dc)
{
  for (int i = 0; i < 16; ++i)
    dc.setPaletteItem(i, InkColors[i]);
}

static void drawBevelBox(Canvas * cv, int x, int y, int w, int h, Ink fill, bool raised = true)
{
  cv->setBrushColor(ink(fill));
  cv->fillRectangle(x, y, x + w - 1, y + h - 1);
  Ink tl = raised ? Ink::White : Ink::DarkGray;
  Ink br = raised ? Ink::DarkGray : Ink::White;
  cv->setPenColor(ink(tl));
  cv->drawLine(x, y, x + w - 1, y);
  cv->drawLine(x, y, x, y + h - 1);
  cv->setPenColor(ink(br));
  cv->drawLine(x, y + h - 1, x + w - 1, y + h - 1);
  cv->drawLine(x + w - 1, y, x + w - 1, y + h - 1);
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Styles

enum StyleClass {
  STYLE_NONE,
  STYLE_BUTTON,
  STYLE_STEPPER,
  STYLE_PANEL_LABEL,
  STYLE_READOUT,
  STYLE_DIALOG,
  STYLE_DIALOG_LABEL,
  STYLE_EDIT,
  STYLE_LIST,
};

struct TrackerStyle : fabgl::uiStyle {
  void setStyle(fabgl::uiObject * object, uint32_t styleClassID) override
  {
    auto * win = (fabgl::uiWindow *) object;
    win->windowProps().focusable = (styleClassID == STYLE_EDIT || styleClassID == STYLE_LIST);

    switch (styleClassID) {
      case STYLE_BUTTON: {
        auto * b = (fabgl::uiButton *) object;
        b->windowStyle().borderColor        = ink(Ink::DarkGray);
        b->windowStyle().activeBorderColor  = ink(Ink::DarkGray);
        b->windowStyle().focusedBorderColor = ink(Ink::DarkGray);
        b->windowStyle().borderSize         = 1;
        auto & s = b->buttonStyle();
        s.backgroundColor          = ink(Ink::AmigaGray);
        s.mouseOverBackgroundColor = ink(Ink::White);
        s.mouseDownBackgroundColor = ink(Ink::AmigaBlue);
        s.downBackgroundColor      = ink(Ink::AmigaBlue);
        s.textColor                = ink(Ink::Black);
        s.mouseOverTextColor       = ink(Ink::Black);
        s.downTextColor            = ink(Ink::White);
        s.textFont                 = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_STEPPER: {
        auto * st = (fabgl::uiStepper *) object;
        st->windowStyle().borderColor       = ink(Ink::DarkGray);
        st->windowStyle().activeBorderColor = ink(Ink::DarkGray);
        st->windowStyle().borderSize        = 1;
        auto & s = st->stepperStyle();
        s.backgroundColor                = ink(Ink::Black);
        s.buttonBackgroundColor          = ink(Ink::AmigaGray);
        s.mouseDownButtonBackgroundColor = ink(Ink::AmigaBlue);
        s.buttonBorderColor              = ink(Ink::DarkGray);
        s.arrowColor                     = ink(Ink::Black);
        s.mouseDownArrowColor            = ink(Ink::White);
        s.textFont                       = &fabgl::FONT_6x8;
        s.textColor                      = ink(Ink::Cyan);
        break;
      }

      case STYLE_PANEL_LABEL: {
        auto & s = ((fabgl::uiStaticLabel *) object)->labelStyle();
        s.backgroundColor = ink(Ink::AmigaGray);
        s.textColor       = ink(Ink::Black);
        s.textFont        = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_READOUT: {
        auto * lbl = (fabgl::uiLabel *) object;
        lbl->windowStyle().borderColor       = ink(Ink::DarkGray);
        lbl->windowStyle().activeBorderColor = ink(Ink::DarkGray);
        lbl->windowStyle().borderSize        = 1;
        auto & s = lbl->labelStyle();
        s.backgroundColor = ink(Ink::Black);
        s.textColor       = ink(Ink::Yellow);
        s.textFont        = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_DIALOG: {
        auto * f = (fabgl::uiFrame *) object;
        f->windowStyle().borderColor        = ink(Ink::Cyan);
        f->windowStyle().activeBorderColor  = ink(Ink::Cyan);
        f->windowStyle().focusedBorderColor = ink(Ink::Cyan);
        f->windowStyle().borderSize         = 1;
        auto & s = f->frameStyle();
        s.backgroundColor            = ink(Ink::AmigaGray);
        s.titleBackgroundColor       = ink(Ink::AmigaBlue);
        s.activeTitleBackgroundColor = ink(Ink::AmigaBlue);
        s.titleColor                 = ink(Ink::White);
        s.activeTitleColor           = ink(Ink::White);
        s.titleFont                  = &fabgl::FONT_std_12;
        break;
      }

      case STYLE_DIALOG_LABEL: {
        auto & s = ((fabgl::uiStaticLabel *) object)->labelStyle();
        s.backgroundColor = ink(Ink::AmigaGray);
        s.textColor       = ink(Ink::Black);
        s.textFont        = &fabgl::FONT_std_12;
        break;
      }

      case STYLE_EDIT: {
        auto * ed = (fabgl::uiTextEdit *) object;
        ed->windowStyle().borderColor        = ink(Ink::DarkGray);
        ed->windowStyle().activeBorderColor  = ink(Ink::DarkGray);
        ed->windowStyle().focusedBorderColor = ink(Ink::Orange);
        ed->windowStyle().borderSize         = 1;
        auto & s = ed->textEditStyle();
        s.backgroundColor          = ink(Ink::Black);
        s.mouseOverBackgroundColor = ink(Ink::Black);
        s.focusedBackgroundColor   = ink(Ink::Black);
        s.textColor                = ink(Ink::Yellow);
        s.textFont                 = &fabgl::FONT_std_14;
        break;
      }

      case STYLE_LIST: {
        auto * list = (fabgl::uiCustomListBox *) object;
        list->windowStyle().borderColor        = ink(Ink::DarkGray);
        list->windowStyle().activeBorderColor  = ink(Ink::DarkGray);
        list->windowStyle().focusedBorderColor = ink(Ink::Orange);
        list->windowStyle().borderSize         = 1;
        auto & sc = list->scrollableControlStyle();
        sc.scrollBarBackgroundColor          = ink(Ink::Black);
        sc.scrollBarForegroundColor          = ink(Ink::DarkGray);
        sc.mouseOverScrollBarForegroundColor = ink(Ink::AmigaGray);
        auto & s = list->listBoxStyle();
        s.backgroundColor                = ink(Ink::Black);
        s.focusedBackgroundColor         = ink(Ink::Black);
        s.selectedBackgroundColor        = ink(Ink::AmigaBlue);
        s.focusedSelectedBackgroundColor = ink(Ink::AmigaBlue);
        s.textColor                      = ink(Ink::White);
        s.selectedTextColor              = ink(Ink::Yellow);
        s.textFont                       = &fabgl::FONT_std_12;
        s.itemHeight                     = 15;
        break;
      }

      default:
        break;
    }
  }
} trackerStyle;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Oscilloscope + VU Bar Widget (4 visible channels at once; supports 4ch & 8ch songs)

class ScopesWidget : public fabgl::uiControl {
public:
  static constexpr int VU_W   = 112;
  static constexpr int VU_H   = 6;
  static constexpr int WAVE_W = 146;
  static constexpr int WAVE_H = 44;

  ScopesWidget(fabgl::uiWindow * parent, Point pos, Size size, ModEngine & engine)
    : uiControl(parent, pos, size, true), m_engine(engine)
  {
    windowProps().focusable = false;
    for (int i = 0; i < 4; ++i) {
      memset(m_vuBuf[i], (uint8_t) Ink::Black, sizeof(m_vuBuf[i]));
      memset(m_waveBuf[i], (uint8_t) Ink::Black, sizeof(m_waveBuf[i]));
      m_vuBmp[i]   = fabgl::Bitmap(VU_W, VU_H, m_vuBuf[i], fabgl::PixelFormat::Native, false);
      m_waveBmp[i] = fabgl::Bitmap(WAVE_W, WAVE_H, m_waveBuf[i], fabgl::PixelFormat::Native, false);
    }
  }

  void setChannelOffset(int offset)
  {
    if (m_chOffset != offset) {
      m_chOffset    = offset;
      m_chromeDirty = true;
      repaint();
    }
  }

  void markChromeDirty() { m_chromeDirty = true; }

  int channelOffset() const { return m_chOffset; }

  // Updates offscreen native bitmaps safely after previous DMA/primitive queue drains
  void prepareLiveFrame(Canvas * cv)
  {
    if (cv)
      cv->waitCompletion(false);

    int8_t wave[SCOPE_LEN];
    int totalCh = m_engine.song().numChannels;

    for (int i = 0; i < 4; ++i) {
      int ch = m_chOffset + i;
      bool valid = (ch < totalCh);
      bool muted = valid && m_engine.channelMute(ch);

      // 1. Render VU meter + peak hold into m_vuBuf[i]
      uint8_t * vuPix = m_vuBuf[i];
      if (!valid || muted) {
        memset(vuPix, (uint8_t) Ink::Black, VU_W * VU_H);
        if (valid) {
          m_vuPeak[ch]     = 0;
          m_vuPeakHold[ch] = 0;
        }
      } else {
        int vu = m_engine.channelVU(ch);
        if (vu >= m_vuPeak[ch]) {
          m_vuPeak[ch]     = vu;
          m_vuPeakHold[ch] = 18;  // ~0.6s hold at 30 Hz
        } else if (m_vuPeakHold[ch] > 0) {
          --m_vuPeakHold[ch];
        } else if (m_vuPeak[ch] > 0) {
          m_vuPeak[ch] = (m_vuPeak[ch] > 2) ? m_vuPeak[ch] - 2 : 0;
        }

        int fillW = (vu * VU_W) / 64;
        int peakX = (m_vuPeak[ch] * (VU_W - 2)) / 64;
        int gEnd  = (VU_W * 60) / 100;
        int yEnd  = (VU_W * 85) / 100;

        uint8_t row[VU_W];
        for (int x = 0; x < VU_W; ++x) {
          if (x < fillW) {
            if (x < gEnd)
              row[x] = (uint8_t) Ink::Green;
            else if (x < yEnd)
              row[x] = (uint8_t) Ink::Yellow;
            else
              row[x] = (uint8_t) Ink::Red;
          } else {
            row[x] = (uint8_t) Ink::DarkGray;
          }
        }
        if (m_vuPeak[ch] > 2) {
          row[peakX]     = (uint8_t) Ink::White;
          row[peakX + 1] = (uint8_t) Ink::White;
        }
        for (int y = 0; y < VU_H; ++y)
          memcpy(vuPix + y * VU_W, row, VU_W);
      }

      // 2. Render waveform trace into m_waveBuf[i]
      uint8_t * wPix = m_waveBuf[i];
      memset(wPix, (uint8_t) Ink::Black, WAVE_W * WAVE_H);
      int midY = WAVE_H / 2;
      memset(wPix + midY * WAVE_W, (uint8_t) Ink::DarkGray, WAVE_W);

      if (valid && !muted) {
        m_engine.copyScope(ch, wave);
        int amp = WAVE_H / 2 - 2;
        int prevY = midY - ((int) wave[0] * amp) / 127;
        if (prevY < 0)
          prevY = 0;
        if (prevY >= WAVE_H)
          prevY = WAVE_H - 1;

        int prevX = 0;
        for (int s = 1; s < SCOPE_LEN; ++s) {
          int x = (s * (WAVE_W - 1)) / (SCOPE_LEN - 1);
          int y = midY - ((int) wave[s] * amp) / 127;
          if (y < 0)
            y = 0;
          if (y >= WAVE_H)
            y = WAVE_H - 1;

          uint8_t col = (wave[s] > 96 || wave[s] < -96) ? (uint8_t) Ink::Cyan : (uint8_t) Ink::SkyBlue;
          int steps = (x > prevX) ? (x - prevX) : 1;
          for (int k = 0; k <= steps; ++k) {
            int cx  = prevX + k;
            int y0  = prevY + ((y - prevY) * k) / steps;
            int y1  = (k < steps) ? (prevY + ((y - prevY) * (k + 1)) / steps) : y;
            int yLo = (y0 < y1) ? y0 : y1;
            int yHi = (y0 > y1) ? y0 : y1;
            for (int py = yLo; py <= yHi; ++py)
              wPix[py * WAVE_W + cx] = col;
          }
          prevX = x;
          prevY = y;
        }
      }
    }
  }

  void repaintLive()
  {
    if (m_chromeDirty)
      repaint();
    else
      repaint(Rect(4, 7, 631, 61));
  }

  std::function<void()> onMuteChanged;

  void processEvent(fabgl::uiEvent * event) override
  {
    uiControl::processEvent(event);
    if (event->id == fabgl::UIEVT_PAINT) {
      beginPaint(event, uiControl::clientRect(fabgl::uiOrigin::Window));
      paintScopes(event->params.rect);
    } else if (event->id == fabgl::UIEVT_MOUSEBUTTONDOWN && event->params.mouse.changedButton == 1) {
      int boxIdx = event->params.mouse.status.X / 160;
      if (boxIdx >= 0 && boxIdx < 4) {
        int ch = m_chOffset + boxIdx;
        if (ch < m_engine.song().numChannels) {
          m_engine.setChannelMute(ch, !m_engine.channelMute(ch));
          m_chromeDirty = true;
          prepareLiveFrame(canvas());
          repaint();
          if (onMuteChanged)
            onMuteChanged();
        }
      }
    }
  }

private:
  void paintScopes(Rect const & updateRect)
  {
    Canvas * cv = canvas();
    int w = size().width;
    int h = size().height;
    int totalCh = m_engine.song().numChannels;
    bool drawChrome = m_chromeDirty || updateRect.Y1 < 7 || updateRect.Y2 > 61;

    if (drawChrome) {
      m_chromeDirty = false;
      // Draw outer frame and narrow inter-box gaps (no full-area overdraw)
      cv->setBrushColor(ink(Ink::AmigaGray));
      cv->fillRectangle(0, 0, w - 1, 1);
      cv->fillRectangle(0, h - 2, w - 1, h - 1);
      cv->fillRectangle(0, 2, 3, h - 3);
      for (int i = 0; i < 3; ++i)
        cv->fillRectangle(4 + i * 158 + 154, 2, 4 + (i + 1) * 158 - 1, h - 3);
      cv->fillRectangle(4 + 3 * 158 + 154, 2, w - 1, h - 3);

      for (int i = 0; i < 4; ++i) {
        int ch = m_chOffset + i;
        int bx = 4 + i * 158;
        int bw = 154;
        int by = 2;
        int bh = h - 4;

        // Recessed 1px bevel without erasing bitmap areas
        cv->setPenColor(ink(Ink::DarkGray));
        cv->drawLine(bx, by, bx + bw - 1, by);
        cv->drawLine(bx, by, bx, by + bh - 1);
        cv->setPenColor(ink(Ink::White));
        cv->drawLine(bx, by + bh - 1, bx + bw - 1, by + bh - 1);
        cv->drawLine(bx + bw - 1, by, bx + bw - 1, by + bh - 1);

        // Black header strip + margins around bitmaps
        cv->setBrushColor(ink(Ink::Black));
        cv->fillRectangle(bx + 1, by + 1, bx + bw - 2, by + 15);
        cv->fillRectangle(bx + 1, by + 16, bx + 3, by + bh - 2);
        cv->fillRectangle(bx + bw - 4, by + 16, bx + bw - 2, by + bh - 2);
        cv->fillRectangle(bx + 4, by + bh - 4, bx + bw - 5, by + bh - 2);

        if (ch >= totalCh) {
          cv->setPenColor(ink(Ink::DarkGray));
          cv->drawText(&fabgl::FONT_6x8, bx + 6, by + 5, "CH-");
        } else {
          bool muted = m_engine.channelMute(ch);
          char hdr[16];
          snprintf(hdr, sizeof(hdr), "CH%d", ch + 1);
          cv->setPenColor(ink(muted ? Ink::Red : Ink::Yellow));
          cv->drawText(&fabgl::FONT_6x8, bx + 6, by + 5, hdr);
          if (muted) {
            cv->setPenColor(ink(Ink::Red));
            cv->drawText(&fabgl::FONT_6x8, bx + 54, by + 5, "[MUTED]");
          }
        }
      }
    }

    // Blit all 8 opaque offscreen bitmaps with zero erase/overdraw
    for (int i = 0; i < 4; ++i) {
      int ch = m_chOffset + i;
      int bx = 4 + i * 158;
      int by = 2;
      bool valid = (ch < totalCh);
      bool muted = valid && m_engine.channelMute(ch);
      if (valid && !muted)
        cv->drawBitmap(bx + 36, by + 5, &m_vuBmp[i]);
      else if (drawChrome && !muted)
        cv->drawBitmap(bx + 36, by + 5, &m_vuBmp[i]);
      cv->drawBitmap(bx + 4, by + 16, &m_waveBmp[i]);
    }
  }

  ModEngine &    m_engine;
  int            m_chOffset    = 0;
  bool           m_chromeDirty = true;
  uint8_t        m_vuBuf[4][VU_W * VU_H]     = {};
  uint8_t        m_waveBuf[4][WAVE_W * WAVE_H] = {};
  fabgl::Bitmap  m_vuBmp[4];
  fabgl::Bitmap  m_waveBmp[4];
  int            m_vuPeak[MAX_CHANNELS]     = {};
  int            m_vuPeakHold[MAX_CHANNELS] = {};
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// ProTracker Pattern Grid Widget (17 visible rows, centered cursor row)

class PatternWidget : public fabgl::uiControl {
public:
  static constexpr int VISIBLE_ROWS = 17;
  static constexpr int CENTER_ROW   = VISIBLE_ROWS / 2;
  static constexpr int HEADER_H     = 19;
  static constexpr int ROW_H        = 15;
  static constexpr int COL_X0       = 36;
  static constexpr int COL_W        = 150;

  PatternWidget(fabgl::uiWindow * parent, Point pos, Size size, ModEngine & engine)
    : uiControl(parent, pos, size, true), m_engine(engine)
  {
    windowProps().focusable = false;
  }

  void setState(int pattern, int row, int cursorCh, bool editMode, int chOffset)
  {
    if (m_pattern != pattern || m_row != row || m_cursorCh != cursorCh ||
        m_editMode != editMode || m_chOffset != chOffset) {
      m_pattern  = pattern;
      m_row      = row;
      m_cursorCh = cursorCh;
      m_editMode = editMode;
      m_chOffset = chOffset;
      repaint();
    }
  }

  void forceRefresh() { repaint(); }

  std::function<void(int row, int ch)> onCellSelect;
  std::function<void(int delta)>       onScrollRow;

  void processEvent(fabgl::uiEvent * event) override
  {
    uiControl::processEvent(event);
    switch (event->id) {
      case fabgl::UIEVT_PAINT:
        beginPaint(event, uiControl::clientRect(fabgl::uiOrigin::Window));
        paintPattern();
        break;

      case fabgl::UIEVT_MOUSEBUTTONDOWN:
        if (event->params.mouse.changedButton == 1 && event->params.mouse.status.Y >= HEADER_H) {
          int visRow = (event->params.mouse.status.Y - HEADER_H) / ROW_H;
          int newRow = m_row + (visRow - CENTER_ROW);
          if (newRow >= 0 && newRow < ROWS_PER_PATTERN) {
            int col = (event->params.mouse.status.X - COL_X0) / COL_W;
            if (col < 0)
              col = 0;
            if (col > 3)
              col = 3;
            int ch = m_chOffset + col;
            if (ch >= m_engine.song().numChannels)
              ch = m_engine.song().numChannels - 1;
            if (onCellSelect)
              onCellSelect(newRow, ch);
          }
        }
        break;

      case fabgl::UIEVT_MOUSEWHEEL:
        if (onScrollRow && event->params.mouse.status.wheelDelta != 0)
          onScrollRow(event->params.mouse.status.wheelDelta > 0 ? -1 : 1);
        break;

      default:
        break;
    }
  }

private:
  void paintPattern()
  {
    Canvas * cv = canvas();
    int w = size().width;
    int h = size().height;

    // Header
    drawBevelBox(cv, 0, 0, w, HEADER_H, Ink::Blue, true);
    cv->setBrushColor(ink(Ink::Blue));
    cv->setPenColor(ink(Ink::White));
    cv->drawText(&fabgl::FONT_8x14, 6, 3, "ROW");
    for (int col = 0; col < 4; ++col) {
      int ch = m_chOffset + col;
      int x  = COL_X0 + col * COL_W;
      cv->setPenColor(ink(Ink::DarkGray));
      cv->drawLine(x - 6, 2, x - 6, h - 2);
      if (ch < m_engine.song().numChannels) {
        bool muted = m_engine.channelMute(ch);
        char lbl[32];
        snprintf(lbl, sizeof(lbl), "TRACK %d%s", ch + 1, muted ? " [MUTE]" : "");
        cv->setPenColor(ink(muted ? Ink::Red : Ink::Yellow));
        cv->drawText(&fabgl::FONT_8x14, x + 22, 3, lbl);
      }
    }

    // Pattern rows
    for (int vis = 0; vis < VISIBLE_ROWS; ++vis) {
      int patRow = m_row + (vis - CENTER_ROW);
      int y      = HEADER_H + vis * ROW_H;
      bool isCenter = (vis == CENTER_ROW);

      Ink bg = Ink::Black;
      if (isCenter)
        bg = Ink::AmigaBlue;
      else if (patRow >= 0 && patRow < ROWS_PER_PATTERN && (patRow % 4) == 0)
        bg = Ink::Navy;

      cv->setBrushColor(ink(bg));
      cv->fillRectangle(0, y, w - 1, y + ROW_H - 1);

      if (isCenter) {
        cv->setPenColor(ink(m_editMode ? Ink::Orange : Ink::Cyan));
        cv->drawLine(0, y, w - 1, y);
        cv->drawLine(0, y + ROW_H - 1, w - 1, y + ROW_H - 1);
      }

      // Column vertical dividers
      cv->setPenColor(ink(Ink::DarkGray));
      for (int col = 0; col < 4; ++col)
        cv->drawLine(COL_X0 + col * COL_W - 6, y, COL_X0 + col * COL_W - 6, y + ROW_H - 1);

      if (patRow < 0 || patRow >= ROWS_PER_PATTERN)
        continue;

      char rowStr[4];
      snprintf(rowStr, sizeof(rowStr), "%02X", patRow);
      cv->setBrushColor(ink(bg));
      cv->setPenColor(ink(isCenter ? Ink::White : ((patRow % 4 == 0) ? Ink::Yellow : Ink::AmigaGray)));
      cv->drawText(&fabgl::FONT_8x14, 8, y + 1, rowStr);

      for (int col = 0; col < 4; ++col) {
        int ch = m_chOffset + col;
        if (ch >= m_engine.song().numChannels)
          continue;

        ModCell c = m_engine.cell(m_pattern, patRow, ch);
        int x     = COL_X0 + col * COL_W + 10;
        bool muted = m_engine.channelMute(ch);

        // Edit cursor frame
        if (isCenter && m_editMode && ch == m_cursorCh) {
          cv->setPenColor(ink(Ink::Orange));
          cv->drawRectangle(COL_X0 + col * COL_W - 2, y + 1, COL_X0 + (col + 1) * COL_W - 10, y + ROW_H - 2);
        }

        char noteTxt[4];
        periodToNoteName(c.period, noteTxt);
        cv->setPenColor(ink(muted ? Ink::DarkGray : (c.period ? Ink::White : Ink::AmigaGray)));
        cv->drawText(&fabgl::FONT_8x14, x, y + 1, noteTxt);

        char smpTxt[4];
        if (c.sample > 0)
          snprintf(smpTxt, sizeof(smpTxt), "%02X", c.sample);
        else
          strcpy(smpTxt, "--");
        cv->setPenColor(ink(muted ? Ink::DarkGray : (c.sample ? Ink::Yellow : Ink::DarkGray)));
        cv->drawText(&fabgl::FONT_8x14, x + 32, y + 1, smpTxt);

        char efxTxt[4];
        if (c.effect || c.param)
          snprintf(efxTxt, sizeof(efxTxt), "%X%02X", c.effect & 0xF, c.param);
        else
          strcpy(efxTxt, "---");
        cv->setPenColor(ink(muted ? Ink::DarkGray : ((c.effect || c.param) ? Ink::Green : Ink::DarkGray)));
        cv->drawText(&fabgl::FONT_8x14, x + 56, y + 1, efxTxt);
      }
    }

    int tailY = HEADER_H + VISIBLE_ROWS * ROW_H;
    if (tailY < h) {
      cv->setBrushColor(ink(Ink::Black));
      cv->fillRectangle(0, tailY, w - 1, h - 1);
    }
  }

  ModEngine & m_engine;
  int         m_pattern  = 0;
  int         m_row      = 0;
  int         m_cursorCh = 0;
  bool        m_editMode = false;
  int         m_chOffset = 0;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Main ProTracker Frame

class TrackerFrame : public fabgl::uiFrame {
public:
  TrackerFrame(fabgl::uiWindow * parent, ModEngine & engine)
    : uiFrame(parent, "", Point(0, 0), parent->clientSize()), m_engine(engine)
  {
    frameProps().resizeable        = false;
    frameProps().moveable          = false;
    frameProps().hasCloseButton    = false;
    frameProps().hasMaximizeButton = false;
    frameProps().hasMinimizeButton = false;
    frameStyle().backgroundColor   = ink(Ink::AmigaGray);
    windowStyle().borderSize       = 0;

    onPaint   = [&]() { paintDeck(); };
    onTimer   = [&](fabgl::uiTimerHandle) { update(); };
    onKeyDown = [&](fabgl::uiKeyEventInfo const & k) { handleKeyDown(k); };

    createDeck();
    createScopesAndPattern();
    refreshAllUI();
  }

private:
  static constexpr int DECK_H   = 108;
  static constexpr int SCOPES_Y = 110;
  static constexpr int SCOPES_H = 68;
  static constexpr int PAT_Y    = 180;
  static constexpr int PAT_H    = 276;
  static constexpr int STAT_Y   = 458;
  static constexpr int STAT_H   = 22;

  static const char * baseName(const char * path)
  {
    const char * s = strrchr(path, '/');
    return s ? s + 1 : path;
  }

  void paintDeck()
  {
    Canvas * cv = canvas();
    drawBevelBox(cv, 0, 0, size().width, DECK_H, Ink::AmigaGray, true);
    drawBevelBox(cv, 0, STAT_Y, size().width, STAT_H, Ink::AmigaGray, true);

    cv->setBrushColor(ink(Ink::AmigaGray));
    cv->setPenColor(ink(Ink::Black));
    cv->drawText(&fabgl::FONT_6x8, 12, 8,  "POS");
    cv->drawText(&fabgl::FONT_6x8, 108, 8, "PAT");
    cv->drawText(&fabgl::FONT_6x8, 204, 8, "BPM");
    cv->drawText(&fabgl::FONT_6x8, 300, 8, "SPD");

    cv->drawText(&fabgl::FONT_6x8, 12, 36, "SMP");
    cv->drawText(&fabgl::FONT_6x8, 424, 36, "OCT");
    cv->drawText(&fabgl::FONT_6x8, 520, 36, "STP");

    cv->drawText(&fabgl::FONT_6x8, 12, 64, "SONG");
  }

  fabgl::uiButton * makeBtn(const char * text, int x, int y, int w, int h, std::function<void()> cb)
  {
    auto * b = new fabgl::uiButton(this, text, Point(x, y), Size(w, h), fabgl::uiButtonKind::Button, true, STYLE_BUTTON);
    b->onClick = cb;
    return b;
  }

  fabgl::uiStepper * makeStep(int x, int y, int w, int h, std::function<void(int)> cb)
  {
    auto * s = new fabgl::uiStepper(this, Point(x, y), Size(w, h), true, STYLE_STEPPER);
    s->onStep = cb;
    return s;
  }

  void createDeck()
  {
    // Row 1: POS, PAT, BPM, SPD + Transport buttons
    m_posStep = makeStep(36,  4, 64, 18, [&](int d) { stepOrder(d); });
    m_patStep = makeStep(132, 4, 64, 18, [&](int d) { stepPattern(d); });
    m_bpmStep = makeStep(228, 4, 64, 18, [&](int d) { m_engine.setBPM(m_engine.bpm() + d * 5); updateHeaderValues(); });
    m_spdStep = makeStep(324, 4, 64, 18, [&](int d) { m_engine.setSpeed(m_engine.speed() + d); updateHeaderValues(); });

    m_playBtn = makeBtn("PLAY", 404, 4, 54, 18, [&]() { startSong(); });
    m_patBtn  = makeBtn("PAT",  462, 4, 54, 18, [&]() { startPattern(); });
    m_stopBtn = makeBtn("STOP", 520, 4, 54, 18, [&]() { stopPlayback(); });
    m_editBtn = makeBtn("EDIT", 578, 4, 54, 18, [&]() { toggleEdit(); });

    // Row 2: Sample selector + Sample info + OCT + Edit Step
    m_smpStep = makeStep(36, 32, 64, 18, [&](int d) { stepSample(d); });
    m_smpInfo = new fabgl::uiLabel(this, "", Point(106, 32), Size(308, 18), true, STYLE_READOUT);
    m_octStep = makeStep(448, 32, 64, 18, [&](int d) {
      m_octave = (m_octave + d - 1 + 3) % 3 + 1;
      updateHeaderValues();
    });
    m_stpStep = makeStep(544, 32, 64, 18, [&](int d) {
      int v = m_editStep + d;
      m_editStep = (v < 0) ? 8 : (v > 8 ? 0 : v);
      updateHeaderValues();
    });

    // Row 3: Song title + Disk/Filter/Interpolation/Channel buttons
    m_songLabel = new fabgl::uiLabel(this, "", Point(42, 60), Size(242, 18), true, STYLE_READOUT);
    makeBtn("LOAD", 290, 60, 46, 18, [&]() { loadDialog(); });
    makeBtn("SAVE", 340, 60, 46, 18, [&]() { saveDialog(); });
    makeBtn("DEMO", 390, 60, 46, 18, [&]() { loadBuiltInDemo(); });
    m_ledBtn = makeBtn("LED:OFF", 440, 60, 62, 18, [&]() {
      m_engine.setLedFilter(!m_engine.ledFilter());
      updateTransportButtons();
    });
    m_hqBtn = makeBtn("CUBIC", 506, 60, 56, 18, [&]() {
      m_engine.setCubicInterp(!m_engine.cubicInterp());
      updateTransportButtons();
      updateHeaderValues();
    });
    m_chPageBtn = makeBtn("CH 1-4", 566, 60, 66, 18, [&]() { toggleChannelPage(); });

    // Row 4: Compact ProTracker badge / memory readout
    m_memLabel = new fabgl::uiLabel(this, "", Point(12, 84), Size(620, 18), true, STYLE_READOUT);

    // Bottom status bar readout
    m_statusLabel = new fabgl::uiLabel(this, "", Point(6, STAT_Y + 3), Size(628, 16), true, STYLE_READOUT);
  }

  void createScopesAndPattern()
  {
    m_scopes = new ScopesWidget(this, Point(0, SCOPES_Y), Size(size().width, SCOPES_H), m_engine);
    m_scopes->onMuteChanged = [&]() {
      if (m_patternWidget)
        m_patternWidget->forceRefresh();
    };

    m_patternWidget = new PatternWidget(this, Point(0, PAT_Y), Size(size().width, PAT_H), m_engine);
    m_patternWidget->onCellSelect = [&](int row, int ch) {
      if (!m_engine.playing())
        m_editRow = row;
      m_cursorCh = ch;
      syncPatternView();
    };
    m_patternWidget->onScrollRow = [&](int delta) {
      if (!m_engine.playing()) {
        m_editRow = (m_editRow + delta + ROWS_PER_PATTERN) % ROWS_PER_PATTERN;
        syncPatternView();
      }
    };
  }

  void startSong()
  {
    m_engine.playSong(m_viewOrder, 0);
    updateTransportButtons();
  }

  void startPattern()
  {
    m_engine.playPattern(m_viewPat, 0);
    updateTransportButtons();
  }

  void stopPlayback()
  {
    if (m_engine.playing()) {
      m_viewOrder = m_engine.orderPos();
      m_viewPat   = m_engine.currentPattern();
      m_editRow   = m_engine.currentRow();
    }
    m_engine.stop();
    updateTransportButtons();
    updateHeaderValues();
    syncPatternView();
  }

  void toggleEdit()
  {
    m_editMode = !m_editMode;
    updateTransportButtons();
    syncPatternView();
  }

  void toggleChannelPage()
  {
    if (m_engine.song().numChannels <= 4)
      m_chOffset = 0;
    else
      m_chOffset = (m_chOffset == 0) ? 4 : 0;
    m_cursorCh = m_chOffset;
    if (m_scopes)
      m_scopes->setChannelOffset(m_chOffset);
    updateTransportButtons();
    syncPatternView();
  }

  void stepOrder(int delta)
  {
    int len = m_engine.song().songLength;
    if (len < 1)
      len = 1;
    m_viewOrder = (m_viewOrder + delta + len) % len;
    uint8_t pat = m_engine.song().order[m_viewOrder];
    if (pat < m_engine.song().numPatterns)
      m_viewPat = pat;
    if (m_engine.playing())
      m_engine.playSong(m_viewOrder, 0);
    updateHeaderValues();
    syncPatternView();
  }

  void stepPattern(int delta)
  {
    int np = m_engine.song().numPatterns;
    if (np < 1)
      np = 1;
    m_viewPat = (m_viewPat + delta + np) % np;
    if (m_engine.playing() && m_engine.patternLoopMode())
      m_engine.playPattern(m_viewPat, 0);
    updateHeaderValues();
    syncPatternView();
  }

  void stepSample(int delta)
  {
    m_sample = (m_sample - 1 + delta + MAX_SAMPLES) % MAX_SAMPLES + 1;
    updateSampleReadout();
  }

  void updateTransportButtons()
  {
    bool pl  = m_engine.playing();
    bool pat = pl && m_engine.patternLoopMode();

    auto setBtnColor = [](fabgl::uiButton * b, Ink bg, Ink fg) {
      b->buttonStyle().backgroundColor = ink(bg);
      b->buttonStyle().textColor       = ink(fg);
      b->repaint();
    };

    setBtnColor(m_playBtn, (pl && !pat) ? Ink::Green : Ink::AmigaGray, Ink::Black);
    setBtnColor(m_patBtn,  pat ? Ink::Green : Ink::AmigaGray, Ink::Black);
    setBtnColor(m_stopBtn, !pl ? Ink::Cyan : Ink::AmigaGray, Ink::Black);
    setBtnColor(m_editBtn, m_editMode ? Ink::Orange : Ink::AmigaGray, Ink::Black);

    m_ledBtn->setText(m_engine.ledFilter() ? "LED:ON" : "LED:OFF");
    setBtnColor(m_ledBtn, m_engine.ledFilter() ? Ink::Red : Ink::AmigaGray,
                m_engine.ledFilter() ? Ink::White : Ink::Black);

    m_hqBtn->setText(m_engine.cubicInterp() ? "CUBIC" : "LIN");
    setBtnColor(m_hqBtn, m_engine.cubicInterp() ? Ink::Green : Ink::AmigaGray, Ink::Black);

    char chTxt[16];
    snprintf(chTxt, sizeof(chTxt), m_chOffset == 0 ? "CH 1-4" : "CH 5-8");
    m_chPageBtn->setText(chTxt);
  }

  void updateSampleReadout()
  {
    char buf[16];
    snprintf(buf, sizeof(buf), "%02X", m_sample);
    m_smpStep->setText(buf);

    ModSample const & s = m_engine.song().samples[m_sample - 1];
    char info[64];
    snprintf(info, sizeof(info), "%02X:%-14.14s L:%-5lu V:%02u %s",
             m_sample,
             s.name[0] ? s.name : "<empty>",
             (unsigned long) s.length,
             s.volume,
             (s.repeatLen > 2) ? "LOOP" : "1SHT");
    m_smpInfo->setText(info);
  }

  void updateHeaderValues()
  {
    int ord = m_engine.playing() ? m_engine.orderPos() : m_viewOrder;
    int pat = m_engine.playing() ? m_engine.currentPattern() : m_viewPat;

    char buf[24];
    snprintf(buf, sizeof(buf), "%02d/%02d", ord + 1, m_engine.song().songLength);
    m_posStep->setText(buf);

    snprintf(buf, sizeof(buf), "%02d/%02d", pat, m_engine.song().numPatterns);
    m_patStep->setText(buf);

    snprintf(buf, sizeof(buf), "%3d", m_engine.bpm());
    m_bpmStep->setText(buf);

    snprintf(buf, sizeof(buf), "%02d", m_engine.speed());
    m_spdStep->setText(buf);

    snprintf(buf, sizeof(buf), "OCT %d", m_octave);
    m_octStep->setText(buf);

    snprintf(buf, sizeof(buf), "STP %d", m_editStep);
    m_stpStep->setText(buf);

    char titleBuf[40];
    snprintf(titleBuf, sizeof(titleBuf), " %-20.20s [%dCH]",
             m_engine.song().title[0] ? m_engine.song().title : "UNTITLED",
             m_engine.song().numChannels);
    m_songLabel->setText(titleBuf);

    char memBuf[120];
    snprintf(memBuf, sizeof(memBuf),
             " ProTracker | %s %lu/%lu KB | %d Hz DAC-16x | %s | File:%.18s",
             m_engine.arenaInPSRAM() ? "PSRAM" : "DRAM",
             (unsigned long) (m_engine.arenaUsed() / 1024),
             (unsigned long) (m_engine.arenaSize() / 1024),
             DEFAULT_RATE,
             m_engine.cubicInterp() ? "CUBIC" : "LINEAR",
             m_currentFile[0] ? baseName(m_currentFile) : "<built-in demo>");
    m_memLabel->setText(memBuf);

    char statBuf[128];
    snprintf(statBuf, sizeof(statBuf),
             " %s | CH%d | Z..M/Q..U=Play Space=Edit Enter=Play Esc=Stop F1-F4=Oct/Smp F5-F8=Mute F9=LED F10=Load F11=HQ",
             m_engine.playing() ? "PLAYING" : (m_editMode ? "EDITING" : "STOPPED"),
             m_cursorCh + 1);
    m_statusLabel->setText(statBuf);
  }

  void syncPatternView()
  {
    int pat = m_engine.playing() ? m_engine.currentPattern() : m_viewPat;
    int row = m_engine.playing() ? m_engine.currentRow() : m_editRow;
    m_patternWidget->setState(pat, row, m_cursorCh, m_editMode, m_chOffset);
  }

  void refreshAllUI()
  {
    m_viewOrder = m_engine.orderPos();
    m_viewPat   = m_engine.currentPattern();
    m_editRow   = m_engine.currentRow();
    m_chOffset  = 0;
    if (m_cursorCh >= m_engine.song().numChannels)
      m_cursorCh = 0;
    if (m_scopes) {
      m_scopes->setChannelOffset(0);
      m_scopes->markChromeDirty();
      m_scopes->prepareLiveFrame(canvas());
      m_scopes->repaint();
    }
    updateTransportButtons();
    updateSampleReadout();
    updateHeaderValues();
    m_patternWidget->forceRefresh();
  }

  void loadBuiltInDemo()
  {
    loadDemoMod(m_engine);
    m_currentFile[0] = '\0';
    refreshAllUI();
  }

  bool mountSD(bool showError)
  {
    if (!m_sdMounted)
      m_sdMounted = fabgl::FileBrowser::mountSDCard(false, "/sdcard", 8);
    if (!m_sdMounted && showError)
      app()->messageBox("MICRO SD", "SD card not found", "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Error);
    return m_sdMounted;
  }

  static bool isModFile(const char * name)
  {
    if (!name)
      return false;
    int len = strlen(name);
    if (len > 4 && strcasecmp(name + len - 4, ".mod") == 0)
      return true;
    if (strncasecmp(name, "mod.", 4) == 0)
      return true;
    return false;
  }

  void loadDialog()
  {
    if (!mountSD(true))
      return;

    bool wasPlaying = m_engine.playing();
    if (wasPlaying)
      stopPlayback();

    static constexpr int W = 400, H = 290;
    auto * dlg = new fabgl::uiFrame(app()->rootWindow(), "LOAD PROTRACKER .MOD",
                                    Point((640 - W) / 2, (480 - H) / 2), Size(W, H), false, STYLE_DIALOG);
    dlg->frameProps().resizeable        = false;
    dlg->frameProps().hasMaximizeButton = false;
    dlg->frameProps().hasMinimizeButton = false;

    auto * browser = new fabgl::uiFileBrowser(dlg, Point(10, 26), Size(W - 20, H - 68), true, STYLE_LIST);
    const char * startDir = "/sdcard";
    struct stat st;
    if (m_lastDir[0])
      startDir = m_lastDir;
    else if (stat("/sdcard/mods", &st) == 0 && S_ISDIR(st.st_mode))
      startDir = "/sdcard/mods";
    browser->setDirectory(startDir);

    auto * loadBtn   = new fabgl::uiButton(dlg, "LOAD", Point(10, H - 32), Size(86, 22), fabgl::uiButtonKind::Button, true, STYLE_BUTTON);
    auto * cancelBtn = new fabgl::uiButton(dlg, "CANCEL", Point(W - 96, H - 32), Size(86, 22), fabgl::uiButtonKind::Button, true, STYLE_BUTTON);
    loadBtn->onClick   = [=]() { dlg->exitModal(1); };
    cancelBtn->onClick = [=]() { dlg->exitModal(0); };
    browser->onDblClick = [=]() {
      if (!browser->isDirectory())
        dlg->exitModal(1);
    };

    app()->setFocusedWindow(browser);
    int res = app()->showModalWindow(dlg);

    char dir[128];
    strlcpy(dir, browser->directory(), sizeof(dir));
    char file[256] = {};
    if (browser->filename() && !browser->isDirectory())
      snprintf(file, sizeof(file), "%s/%s", dir, browser->filename());
    strlcpy(m_lastDir, dir, sizeof(m_lastDir));
    app()->destroyWindow(dlg);
    app()->setFocusedWindow(this);

    if (res == 1 && file[0]) {
      if (!isModFile(baseName(file))) {
        app()->messageBox("LOAD MOD", "Select a .mod file", "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Warning);
        return;
      }
      if (!m_engine.loadFromFile(file)) {
        loadDemoMod(m_engine);
        m_currentFile[0] = '\0';
        refreshAllUI();
        app()->messageBox("LOAD MOD", "Invalid, unsupported, or oversized .MOD file", "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Error);
      } else {
        strlcpy(m_currentFile, file, sizeof(m_currentFile));
        refreshAllUI();
      }
    }
  }

  void saveDialog()
  {
    if (!mountSD(true))
      return;

    char fname[32] = "song.mod";
    if (m_currentFile[0])
      strlcpy(fname, baseName(m_currentFile), sizeof(fname));
    else if (m_engine.song().title[0]) {
      int j = 0;
      for (int i = 0; m_engine.song().title[i] && j < 20; ++i) {
        char ch = m_engine.song().title[i];
        fname[j++] = (isalnum((unsigned char) ch) || ch == '_' || ch == '-') ? tolower((unsigned char) ch) : '_';
      }
      fname[j] = '\0';
      strlcat(fname, ".mod", sizeof(fname));
    }

    if (app()->inputBox("SAVE .MOD TO /sdcard/mods/", "Filename:", fname, sizeof(fname) - 1, "Save", "Cancel") != fabgl::uiMessageBoxResult::Button1) {
      app()->setFocusedWindow(this);
      return;
    }
    app()->setFocusedWindow(this);

    if (!fname[0])
      return;
    if (!isModFile(fname))
      strlcat(fname, ".mod", sizeof(fname));

    struct stat st;
    if (stat("/sdcard/mods", &st) != 0)
      mkdir("/sdcard/mods", 0775);

    char path[96];
    snprintf(path, sizeof(path), "/sdcard/mods/%s", fname);
    if (m_engine.saveToFile(path)) {
      strlcpy(m_currentFile, path, sizeof(m_currentFile));
      updateHeaderValues();
      app()->messageBox("SAVE MOD", "Module saved to /sdcard/mods/", "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Info);
    } else {
      app()->messageBox("SAVE MOD", "Failed to write .MOD file", "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Error);
    }
  }

  static int keyToNoteOffset(fabgl::VirtualKey vk)
  {
    // Lower octave (C..B): Z S X D C V G B H N J M
    // Upper octave (C..E): Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P
    switch (vk) {
      case fabgl::VK_z: case fabgl::VK_Z: return 0;
      case fabgl::VK_s: case fabgl::VK_S: return 1;
      case fabgl::VK_x: case fabgl::VK_X: return 2;
      case fabgl::VK_d: case fabgl::VK_D: return 3;
      case fabgl::VK_c: case fabgl::VK_C: return 4;
      case fabgl::VK_v: case fabgl::VK_V: return 5;
      case fabgl::VK_g: case fabgl::VK_G: return 6;
      case fabgl::VK_b: case fabgl::VK_B: return 7;
      case fabgl::VK_h: case fabgl::VK_H: return 8;
      case fabgl::VK_n: case fabgl::VK_N: return 9;
      case fabgl::VK_j: case fabgl::VK_J: return 10;
      case fabgl::VK_m: case fabgl::VK_M: return 11;

      case fabgl::VK_q: case fabgl::VK_Q: return 12;
      case fabgl::VK_2:                   return 13;
      case fabgl::VK_w: case fabgl::VK_W: return 14;
      case fabgl::VK_3:                   return 15;
      case fabgl::VK_e: case fabgl::VK_E: return 16;
      case fabgl::VK_r: case fabgl::VK_R: return 17;
      case fabgl::VK_5:                   return 18;
      case fabgl::VK_t: case fabgl::VK_T: return 19;
      case fabgl::VK_6:                   return 20;
      case fabgl::VK_y: case fabgl::VK_Y: return 21;
      case fabgl::VK_7:                   return 22;
      case fabgl::VK_u: case fabgl::VK_U: return 23;
      case fabgl::VK_i: case fabgl::VK_I: return 24;
      default: return -1;
    }
  }

  void handleKeyDown(fabgl::uiKeyEventInfo const & key)
  {
    switch (key.VK) {
      case fabgl::VK_SPACE:
        if (m_engine.playing())
          stopPlayback();
        else
          toggleEdit();
        return;

      case fabgl::VK_RETURN:
      case fabgl::VK_KP_ENTER:
        if (key.SHIFT || key.CTRL)
          startPattern();
        else
          startSong();
        return;

      case fabgl::VK_ESCAPE:
        stopPlayback();
        return;

      case fabgl::VK_UP:
        if (!m_engine.playing()) {
          m_editRow = (m_editRow - 1 + ROWS_PER_PATTERN) % ROWS_PER_PATTERN;
          syncPatternView();
        }
        return;

      case fabgl::VK_DOWN:
        if (!m_engine.playing()) {
          m_editRow = (m_editRow + 1) % ROWS_PER_PATTERN;
          syncPatternView();
        }
        return;

      case fabgl::VK_PAGEUP:
        if (!m_engine.playing()) {
          m_editRow = (m_editRow - 16 + ROWS_PER_PATTERN) % ROWS_PER_PATTERN;
          syncPatternView();
        }
        return;

      case fabgl::VK_PAGEDOWN:
        if (!m_engine.playing()) {
          m_editRow = (m_editRow + 16) % ROWS_PER_PATTERN;
          syncPatternView();
        }
        return;

      case fabgl::VK_LEFT:
      case fabgl::VK_RIGHT:
      case fabgl::VK_TAB: {
        int dir = (key.VK == fabgl::VK_LEFT) ? -1 : 1;
        int nch = m_engine.song().numChannels;
        m_cursorCh = (m_cursorCh + dir + nch) % nch;
        int targetOff = (m_cursorCh >= 4) ? 4 : 0;
        if (targetOff != m_chOffset) {
          m_chOffset = targetOff;
          m_scopes->setChannelOffset(m_chOffset);
          updateTransportButtons();
        }
        updateHeaderValues();
        syncPatternView();
        return;
      }

      case fabgl::VK_DELETE:
      case fabgl::VK_BACKSPACE:
        if (m_editMode && !m_engine.playing()) {
          ModCell empty{};
          m_engine.setCell(m_viewPat, m_editRow, m_cursorCh, empty);
          m_editRow = (m_editRow + m_editStep) % ROWS_PER_PATTERN;
          m_patternWidget->forceRefresh();
        }
        return;

      case fabgl::VK_F1:
        m_octave = (m_octave > 1) ? m_octave - 1 : 3;
        updateHeaderValues();
        return;

      case fabgl::VK_F2:
        m_octave = (m_octave < 3) ? m_octave + 1 : 1;
        updateHeaderValues();
        return;

      case fabgl::VK_F3:
        stepSample(-1);
        return;

      case fabgl::VK_F4:
        stepSample(1);
        return;

      case fabgl::VK_F5:
      case fabgl::VK_F6:
      case fabgl::VK_F7:
      case fabgl::VK_F8: {
        int ch = m_chOffset + (int) (key.VK - fabgl::VK_F5);
        if (ch < m_engine.song().numChannels) {
          m_engine.setChannelMute(ch, !m_engine.channelMute(ch));
          m_scopes->markChromeDirty();
          m_scopes->prepareLiveFrame(canvas());
          m_scopes->repaint();
          m_patternWidget->forceRefresh();
        }
        return;
      }

      case fabgl::VK_F9:
        m_engine.setLedFilter(!m_engine.ledFilter());
        updateTransportButtons();
        return;

      case fabgl::VK_F10:
        loadDialog();
        return;

      case fabgl::VK_F11:
        m_engine.setCubicInterp(!m_engine.cubicInterp());
        updateTransportButtons();
        updateHeaderValues();
        return;

      default:
        break;
    }

    int offset = keyToNoteOffset(key.VK);
    if (offset >= 0) {
      int noteIdx = (m_octave - 1) * 12 + offset;
      if (noteIdx > 35)
        noteIdx = 35;

      m_engine.triggerLiveNote(m_cursorCh, noteIdx, m_sample);

      if (m_editMode && !m_engine.playing()) {
        ModCell c = m_engine.cell(m_viewPat, m_editRow, m_cursorCh);
        c.period  = noteIndexToPeriod(noteIdx, 0);
        c.sample  = (uint8_t) m_sample;
        m_engine.setCell(m_viewPat, m_editRow, m_cursorCh, c);
        m_editRow = (m_editRow + m_editStep) % ROWS_PER_PATTERN;
        syncPatternView();
        m_patternWidget->forceRefresh();
      }
    }
  }

  void update()
  {
    bool playing = m_engine.playing();
    if (playing) {
      int ord = m_engine.orderPos();
      int pat = m_engine.currentPattern();
      int row = m_engine.currentRow();
      int bpm = m_engine.bpm();
      int spd = m_engine.speed();
      if (ord != m_lastOrd || pat != m_lastPat || row != m_lastRow) {
        m_lastRow = row;
        m_patternWidget->setState(pat, row, m_cursorCh, m_editMode, m_chOffset);
      }
      if (ord != m_lastOrd || pat != m_lastPat || bpm != m_lastBpm || spd != m_lastSpd) {
        m_lastOrd = ord;
        m_lastPat = pat;
        m_lastBpm = bpm;
        m_lastSpd = spd;
        updateHeaderValues();
      }
      m_scopes->prepareLiveFrame(canvas());
      m_scopes->repaintLive();
    } else if (m_wasPlaying) {
      updateTransportButtons();
      updateHeaderValues();
      m_scopes->prepareLiveFrame(canvas());
      m_scopes->repaintLive();
    } else {
      // Refresh scopes slowly when idle/live-jamming if any VU is active
      bool anyActive = false;
      for (int c = 0; c < m_engine.song().numChannels; ++c)
        anyActive |= m_engine.channelVU(c) > 0;
      if (anyActive || m_hadLiveAudio) {
        m_scopes->prepareLiveFrame(canvas());
        m_scopes->repaintLive();
        m_hadLiveAudio = anyActive;
      }
    }
    m_wasPlaying = playing;
  }

  ModEngine &      m_engine;
  ScopesWidget *   m_scopes        = nullptr;
  PatternWidget *  m_patternWidget = nullptr;

  fabgl::uiStepper * m_posStep   = nullptr;
  fabgl::uiStepper * m_patStep   = nullptr;
  fabgl::uiStepper * m_bpmStep   = nullptr;
  fabgl::uiStepper * m_spdStep   = nullptr;
  fabgl::uiStepper * m_smpStep   = nullptr;
  fabgl::uiStepper * m_octStep   = nullptr;
  fabgl::uiStepper * m_stpStep   = nullptr;

  fabgl::uiButton *  m_playBtn   = nullptr;
  fabgl::uiButton *  m_patBtn    = nullptr;
  fabgl::uiButton *  m_stopBtn   = nullptr;
  fabgl::uiButton *  m_editBtn   = nullptr;
  fabgl::uiButton *  m_ledBtn    = nullptr;
  fabgl::uiButton *  m_hqBtn     = nullptr;
  fabgl::uiButton *  m_chPageBtn = nullptr;

  fabgl::uiLabel *   m_smpInfo     = nullptr;
  fabgl::uiLabel *   m_songLabel   = nullptr;
  fabgl::uiLabel *   m_memLabel    = nullptr;
  fabgl::uiLabel *   m_statusLabel = nullptr;

  int  m_viewOrder    = 0;
  int  m_viewPat      = 0;
  int  m_editRow      = 0;
  int  m_cursorCh     = 0;
  int  m_chOffset     = 0;
  int  m_sample       = 1;
  int  m_octave       = 2;
  int  m_editStep     = 1;
  bool m_editMode     = false;
  bool m_sdMounted    = false;
  bool m_wasPlaying   = false;
  bool m_hadLiveAudio = false;
  int  m_lastOrd      = -1;
  int  m_lastPat      = -1;
  int  m_lastRow      = -1;
  int  m_lastBpm      = -1;
  int  m_lastSpd      = -1;

  char m_lastDir[128]     = "";
  char m_currentFile[256] = "";
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Application

void TrackerApp::init()
{
  setStyle(&trackerStyle);
  appProps().holdDrawingWhilePainting = true;

  auto & dlg = appProps().dialogStyleClasses;
  dlg.frame    = STYLE_DIALOG;
  dlg.label    = STYLE_DIALOG_LABEL;
  dlg.button   = STYLE_BUTTON;
  dlg.textEdit = STYLE_EDIT;

  auto * frame = new TrackerFrame(rootWindow(), m_engine);
  showWindow(frame, true);
  setActiveWindow(frame);
  setFocusedWindow(frame);

  setTimer(frame, 33);  // ~30 Hz scopes & playhead updates
}

} // namespace modtracker
