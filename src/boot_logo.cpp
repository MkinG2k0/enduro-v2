#include "boot_logo.h"

#include <LittleFS.h>
#include <string.h>

#include "stats.h"

static constexpr uint16_t kLogoMagic = 0xE106;
static constexpr const char *kLogoPath = "/logo.bin";

struct __attribute__((packed)) LogoHdr {
  uint16_t magic;
  uint16_t w;
  uint16_t h;
  uint16_t color565;
};

static BootLogoRam g_logo = {};
static BootLogoRam g_upload = {};
static bool g_uploading = false;
static size_t g_uploadExpected = 0;
static size_t g_uploadPos = 0;

static size_t bitmapBytes(uint16_t w, uint16_t h) {
  return (size_t)((w + 7u) / 8u) * (size_t)h;
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return 10 + (c - 'a');
  }
  if (c >= 'A' && c <= 'F') {
    return 10 + (c - 'A');
  }
  return -1;
}

bool bootLogoLoad() {
  g_logo.valid = false;
  if (!statsFsReady() || !LittleFS.exists(kLogoPath)) {
    return false;
  }
  File f = LittleFS.open(kLogoPath, "r");
  if (!f) {
    return false;
  }
  LogoHdr hdr = {};
  if (f.read(reinterpret_cast<uint8_t *>(&hdr), sizeof(hdr)) != sizeof(hdr)) {
    f.close();
    return false;
  }
  if (hdr.magic != kLogoMagic || hdr.w == 0 || hdr.h == 0 ||
      hdr.w > LOGO_MAX_DIM || hdr.h > LOGO_MAX_DIM) {
    f.close();
    return false;
  }
  const size_t need = bitmapBytes(hdr.w, hdr.h);
  if (need == 0 || need > LOGO_MAX_BYTES) {
    f.close();
    return false;
  }
  const size_t got = f.read(g_logo.bits, need);
  f.close();
  if (got != need) {
    return false;
  }
  g_logo.w = hdr.w;
  g_logo.h = hdr.h;
  g_logo.color565 = hdr.color565;
  g_logo.valid = true;
  return true;
}

const BootLogoRam &bootLogoGet() { return g_logo; }

bool bootLogoUploadBegin(uint16_t w, uint16_t h, uint16_t color565) {
  if (w == 0 || h == 0 || w > LOGO_MAX_DIM || h > LOGO_MAX_DIM) {
    return false;
  }
  const size_t need = bitmapBytes(w, h);
  if (need == 0 || need > LOGO_MAX_BYTES) {
    return false;
  }
  g_upload = {};
  g_upload.w = w;
  g_upload.h = h;
  g_upload.color565 = color565;
  g_uploadExpected = need;
  g_uploadPos = 0;
  g_uploading = true;
  return true;
}

bool bootLogoUploadHex(const char *hex) {
  if (!g_uploading || !hex) {
    return false;
  }
  while (*hex) {
    while (*hex == ' ' || *hex == '\t') {
      hex++;
    }
    if (!*hex) {
      break;
    }
    const int hi = hexVal(hex[0]);
    const int lo = hexVal(hex[1]);
    if (hi < 0 || lo < 0 || g_uploadPos >= g_uploadExpected) {
      return false;
    }
    g_upload.bits[g_uploadPos++] = (uint8_t)((hi << 4) | lo);
    hex += 2;
  }
  return true;
}

bool bootLogoUploadEnd() {
  if (!g_uploading || g_uploadPos != g_uploadExpected) {
    g_uploading = false;
    return false;
  }
  g_uploading = false;
  if (!statsFsReady()) {
    return false;
  }
  File f = LittleFS.open(kLogoPath, "w");
  if (!f) {
    return false;
  }
  LogoHdr hdr = {kLogoMagic, g_upload.w, g_upload.h, g_upload.color565};
  const size_t w1 = f.write(reinterpret_cast<const uint8_t *>(&hdr), sizeof(hdr));
  const size_t w2 = f.write(g_upload.bits, g_uploadExpected);
  f.close();
  if (w1 != sizeof(hdr) || w2 != g_uploadExpected) {
    return false;
  }
  g_logo = g_upload;
  g_logo.valid = true;
  return true;
}

bool bootLogoClear() {
  g_uploading = false;
  g_logo.valid = false;
  if (statsFsReady() && LittleFS.exists(kLogoPath)) {
    LittleFS.remove(kLogoPath);
  }
  return true;
}

void bootLogoPrintInfo() {
  Serial.print(F("LOGO custom="));
  Serial.print(g_logo.valid ? 1 : 0);
  Serial.print(F(" w="));
  Serial.print(g_logo.valid ? g_logo.w : 0);
  Serial.print(F(" h="));
  Serial.print(g_logo.valid ? g_logo.h : 0);
  Serial.print(F(" col=0x"));
  Serial.println(g_logo.valid ? g_logo.color565 : 0, HEX);
}
