#include "tracker_ui.h"

#include <ctype.h>
#include <functional>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_system.h"

#include "demo_mod.h"

namespace modtracker {

static constexpr char PREFS_NS[] = "modtrk";

////////////////////////////////////////////////////////////////////////////////////////////////////
// Drawing Helpers

static void drawStyledBevel(Canvas * cv, int x, int y, int w, int h,
                            Ink fill, BevelStyle bevel, bool raised = true, bool fillRect = true)
{
  if (fillRect) {
    cv->setBrushColor(ink(fill));
    cv->fillRectangle(x, y, x + w - 1, y + h - 1);
  }
  if (bevel == BevelStyle::Flat) {
    cv->setPenColor(ink(raised ? Ink::BevelLight : Ink::BevelDark));
    cv->drawRectangle(x, y, x + w - 1, y + h - 1);
    return;
  }

  Ink tl = raised ? Ink::BevelLight : Ink::BevelDark;
  Ink br = raised ? Ink::BevelDark : Ink::BevelLight;
  cv->setPenColor(ink(tl));
  cv->drawLine(x, y, x + w - 1, y);
  cv->drawLine(x, y, x, y + h - 1);
  cv->setPenColor(ink(br));
  cv->drawLine(x, y + h - 1, x + w - 1, y + h - 1);
  cv->drawLine(x + w - 1, y, x + w - 1, y + h - 1);

  if (bevel == BevelStyle::Double && w > 4 && h > 4) {
    cv->setPenColor(ink(raised ? Ink::BevelDark : Ink::BevelLight));
    cv->drawRectangle(x + 1, y + 1, x + w - 2, y + h - 2);
  }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Styles (all colors reference the 16 semantic Ink slots, so palette swaps apply everywhere)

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
        b->windowStyle().borderColor        = ink(Ink::BevelDark);
        b->windowStyle().activeBorderColor  = ink(Ink::BevelDark);
        b->windowStyle().focusedBorderColor = ink(Ink::Accent);
        b->windowStyle().borderSize         = 1;
        auto & s = b->buttonStyle();
        s.backgroundColor          = ink(Ink::PanelBg);
        s.mouseOverBackgroundColor = ink(Ink::BevelLight);
        s.mouseDownBackgroundColor = ink(Ink::CursorBar);
        s.downBackgroundColor      = ink(Ink::CursorBar);
        s.textColor                = ink(Ink::PanelText);
        s.mouseOverTextColor       = ink(Ink::Black);
        s.downTextColor            = ink(Ink::White);
        s.textFont                 = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_STEPPER: {
        auto * st = (fabgl::uiStepper *) object;
        st->windowStyle().borderColor       = ink(Ink::BevelDark);
        st->windowStyle().activeBorderColor = ink(Ink::BevelDark);
        st->windowStyle().borderSize        = 1;
        auto & s = st->stepperStyle();
        s.backgroundColor                = ink(Ink::Black);
        s.buttonBackgroundColor          = ink(Ink::PanelBg);
        s.mouseDownButtonBackgroundColor = ink(Ink::CursorBar);
        s.buttonBorderColor              = ink(Ink::BevelDark);
        s.arrowColor                     = ink(Ink::PanelText);
        s.mouseDownArrowColor            = ink(Ink::White);
        s.textFont                       = &fabgl::FONT_6x8;
        s.textColor                      = ink(Ink::Accent);
        break;
      }

      case STYLE_PANEL_LABEL: {
        auto & s = ((fabgl::uiStaticLabel *) object)->labelStyle();
        s.backgroundColor = ink(Ink::PanelBg);
        s.textColor       = ink(Ink::PanelText);
        s.textFont        = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_READOUT: {
        auto * lbl = (fabgl::uiLabel *) object;
        lbl->windowStyle().borderColor       = ink(Ink::BevelDark);
        lbl->windowStyle().activeBorderColor = ink(Ink::BevelDark);
        lbl->windowStyle().borderSize        = 1;
        auto & s = lbl->labelStyle();
        s.backgroundColor = ink(Ink::Black);
        s.textColor       = ink(Ink::Sample);
        s.textFont        = &fabgl::FONT_6x8;
        break;
      }

      case STYLE_DIALOG: {
        auto * f = (fabgl::uiFrame *) object;
        f->windowStyle().borderColor        = ink(Ink::Accent);
        f->windowStyle().activeBorderColor  = ink(Ink::Accent);
        f->windowStyle().focusedBorderColor = ink(Ink::Accent);
        f->windowStyle().borderSize         = 1;
        auto & s = f->frameStyle();
        s.backgroundColor            = ink(Ink::PanelBg);
        s.titleBackgroundColor       = ink(Ink::HeaderBg);
        s.activeTitleBackgroundColor = ink(Ink::HeaderBg);
        s.titleColor                 = ink(Ink::White);
        s.activeTitleColor           = ink(Ink::White);
        s.titleFont                  = &fabgl::FONT_std_12;
        break;
      }

      case STYLE_DIALOG_LABEL: {
        auto & s = ((fabgl::uiStaticLabel *) object)->labelStyle();
        s.backgroundColor = ink(Ink::PanelBg);
        s.textColor       = ink(Ink::PanelText);
        s.textFont        = &fabgl::FONT_std_12;
        break;
      }

      case STYLE_EDIT: {
        auto * ed = (fabgl::uiTextEdit *) object;
        ed->windowStyle().borderColor        = ink(Ink::BevelDark);
        ed->windowStyle().activeBorderColor  = ink(Ink::BevelDark);
        ed->windowStyle().focusedBorderColor = ink(Ink::EditCursor);
        ed->windowStyle().borderSize         = 1;
        auto & s = ed->textEditStyle();
        s.backgroundColor          = ink(Ink::Black);
        s.mouseOverBackgroundColor = ink(Ink::Black);
        s.focusedBackgroundColor   = ink(Ink::Black);
        s.textColor                = ink(Ink::Sample);
        s.textFont                 = &fabgl::FONT_std_14;
        break;
      }

      case STYLE_LIST: {
        auto * list = (fabgl::uiCustomListBox *) object;
        list->windowStyle().borderColor        = ink(Ink::BevelDark);
        list->windowStyle().activeBorderColor  = ink(Ink::BevelDark);
        list->windowStyle().focusedBorderColor = ink(Ink::EditCursor);
        list->windowStyle().borderSize         = 1;
        auto & sc = list->scrollableControlStyle();
        sc.scrollBarBackgroundColor          = ink(Ink::Black);
        sc.scrollBarForegroundColor          = ink(Ink::BevelDark);
        sc.mouseOverScrollBarForegroundColor = ink(Ink::BevelLight);
        auto & s = list->listBoxStyle();
        s.backgroundColor                = ink(Ink::Black);
        s.focusedBackgroundColor         = ink(Ink::Black);
        s.selectedBackgroundColor        = ink(Ink::CursorBar);
        s.focusedSelectedBackgroundColor = ink(Ink::CursorBar);
        s.textColor                      = ink(Ink::White);
        s.selectedTextColor              = ink(Ink::Sample);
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
// Skin-Aware Flicker-Free Oscilloscope + VU Widget (offscreen native bitmaps)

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

  void setSkin(int index)
  {
    m_skinIndex   = index;
    m_chromeDirty = true;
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
  int  channelOffset() const { return m_chOffset; }

  void prepareLiveFrame(Canvas * cv)
  {
    if (cv)
      cv->waitCompletion(false);

    TrackerSkin const & skin = getSkin(m_skinIndex);
    int8_t wave[SCOPE_LEN];
    int totalCh = m_engine.song().numChannels;

    for (int i = 0; i < 4; ++i) {
      int  ch    = m_chOffset + i;
      bool valid = (ch < totalCh);
      bool muted = valid && m_engine.channelMute(ch);

      // 1. VU Meter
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
          m_vuPeakHold[ch] = 18;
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
          bool segGap = (skin.vu == VuStyle::Segments) && ((x % 6) >= 4);
          if (segGap) {
            row[x] = (uint8_t) Ink::Black;
          } else if (x < fillW) {
            if (x < gEnd)
              row[x] = (uint8_t) Ink::Effect;
            else if (x < yEnd)
              row[x] = (uint8_t) Ink::Sample;
            else
              row[x] = (uint8_t) Ink::Alert;
          } else {
            row[x] = (uint8_t) Ink::BevelDark;
          }
        }
        if (m_vuPeak[ch] > 2) {
          row[peakX]     = (uint8_t) Ink::White;
          row[peakX + 1] = (uint8_t) Ink::White;
        }
        for (int y = 0; y < VU_H; ++y)
          memcpy(vuPix + y * VU_W, row, VU_W);
      }

      // 2. Oscilloscope trace
      uint8_t * wPix = m_waveBuf[i];
      memset(wPix, (uint8_t) Ink::Black, WAVE_W * WAVE_H);
      int midY = WAVE_H / 2;
      memset(wPix + midY * WAVE_W, (uint8_t) Ink::BevelDark, WAVE_W);

      if (valid && !muted) {
        m_engine.copyScope(ch, wave);
        int amp   = WAVE_H / 2 - 2;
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

          uint8_t col = (wave[s] > 96 || wave[s] < -96) ? (uint8_t) Ink::Accent : (uint8_t) Ink::ScopeWave;

          if (skin.scope == ScopeStyle::Dots) {
            wPix[y * WAVE_W + x] = col;
            if (x + 1 < WAVE_W)
              wPix[y * WAVE_W + x + 1] = col;
          } else if (skin.scope == ScopeStyle::Filled) {
            int steps = (x > prevX) ? (x - prevX) : 1;
            for (int k = 0; k <= steps; ++k) {
              int cx = prevX + k;
              int cy = prevY + ((y - prevY) * k) / steps;
              int lo = (cy < midY) ? cy : midY;
              int hi = (cy > midY) ? cy : midY;
              for (int py = lo; py <= hi; ++py)
                wPix[py * WAVE_W + cx] = (py == cy) ? (uint8_t) Ink::Accent : col;
            }
          } else {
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
    TrackerSkin const & skin = getSkin(m_skinIndex);
    bool drawChrome = m_chromeDirty || updateRect.Y1 < 7 || updateRect.Y2 > 61;

    if (drawChrome) {
      m_chromeDirty = false;
      cv->setBrushColor(ink(Ink::PanelBg));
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

        drawStyledBevel(cv, bx, by, bw, bh, Ink::Black, skin.bevel, false, false);

        cv->setBrushColor(ink(Ink::Black));
        cv->fillRectangle(bx + 1, by + 1, bx + bw - 2, by + 15);
        cv->fillRectangle(bx + 1, by + 16, bx + 3, by + bh - 2);
        cv->fillRectangle(bx + bw - 4, by + 16, bx + bw - 2, by + bh - 2);
        cv->fillRectangle(bx + 4, by + bh - 4, bx + bw - 5, by + bh - 2);

        if (ch >= totalCh) {
          cv->setPenColor(ink(Ink::NoteDim));
          cv->drawText(&fabgl::FONT_6x8, bx + 6, by + 5, "CH-");
        } else {
          bool muted = m_engine.channelMute(ch);
          char hdr[16];
          snprintf(hdr, sizeof(hdr), "CH%d", ch + 1);
          cv->setPenColor(ink(muted ? Ink::Alert : Ink::Sample));
          cv->drawText(&fabgl::FONT_6x8, bx + 6, by + 5, hdr);
          if (muted) {
            cv->setPenColor(ink(Ink::Alert));
            cv->drawText(&fabgl::FONT_6x8, bx + 54, by + 5, "[MUTED]");
          }
        }
      }
    }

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

  ModEngine &   m_engine;
  int           m_skinIndex   = 0;
  int           m_chOffset    = 0;
  bool          m_chromeDirty = true;
  uint8_t       m_vuBuf[4][VU_W * VU_H]     = {};
  uint8_t       m_waveBuf[4][WAVE_W * WAVE_H] = {};
  fabgl::Bitmap m_vuBmp[4];
  fabgl::Bitmap m_waveBmp[4];
  int           m_vuPeak[MAX_CHANNELS]     = {};
  int           m_vuPeakHold[MAX_CHANNELS] = {};
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Skin-Aware ProTracker Pattern Grid Widget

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

  void setSkin(int index) { m_skinIndex = index; }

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
    TrackerSkin const & skin = getSkin(m_skinIndex);

    drawStyledBevel(cv, 0, 0, w, HEADER_H, Ink::HeaderBg, skin.bevel, true);
    cv->setBrushColor(ink(Ink::HeaderBg));
    cv->setPenColor(ink(Ink::White));
    cv->drawText(&fabgl::FONT_8x14, 6, 3, "ROW");
    for (int col = 0; col < 4; ++col) {
      int ch = m_chOffset + col;
      int x  = COL_X0 + col * COL_W;
      cv->setPenColor(ink(Ink::BevelDark));
      cv->drawLine(x - 6, 2, x - 6, h - 2);
      if (ch < m_engine.song().numChannels) {
        bool muted = m_engine.channelMute(ch);
        char lbl[32];
        snprintf(lbl, sizeof(lbl), "TRACK %d%s", ch + 1, muted ? " [MUTE]" : "");
        cv->setPenColor(ink(muted ? Ink::Alert : Ink::Sample));
        cv->drawText(&fabgl::FONT_8x14, x + 22, 3, lbl);
      }
    }

    for (int vis = 0; vis < VISIBLE_ROWS; ++vis) {
      int  patRow   = m_row + (vis - CENTER_ROW);
      int  y        = HEADER_H + vis * ROW_H;
      bool isCenter = (vis == CENTER_ROW);

      Ink bg = Ink::Black;
      if (isCenter)
        bg = Ink::CursorBar;
      else if (patRow >= 0 && patRow < ROWS_PER_PATTERN && (patRow % 4) == 0)
        bg = Ink::BeatBg;

      cv->setBrushColor(ink(bg));
      cv->fillRectangle(0, y, w - 1, y + ROW_H - 1);

      if (isCenter) {
        cv->setPenColor(ink(m_editMode ? Ink::EditCursor : Ink::Accent));
        cv->drawLine(0, y, w - 1, y);
        cv->drawLine(0, y + ROW_H - 1, w - 1, y + ROW_H - 1);
      }

      cv->setPenColor(ink(Ink::BevelDark));
      for (int col = 0; col < 4; ++col)
        cv->drawLine(COL_X0 + col * COL_W - 6, y, COL_X0 + col * COL_W - 6, y + ROW_H - 1);

      if (patRow < 0 || patRow >= ROWS_PER_PATTERN)
        continue;

      char rowStr[4];
      snprintf(rowStr, sizeof(rowStr), "%02X", patRow);
      cv->setBrushColor(ink(bg));
      cv->setPenColor(ink(isCenter ? Ink::White : ((patRow % 4 == 0) ? Ink::Sample : Ink::NoteDim)));
      cv->drawText(&fabgl::FONT_8x14, 8, y + 1, rowStr);

      for (int col = 0; col < 4; ++col) {
        int ch = m_chOffset + col;
        if (ch >= m_engine.song().numChannels)
          continue;

        ModCell c     = m_engine.cell(m_pattern, patRow, ch);
        int     x     = COL_X0 + col * COL_W + 10;
        bool    muted = m_engine.channelMute(ch);

        if (isCenter && m_editMode && ch == m_cursorCh) {
          cv->setPenColor(ink(Ink::EditCursor));
          cv->drawRectangle(COL_X0 + col * COL_W - 2, y + 1, COL_X0 + (col + 1) * COL_W - 10, y + ROW_H - 2);
        }

        char noteTxt[4];
        periodToNoteName(c.period, noteTxt);
        cv->setPenColor(ink(muted ? Ink::BevelDark : (c.period ? Ink::White : Ink::NoteDim)));
        cv->drawText(&fabgl::FONT_8x14, x, y + 1, noteTxt);

        char smpTxt[4];
        if (c.sample > 0)
          snprintf(smpTxt, sizeof(smpTxt), "%02X", c.sample);
        else
          strcpy(smpTxt, "--");
        cv->setPenColor(ink(muted ? Ink::BevelDark : (c.sample ? Ink::Sample : Ink::BevelDark)));
        cv->drawText(&fabgl::FONT_8x14, x + 32, y + 1, smpTxt);

        char efxTxt[4];
        if (c.effect || c.param)
          snprintf(efxTxt, sizeof(efxTxt), "%X%02X", c.effect & 0xF, c.param);
        else
          strcpy(efxTxt, "---");
        cv->setPenColor(ink(muted ? Ink::BevelDark : ((c.effect || c.param) ? Ink::Effect : Ink::BevelDark)));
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
  int         m_skinIndex = 0;
  int         m_pattern   = 0;
  int         m_row       = 0;
  int         m_cursorCh  = 0;
  bool        m_editMode  = false;
  int         m_chOffset  = 0;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Custom Skin-Aware Button (5 distinct button geometries & active LED/keycap visuals)

class SkinButton : public fabgl::uiControl {
public:
  SkinButton(fabgl::uiWindow * parent, char const * text, Point pos, Size size,
             fabgl::FontInfo const * font = &fabgl::FONT_6x8)
    : uiControl(parent, pos, size, true), m_font(font)
  {
    windowProps().focusable = false;
    strlcpy(m_text, text ? text : "", sizeof(m_text));
  }

  void setText(char const * text)
  {
    if (!text)
      text = "";
    if (strcmp(m_text, text) != 0) {
      strlcpy(m_text, text, sizeof(m_text));
      repaint();
    }
  }

  void setSkin(int index)
  {
    if (m_skinIndex != index) {
      m_skinIndex = index;
      repaint();
    }
  }

  void setActive(bool active, Ink activeColor = Ink::Effect)
  {
    if (m_active != active || m_activeColor != activeColor) {
      m_active      = active;
      m_activeColor = activeColor;
      repaint();
    }
  }

  void setDanger(bool danger)
  {
    if (m_danger != danger) {
      m_danger = danger;
      repaint();
    }
  }

  void setSelected(bool selected)
  {
    if (m_selected != selected) {
      m_selected = selected;
      repaint();
    }
  }

  std::function<void()> onClick;

  void processEvent(fabgl::uiEvent * event) override
  {
    uiControl::processEvent(event);
    switch (event->id) {
      case fabgl::UIEVT_PAINT:
        beginPaint(event, uiControl::clientRect(fabgl::uiOrigin::Window));
        paintButton();
        break;
      case fabgl::UIEVT_MOUSEENTER:
      case fabgl::UIEVT_MOUSELEAVE:
        repaint();
        break;
      case fabgl::UIEVT_MOUSEBUTTONDOWN:
        if (event->params.mouse.changedButton == 1) {
          m_down = true;
          repaint();
        }
        break;
      case fabgl::UIEVT_MOUSEBUTTONUP:
        if (event->params.mouse.changedButton == 1 && m_down) {
          m_down = false;
          repaint();
        }
        break;
      case fabgl::UIEVT_CLICK:
        if (onClick)
          onClick();
        break;
      default:
        break;
    }
  }

private:
  void paintButton()
  {
    Canvas * cv = canvas();
    int w = size().width;
    int h = size().height;
    TrackerSkin const & skin = getSkin(m_skinIndex);
    bool hover   = isMouseOver() || m_selected;
    bool pressed = m_down;

    Ink bgInk = Ink::PanelBg;
    Ink fgInk = Ink::PanelText;
    int textOffX = 0;
    int textOffY = 0;

    switch (skin.button) {
      case ButtonStyle::Amiga3D: {
        bgInk = m_danger ? Ink::Alert : (m_active ? m_activeColor : (hover ? Ink::BevelLight : Ink::PanelBg));
        fgInk = (m_danger) ? Ink::White : ((m_active || hover) ? Ink::Black : Ink::PanelText);
        bool sunken = pressed || m_active;
        cv->setBrushColor(ink(bgInk));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        cv->setPenColor(ink(Ink::Black));
        cv->drawRectangle(0, 0, w - 1, h - 1);
        Ink tl = sunken ? Ink::BevelDark : Ink::BevelLight;
        Ink br = sunken ? Ink::BevelLight : Ink::BevelDark;
        cv->setPenColor(ink(tl));
        cv->drawLine(1, 1, w - 2, 1);
        cv->drawLine(1, 2, w - 3, 2);
        cv->drawLine(1, 1, 1, h - 2);
        cv->drawLine(2, 1, 2, h - 3);
        cv->setPenColor(ink(br));
        cv->drawLine(1, h - 2, w - 2, h - 2);
        cv->drawLine(2, h - 3, w - 2, h - 3);
        cv->drawLine(w - 2, 1, w - 2, h - 2);
        cv->drawLine(w - 3, 2, w - 3, h - 2);
        if (sunken) {
          textOffX = 1;
          textOffY = 1;
        }
        break;
      }

      case ButtonStyle::FT2Steel: {
        bgInk = m_danger ? Ink::Alert : (pressed ? Ink::CursorBar : (hover ? Ink::CursorBar : Ink::PanelBg));
        fgInk = (m_danger || pressed || hover || m_active) ? Ink::White : Ink::PanelText;
        cv->setBrushColor(ink(bgInk));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        cv->setPenColor(ink(Ink::Black));
        cv->drawRectangle(0, 0, w - 1, h - 1);
        cv->setPenColor(ink(pressed ? Ink::BevelDark : Ink::BevelLight));
        cv->drawLine(1, 1, w - 2, 1);
        cv->drawLine(1, 1, 1, h - 2);
        cv->setPenColor(ink(pressed ? Ink::BevelLight : Ink::BevelDark));
        cv->drawLine(1, h - 2, w - 2, h - 2);
        cv->drawLine(w - 2, 1, w - 2, h - 2);
        // 4 corner steel rivets
        cv->setPenColor(ink(Ink::BevelLight));
        cv->setPixel(3, 3);
        cv->setPixel(w - 4, 3);
        cv->setPixel(3, h - 4);
        cv->setPixel(w - 4, h - 4);
        if (m_active && !m_danger) {
          cv->setBrushColor(ink(m_activeColor));
          cv->fillRectangle(6, 2, w - 7, 3);
        }
        if (pressed)
          textOffY = 1;
        break;
      }

      case ButtonStyle::ModernLed: {
        bgInk = m_danger ? Ink::Alert : (pressed ? Ink::CursorBar : Ink::Black);
        fgInk = (m_danger || pressed || m_active || hover) ? Ink::White : Ink::PanelText;
        cv->setBrushColor(ink(Ink::PanelBg));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        cv->setBrushColor(ink(bgInk));
        cv->fillRectangle(1, 1, w - 2, h - 2);
        cv->setPenColor(ink(hover ? Ink::Accent : (m_active ? m_activeColor : Ink::BevelLight)));
        cv->drawLine(2, 1, w - 3, 1);
        cv->drawLine(2, h - 2, w - 3, h - 2);
        cv->drawLine(1, 2, 1, h - 3);
        cv->drawLine(w - 2, 2, w - 2, h - 3);
        // Glowing hardware LED indicator bar on the left
        Ink ledCol = m_danger ? Ink::White : (m_active ? m_activeColor : Ink::NoteDim);
        cv->setBrushColor(ink(ledCol));
        cv->fillRectangle(4, 4, 6, h - 5);
        textOffX = 3;
        break;
      }

      case ButtonStyle::Terminal: {
        bool lit = pressed || m_active || m_danger;
        bgInk = m_danger ? Ink::Alert : (lit ? m_activeColor : Ink::Black);
        fgInk = lit ? Ink::Black : (hover ? Ink::White : Ink::PanelText);
        cv->setBrushColor(ink(bgInk));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        Ink brd = hover ? Ink::White : Ink::BevelLight;
        cv->setPenColor(ink(brd));
        // Terminal square brackets '[' and ']'
        cv->drawLine(1, 1, 1, h - 2);
        cv->drawLine(1, 1, 5, 1);
        cv->drawLine(1, h - 2, 5, h - 2);
        cv->drawLine(w - 2, 1, w - 2, h - 2);
        cv->drawLine(w - 6, 1, w - 2, 1);
        cv->drawLine(w - 6, h - 2, w - 2, h - 2);
        break;
      }

      case ButtonStyle::C64Keycap: {
        int drop = pressed ? 2 : 0;
        // Dark molded keycap base
        cv->setBrushColor(ink(Ink::Black));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        // Keycap bottom 3D skirt
        cv->setBrushColor(ink(Ink::BevelDark));
        cv->fillRectangle(1, 2 + drop, w - 2, h - 2);
        // Top keyface
        Ink topCol = m_danger ? Ink::Alert : (m_active ? m_activeColor : (hover ? Ink::CursorBar : Ink::PanelBg));
        fgInk      = (m_danger || m_active) ? Ink::Black : (hover ? Ink::White : Ink::PanelText);
        int topH   = h - 4;
        if (topH < 6)
          topH = 6;
        cv->setBrushColor(ink(topCol));
        cv->fillRectangle(2, 1 + drop, w - 3, drop + topH - 1);
        cv->setPenColor(ink(Ink::BevelLight));
        cv->drawLine(2, 1 + drop, w - 3, 1 + drop);
        cv->drawLine(2, 1 + drop, 2, drop + topH - 1);
        bgInk    = topCol;
        textOffY = drop - 1;
        break;
      }

      case ButtonStyle::OctaMedWB: {
        bool sunken = pressed || m_active;
        bgInk = m_danger ? Ink::Alert : (hover ? Ink::BevelLight : Ink::PanelBg);
        fgInk = m_danger ? Ink::White : ((hover || m_active) ? Ink::Black : Ink::PanelText);
        cv->setBrushColor(ink(bgInk));
        cv->fillRectangle(0, 0, w - 1, h - 1);
        // Workbench 2.0 1px crisp white/black bevel
        Ink tl = sunken ? Ink::Black : Ink::BevelLight;
        Ink br = sunken ? Ink::BevelLight : Ink::Black;
        cv->setPenColor(ink(tl));
        cv->drawLine(0, 0, w - 1, 0);
        cv->drawLine(0, 0, 0, h - 1);
        cv->setPenColor(ink(br));
        cv->drawLine(0, h - 1, w - 1, h - 1);
        cv->drawLine(w - 1, 0, w - 1, h - 1);
        // Signature 4px left Workbench color tab (blue when idle, accent/activeColor when active)
        Ink tabInk = m_danger ? Ink::White : (m_active ? m_activeColor : Ink::HeaderBg);
        cv->setBrushColor(ink(tabInk));
        cv->fillRectangle(2, 2, 5, h - 3);
        textOffX = 3 + (sunken ? 1 : 0);
        textOffY = sunken ? 1 : 0;
        break;
      }
    }

    int textW = cv->textExtent(m_font, m_text);
    int tx    = (w - textW) / 2 + textOffX;
    int ty    = (h - m_font->height) / 2 + textOffY;
    if (tx < 2)
      tx = 2;
    if (ty < 1)
      ty = 1;
    cv->setBrushColor(ink(bgInk));
    cv->setPenColor(ink(fgInk));
    cv->drawText(m_font, tx, ty, m_text);

    if (m_selected) {
      Ink selInk = m_danger ? Ink::White : Ink::EditCursor;
      cv->setPenColor(ink(selInk));
      cv->drawRectangle(0, 0, w - 1, h - 1);
      int cy = h / 2;
      cv->drawLine(3, cy - 2, 3, cy + 2);
      cv->drawLine(4, cy - 1, 4, cy + 1);
      cv->drawLine(5, cy, 5, cy);
      cv->drawLine(w - 4, cy - 2, w - 4, cy + 2);
      cv->drawLine(w - 5, cy - 1, w - 5, cy + 1);
      cv->drawLine(w - 6, cy, w - 6, cy);
    }
  }

  fabgl::FontInfo const * m_font;
  char                    m_text[44]    = {};
  int                     m_skinIndex   = 0;
  bool                    m_active      = false;
  Ink                     m_activeColor = Ink::Effect;
  bool                    m_danger      = false;
  bool                    m_selected    = false;
  bool                    m_down        = false;
};

////////////////////////////////////////////////////////////////////////////////////////////////////
// Main ProTracker Frame

class TrackerFrame : public fabgl::uiFrame {
public:
  TrackerFrame(fabgl::uiWindow * parent, ModEngine & engine, fabgl::Display16Controller & dc)
    : uiFrame(parent, "", Point(0, 0), parent->clientSize()), m_engine(engine), m_dc(dc)
  {
    frameProps().resizeable        = false;
    frameProps().moveable          = false;
    frameProps().hasCloseButton    = false;
    frameProps().hasMaximizeButton = false;
    frameProps().hasMinimizeButton = false;
    frameStyle().backgroundColor   = ink(Ink::PanelBg);
    windowStyle().borderSize       = 0;

    loadPreferences();
    applySkinPalette(m_dc, m_skin);

    onPaint   = [&]() { paintDeck(); };
    onTimer   = [&](fabgl::uiTimerHandle) { update(); };
    onKeyDown = [&](fabgl::uiKeyEventInfo const & k) { handleKeyDown(k); };

    createDeck();
    createScopesAndPattern();
    applySkinToWidgets();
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

  void loadPreferences()
  {
    fabgl::Preferences prefs;
    if (prefs.begin(PREFS_NS, true)) {
      int sk = prefs.getInt("skin", 0);
      m_skin = (sk >= 0 && sk < SKIN_COUNT) ? sk : 0;
      m_engine.setLedFilter(prefs.getBool("led", false));
      m_engine.setCubicInterp(prefs.getBool("cubic", true));
      prefs.end();
    }
  }

  void savePreferences()
  {
    fabgl::Preferences prefs;
    if (prefs.begin(PREFS_NS, false)) {
      prefs.putInt("skin", m_skin);
      prefs.putBool("led", m_engine.ledFilter());
      prefs.putBool("cubic", m_engine.cubicInterp());
      prefs.end();
    }
  }

  void paintDeck()
  {
    Canvas * cv = canvas();
    TrackerSkin const & skin = getSkin(m_skin);

    // Top deck background + header bar + bottom status bar
    drawStyledBevel(cv, 0, 0, size().width, DECK_H, Ink::PanelBg, skin.bevel, true);
    drawStyledBevel(cv, 0, STAT_Y, size().width, STAT_H, Ink::PanelBg, skin.bevel, true);

    // Header banner logo + skin title
    drawSkinLogo(cv, 6, 3, skin.logo);
    cv->setBrushColor(ink(Ink::PanelBg));
    cv->setPenColor(ink(Ink::BevelDark));
    cv->drawText(&fabgl::FONT_8x14, 24, 4, skin.title);
    cv->setPenColor(ink(Ink::Accent));
    cv->drawText(&fabgl::FONT_8x14, 23, 3, skin.title);

    // 3 framed sub-panels inside Y = 22..106
    drawStyledBevel(cv,   4, 22, 252, 84, Ink::PanelBg, skin.bevel, true);  // Left: Sequencer + Transport
    drawStyledBevel(cv, 260, 22, 224, 84, Ink::PanelBg, skin.bevel, true);  // Center: Sample + Disk
    drawStyledBevel(cv, 488, 22, 148, 84, Ink::PanelBg, skin.bevel, true);  // Right: Audio + Skin

    // Skin-specific decorative chrome on the 3 deck panels
    struct SubRect { int x, w; };
    static const SubRect panels[3] = { {4, 252}, {260, 224}, {488, 148} };
    for (auto const & p : panels) {
      if (skin.button == ButtonStyle::ModernLed) {
        cv->setBrushColor(ink(Ink::Accent));
        cv->fillRectangle(p.x + 2, 23, p.x + p.w - 3, 24);
      } else if (skin.button == ButtonStyle::FT2Steel) {
        cv->setPenColor(ink(Ink::BevelLight));
        cv->setPixel(p.x + 4, 25);
        cv->setPixel(p.x + p.w - 5, 25);
        cv->setPixel(p.x + 4, 102);
        cv->setPixel(p.x + p.w - 5, 102);
      } else if (skin.button == ButtonStyle::Terminal) {
        cv->setPenColor(ink(Ink::Accent));
        cv->drawLine(p.x, 22, p.x + 6, 22);
        cv->drawLine(p.x, 22, p.x, 28);
        cv->drawLine(p.x + p.w - 7, 22, p.x + p.w - 1, 22);
        cv->drawLine(p.x + p.w - 1, 22, p.x + p.w - 1, 28);
      } else if (skin.button == ButtonStyle::C64Keycap) {
        cv->setBrushColor(ink(Ink::Alert));
        cv->fillRectangle(p.x + 2, 22, p.x + p.w / 2, 23);
        cv->setBrushColor(ink(Ink::Accent));
        cv->fillRectangle(p.x + p.w / 2 + 1, 22, p.x + p.w - 3, 23);
      } else if (skin.button == ButtonStyle::OctaMedWB) {
        cv->setBrushColor(ink(Ink::HeaderBg));
        cv->fillRectangle(p.x + 2, 23, p.x + p.w - 3, 24);
        cv->setBrushColor(ink(Ink::Accent));
        cv->fillRectangle(p.x + 2, 23, p.x + 14, 24);
      }
    }

    // Panel labels
    cv->setBrushColor(ink(Ink::PanelBg));
    cv->setPenColor(ink(Ink::PanelText));
    cv->drawText(&fabgl::FONT_6x8, 10,  34, "POS");
    cv->drawText(&fabgl::FONT_6x8, 128, 34, "PAT");
    cv->drawText(&fabgl::FONT_6x8, 10,  59, "BPM");
    cv->drawText(&fabgl::FONT_6x8, 128, 59, "SPD");

    cv->drawText(&fabgl::FONT_6x8, 264, 34, "SMP");
    cv->drawText(&fabgl::FONT_6x8, 342, 34, "OCT");
    cv->drawText(&fabgl::FONT_6x8, 414, 34, "STP");
  }

  SkinButton * makeBtn(const char * text, int x, int y, int w, int h, std::function<void()> cb)
  {
    auto * b = new SkinButton(this, text, Point(x, y), Size(w, h));
    b->setSkin(m_skin);
    b->onClick = cb;
    if (m_skinBtnCount < 16)
      m_skinBtns[m_skinBtnCount++] = b;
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
    // Top Header Row (Y = 2..17)
    m_songLabel = new fabgl::uiLabel(this, "", Point(104, 2), Size(228, 16), true, STYLE_READOUT);
    m_memLabel  = new fabgl::uiLabel(this, "", Point(336, 2), Size(220, 16), true, STYLE_READOUT);
    m_menuBtn   = makeBtn("F12:MENU", 562, 2, 74, 16, [&]() { serviceMenuDialog(); });

    // Left Sub-panel (X = 4..255)
    m_posStep = makeStep(34,  29, 86, 18, [&](int d) { stepOrder(d); });
    m_patStep = makeStep(152, 29, 96, 18, [&](int d) { stepPattern(d); });
    m_bpmStep = makeStep(34,  54, 86, 18, [&](int d) { m_engine.setBPM(m_engine.bpm() + d * 5); updateHeaderValues(); });
    m_spdStep = makeStep(152, 54, 96, 18, [&](int d) { m_engine.setSpeed(m_engine.speed() + d); updateHeaderValues(); });

    m_playBtn = makeBtn("PLAY", 10,  78, 56, 20, [&]() { startSong(); });
    m_patBtn  = makeBtn("PAT",  70,  78, 56, 20, [&]() { startPattern(); });
    m_stopBtn = makeBtn("STOP", 130, 78, 56, 20, [&]() { stopPlayback(); });
    m_editBtn = makeBtn("EDIT", 190, 78, 58, 20, [&]() { toggleEdit(); });

    // Center Sub-panel (X = 260..483)
    m_smpStep = makeStep(284, 29, 54, 18, [&](int d) { stepSample(d); });
    m_octStep = makeStep(362, 29, 48, 18, [&](int d) {
      m_octave = (m_octave + d - 1 + 3) % 3 + 1;
      updateHeaderValues();
    });
    m_stpStep = makeStep(434, 29, 46, 18, [&](int d) {
      int v = m_editStep + d;
      m_editStep = (v < 0) ? 8 : (v > 8 ? 0 : v);
      updateHeaderValues();
    });

    m_smpInfo   = new fabgl::uiLabel(this, "", Point(266, 53), Size(212, 20), true, STYLE_READOUT);
    m_loadBtn   = makeBtn("LOAD",   266, 78, 48, 20, [&]() { loadDialog(); });
    m_saveBtn   = makeBtn("SAVE",   318, 78, 48, 20, [&]() { saveDialog(); });
    m_demoBtn   = makeBtn("DEMO",   370, 78, 48, 20, [&]() { loadBuiltInDemo(); });
    m_chPageBtn = makeBtn("CH 1-4", 422, 78, 56, 20, [&]() { toggleChannelPage(); });

    // Right Sub-panel (X = 488..635)
    m_ledBtn = makeBtn("LED FILTER: OFF", 494, 28, 136, 20, [&]() { toggleLedFilter(); });
    m_hqBtn  = makeBtn("RESAMPLE: CUBIC", 494, 53, 136, 20, [&]() { toggleCubicInterp(); });
    m_skinBtn = makeBtn("SKIN: AMIGA",    494, 78, 136, 20, [&]() { cycleSkin(); });

    // Bottom Status Bar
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

  void applySkinToWidgets()
  {
    applySkinPalette(m_dc, m_skin);
    frameStyle().backgroundColor = ink(Ink::PanelBg);

    for (int i = 0; i < m_skinBtnCount; ++i)
      m_skinBtns[i]->setSkin(m_skin);

    if (m_scopes) {
      m_scopes->setSkin(m_skin);
      m_scopes->prepareLiveFrame(canvas());
      m_scopes->repaint();
    }
    if (m_patternWidget) {
      m_patternWidget->setSkin(m_skin);
      m_patternWidget->forceRefresh();
    }
    repaint();
    updateTransportButtons();
    updateHeaderValues();
  }

  void cycleSkin()
  {
    m_skin = (m_skin + 1) % SKIN_COUNT;
    savePreferences();
    applySkinToWidgets();
  }

  void toggleLedFilter()
  {
    m_engine.setLedFilter(!m_engine.ledFilter());
    savePreferences();
    updateTransportButtons();
  }

  void toggleCubicInterp()
  {
    m_engine.setCubicInterp(!m_engine.cubicInterp());
    savePreferences();
    updateTransportButtons();
    updateHeaderValues();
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

    m_playBtn->setActive(pl && !pat, Ink::Effect);
    m_patBtn->setActive(pat, Ink::Effect);
    m_stopBtn->setActive(!pl, Ink::Accent);
    m_editBtn->setActive(m_editMode, Ink::EditCursor);

    m_ledBtn->setText(m_engine.ledFilter() ? "LED FILTER: ON" : "LED FILTER: OFF");
    m_ledBtn->setActive(m_engine.ledFilter(), Ink::Alert);

    m_hqBtn->setText(m_engine.cubicInterp() ? "RESAMPLE: CUBIC" : "RESAMPLE: LIN");
    m_hqBtn->setActive(m_engine.cubicInterp(), Ink::Effect);

    char skinTxt[28];
    snprintf(skinTxt, sizeof(skinTxt), "SKIN:%s", getSkin(m_skin).name);
    m_skinBtn->setText(skinTxt);
    m_skinBtn->setActive(true, Ink::Accent);

    m_chPageBtn->setText(m_chOffset == 0 ? "CH 1-4" : "CH 5-8");
    m_chPageBtn->setActive(m_chOffset != 0, Ink::Sample);
  }

  void updateSampleReadout()
  {
    char buf[16];
    snprintf(buf, sizeof(buf), "%02X", m_sample);
    m_smpStep->setText(buf);

    ModSample const & s = m_engine.song().samples[m_sample - 1];
    char info[64];
    snprintf(info, sizeof(info), "%02X:%-13.13s L:%-5lu V:%02u %s",
             m_sample,
             s.name[0] ? s.name : "<empty>",
             (unsigned long) s.length,
             s.volume,
             (s.repeatLen > 2) ? "LP" : "1S");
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

    snprintf(buf, sizeof(buf), "%d", m_octave);
    m_octStep->setText(buf);

    snprintf(buf, sizeof(buf), "%d", m_editStep);
    m_stpStep->setText(buf);

    char titleBuf[56];
    snprintf(titleBuf, sizeof(titleBuf), " %-18.18s [%dCH] %.14s",
             m_engine.song().title[0] ? m_engine.song().title : "UNTITLED",
             m_engine.song().numChannels,
             m_currentFile[0] ? baseName(m_currentFile) : "<demo>");
    m_songLabel->setText(titleBuf);

    char memBuf[64];
    snprintf(memBuf, sizeof(memBuf), " %dkHz 16x | %s %lu/%luKB",
             DEFAULT_RATE / 1000,
             m_engine.arenaInPSRAM() ? "PSRAM" : "DRAM",
             (unsigned long) (m_engine.arenaUsed() / 1024),
             (unsigned long) (m_engine.arenaSize() / 1024));
    m_memLabel->setText(memBuf);

    char statBuf[120];
    snprintf(statBuf, sizeof(statBuf),
             " %-7s | CH%d | Z-M/Q-I=Note Spc=Edit Ent=Play Esc=Stop F1-4=Oct/Smp F5-8=Mute F11=Skin F12=Menu",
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

    if (m_engine.playing())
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

  void serviceMenuDialog()
  {
    enum Action {
      ACT_NONE = 0,
      ACT_SKIN = 1,
      ACT_CUBIC,
      ACT_LED,
      ACT_NEW_SONG,
      ACT_RELOAD_DEMO,
      ACT_SYS_INFO,
      ACT_RESET_BOARD,
    };

    static constexpr int W = 310, H = 264;
    auto * dlg = new fabgl::uiFrame(app()->rootWindow(), "SERVICE MENU [F12]",
                                    Point((640 - W) / 2, (480 - H) / 2), Size(W, H), false, STYLE_DIALOG);
    dlg->frameProps().resizeable        = false;
    dlg->frameProps().hasMaximizeButton = false;
    dlg->frameProps().hasMinimizeButton = false;
    dlg->windowProps().focusable        = true;
    dlg->onShow = [=, this]() {
      app()->setFocusedWindow(dlg);
    };

    char skinLbl[48], cubicLbl[40], ledLbl[40];
    snprintf(skinLbl,  sizeof(skinLbl),  "Cycle Skin  (%s)", getSkin(m_skin).name);
    snprintf(cubicLbl, sizeof(cubicLbl), "Resampling: %s",   m_engine.cubicInterp() ? "CUBIC (4-pt)" : "LINEAR");
    snprintf(ledLbl,   sizeof(ledLbl),   "Amiga LED Filter: %s", m_engine.ledFilter() ? "ON" : "OFF");

    struct Item { char const * label; int id; bool danger; };
    Item items[] = {
      { skinLbl,                         ACT_SKIN,        false },
      { cubicLbl,                        ACT_CUBIC,       false },
      { ledLbl,                          ACT_LED,         false },
      { "New Empty 4-CH Song",           ACT_NEW_SONG,    false },
      { "Reload Built-in Demo",          ACT_RELOAD_DEMO, false },
      { "System & Memory Info",          ACT_SYS_INFO,    false },
      { "Reset Board (Return MultiBoot)",ACT_RESET_BOARD, true  },
    };

    SkinButton * btns[8]  = {};
    int          ids[8]   = {};
    int          count    = 0;
    int          selected = 0;

    int y = 28;
    for (auto const & it : items) {
      auto * b = new SkinButton(dlg, it.label, Point(14, y), Size(W - 28, 24), &fabgl::FONT_std_12);
      b->setSkin(m_skin);
      b->setDanger(it.danger);
      int id = it.id;
      b->onClick = [=]() { dlg->exitModal(id); };
      btns[count] = b;
      ids[count]  = id;
      ++count;
      y += 28;
    }

    auto * closeBtn = new SkinButton(dlg, "CLOSE [ESC]", Point((W - 100) / 2, H - 30), Size(100, 22));
    closeBtn->setSkin(m_skin);
    closeBtn->onClick = [=]() { dlg->exitModal(ACT_NONE); };
    btns[count] = closeBtn;
    ids[count]  = ACT_NONE;
    ++count;

    btns[selected]->setSelected(true);

    dlg->onKeyDown = [=, &selected, &btns, &ids](fabgl::uiKeyEventInfo const & key) {
      int next = selected;
      if (key.VK == fabgl::VK_UP)
        next = (selected + count - 1) % count;
      else if (key.VK == fabgl::VK_DOWN)
        next = (selected + 1) % count;
      else if (key.VK == fabgl::VK_HOME)
        next = 0;
      else if (key.VK == fabgl::VK_END)
        next = count - 1;
      else if (key.VK == fabgl::VK_RETURN || key.VK == fabgl::VK_KP_ENTER || key.VK == fabgl::VK_SPACE) {
        dlg->exitModal(ids[selected]);
        return;
      } else if (key.VK == fabgl::VK_ESCAPE || key.VK == fabgl::VK_F12) {
        dlg->exitModal(ACT_NONE);
        return;
      } else {
        return;
      }
      if (next != selected) {
        btns[selected]->setSelected(false);
        selected = next;
        btns[selected]->setSelected(true);
      }
    };

    app()->setFocusedWindow(dlg);
    int res = app()->showModalWindow(dlg);
    app()->destroyWindow(dlg);
    app()->setFocusedWindow(this);

    switch (res) {
      case ACT_SKIN:
        cycleSkin();
        break;
      case ACT_CUBIC:
        toggleCubicInterp();
        break;
      case ACT_LED:
        toggleLedFilter();
        break;
      case ACT_NEW_SONG:
        if (app()->messageBox("NEW SONG", "Clear current module and create empty 4-CH song?", "Create", "Cancel", nullptr, fabgl::uiMessageBoxIcon::Question) == fabgl::uiMessageBoxResult::Button1) {
          m_engine.prepareNewSong("UNTITLED", 4, 4);
          m_currentFile[0] = '\0';
          refreshAllUI();
        }
        break;
      case ACT_RELOAD_DEMO:
        loadBuiltInDemo();
        break;
      case ACT_SYS_INFO: {
        char info[160];
        snprintf(info, sizeof(info),
                 "v%s | Free DRAM: %lu KB | %s: %lu/%lu KB | Rate: %d Hz | SD: %s",
                 esp_app_get_description()->version,
                 (unsigned long) (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
                 m_engine.arenaInPSRAM() ? "PSRAM" : "DRAM",
                 (unsigned long) (m_engine.arenaUsed() / 1024),
                 (unsigned long) (m_engine.arenaSize() / 1024),
                 DEFAULT_RATE,
                 m_sdMounted ? "Mounted" : "Idle");
        app()->messageBox("SYSTEM INFO", info, "OK", nullptr, nullptr, fabgl::uiMessageBoxIcon::Info);
        break;
      }
      case ACT_RESET_BOARD:
        if (app()->messageBox("RESET BOARD", "Reboot ESP32 now (returns to MultiBoot menu)?", "Reset", "Cancel", nullptr, fabgl::uiMessageBoxIcon::Warning) == fabgl::uiMessageBoxResult::Button1) {
          m_engine.stop();
          m_engine.waitRender();
          if (m_sdMounted)
            fabgl::FileBrowser::unmountSDCard();
          esp_restart();
        }
        break;
      default:
        break;
    }
    app()->setFocusedWindow(this);
  }

  static int keyToNoteOffset(fabgl::VirtualKey vk)
  {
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
        toggleLedFilter();
        return;

      case fabgl::VK_F10:
        loadDialog();
        return;

      case fabgl::VK_F11:
        cycleSkin();
        return;

      case fabgl::VK_F12:
        serviceMenuDialog();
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

  ModEngine &                  m_engine;
  fabgl::Display16Controller & m_dc;
  ScopesWidget *               m_scopes        = nullptr;
  PatternWidget *              m_patternWidget = nullptr;

  fabgl::uiStepper * m_posStep   = nullptr;
  fabgl::uiStepper * m_patStep   = nullptr;
  fabgl::uiStepper * m_bpmStep   = nullptr;
  fabgl::uiStepper * m_spdStep   = nullptr;
  fabgl::uiStepper * m_smpStep   = nullptr;
  fabgl::uiStepper * m_octStep   = nullptr;
  fabgl::uiStepper * m_stpStep   = nullptr;

  SkinButton *       m_playBtn   = nullptr;
  SkinButton *       m_patBtn    = nullptr;
  SkinButton *       m_stopBtn   = nullptr;
  SkinButton *       m_editBtn   = nullptr;
  SkinButton *       m_loadBtn   = nullptr;
  SkinButton *       m_saveBtn   = nullptr;
  SkinButton *       m_demoBtn   = nullptr;
  SkinButton *       m_ledBtn    = nullptr;
  SkinButton *       m_hqBtn     = nullptr;
  SkinButton *       m_skinBtn   = nullptr;
  SkinButton *       m_chPageBtn = nullptr;
  SkinButton *       m_menuBtn   = nullptr;
  SkinButton *       m_skinBtns[16] = {};
  int                m_skinBtnCount = 0;

  fabgl::uiLabel *   m_smpInfo     = nullptr;
  fabgl::uiLabel *   m_songLabel   = nullptr;
  fabgl::uiLabel *   m_memLabel    = nullptr;
  fabgl::uiLabel *   m_statusLabel = nullptr;

  int  m_skin         = 0;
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

  auto * frame = new TrackerFrame(rootWindow(), m_engine, m_dc);
  showWindow(frame, true);
  setActiveWindow(frame);
  setFocusedWindow(frame);

  setTimer(frame, 33);  // ~30 Hz scopes & playhead updates
}

} // namespace modtracker
