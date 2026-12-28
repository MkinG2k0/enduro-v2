#include "screen_capture.h"

#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "ui_config.h"

namespace {

class Panel_StripCapture : public lgfx::Panel_FrameBufferBase {
public:
  Panel_StripCapture() {
    auto cfg = config();
    cfg.panel_width = UI_SIZE;
    cfg.panel_height = UI_SIZE;
    cfg.memory_width = UI_SIZE;
    cfg.memory_height = UI_SIZE;
    cfg.readable = false;
    cfg.rgb_order = false;
    config(cfg);
    _write_depth = lgfx::rgb565_2Byte;
    _read_depth = lgfx::rgb565_2Byte;
    _write_bits = 16;
    _read_bits = 16;
  }

  lgfx::color_depth_t setColorDepth(lgfx::color_depth_t /*depth*/) override {
    _write_depth = lgfx::rgb565_2Byte;
    _read_depth = lgfx::rgb565_2Byte;
    _write_bits = 16;
    _read_bits = 16;
    return _write_depth;
  }

  void bindBand(uint16_t *bandBuf, uint16_t *dummyRow, int y0, int bandH) {
    for (int y = 0; y < UI_SIZE; y++) {
      if (y >= y0 && y < y0 + bandH) {
        _rowPtrs[y] = reinterpret_cast<uint8_t *>(bandBuf + (y - y0) * UI_SIZE);
      } else {
        _rowPtrs[y] = reinterpret_cast<uint8_t *>(dummyRow);
      }
    }
    _lines_buffer = _rowPtrs;
    setRotation(0);
  }

private:
  uint8_t *_rowPtrs[UI_SIZE] = {};
};

enum CapState : uint8_t {
  CAP_IDLE = 0,
  CAP_RENDER_BAND = 1,
  CAP_BAND_READY = 2,
  CAP_FINISH = 3,
  CAP_DONE = 4,
};

static volatile CapState g_capState = CAP_IDLE;
static volatile uint8_t g_capScale = 1;
static volatile uint8_t g_capBand = 0;
static volatile uint16_t g_capBandH = 60;
static volatile uint8_t g_capNumBands = 6;
static volatile uint8_t g_capStage = 0;
static uint32_t g_capStartMs = 0;
static bool g_capErrSent = false;

/* Allocated and freed strictly on Core 0 only while capture is running */
static uint16_t *g_bandBuf = nullptr;
static uint16_t *g_dummyRow = nullptr;
static Panel_StripCapture g_stripPanel;

static const char kB64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Streaming Base64 encoder that emits fast 512-char SCRD lines in single writes */
struct B64LineWriter {
  uint8_t rem[3];
  uint8_t remLen;
  char line[540];
  size_t lineLen;

  void begin() {
    remLen = 0;
    line[0] = 'S';
    line[1] = 'C';
    line[2] = 'R';
    line[3] = 'D';
    line[4] = ' ';
    lineLen = 5;
  }

  void flushLine() {
    if (lineLen <= 5) {
      return;
    }
    line[lineLen++] = '\n';
    Serial.write(reinterpret_cast<const uint8_t *>(line), lineLen);
    lineLen = 5;
  }

  void pushTriplet(uint8_t a, uint8_t b, uint8_t c, int pad) {
    line[lineLen++] = kB64[(a >> 2) & 0x3F];
    line[lineLen++] = kB64[((a & 0x03) << 4) | ((b >> 4) & 0x0F)];
    line[lineLen++] = (pad >= 2) ? '=' : kB64[((b & 0x0F) << 2) | ((c >> 6) & 0x03)];
    line[lineLen++] = (pad >= 1) ? '=' : kB64[c & 0x3F];
    if (lineLen >= 5 + 512) {
      flushLine();
    }
  }

  void writeByte(uint8_t byte) {
    rem[remLen++] = byte;
    if (remLen == 3) {
      pushTriplet(rem[0], rem[1], rem[2], 0);
      remLen = 0;
    }
  }

  void finish() {
    if (remLen == 1) {
      pushTriplet(rem[0], 0, 0, 2);
    } else if (remLen == 2) {
      pushTriplet(rem[0], rem[1], 0, 1);
    }
    remLen = 0;
    flushLine();
  }
};

/* PackBits-style RGB565 RLE encoder (0x80|(n-1) = repeat n, 0x00|(n-1) = literal n) */
static void streamBandRle(const uint16_t *band, int bandH, uint8_t scale) {
  const int step = (scale == 2) ? 2 : 1;
  const int outW = UI_SIZE / step;
  const int outH = bandH / step;
  const int total = outW * outH;

  auto pixelAt = [&](int idx) -> uint16_t {
    const int oy = idx / outW;
    const int ox = idx - oy * outW;
    return band[(oy * step) * UI_SIZE + (ox * step)];
  };

  B64LineWriter wr;
  wr.begin();

  int i = 0;
  while (i < total) {
    const uint16_t p0 = pixelAt(i);
    int run = 1;
    while (run < 128 && (i + run) < total && pixelAt(i + run) == p0) {
      run++;
    }
    if (run >= 3) {
      wr.writeByte((uint8_t)(0x80u | (uint8_t)(run - 1)));
      /* rgb565_2Byte is big-endian in memory: low byte of uint16_t is MSB, high byte is LSB */
      wr.writeByte((uint8_t)((p0 >> 8) & 0xFFu));
      wr.writeByte((uint8_t)(p0 & 0xFFu));
      i += run;
    } else {
      int litStart = i;
      int litLen = 0;
      while (litLen < 128 && (litStart + litLen) < total) {
        const uint16_t cur = pixelAt(litStart + litLen);
        if ((litStart + litLen + 2) < total &&
            pixelAt(litStart + litLen + 1) == cur &&
            pixelAt(litStart + litLen + 2) == cur) {
          break;
        }
        litLen++;
      }
      if (litLen == 0) {
        litLen = 1;
      }
      wr.writeByte((uint8_t)(litLen - 1));
      for (int k = 0; k < litLen; k++) {
        const uint16_t px = pixelAt(litStart + k);
        wr.writeByte((uint8_t)((px >> 8) & 0xFFu));
        wr.writeByte((uint8_t)(px & 0xFFu));
      }
      i = litStart + litLen;
    }
  }
  wr.finish();
}

static void freeCaptureBufs() {
  if (g_bandBuf != nullptr) {
    free(g_bandBuf);
    g_bandBuf = nullptr;
  }
  if (g_dummyRow != nullptr) {
    free(g_dummyRow);
    g_dummyRow = nullptr;
  }
}

} /* namespace */

bool screenCaptureBusy() { return g_capState != CAP_IDLE; }

bool screenCaptureRequest(uint8_t scale) {
  if (g_capState != CAP_IDLE) {
    return false;
  }
  if (g_dummyRow == nullptr) {
    g_dummyRow = static_cast<uint16_t *>(malloc((size_t)UI_SIZE * sizeof(uint16_t)));
  }
  if (g_dummyRow == nullptr) {
    freeCaptureBufs();
    return false;
  }

  /* 60 rows (43.2 KB, 6 bands) -> fallback 40 rows (28.8 KB, 9 bands).
   * Leaves generous free heap for theme sprites and VLW fonts. */
  static constexpr uint16_t kBandCandidates[] = {60, 40};
  uint16_t chosenH = 0;
  if (g_bandBuf != nullptr) {
    free(g_bandBuf);
    g_bandBuf = nullptr;
  }
  for (uint16_t cand : kBandCandidates) {
    g_bandBuf = static_cast<uint16_t *>(malloc((size_t)UI_SIZE * cand * sizeof(uint16_t)));
    if (g_bandBuf != nullptr) {
      chosenH = cand;
      break;
    }
  }
  if (g_bandBuf == nullptr || chosenH == 0) {
    freeCaptureBufs();
    return false;
  }

  g_capScale = (scale == 2) ? 2 : 1;
  g_capBandH = chosenH;
  g_capNumBands = (uint8_t)(UI_SIZE / chosenH);
  g_capBand = 0;
  g_capStage = 0;
  g_capErrSent = false;
  g_capStartMs = millis();

  const int outSize = UI_SIZE / g_capScale;
  Serial.print(F("SCR BEGIN "));
  Serial.print(outSize);
  Serial.print(' ');
  Serial.print(outSize);
  Serial.print(' ');
  Serial.println((int)(chosenH / g_capScale));

  __dmb();
  g_capState = CAP_RENDER_BAND;
  return true;
}

void screenCapturePollCore0() {
  const CapState st = g_capState;
  if (st == CAP_IDLE) {
    return;
  }
  if (st == CAP_DONE) {
    __dmb();
    freeCaptureBufs();
    __dmb();
    g_capState = CAP_IDLE;
    return;
  }
  /* Safety timeout in case Core 1 is busy during boot/logo preview */
  if (st == CAP_RENDER_BAND && (millis() - g_capStartMs) > 3500u) {
    if (!g_capErrSent) {
      g_capErrSent = true;
      Serial.print(F("SCR ERR b="));
      Serial.print((unsigned)g_capBand);
      Serial.print(F(" st="));
      Serial.println((unsigned)g_capStage);
    }
    __dmb();
    g_capState = CAP_FINISH;
    return;
  }
  if (st != CAP_BAND_READY) {
    return;
  }
  __dmb();
  const uint8_t b = g_capBand;
  const int bandH = (int)g_capBandH;
  Serial.print(F("SCRB "));
  Serial.println((unsigned)b);
  streamBandRle(g_bandBuf, bandH, g_capScale);

  if ((uint8_t)(b + 1) < g_capNumBands) {
    g_capBand = (uint8_t)(b + 1);
    __dmb();
    g_capState = CAP_RENDER_BAND;
  } else {
    Serial.println(F("SCR END"));
    __dmb();
    g_capState = CAP_FINISH;
  }
}

bool screenCaptureTickCore1(Tft &tft, const ClusterSnapshot &snap) {
  static lgfx::Panel_Device *s_savedPanel = nullptr;

  const CapState st = g_capState;
  if (st == CAP_IDLE || st == CAP_DONE) {
    return false;
  }
  if (st == CAP_FINISH) {
    if (s_savedPanel != nullptr) {
      tft.clearClipRect();
      tft.setPanel(s_savedPanel);
      tft.setColorDepth(16);
      tft.setRotation(g_ui.rotation);
      s_savedPanel = nullptr;
    }
    __dmb();
    g_capState = CAP_DONE;
    return true;
  }
  if (st != CAP_RENDER_BAND) {
    return true;
  }
  __dmb();

  if (s_savedPanel == nullptr) {
    g_capStage = 1;
    tft.waitDMA();
    s_savedPanel = tft.getPanel();
    tft.setPanel(&g_stripPanel);
    tft.setColorDepth(16);
    tft.setRotation(0);
  }

  g_capStage = 2;
  const int bandH = (int)g_capBandH;
  const int y0 = (int)g_capBand * bandH;
  memset(g_bandBuf, 0, (size_t)UI_SIZE * (size_t)bandH * sizeof(uint16_t));
  g_stripPanel.bindBand(g_bandBuf, g_dummyRow, y0, bandH);
  tft.setClipRect(0, y0, UI_SIZE, bandH);

  g_capStage = 3;
  if (snap.screen == SCREEN_MAIN) {
    uiDrawChrome();
  }
  g_capStage = 4;
  uiUpdateSnapshot(snap, true);

  g_capStage = 5;
  __dmb();
  g_capState = CAP_BAND_READY;
  return true;
}
