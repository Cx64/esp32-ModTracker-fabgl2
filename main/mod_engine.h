#pragma once

#include <stddef.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soundgen.h"

namespace modtracker {

static constexpr int MAX_CHANNELS     = 8;
static constexpr int MAX_SAMPLES      = 31;
static constexpr int ROWS_PER_PATTERN = 64;
static constexpr int MAX_ORDER        = 128;
static constexpr int MAX_PATTERNS     = 64;
static constexpr int SCOPE_LEN        = 64;
static constexpr int BLOCK_SIZE       = 16;
static constexpr int DEFAULT_RATE     = 32000;
static constexpr int PAULA_PAL_CLOCK  = 3546895;

struct ModSample {
  char          name[23];
  int8_t const *data;
  uint32_t      length;       // bytes
  uint32_t      repeatStart;  // bytes
  uint32_t      repeatLen;    // bytes (loop active when > 2)
  int8_t        finetune;     // -8..+7
  uint8_t       volume;       // 0..64
};

struct ModCell {
  uint16_t period;  // Amiga period (0 = empty, typically 113..856)
  uint8_t  sample;  // 0 = none, 1..31
  uint8_t  effect;  // 0x0..0xF
  uint8_t  param;   // 0x00..0xFF
};

struct ModSong {
  char      title[21];
  uint8_t   numChannels;
  uint8_t   songLength;
  uint8_t   restartPos;
  uint8_t   order[MAX_ORDER];
  uint8_t   numPatterns;
  ModSample samples[MAX_SAMPLES];
  ModCell * patternData;      // flat [numPatterns * 64 * numChannels] in arena
};

// Period <-> Note conversion helpers (notes 0..35 = C-1..B-3, -1 = none)
int      periodToNoteIndex(uint16_t period);
uint16_t noteIndexToPeriod(int noteIndex, int finetune = 0);
void     periodToNoteName(uint16_t period, char out[4]);

class ModEngine {
public:
  ModEngine();
  ~ModEngine();

  bool begin(fabgl::SoundGenerator * soundGenerator);

  // Single-arena allocator for .MOD data (PSRAM on ESP32-PICO, DRAM fallback)
  uint8_t * arenaAlloc(size_t size);
  void      resetArena();
  size_t    arenaSize() const { return m_arenaSize; }
  size_t    arenaUsed() const { return m_arenaUsed; }
  bool      arenaInPSRAM() const { return m_arenaInPSRAM; }
  static void safeCopy(void * dest, void const * src, size_t count);

  // Song management (stops playback and syncs ISR safely before replacing data)
  void prepareNewSong(const char * title, int numChannels, int numPatterns);
  bool loadFromFile(const char * path);
  bool loadFromMemory(const uint8_t * data, size_t size);
  bool saveToFile(const char * path) const;

  ModSong &       song()       { return m_song; }
  ModSong const & song() const { return m_song; }

  ModCell cell(int pattern, int row, int ch) const;
  void    setCell(int pattern, int row, int ch, ModCell const & cell);

  // Transport
  void playSong(int startOrder = 0, int startRow = 0);
  void playPattern(int pattern, int startRow = 0);
  void stop();
  void waitRender();

  // Live preview / jamming from keyboard
  void triggerLiveNote(int ch, int noteIndex, int sampleIdx1Based);

  // Runtime controls
  void setMasterVolume(int vol0to127);
  int  masterVolume() { return m_channel.volume(); }

  void setChannelMute(int ch, bool muted);
  bool channelMute(int ch) const;

  void setLedFilter(bool enabled) { m_ledFilter = enabled; }
  bool ledFilter() const          { return m_ledFilter; }

  void setCubicInterp(bool enabled) { m_cubicInterp = enabled; }
  bool cubicInterp() const          { return m_cubicInterp; }

  void setSpeed(int speed);
  void setBPM(int bpm);

  // Live playback telemetry (safe for UI polling)
  bool playing() const        { return m_playing; }
  bool patternLoopMode() const{ return m_patternOnly; }
  int  orderPos() const       { return m_orderPos; }
  int  currentPattern() const { return m_currentPattern; }
  int  currentRow() const     { return m_row; }
  int  speed() const          { return m_speed; }
  int  bpm() const            { return m_bpm; }

  // Channel scopes & meters
  void copyScope(int ch, int8_t out[SCOPE_LEN]) const;
  int  channelVU(int ch) const;  // 0..64

private:
  struct ChannelState {
    int8_t const * data;
    uint32_t       length;
    uint32_t       repeatStart;
    uint32_t       repeatLen;
    bool           active;

    uint32_t       index;
    uint32_t       frac;          // Q16
    uint32_t       inc;           // Q16

    uint8_t        sampleNum;     // 1..31
    int16_t        volume;        // 0..64
    uint16_t       period;        // active base period
    uint16_t       renderPeriod;  // period after arp/vib
    int8_t         finetune;

    uint8_t        effect;
    uint8_t        param;
    uint16_t       portaTarget;
    uint8_t        portaSpeed;
    uint8_t        vibratoParam;
    uint8_t        vibratoPos;
    uint8_t        tremoloParam;
    uint8_t        tremoloPos;
    uint8_t        sampleOffset;

    int8_t         patLoopRow;
    uint8_t        patLoopCount;
    bool           mute;

    int8_t         volDelta;      // tremolo offset
    uint8_t        vu;            // 0..64
    int32_t        currentVolQ12; // smoothed channel volume (Q12: 0..64<<12)
  };

  struct LiveHit {
    uint8_t ch;
    uint8_t noteIndex;
    uint8_t sampleIdx;  // 1..31
  };

  class AudioChannel : public fabgl::WaveformGenerator {
  public:
    explicit AudioChannel(ModEngine * eng) : m_eng(eng), m_pos(BLOCK_SIZE) {}
    int getSample16() override
    {
      if (m_pos >= BLOCK_SIZE) {
        m_eng->renderBlock(m_block);
        m_pos = 0;
      }
      return m_block[m_pos++];
    }
    int getSample() override
    {
      int x = (getSample16() + 128) >> 8;
      return x > 127 ? 127 : (x < -127 ? -127 : x);
    }
    void setFrequency(int) override {}

  private:
    ModEngine * m_eng;
    int16_t     m_block[BLOCK_SIZE];
    int         m_pos;
  };

  void allocArena();
  void renderBlock(int16_t * dest);
  void resetChannels();
  void processTick();
  void processRow();
  void applyNoteOnChannel(int ch, ModCell const & cell, bool isDelayed);
  void updateChannelIncrement(ChannelState & cs, uint16_t period);

  fabgl::SoundGenerator * m_soundGenerator = nullptr;
  int                     m_sampleRate     = DEFAULT_RATE;
  AudioChannel            m_channel;

  uint8_t *               m_arena          = nullptr;
  size_t                  m_arenaSize      = 0;
  size_t                  m_arenaUsed      = 0;
  bool                    m_arenaInPSRAM   = false;

  ModSong                 m_song           = {};
  ChannelState            m_ch[MAX_CHANNELS] = {};

  static constexpr int HIT_QUEUE_SIZE = 16;
  LiveHit                 m_hits[HIT_QUEUE_SIZE] = {};
  volatile int            m_hitsWrite = 0;
  volatile int            m_hitsRead  = 0;

  volatile bool           m_playing        = false;
  volatile bool           m_patternOnly    = false;
  volatile int            m_orderPos       = 0;
  volatile int            m_currentPattern = 0;
  volatile int            m_row            = 0;
  volatile int            m_tick           = 0;
  volatile int            m_speed          = 6;
  volatile int            m_bpm            = 125;
  int32_t                 m_samplesToTick  = 0;

  int                     m_jumpOrder      = -1;
  int                     m_breakRow       = -1;
  int                     m_patternDelay   = 0;

  volatile bool           m_ledFilter      = false;
  volatile bool           m_cubicInterp    = true;
  int32_t                 m_lpX1           = 0;
  int32_t                 m_lpX2           = 0;
  int32_t                 m_lpY1           = 0;
  int32_t                 m_lpY2           = 0;
  int32_t                 m_dcPrevIn       = 0;
  int32_t                 m_dcPrevOut      = 0;

  int8_t                  m_scope[MAX_CHANNELS][SCOPE_LEN] = {};
  volatile uint8_t        m_scopePos[MAX_CHANNELS]         = {};
  volatile uint32_t       m_renderCount                    = 0;
};

} // namespace modtracker
