#include "demo_mod.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

namespace modtracker {

static constexpr float TWO_PI = 6.28318530718f;

// Note indices (0..35 = C-1..B-3)
enum Note {
  C_1 = 0, Cs1, D_1, Ds1, E_1, F_1, Fs1, G_1, Gs1, A_1, As1, B_1,
  C_2 = 12, Cs2, D_2, Ds2, E_2, F_2, Fs2, G_2, Gs2, A_2, As2, B_2,
  C_3 = 24, Cs3, D_3, Ds3, E_3, F_3, Fs3, G_3, Gs3, A_3, As3, B_3,
};

static inline int8_t clampS8(float v)
{
  int x = (int) lroundf(v);
  if (x < -127)
    x = -127;
  if (x > 127)
    x = 127;
  return (int8_t) x;
}

static bool allocAndWriteSample(ModEngine & engine, int idx, const char * name,
                                const int8_t * tmpBuf, uint32_t length,
                                uint32_t repeatStart, uint32_t repeatLen,
                                uint8_t volume, int8_t finetune = 0)
{
  uint8_t * dst = engine.arenaAlloc(length);
  if (!dst)
    return false;
  ModEngine::safeCopy(dst, tmpBuf, length);

  ModSample & s = engine.song().samples[idx];
  memset(&s, 0, sizeof(s));
  strlcpy(s.name, name, sizeof(s.name));
  s.data        = (int8_t const *) dst;
  s.length      = length;
  s.repeatStart = repeatStart;
  s.repeatLen   = repeatLen;
  s.volume      = volume;
  s.finetune    = finetune;
  return true;
}

static void putNote(ModEngine & engine, int pat, int row, int ch,
                    int note, int smp, uint8_t eff = 0, uint8_t param = 0)
{
  ModCell c{};
  c.period = (note >= 0) ? noteIndexToPeriod(note, 0) : 0;
  c.sample = (uint8_t) smp;
  c.effect = eff;
  c.param  = param;
  engine.setCell(pat, row, ch, c);
}

static void putEfx(ModEngine & engine, int pat, int row, int ch, uint8_t eff, uint8_t param)
{
  ModCell c = engine.cell(pat, row, ch);
  c.effect  = eff;
  c.param   = param;
  engine.setCell(pat, row, ch, c);
}

bool loadDemoMod(ModEngine & engine)
{
  engine.prepareNewSong("AMIGA DREAMWAVE '92", 4, 4);

  ModSong & song = engine.song();
  song.songLength = 6;
  song.restartPos = 1;
  song.order[0]   = 0;
  song.order[1]   = 1;
  song.order[2]   = 2;
  song.order[3]   = 1;
  song.order[4]   = 3;
  song.order[5]   = 2;

  int8_t buf[3200];

  // 01: AMIGA KICK (3200 bytes one-shot @ C-2 = 8287 Hz)
  {
    float phase = 0.0f;
    for (int i = 0; i < 3200; ++i) {
      float t    = i / 8287.0f;
      float freq = 46.0f + 190.0f * expf(-t * 36.0f);
      phase     += TWO_PI * freq / 8287.0f;
      float env  = expf(-t * 8.5f);
      float click = (i < 45) ? (1.0f - i / 45.0f) * 0.45f : 0.0f;
      float val  = (sinf(phase) + 0.25f * sinf(phase * 2.0f) + click) * env * 116.0f;
      buf[i]     = clampS8(val);
    }
    allocAndWriteSample(engine, 0, "AMIGA KICK", buf, 3200, 0, 0, 64);
  }

  // 02: CRISP SNARE (2200 bytes one-shot @ C-2)
  {
    uint32_t lfsr = 0xACE1u;
    float phase = 0.0f;
    float lp = 0.0f;
    for (int i = 0; i < 2200; ++i) {
      float t     = i / 8287.0f;
      float freq  = 115.0f + 130.0f * expf(-t * 30.0f);
      phase      += TWO_PI * freq / 8287.0f;
      lfsr        = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
      float n     = ((int) (lfsr & 0xFF) - 128) / 128.0f;
      lp         += (n - lp) * 0.65f;
      float body  = sinf(phase) * expf(-t * 20.0f) * 0.55f;
      float noise = lp * expf(-t * 11.5f) * 0.78f;
      buf[i]      = clampS8((body + noise) * 122.0f);
    }
    allocAndWriteSample(engine, 1, "CRISP SNARE", buf, 2200, 0, 0, 60);
  }

  // 03: CLOSED HAT (900 bytes one-shot @ C-3 = 16574 Hz)
  {
    uint32_t lfsr = 0x7319u;
    float prev = 0.0f;
    for (int i = 0; i < 900; ++i) {
      float t = i / 16574.0f;
      lfsr    = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u);
      float n = ((int) (lfsr & 0xFF) - 128) / 128.0f;
      float hp = n - prev * 0.75f;
      prev     = n;
      float env = expf(-t * 48.0f);
      buf[i]    = clampS8(hp * env * 110.0f);
    }
    allocAndWriteSample(engine, 2, "CLOSED HAT", buf, 900, 0, 0, 48);
  }

  // 04: ACID BASS (64 bytes looped: C3 @ C-2)
  {
    for (int i = 0; i < 64; ++i) {
      float p   = i / 64.0f;
      float saw = 1.0f - 2.0f * p;
      float sq  = (i < 24) ? 0.65f : -0.65f;
      float sub = sinf(TWO_PI * p);
      buf[i]    = clampS8((saw * 0.45f + sq * 0.30f + sub * 0.40f) * 118.0f);
    }
    allocAndWriteSample(engine, 3, "ACID BASS", buf, 64, 0, 64, 62);
  }

  // 05: PULSE LEAD (32 bytes looped: C4 @ C-2)
  {
    for (int i = 0; i < 32; ++i) {
      float p    = i / 32.0f;
      float pw   = (i < 9) ? 0.85f : -0.85f;
      float harm = 0.35f * sinf(TWO_PI * p * 2.0f);
      buf[i]     = clampS8((pw * 0.75f + harm) * 105.0f);
    }
    allocAndWriteSample(engine, 4, "PULSE LEAD", buf, 32, 0, 32, 56);
  }

  // 06: RAVE MINOR7 CHORD (640 bytes looped: exact 10/12/15/18 integer cycles -> clickless loop)
  {
    for (int i = 0; i < 640; ++i) {
      float p = i / 640.0f;
      float v = sinf(TWO_PI * p * 10.0f) * 0.32f
              + sinf(TWO_PI * p * 12.0f) * 0.28f
              + sinf(TWO_PI * p * 15.0f) * 0.25f
              + sinf(TWO_PI * p * 18.0f) * 0.22f
              + 0.15f * sinf(TWO_PI * p * 20.0f);
      buf[i] = clampS8(v * 110.0f);
    }
    allocAndWriteSample(engine, 5, "RAVE MINOR7", buf, 640, 0, 640, 48);
  }

  // Fill Drum Groove helper for patterns 0..3
  auto fillDrums = [&](int pat, bool fullKit) {
    for (int r = 0; r < 64; ++r) {
      if ((r % 8) == 0 || r == 28 || r == 60) {
        putNote(engine, pat, r, 0, C_2, 1);  // Kick on CH1
      } else if (fullKit && (r % 8) == 4) {
        putNote(engine, pat, r, 0, C_2, 2);  // Snare on CH1
      } else if (fullKit && (r % 4) == 2) {
        putNote(engine, pat, r, 0, C_3, 3, 0x0C, 34);  // Closed Hat offbeat on CH1
      }
    }
  };

  // Fill Bassline helper (A minor progression: A-1, F-1, G-1, E-1)
  static const int bassProg[4] = { A_1, F_1, G_1, E_1 };
  auto fillBass = [&](int pat) {
    for (int bar = 0; bar < 4; ++bar) {
      int root = bassProg[bar];
      int base = bar * 16;
      for (int s = 0; s < 16; s += 2) {
        int note = (s == 4 || s == 12) ? (root + 12) : root;
        putNote(engine, pat, base + s, 1, note, 4);
        if (s == 2 || s == 10)
          putEfx(engine, pat, base + s + 1, 1, 0x0C, 22);
      }
    }
  };

  // Pattern 0: Intro (Speed 6, 125 BPM)
  putEfx(engine, 0, 0, 0, 0x0F, 6);
  putEfx(engine, 0, 0, 1, 0x0F, 125);
  fillDrums(0, false);
  fillBass(0);
  putNote(engine, 0, 0,  3, A_1, 6, 0x0C, 42);
  putNote(engine, 0, 16, 3, F_1, 6, 0x0C, 42);
  putNote(engine, 0, 32, 3, G_1, 6, 0x0C, 42);
  putNote(engine, 0, 48, 3, E_1, 6, 0x0C, 42);

  // Pattern 1: Main Groove + Arp Chords
  fillDrums(1, true);
  fillBass(1);
  static const int leadMel1[16] = {
    A_2, C_3, E_3, A_2, G_2, E_2, C_2, E_2,
    F_2, A_2, C_3, E_3, G_2, B_2, D_3, B_2
  };
  for (int i = 0; i < 16; ++i) {
    int r = i * 4;
    putNote(engine, 1, r, 2, leadMel1[i], 5, 0x04, 0x42);  // Vibrato 42
    putNote(engine, 1, r + 2, 2, -1, 0, 0x0C, 24);         // Echo cut
  }
  putNote(engine, 1, 0,  3, A_1, 6, 0x00, 0x37);  // Arp 037
  putNote(engine, 1, 16, 3, F_1, 6, 0x00, 0x47);  // Arp 047
  putNote(engine, 1, 32, 3, G_1, 6, 0x00, 0x47);
  putNote(engine, 1, 48, 3, E_1, 6, 0x00, 0x37);

  // Pattern 2: Arpeggio Lead Showcase
  fillDrums(2, true);
  fillBass(2);
  static const int arpRoots[8] = { A_2, C_3, F_2, A_2, G_2, B_2, E_2, G_2 };
  static const uint8_t arpCodes[8] = { 0x37, 0x47, 0x47, 0x37, 0x47, 0x3A, 0x37, 0x47 };
  for (int i = 0; i < 8; ++i) {
    int r = i * 8;
    putNote(engine, 2, r, 2, arpRoots[i], 5, 0x00, arpCodes[i]);
    putNote(engine, 2, r + 4, 2, arpRoots[i] + 12, 5, 0x0A, 0x04);
    putNote(engine, 2, r + 6, 2, -1, 0, 0x0A, 0x06);
  }
  putNote(engine, 2, 0,  3, A_1, 6, 0x0C, 46);
  putNote(engine, 2, 32, 3, G_1, 6, 0x0C, 46);
  putNote(engine, 2, 48, 3, E_1, 6, 0x04, 0x53);

  // Pattern 3: Climax
  fillDrums(3, true);
  fillBass(3);
  for (int r = 0; r < 64; r += 2) {
    int baseNote = (r < 16) ? A_2 : (r < 32 ? F_2 : (r < 48 ? G_2 : E_2));
    int offset   = (r % 8 == 0) ? 0 : ((r % 8 == 2) ? 7 : ((r % 8 == 4) ? 12 : 7));
    putNote(engine, 3, r, 2, baseNote + offset, 5, 0x0C, (r % 4 == 0) ? 58 : 38);
  }
  putNote(engine, 3, 0,  3, A_1, 6, 0x00, 0x37);
  putNote(engine, 3, 16, 3, F_1, 6, 0x00, 0x47);
  putNote(engine, 3, 32, 3, G_1, 6, 0x00, 0x47);
  putNote(engine, 3, 48, 3, E_1, 6, 0x00, 0x37);

  engine.playSong(0, 0);
  engine.stop();  // Start ready to play on user trigger (or auto-ready)
  return true;
}

} // namespace modtracker
