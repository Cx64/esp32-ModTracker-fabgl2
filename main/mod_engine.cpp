#include "mod_engine.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_memory_utils.h"

namespace modtracker {

// Standard ProTracker period table: 16 finetunes (-8..+7 stored as 0..7, -8..-1 -> indices 0..15)
// 36 notes: C-1 .. B-3
static const uint16_t PT_PERIODS[16][36] = {
  // 0
  { 856,808,762,720,678,640,604,570,538,508,480,453,
    428,404,381,360,339,320,302,285,269,254,240,226,
    214,202,190,180,170,160,151,143,135,127,120,113 },
  // +1
  { 850,802,757,715,674,637,601,567,535,505,477,450,
    425,401,379,357,337,318,300,284,268,253,239,225,
    213,201,189,179,169,159,150,142,134,126,119,113 },
  // +2
  { 844,796,752,709,670,632,597,563,532,502,474,447,
    422,398,376,355,335,316,298,282,266,251,237,224,
    211,199,188,177,167,158,149,141,133,125,118,112 },
  // +3
  { 838,791,746,704,665,628,592,559,528,498,470,444,
    419,395,373,352,332,314,296,280,264,249,235,222,
    209,198,187,176,166,157,148,140,132,125,118,111 },
  // +4
  { 832,785,741,699,660,623,588,555,524,495,467,441,
    416,392,370,350,330,312,294,278,262,247,233,220,
    208,196,185,175,165,156,147,139,131,124,117,110 },
  // +5
  { 826,779,736,694,655,619,584,551,520,491,463,437,
    413,390,368,347,328,309,292,276,260,245,232,219,
    206,195,184,174,164,155,146,138,130,123,116,109 },
  // +6
  { 820,774,730,689,651,614,580,547,516,487,460,434,
    410,387,365,345,325,307,290,274,258,244,230,217,
    205,193,183,172,163,154,145,137,129,122,115,109 },
  // +7
  { 814,768,725,684,646,610,575,543,513,484,457,431,
    407,384,363,342,323,305,288,272,256,242,228,216,
    204,192,181,171,161,152,144,136,128,121,114,108 },
  // -8
  { 907,856,808,762,720,678,640,604,570,538,508,480,
    453,428,404,381,360,339,320,302,285,269,254,240,
    226,214,202,190,180,170,160,151,143,135,127,120 },
  // -7
  { 900,850,802,757,715,675,636,601,567,535,505,477,
    450,425,401,379,357,337,318,300,284,268,253,238,
    225,212,200,189,179,169,159,150,142,134,126,119 },
  // -6
  { 894,844,796,752,709,670,632,597,563,532,502,474,
    447,422,398,376,355,335,316,298,282,266,251,237,
    223,211,199,188,177,167,158,149,141,133,125,118 },
  // -5
  { 887,838,791,746,704,665,628,592,559,528,498,470,
    444,419,395,373,352,332,314,296,280,264,249,235,
    222,209,198,187,176,166,157,148,140,132,125,118 },
  // -4
  { 881,832,785,741,699,660,623,588,555,524,494,467,
    441,416,392,370,350,330,312,294,278,262,247,233,
    220,208,196,185,175,165,156,147,139,131,123,117 },
  // -3
  { 875,826,779,736,694,655,619,584,551,520,491,463,
    437,413,390,368,347,328,309,292,276,260,245,232,
    219,206,195,184,174,164,155,146,138,130,123,116 },
  // -2
  { 868,820,774,730,689,651,614,580,547,516,487,460,
    434,410,387,365,345,325,307,290,274,258,244,230,
    217,205,193,183,172,163,154,145,137,129,122,115 },
  // -1
  { 862,814,768,725,684,646,610,575,543,513,484,457,
    431,407,384,363,342,323,305,288,272,256,242,228,
    216,203,192,181,171,161,152,144,136,128,121,114 },
};

static const uint8_t SINE_LUT[32] = {
    0,  24,  49,  74,  97, 120, 141, 161,
  180, 197, 212, 224, 235, 244, 250, 253,
  255, 253, 250, 244, 235, 224, 212, 197,
  180, 161, 141, 120,  97,  74,  49,  24
};

static const char * NOTE_NAMES[12] = {
  "C-", "C#", "D-", "D#", "E-", "F-",
  "F#", "G-", "G#", "A-", "A#", "B-"
};

int periodToNoteIndex(uint16_t period)
{
  if (period == 0)
    return -1;
  int bestIdx  = 0;
  int bestDiff = 100000;
  for (int i = 0; i < 36; ++i) {
    int d = abs((int) period - (int) PT_PERIODS[0][i]);
    if (d < bestDiff) {
      bestDiff = d;
      bestIdx  = i;
    }
  }
  return bestIdx;
}

uint16_t noteIndexToPeriod(int noteIndex, int finetune)
{
  if (noteIndex < 0)
    noteIndex = 0;
  if (noteIndex > 35)
    noteIndex = 35;
  int ft = finetune & 0x0F;
  return PT_PERIODS[ft][noteIndex];
}

void periodToNoteName(uint16_t period, char out[4])
{
  if (period == 0) {
    out[0] = '-';
    out[1] = '-';
    out[2] = '-';
    out[3] = '\0';
    return;
  }
  int note = periodToNoteIndex(period);
  int semi = note % 12;
  int oct  = 1 + note / 12;
  out[0] = NOTE_NAMES[semi][0];
  out[1] = NOTE_NAMES[semi][1];
  out[2] = (char) ('0' + oct);
  out[3] = '\0';
}

static inline int iclamp(int v, int lo, int hi)
{
  return v < lo ? lo : (v > hi ? hi : v);
}

static inline int imin(int a, int b)
{
  return a < b ? a : b;
}

static inline int imax(int a, int b)
{
  return a > b ? a : b;
}

static inline uint32_t umin(uint32_t a, uint32_t b)
{
  return a < b ? a : b;
}

static inline int softClip(int x)
{
  constexpr int HEADROOM = 24576;
  constexpr int R        = 32767 - HEADROOM;
  int a = x < 0 ? -x : x;
  if (a <= HEADROOM)
    return x;
  int u = a - HEADROOM;
  if (u > R * 31)
    u = R * 31;
  int y = HEADROOM + R * u / (R + u);
  return x < 0 ? -y : y;
}

ModEngine::ModEngine()
  : m_channel(this)
{
  m_channel.setVolume(127);
  memset(&m_song, 0, sizeof(m_song));
  m_song.numChannels = 4;
  m_song.songLength  = 1;
}

ModEngine::~ModEngine()
{
  if (m_soundGenerator)
    m_soundGenerator->detach(&m_channel);
  free(m_arena);
  m_arena = nullptr;
}

void ModEngine::allocArena()
{
  if (m_arena)
    return;
  constexpr size_t PSRAM_ARENA_SIZE = 2560 * 1024;  // 2.5 MB in PSRAM
  constexpr size_t DRAM_ARENA_SIZE  = 64 * 1024;    // fallback without PSRAM
  m_arena = (uint8_t *) heap_caps_malloc(PSRAM_ARENA_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (m_arena) {
    m_arenaSize    = PSRAM_ARENA_SIZE;
    m_arenaInPSRAM = true;
  } else {
    m_arena = (uint8_t *) heap_caps_malloc(DRAM_ARENA_SIZE, MALLOC_CAP_8BIT);
    m_arenaSize    = m_arena ? DRAM_ARENA_SIZE : 0;
    m_arenaInPSRAM = false;
  }
  m_arenaUsed = 0;
}

void ModEngine::resetArena()
{
  m_arenaUsed = 0;
}

uint8_t * ModEngine::arenaAlloc(size_t size)
{
  if (!m_arena || size == 0)
    return nullptr;
  // 4-byte align
  size_t aligned = (m_arenaUsed + 3u) & ~3u;
  if (aligned + size > m_arenaSize)
    return nullptr;
  uint8_t * ptr = m_arena + aligned;
  m_arenaUsed = aligned + size;
  return ptr;
}

// ESP32 rev < 3 PSRAM store-before-load erratum workaround
void ModEngine::safeCopy(void * dest, void const * src, size_t count)
{
  if (!dest || !src || count == 0)
    return;
  uint8_t *       d = (uint8_t *) dest;
  uint8_t const * s = (uint8_t const *) src;
  if (esp_ptr_external_ram(dest)) {
    for (size_t i = 0; i < count; ++i) {
      d[i] = s[i];
      __asm__ __volatile__ ("memw");
    }
    return;
  }
  memcpy(d, s, count);
}

bool ModEngine::begin(fabgl::SoundGenerator * soundGenerator)
{
  m_soundGenerator = soundGenerator;
  allocArena();
  soundGenerator->attach(&m_channel);
  m_channel.enable(true);
  soundGenerator->play(true);
  m_sampleRate = soundGenerator->sampleRate();
  return m_arena != nullptr;
}

void ModEngine::waitRender()
{
  if (!m_soundGenerator || !m_soundGenerator->playing())
    return;
  uint32_t start = m_renderCount;
  for (int i = 0; i < 50 && m_renderCount - start < 2; ++i)
    vTaskDelay(1);
}

void ModEngine::resetChannels()
{
  for (int i = 0; i < MAX_CHANNELS; ++i) {
    bool keptMute = m_ch[i].mute;
    memset(&m_ch[i], 0, sizeof(ChannelState));
    m_ch[i].mute = keptMute;
  }
  memset(m_scope, 0, sizeof(m_scope));
  for (int i = 0; i < MAX_CHANNELS; ++i)
    m_scopePos[i] = 0;
  m_lpX1      = 0;
  m_lpX2      = 0;
  m_lpY1      = 0;
  m_lpY2      = 0;
  m_dcPrevIn  = 0;
  m_dcPrevOut = 0;
}

void ModEngine::prepareNewSong(const char * title, int numChannels, int numPatterns)
{
  stop();
  waitRender();
  resetArena();
  resetChannels();

  memset(&m_song, 0, sizeof(m_song));
  if (title)
    strlcpy(m_song.title, title, sizeof(m_song.title));
  m_song.numChannels = (uint8_t) iclamp(numChannels, 1, MAX_CHANNELS);
  m_song.songLength  = 1;
  m_song.numPatterns = (uint8_t) iclamp(numPatterns, 1, MAX_PATTERNS);

  size_t cellBytes = (size_t) m_song.numPatterns * ROWS_PER_PATTERN * m_song.numChannels * sizeof(ModCell);
  m_song.patternData = (ModCell *) arenaAlloc(cellBytes);
  if (m_song.patternData) {
    static const ModCell zeroCell = {};
    for (size_t i = 0; i < cellBytes / sizeof(ModCell); ++i)
      safeCopy(&m_song.patternData[i], &zeroCell, sizeof(ModCell));
  }

  m_speed = 6;
  m_bpm   = 125;
  m_orderPos = 0;
  m_currentPattern = 0;
  m_row = 0;
}

ModCell ModEngine::cell(int pattern, int row, int ch) const
{
  if (!m_song.patternData || pattern < 0 || pattern >= m_song.numPatterns ||
      row < 0 || row >= ROWS_PER_PATTERN || ch < 0 || ch >= m_song.numChannels)
    return ModCell{};
  size_t idx = ((size_t) pattern * ROWS_PER_PATTERN + (size_t) row) * m_song.numChannels + (size_t) ch;
  return m_song.patternData[idx];
}

void ModEngine::setCell(int pattern, int row, int ch, ModCell const & c)
{
  if (!m_song.patternData || pattern < 0 || pattern >= m_song.numPatterns ||
      row < 0 || row >= ROWS_PER_PATTERN || ch < 0 || ch >= m_song.numChannels)
    return;
  size_t idx = ((size_t) pattern * ROWS_PER_PATTERN + (size_t) row) * m_song.numChannels + (size_t) ch;
  safeCopy(&m_song.patternData[idx], &c, sizeof(ModCell));
}

static uint16_t readBE16(uint8_t const * p)
{
  return (uint16_t) ((p[0] << 8) | p[1]);
}

bool ModEngine::loadFromFile(const char * path)
{
  FILE * f = fopen(path, "rb");
  if (!f)
    return false;

  fseek(f, 0, SEEK_END);
  long fsize = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (fsize < 1084 || fsize > (long) m_arenaSize) {
    fclose(f);
    return false;
  }

  uint8_t header[1084];
  if (fread(header, 1, 1084, f) != 1084) {
    fclose(f);
    return false;
  }

  // Detect tag at offset 1080
  char tag[5] = { (char) header[1080], (char) header[1081], (char) header[1082], (char) header[1083], 0 };
  int channels    = 4;
  int sampleCount = 31;
  bool recognizedTag = true;

  if (memcmp(tag, "M.K.", 4) == 0 || memcmp(tag, "M!K!", 4) == 0 ||
      memcmp(tag, "4CHN", 4) == 0 || memcmp(tag, "FLT4", 4) == 0) {
    channels = 4;
  } else if (memcmp(tag, "6CHN", 4) == 0) {
    channels = 6;
  } else if (memcmp(tag, "8CHN", 4) == 0 || memcmp(tag, "FLT8", 4) == 0) {
    channels = 8;
  } else {
    recognizedTag = false;
    sampleCount   = 15;
    channels      = 4;
  }

  int songTableOffset = 20 + sampleCount * 30;
  uint8_t songLen     = header[songTableOffset];
  uint8_t restartPos  = header[songTableOffset + 1];
  if (songLen == 0 || songLen > 128)
    songLen = 1;

  int maxPat = 0;
  for (int i = 0; i < 128; ++i) {
    uint8_t p = header[songTableOffset + 2 + i];
    if (p > maxPat)
      maxPat = p;
  }
  int numPatterns = maxPat + 1;
  if (numPatterns > MAX_PATTERNS) {
    fclose(f);
    return false;
  }

  size_t patOffset     = recognizedTag ? 1084 : (size_t) (songTableOffset + 130);
  size_t patBytesTotal = (size_t) numPatterns * ROWS_PER_PATTERN * channels * 4;
  if (patOffset + patBytesTotal > (size_t) fsize) {
    fclose(f);
    return false;
  }

  stop();
  waitRender();
  resetArena();
  resetChannels();

  memset(&m_song, 0, sizeof(m_song));
  memcpy(m_song.title, header, 20);
  m_song.title[20]   = '\0';
  m_song.numChannels = (uint8_t) channels;
  m_song.songLength  = songLen;
  m_song.restartPos  = restartPos < songLen ? restartPos : 0;
  memcpy(m_song.order, &header[songTableOffset + 2], 128);
  m_song.numPatterns = (uint8_t) numPatterns;

  for (int i = 0; i < sampleCount; ++i) {
    uint8_t const * sh = &header[20 + i * 30];
    memcpy(m_song.samples[i].name, sh, 22);
    m_song.samples[i].name[22] = '\0';
    m_song.samples[i].length   = (uint32_t) readBE16(&sh[22]) * 2u;
    int8_t ft = (int8_t) (sh[24] & 0x0F);
    if (ft > 7)
      ft = (int8_t) (ft - 16);
    m_song.samples[i].finetune    = ft;
    m_song.samples[i].volume      = (uint8_t) iclamp(sh[25], 0, 64);
    m_song.samples[i].repeatStart = (uint32_t) readBE16(&sh[26]) * 2u;
    m_song.samples[i].repeatLen   = (uint32_t) readBE16(&sh[28]) * 2u;
    if (m_song.samples[i].repeatStart + m_song.samples[i].repeatLen > m_song.samples[i].length) {
      if (m_song.samples[i].repeatStart >= m_song.samples[i].length) {
        m_song.samples[i].repeatStart = 0;
        m_song.samples[i].repeatLen   = 0;
      } else {
        m_song.samples[i].repeatLen = m_song.samples[i].length - m_song.samples[i].repeatStart;
      }
    }
  }

  size_t cellCount  = (size_t) numPatterns * ROWS_PER_PATTERN * channels;
  m_song.patternData = (ModCell *) arenaAlloc(cellCount * sizeof(ModCell));
  if (!m_song.patternData) {
    fclose(f);
    return false;
  }

  fseek(f, (long) patOffset, SEEK_SET);
  uint8_t rowBuf[8 * 4];
  size_t cellIdx = 0;
  for (int pat = 0; pat < numPatterns; ++pat) {
    for (int row = 0; row < ROWS_PER_PATTERN; ++row) {
      if (fread(rowBuf, 4, (size_t) channels, f) != (size_t) channels) {
        fclose(f);
        return false;
      }
      for (int ch = 0; ch < channels; ++ch) {
        uint8_t const * b = &rowBuf[ch * 4];
        ModCell c;
        c.period = (uint16_t) (((b[0] & 0x0F) << 8) | b[1]);
        c.sample = (uint8_t) ((b[0] & 0xF0) | (b[2] >> 4));
        if (c.sample > MAX_SAMPLES)
          c.sample = 0;
        c.effect = (uint8_t) (b[2] & 0x0F);
        c.param  = b[3];
        safeCopy(&m_song.patternData[cellIdx++], &c, sizeof(ModCell));
      }
    }
  }

  // Stream sample payloads into arena
  uint8_t ioBuf[1024];
  for (int i = 0; i < sampleCount; ++i) {
    uint32_t len = m_song.samples[i].length;
    if (len == 0)
      continue;
    uint8_t * dst = arenaAlloc(len);
    if (!dst) {
      m_song.samples[i].length = 0;
      fseek(f, (long) len, SEEK_CUR);
      continue;
    }
    uint32_t rem = len;
    uint32_t off = 0;
    while (rem > 0) {
      size_t chunk = rem < sizeof(ioBuf) ? rem : sizeof(ioBuf);
      size_t got   = fread(ioBuf, 1, chunk, f);
      if (got == 0) {
        memset(ioBuf, 0, chunk);
        safeCopy(dst + off, ioBuf, chunk);
        break;
      }
      safeCopy(dst + off, ioBuf, got);
      off += (uint32_t) got;
      rem -= (uint32_t) got;
    }
    m_song.samples[i].data = (int8_t const *) dst;
  }

  fclose(f);
  m_speed          = 6;
  m_bpm            = 125;
  m_orderPos       = 0;
  m_currentPattern = m_song.order[0] < m_song.numPatterns ? m_song.order[0] : 0;
  m_row            = 0;
  return true;
}

bool ModEngine::loadFromMemory(const uint8_t * data, size_t size)
{
  if (!data || size < 1084)
    return false;

  char tag[5] = { (char) data[1080], (char) data[1081], (char) data[1082], (char) data[1083], 0 };
  int channels = 4;
  if (memcmp(tag, "6CHN", 4) == 0)
    channels = 6;
  else if (memcmp(tag, "8CHN", 4) == 0 || memcmp(tag, "FLT8", 4) == 0)
    channels = 8;

  uint8_t songLen = data[950];
  if (songLen == 0 || songLen > 128)
    songLen = 1;
  int maxPat = 0;
  for (int i = 0; i < 128; ++i)
    if (data[952 + i] > maxPat)
      maxPat = data[952 + i];
  int numPatterns = maxPat + 1;
  if (numPatterns > MAX_PATTERNS)
    return false;

  size_t patOffset = 1084;
  size_t patBytes  = (size_t) numPatterns * ROWS_PER_PATTERN * channels * 4;
  if (patOffset + patBytes > size)
    return false;

  stop();
  waitRender();
  resetArena();
  resetChannels();

  memset(&m_song, 0, sizeof(m_song));
  memcpy(m_song.title, data, 20);
  m_song.title[20]   = '\0';
  m_song.numChannels = (uint8_t) channels;
  m_song.songLength  = songLen;
  m_song.restartPos  = data[951] < songLen ? data[951] : 0;
  memcpy(m_song.order, &data[952], 128);
  m_song.numPatterns = (uint8_t) numPatterns;

  for (int i = 0; i < 31; ++i) {
    uint8_t const * sh = &data[20 + i * 30];
    memcpy(m_song.samples[i].name, sh, 22);
    m_song.samples[i].name[22] = '\0';
    m_song.samples[i].length   = (uint32_t) readBE16(&sh[22]) * 2u;
    int8_t ft = (int8_t) (sh[24] & 0x0F);
    if (ft > 7)
      ft = (int8_t) (ft - 16);
    m_song.samples[i].finetune    = ft;
    m_song.samples[i].volume      = (uint8_t) iclamp(sh[25], 0, 64);
    m_song.samples[i].repeatStart = (uint32_t) readBE16(&sh[26]) * 2u;
    m_song.samples[i].repeatLen   = (uint32_t) readBE16(&sh[28]) * 2u;
  }

  size_t cellCount = (size_t) numPatterns * ROWS_PER_PATTERN * channels;
  m_song.patternData = (ModCell *) arenaAlloc(cellCount * sizeof(ModCell));
  if (!m_song.patternData)
    return false;

  size_t off = patOffset;
  for (size_t idx = 0; idx < cellCount; ++idx, off += 4) {
    ModCell c;
    c.period = (uint16_t) (((data[off] & 0x0F) << 8) | data[off + 1]);
    c.sample = (uint8_t) ((data[off] & 0xF0) | (data[off + 2] >> 4));
    if (c.sample > MAX_SAMPLES)
      c.sample = 0;
    c.effect = (uint8_t) (data[off + 2] & 0x0F);
    c.param  = data[off + 3];
    safeCopy(&m_song.patternData[idx], &c, sizeof(ModCell));
  }

  for (int i = 0; i < 31; ++i) {
    uint32_t len = m_song.samples[i].length;
    if (len == 0 || off + len > size) {
      m_song.samples[i].length = 0;
      continue;
    }
    uint8_t * dst = arenaAlloc(len);
    if (!dst) {
      m_song.samples[i].length = 0;
      continue;
    }
    safeCopy(dst, data + off, len);
    m_song.samples[i].data = (int8_t const *) dst;
    off += len;
  }

  m_speed          = 6;
  m_bpm            = 125;
  m_orderPos       = 0;
  m_currentPattern = m_song.order[0] < m_song.numPatterns ? m_song.order[0] : 0;
  m_row            = 0;
  return true;
}

static void writeBE16(uint8_t * p, uint16_t v)
{
  p[0] = (uint8_t) (v >> 8);
  p[1] = (uint8_t) (v & 0xFF);
}

bool ModEngine::saveToFile(const char * path) const
{
  if (!path || !m_song.patternData)
    return false;
  FILE * f = fopen(path, "wb");
  if (!f)
    return false;

  uint8_t header[1084] = {};
  memcpy(header, m_song.title, 20);
  for (int i = 0; i < 31; ++i) {
    uint8_t * sh = &header[20 + i * 30];
    memcpy(sh, m_song.samples[i].name, 22);
    writeBE16(&sh[22], (uint16_t) (m_song.samples[i].length / 2u));
    sh[24] = (uint8_t) (m_song.samples[i].finetune & 0x0F);
    sh[25] = m_song.samples[i].volume;
    writeBE16(&sh[26], (uint16_t) (m_song.samples[i].repeatStart / 2u));
    uint16_t repWords = (uint16_t) (m_song.samples[i].repeatLen / 2u);
    writeBE16(&sh[28], repWords > 0 ? repWords : 1);
  }
  header[950] = m_song.songLength;
  header[951] = m_song.restartPos;
  memcpy(&header[952], m_song.order, 128);
  const char * tag = (m_song.numChannels == 8) ? "8CHN" : (m_song.numChannels == 6 ? "6CHN" : "M.K.");
  memcpy(&header[1080], tag, 4);

  if (fwrite(header, 1, 1084, f) != 1084) {
    fclose(f);
    return false;
  }

  for (int pat = 0; pat < m_song.numPatterns; ++pat) {
    for (int row = 0; row < ROWS_PER_PATTERN; ++row) {
      for (int ch = 0; ch < m_song.numChannels; ++ch) {
        ModCell c = cell(pat, row, ch);
        uint8_t b[4];
        b[0] = (uint8_t) ((c.sample & 0xF0) | ((c.period >> 8) & 0x0F));
        b[1] = (uint8_t) (c.period & 0xFF);
        b[2] = (uint8_t) (((c.sample & 0x0F) << 4) | (c.effect & 0x0F));
        b[3] = c.param;
        if (fwrite(b, 1, 4, f) != 4) {
          fclose(f);
          return false;
        }
      }
    }
  }

  for (int i = 0; i < 31; ++i) {
    uint32_t len = m_song.samples[i].length & ~1u;
    if (len > 0 && m_song.samples[i].data) {
      if (fwrite(m_song.samples[i].data, 1, len, f) != len) {
        fclose(f);
        return false;
      }
    }
  }

  fclose(f);
  return true;
}

void ModEngine::playSong(int startOrder, int startRow)
{
  stop();
  waitRender();
  resetChannels();
  m_patternOnly    = false;
  m_orderPos       = iclamp(startOrder, 0, imax(0, (int) m_song.songLength - 1));
  m_currentPattern = m_song.order[m_orderPos] < m_song.numPatterns ? m_song.order[m_orderPos] : 0;
  m_row            = iclamp(startRow, 0, ROWS_PER_PATTERN - 1);
  m_tick           = 0;
  m_samplesToTick  = 0;
  m_jumpOrder      = -1;
  m_breakRow       = -1;
  m_patternDelay   = 0;
  m_playing        = true;
}

void ModEngine::playPattern(int pattern, int startRow)
{
  stop();
  waitRender();
  resetChannels();
  m_patternOnly    = true;
  m_currentPattern = iclamp(pattern, 0, imax(0, (int) m_song.numPatterns - 1));
  m_row            = iclamp(startRow, 0, ROWS_PER_PATTERN - 1);
  m_tick           = 0;
  m_samplesToTick  = 0;
  m_jumpOrder      = -1;
  m_breakRow       = -1;
  m_patternDelay   = 0;
  m_playing        = true;
}

void ModEngine::stop()
{
  m_playing = false;
  for (int i = 0; i < MAX_CHANNELS; ++i)
    m_ch[i].active = false;
}

void ModEngine::setMasterVolume(int vol0to127)
{
  m_channel.setVolume(iclamp(vol0to127, 0, 127));
}

void ModEngine::setChannelMute(int ch, bool muted)
{
  if (ch >= 0 && ch < MAX_CHANNELS)
    m_ch[ch].mute = muted;
}

bool ModEngine::channelMute(int ch) const
{
  return (ch >= 0 && ch < MAX_CHANNELS) ? m_ch[ch].mute : false;
}

void ModEngine::setSpeed(int speed)
{
  m_speed = iclamp(speed, 1, 31);
}

void ModEngine::setBPM(int bpm)
{
  m_bpm = iclamp(bpm, 32, 255);
}

void ModEngine::triggerLiveNote(int ch, int noteIndex, int sampleIdx1Based)
{
  if (ch < 0 || ch >= m_song.numChannels || noteIndex < 0 || noteIndex > 35)
    return;
  if (sampleIdx1Based < 1 || sampleIdx1Based > MAX_SAMPLES)
    return;
  int w    = m_hitsWrite;
  int next = (w + 1) % HIT_QUEUE_SIZE;
  if (next == m_hitsRead)
    return;
  m_hits[w] = { (uint8_t) ch, (uint8_t) noteIndex, (uint8_t) sampleIdx1Based };
  __sync_synchronize();
  m_hitsWrite = next;
}

void ModEngine::copyScope(int ch, int8_t out[SCOPE_LEN]) const
{
  if (ch < 0 || ch >= MAX_CHANNELS) {
    memset(out, 0, SCOPE_LEN);
    return;
  }
  uint8_t head = m_scopePos[ch];
  for (int i = 0; i < SCOPE_LEN; ++i)
    out[i] = m_scope[ch][(head + i) & (SCOPE_LEN - 1)];
}

int ModEngine::channelVU(int ch) const
{
  return (ch >= 0 && ch < MAX_CHANNELS) ? m_ch[ch].vu : 0;
}

void ModEngine::updateChannelIncrement(ChannelState & cs, uint16_t period)
{
  if (period < 54)
    period = 54;
  uint32_t freqHz = PAULA_PAL_CLOCK / (uint32_t) period;
  cs.inc = (uint32_t) (((uint64_t) freqHz << 16) / (uint32_t) m_sampleRate);
}

void ModEngine::applyNoteOnChannel(int ch, ModCell const & cell, bool isDelayed)
{
  ChannelState & cs = m_ch[ch];

  uint8_t eff   = cell.effect;
  uint8_t param = cell.param;
  if (!isDelayed) {
    cs.effect   = eff;
    cs.param    = param;
    cs.volDelta = 0;
  }

  // Note Delay (EDx where x > 0) defers trigger to tick x
  if (!isDelayed && eff == 0x0E && (param >> 4) == 0x0D && (param & 0x0F) > 0)
    return;

  if (cell.sample > 0 && cell.sample <= MAX_SAMPLES) {
    ModSample const & smp = m_song.samples[cell.sample - 1];
    cs.sampleNum = cell.sample;
    cs.volume    = smp.volume;
    cs.finetune  = smp.finetune;
    cs.data      = smp.data;
    cs.length    = smp.length;
    cs.repeatStart = smp.repeatStart;
    cs.repeatLen   = smp.repeatLen;
  }

  bool isTonePorta = (eff == 0x03 || eff == 0x05);
  if (cell.period > 0) {
    int noteIdx = periodToNoteIndex(cell.period);
    uint16_t ftPeriod = noteIndexToPeriod(noteIdx, cs.finetune);
    if (isTonePorta) {
      cs.portaTarget = ftPeriod;
      if (cs.period == 0)
        cs.period = ftPeriod;
    } else {
      cs.period       = ftPeriod;
      cs.renderPeriod = ftPeriod;
      cs.vibratoPos   = 0;
      cs.tremoloPos   = 0;
      if (cs.data && cs.length > 0) {
        uint32_t startOff = 0;
        if (eff == 0x09) {
          if (param != 0)
            cs.sampleOffset = param;
          startOff = (uint32_t) cs.sampleOffset * 256u;
        }
        if (startOff < cs.length) {
          cs.index  = startOff;
          cs.frac   = 0;
          cs.active = true;
          updateChannelIncrement(cs, cs.renderPeriod);
        } else {
          cs.active = false;
        }
      } else {
        cs.active = false;
      }
    }
  } else if (cell.sample > 0 && cs.period > 0 && cs.data && cs.length > 0 && !cs.active) {
    // Re-arm volume / sample metadata only
    cs.renderPeriod = cs.period;
  }

  if (isDelayed)
    return;

  // Tick-0 immediate effects
  switch (eff) {
    case 0x03:
      if (param != 0)
        cs.portaSpeed = param;
      break;
    case 0x04:
      if (param & 0xF0)
        cs.vibratoParam = (uint8_t) ((param & 0xF0) | (cs.vibratoParam & 0x0F));
      if (param & 0x0F)
        cs.vibratoParam = (uint8_t) ((cs.vibratoParam & 0xF0) | (param & 0x0F));
      break;
    case 0x07:
      if (param & 0xF0)
        cs.tremoloParam = (uint8_t) ((param & 0xF0) | (cs.tremoloParam & 0x0F));
      if (param & 0x0F)
        cs.tremoloParam = (uint8_t) ((cs.tremoloParam & 0xF0) | (param & 0x0F));
      break;
    case 0x0B:
      m_jumpOrder = param;
      break;
    case 0x0C:
      cs.volume = (int16_t) iclamp(param, 0, 64);
      break;
    case 0x0D:
      m_breakRow = ((param >> 4) * 10) + (param & 0x0F);
      if (m_breakRow >= ROWS_PER_PATTERN)
        m_breakRow = 0;
      break;
    case 0x0E: {
      uint8_t sub = param >> 4;
      uint8_t val = param & 0x0F;
      switch (sub) {
        case 0x0:
          m_ledFilter = (val & 1) == 0;
          break;
        case 0x1:
          if (cs.period > 0) {
            cs.period = (uint16_t) iclamp((int) cs.period - val, 113, 856);
            cs.renderPeriod = cs.period;
            updateChannelIncrement(cs, cs.renderPeriod);
          }
          break;
        case 0x2:
          if (cs.period > 0) {
            cs.period = (uint16_t) iclamp((int) cs.period + val, 113, 856);
            cs.renderPeriod = cs.period;
            updateChannelIncrement(cs, cs.renderPeriod);
          }
          break;
        case 0x6:
          if (val == 0) {
            cs.patLoopRow = (int8_t) m_row;
          } else {
            if (cs.patLoopCount == 0) {
              cs.patLoopCount = val;
              m_breakRow = cs.patLoopRow;
              m_jumpOrder = m_orderPos;
            } else if (--cs.patLoopCount > 0) {
              m_breakRow = cs.patLoopRow;
              m_jumpOrder = m_orderPos;
            }
          }
          break;
        case 0xA:
          cs.volume = (int16_t) iclamp(cs.volume + val, 0, 64);
          break;
        case 0xB:
          cs.volume = (int16_t) iclamp(cs.volume - val, 0, 64);
          break;
        case 0xC:
          if (val == 0)
            cs.volume = 0;
          break;
        case 0xE:
          m_patternDelay = val;
          break;
        default:
          break;
      }
      break;
    }
    case 0x0F:
      if (param > 0) {
        if (param <= 0x1F)
          m_speed = param;
        else
          m_bpm = param;
      }
      break;
    default:
      break;
  }
}

void ModEngine::processRow()
{
  int pat = m_currentPattern;
  int row = m_row;
  for (int ch = 0; ch < m_song.numChannels; ++ch) {
    ModCell c = cell(pat, row, ch);
    applyNoteOnChannel(ch, c, false);
  }
}

void ModEngine::processTick()
{
  if (m_tick == 0) {
    processRow();
  } else {
    for (int ch = 0; ch < m_song.numChannels; ++ch) {
      ChannelState & cs = m_ch[ch];
      uint8_t eff   = cs.effect;
      uint8_t param = cs.param;
      cs.volDelta   = 0;

      auto doPorta = [&]() {
        if (cs.portaTarget > 0 && cs.period > 0) {
          if (cs.period < cs.portaTarget) {
            cs.period = (uint16_t) iclamp((int) cs.period + cs.portaSpeed, 113, cs.portaTarget);
          } else if (cs.period > cs.portaTarget) {
            cs.period = (uint16_t) iclamp((int) cs.period - cs.portaSpeed, cs.portaTarget, 856);
          }
          cs.renderPeriod = cs.period;
          updateChannelIncrement(cs, cs.renderPeriod);
        }
      };

      auto doVolSlide = [&](uint8_t p) {
        int hi = p >> 4;
        int lo = p & 0x0F;
        if (hi > 0)
          cs.volume = (int16_t) iclamp(cs.volume + hi, 0, 64);
        else
          cs.volume = (int16_t) iclamp(cs.volume - lo, 0, 64);
      };

      auto doVibrato = [&]() {
        if (cs.period == 0)
          return;
        int spd   = cs.vibratoParam >> 4;
        int depth = cs.vibratoParam & 0x0F;
        int amp   = SINE_LUT[cs.vibratoPos & 31];
        int delta = (amp * depth) >> 7;
        if (cs.vibratoPos & 32)
          delta = -delta;
        cs.renderPeriod = (uint16_t) iclamp((int) cs.period + delta, 113, 856);
        updateChannelIncrement(cs, cs.renderPeriod);
        cs.vibratoPos = (uint8_t) ((cs.vibratoPos + spd) & 63);
      };

      switch (eff) {
        case 0x00:
          if (param != 0 && cs.period > 0) {
            int rem = m_tick % 3;
            int semi = (rem == 1) ? (param >> 4) : ((rem == 2) ? (param & 0x0F) : 0);
            int baseNote = periodToNoteIndex(cs.period);
            cs.renderPeriod = noteIndexToPeriod(baseNote + semi, cs.finetune);
            updateChannelIncrement(cs, cs.renderPeriod);
          }
          break;
        case 0x01:
          if (cs.period > 0) {
            cs.period = (uint16_t) iclamp((int) cs.period - param, 113, 856);
            cs.renderPeriod = cs.period;
            updateChannelIncrement(cs, cs.renderPeriod);
          }
          break;
        case 0x02:
          if (cs.period > 0) {
            cs.period = (uint16_t) iclamp((int) cs.period + param, 113, 856);
            cs.renderPeriod = cs.period;
            updateChannelIncrement(cs, cs.renderPeriod);
          }
          break;
        case 0x03:
          doPorta();
          break;
        case 0x04:
          doVibrato();
          break;
        case 0x05:
          doPorta();
          doVolSlide(param);
          break;
        case 0x06:
          doVibrato();
          doVolSlide(param);
          break;
        case 0x07: {
          int spd   = cs.tremoloParam >> 4;
          int depth = cs.tremoloParam & 0x0F;
          int amp   = SINE_LUT[cs.tremoloPos & 31];
          int delta = (amp * depth) >> 6;
          if (cs.tremoloPos & 32)
            delta = -delta;
          cs.volDelta   = (int8_t) delta;
          cs.tremoloPos = (uint8_t) ((cs.tremoloPos + spd) & 63);
          break;
        }
        case 0x0A:
          doVolSlide(param);
          break;
        case 0x0E: {
          uint8_t sub = param >> 4;
          uint8_t val = param & 0x0F;
          if (sub == 0x9 && val > 0 && (m_tick % val) == 0) {
            if (cs.data && cs.length > 0) {
              cs.index  = 0;
              cs.frac   = 0;
              cs.active = true;
            }
          } else if (sub == 0xC && m_tick == val) {
            cs.volume = 0;
          } else if (sub == 0xD && val > 0 && m_tick == val) {
            ModCell c = cell(m_currentPattern, m_row, ch);
            applyNoteOnChannel(ch, c, true);
          }
          break;
        }
        default:
          break;
      }
    }
  }

  m_tick = m_tick + 1;
  if (m_tick >= m_speed) {
    m_tick = 0;
    if (m_patternDelay > 0) {
      --m_patternDelay;
      return;
    }

    if (m_jumpOrder >= 0 || m_breakRow >= 0) {
      int nextOrd = (m_jumpOrder >= 0) ? m_jumpOrder : (m_orderPos + 1);
      int nextRow = (m_breakRow >= 0) ? m_breakRow : 0;
      m_jumpOrder = -1;
      m_breakRow  = -1;

      if (!m_patternOnly) {
        if (nextOrd >= m_song.songLength)
          nextOrd = m_song.restartPos;
        m_orderPos = nextOrd;
        uint8_t pat = m_song.order[m_orderPos];
        m_currentPattern = (pat < m_song.numPatterns) ? pat : 0;
      }
      m_row = nextRow % ROWS_PER_PATTERN;
    } else {
      int nextRow = m_row + 1;
      if (nextRow >= ROWS_PER_PATTERN) {
        nextRow = 0;
        if (!m_patternOnly) {
          int nextOrd = m_orderPos + 1;
          if (nextOrd >= m_song.songLength)
            nextOrd = m_song.restartPos;
          m_orderPos = nextOrd;
          uint8_t pat = m_song.order[m_orderPos];
          m_currentPattern = (pat < m_song.numPatterns) ? pat : 0;
        }
      }
      m_row = nextRow;
    }
  }
}

void ModEngine::renderBlock(int16_t * dest)
{
  // Consume any live note triggers from keyboard/UI
  while (m_hitsRead != m_hitsWrite) {
    LiveHit h = m_hits[m_hitsRead];
    m_hitsRead = (m_hitsRead + 1) % HIT_QUEUE_SIZE;
    if (h.ch < m_song.numChannels && h.sampleIdx >= 1 && h.sampleIdx <= MAX_SAMPLES) {
      ModCell liveCell{};
      liveCell.period = noteIndexToPeriod(h.noteIndex, 0);
      liveCell.sample = h.sampleIdx;
      applyNoteOnChannel(h.ch, liveCell, false);
    }
  }

  int32_t samplesPerTick = (m_sampleRate * 5) / (2 * imax(32, (int) m_bpm));
  int32_t sum[BLOCK_SIZE] = {};
  int     chPeak[MAX_CHANNELS] = {};

  int rem       = BLOCK_SIZE;
  int blockOff  = 0;
  int activeChs = m_song.numChannels;

  bool cubic = m_cubicInterp;

  while (rem > 0) {
    if (m_playing && m_samplesToTick <= 0) {
      processTick();
      samplesPerTick  = (m_sampleRate * 5) / (2 * imax(32, (int) m_bpm));
      m_samplesToTick += samplesPerTick;
    }

    int chunk = rem;
    if (m_playing && m_samplesToTick < chunk)
      chunk = m_samplesToTick;
    if (chunk <= 0)
      chunk = rem;

    for (int ch = 0; ch < activeChs; ++ch) {
      ChannelState & cs = m_ch[ch];
      if (!cs.active || !cs.data || cs.length == 0) {
        cs.currentVolQ12 = 0;
        uint8_t sp = m_scopePos[ch];
        for (int n = 0; n < chunk; ++n) {
          m_scope[ch][sp] = 0;
          sp = (uint8_t) ((sp + 1) & (SCOPE_LEN - 1));
        }
        m_scopePos[ch] = sp;
        continue;
      }

      int targetVol      = cs.mute ? 0 : iclamp(cs.volume + cs.volDelta, 0, 64);
      int32_t targetQ12  = targetVol << 12;
      int32_t volQ12     = cs.currentVolQ12;
      int32_t dVolQ12    = (targetQ12 - volQ12) / chunk;

      bool hasLoop       = (cs.repeatLen > 2) && (cs.repeatStart < cs.length);
      uint32_t endIdx    = hasLoop ? umin(cs.length, cs.repeatStart + cs.repeatLen) : cs.length;
      uint32_t index     = cs.index;
      uint32_t frac      = cs.frac;
      uint32_t inc       = cs.inc;
      int8_t const * data = cs.data;
      uint8_t sp         = m_scopePos[ch];

      for (int n = 0; n < chunk; ++n) {
        if (index >= endIdx) {
          if (hasLoop) {
            uint32_t over = index - cs.repeatStart;
            index = cs.repeatStart + (over % cs.repeatLen);
          } else {
            cs.active        = false;
            cs.currentVolQ12 = 0;
            for (int r = n; r < chunk; ++r) {
              m_scope[ch][sp] = 0;
              sp = (uint8_t) ((sp + 1) & (SCOPE_LEN - 1));
            }
            break;
          }
        }

        uint32_t nextIdx1 = index + 1u;
        if (nextIdx1 >= endIdx)
          nextIdx1 = hasLoop ? cs.repeatStart : index;

        int32_t interp;
        if (cubic) {
          uint32_t prevIdx = (hasLoop && index == cs.repeatStart)
                               ? (endIdx - 1u)
                               : (index > 0u ? (index - 1u) : 0u);
          uint32_t nextIdx2 = nextIdx1 + 1u;
          if (nextIdx2 >= endIdx)
            nextIdx2 = hasLoop ? cs.repeatStart : nextIdx1;

          int32_t ym1 = data[prevIdx];
          int32_t y0  = data[index];
          int32_t y1  = data[nextIdx1];
          int32_t y2  = data[nextIdx2];
          int32_t t   = (int32_t) (frac >> 8);
          int32_t a   = -ym1 + 3 * y0 - 3 * y1 + y2;
          int32_t b   = 2 * ym1 - 5 * y0 + 4 * y1 - y2;
          int32_t c   = -ym1 + y1;
          int32_t d   = 2 * y0;
          int32_t p   = (((((a * t) >> 8) + b) * t >> 8) + c) * t >> 8;
          interp      = iclamp((p + d) << 7, -32768, 32767);
        } else {
          int32_t s0 = data[index];
          int32_t s1 = data[nextIdx1];
          interp     = (s0 << 8) + (((s1 - s0) * (int32_t) (frac >> 8)));
        }

        volQ12 += dVolQ12;
        if (n == chunk - 1)
          volQ12 = targetQ12;

        int32_t out = (interp * (volQ12 >> 12)) >> 6;
        sum[blockOff + n] += out;

        int8_t sc = (int8_t) iclamp(out >> 8, -127, 127);
        m_scope[ch][sp] = sc;
        sp = (uint8_t) ((sp + 1) & (SCOPE_LEN - 1));

        int absOut = out < 0 ? -out : out;
        if (absOut > chPeak[ch])
          chPeak[ch] = absOut;

        frac  += inc;
        index += frac >> 16;
        frac  &= 0xFFFF;
      }

      cs.index = index;
      cs.frac  = frac;
      if (cs.active)
        cs.currentVolQ12 = targetQ12;
      m_scopePos[ch] = sp;
    }

    if (m_playing)
      m_samplesToTick -= chunk;
    blockOff += chunk;
    rem      -= chunk;
  }

  // Smooth VU meter decay
  for (int ch = 0; ch < activeChs; ++ch) {
    int peakVU = iclamp(chPeak[ch] >> 9, 0, 64);
    if (peakVU > m_ch[ch].vu)
      m_ch[ch].vu = (uint8_t) peakVU;
    else if ((m_renderCount & 3u) == 0u && m_ch[ch].vu > 0)
      m_ch[ch].vu = (uint8_t) (m_ch[ch].vu - 1);
  }

  // Headroom scaling + DC blocker + optional 2-pole Butterworth A500 LED filter (3.275 kHz @ 32 kHz)
  int mvol     = m_channel.volume();
  int shiftDiv = (activeChs > 4) ? 3 : 2;
  bool ledOn   = m_ledFilter;
  for (int n = 0; n < BLOCK_SIZE; ++n) {
    int32_t x = (sum[n] * mvol) >> (7 + shiftDiv);

    // DC blocker (~0.9961 pole @ 32 kHz)
    int32_t dc = x - m_dcPrevIn + (int32_t) (((int64_t) m_dcPrevOut * 32640) >> 15);
    m_dcPrevIn  = x;
    m_dcPrevOut = dc;
    x = dc;

    if (ledOn) {
      int32_t y = (int32_t) ((1149LL * x + 2298LL * m_lpX1 + 1149LL * m_lpX2
                              + 18414LL * m_lpY1 - 6627LL * m_lpY2) >> 14);
      m_lpX2 = m_lpX1;
      m_lpX1 = x;
      m_lpY2 = m_lpY1;
      m_lpY1 = y;
      x = y;
    }
    dest[n] = (int16_t) iclamp(softClip(x), -32767, 32767);
  }

  m_renderCount = m_renderCount + 1;
}

} // namespace modtracker
