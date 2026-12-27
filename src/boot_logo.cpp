#include "boot_logo.h"

#include <LittleFS.h>
#include <string.h>

#include "stats.h"

static constexpr uint16_t kLogoMagicV1 = 0xE106; /* Legacy v1 mono header */
static constexpr uint16_t kLogoMagicV2 = 0xE107; /* v2 mono + full-color JPEG */
static constexpr const char *kLogoPath = "/logo.bin";
static constexpr const char *kLogoTmpPath = "/logo.tmp";

struct __attribute__((packed)) LogoHdrV1 {
  uint16_t magic;
  uint16_t w;
  uint16_t h;
  uint16_t color565;
};

struct __attribute__((packed)) LogoHdrV2 {
  uint16_t magic;
  uint8_t fmt;
  uint8_t reserved;
  uint16_t w;
  uint16_t h;
  uint16_t color565;
  uint32_t len;
};

static BootLogoRam g_logo = {};

/* Streaming upload state (writes directly to /logo.tmp so we only keep ONE 48KB RAM buffer) */
static File g_upFile;
static bool g_uploading = false;
static uint8_t g_upFmt = LOGO_FMT_NONE;
static uint32_t g_upExpected = 0;
static uint32_t g_upWritten = 0;

static size_t monoBytes(uint16_t w, uint16_t h) {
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

static int b64Val(char c) {
  if (c >= 'A' && c <= 'Z') {
    return c - 'A';
  }
  if (c >= 'a' && c <= 'z') {
    return 26 + (c - 'a');
  }
  if (c >= '0' && c <= '9') {
    return 52 + (c - '0');
  }
  if (c == '+') {
    return 62;
  }
  if (c == '/') {
    return 63;
  }
  return -1;
}

static void abortUpload() {
  if (g_upFile) {
    g_upFile.close();
  }
  g_uploading = false;
  g_upFmt = LOGO_FMT_NONE;
  g_upExpected = 0;
  g_upWritten = 0;
  if (statsFsReady() && LittleFS.exists(kLogoTmpPath)) {
    LittleFS.remove(kLogoTmpPath);
  }
}

bool bootLogoLoad() {
  g_logo.valid = false;
  g_logo.fmt = LOGO_FMT_NONE;
  g_logo.len = 0;
  if (!statsFsReady() || !LittleFS.exists(kLogoPath)) {
    return false;
  }
  File f = LittleFS.open(kLogoPath, "r");
  if (!f) {
    return false;
  }
  uint16_t magic = 0;
  if (f.read(reinterpret_cast<uint8_t *>(&magic), sizeof(magic)) !=
      sizeof(magic)) {
    f.close();
    return false;
  }
  f.seek(0);

  if (magic == kLogoMagicV2) {
    LogoHdrV2 hdr = {};
    if (f.read(reinterpret_cast<uint8_t *>(&hdr), sizeof(hdr)) != sizeof(hdr)) {
      f.close();
      return false;
    }
    if ((hdr.fmt != LOGO_FMT_MONO && hdr.fmt != LOGO_FMT_JPG) || hdr.len == 0 ||
        hdr.len > LOGO_MAX_BYTES) {
      f.close();
      return false;
    }
    const size_t got = f.read(g_logo.data, hdr.len);
    f.close();
    if (got != hdr.len) {
      return false;
    }
    g_logo.fmt = hdr.fmt;
    g_logo.w = hdr.w;
    g_logo.h = hdr.h;
    g_logo.color565 = hdr.color565;
    g_logo.len = hdr.len;
    g_logo.valid = true;
    return true;
  }

  if (magic == kLogoMagicV1) {
    LogoHdrV1 hdr = {};
    if (f.read(reinterpret_cast<uint8_t *>(&hdr), sizeof(hdr)) != sizeof(hdr)) {
      f.close();
      return false;
    }
    const size_t need = monoBytes(hdr.w, hdr.h);
    if (hdr.w == 0 || hdr.h == 0 || hdr.w > LOGO_MONO_MAX_DIM ||
        hdr.h > LOGO_MONO_MAX_DIM || need == 0 || need > LOGO_MAX_BYTES) {
      f.close();
      return false;
    }
    const size_t got = f.read(g_logo.data, need);
    f.close();
    if (got != need) {
      return false;
    }
    g_logo.fmt = LOGO_FMT_MONO;
    g_logo.w = hdr.w;
    g_logo.h = hdr.h;
    g_logo.color565 = hdr.color565;
    g_logo.len = (uint32_t)need;
    g_logo.valid = true;
    return true;
  }

  f.close();
  return false;
}

const BootLogoRam &bootLogoGet() { return g_logo; }

static bool startStreamUpload(uint8_t fmt, uint16_t w, uint16_t h,
                              uint16_t color565, uint32_t byteLen) {
  abortUpload();
  if (!statsFsReady() || byteLen == 0 || byteLen > LOGO_MAX_BYTES) {
    return false;
  }
  g_upFile = LittleFS.open(kLogoTmpPath, "w");
  if (!g_upFile) {
    return false;
  }
  LogoHdrV2 hdr = {kLogoMagicV2, fmt, 0, w, h, color565, byteLen};
  if (g_upFile.write(reinterpret_cast<const uint8_t *>(&hdr), sizeof(hdr)) !=
      sizeof(hdr)) {
    abortUpload();
    return false;
  }
  g_upFmt = fmt;
  g_upExpected = byteLen;
  g_upWritten = 0;
  g_uploading = true;
  return true;
}

bool bootLogoUploadBeginMono(uint16_t w, uint16_t h, uint16_t color565) {
  if (w == 0 || h == 0 || w > LOGO_MONO_MAX_DIM || h > LOGO_MONO_MAX_DIM) {
    return false;
  }
  return startStreamUpload(LOGO_FMT_MONO, w, h, color565,
                           (uint32_t)monoBytes(w, h));
}

bool bootLogoUploadBeginJpg(uint32_t byteLen, uint16_t w, uint16_t h) {
  if (w > LOGO_JPG_MAX_DIM || h > LOGO_JPG_MAX_DIM) {
    return false;
  }
  return startStreamUpload(LOGO_FMT_JPG, w, h, 0, byteLen);
}

bool bootLogoUploadHex(const char *hex) {
  if (!g_uploading || !g_upFile || !hex) {
    return false;
  }
  uint8_t buf[96];
  size_t n = 0;
  while (*hex) {
    while (*hex == ' ' || *hex == '\t') {
      hex++;
    }
    if (!*hex) {
      break;
    }
    const int hi = hexVal(hex[0]);
    const int lo = hexVal(hex[1]);
    if (hi < 0 || lo < 0 || g_upWritten + n >= g_upExpected) {
      return false;
    }
    buf[n++] = (uint8_t)((hi << 4) | lo);
    hex += 2;
    if (n == sizeof(buf)) {
      g_upFile.write(buf, n);
      g_upWritten += (uint32_t)n;
      n = 0;
    }
  }
  if (n > 0) {
    g_upFile.write(buf, n);
    g_upWritten += (uint32_t)n;
  }
  return true;
}

bool bootLogoUploadBase64(const char *b64) {
  if (!g_uploading || !g_upFile || !b64) {
    return false;
  }
  uint8_t buf[128];
  size_t n = 0;
  uint32_t acc = 0;
  int bits = 0;
  while (*b64) {
    const char c = *b64++;
    if (c == ' ' || c == '\t' || c == '=') {
      continue;
    }
    const int v = b64Val(c);
    if (v < 0) {
      return false;
    }
    acc = (acc << 6) | (uint32_t)v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (g_upWritten + n >= g_upExpected) {
        return false;
      }
      buf[n++] = (uint8_t)((acc >> bits) & 0xFFu);
      if (n == sizeof(buf)) {
        g_upFile.write(buf, n);
        g_upWritten += (uint32_t)n;
        n = 0;
      }
    }
  }
  if (n > 0) {
    g_upFile.write(buf, n);
    g_upWritten += (uint32_t)n;
  }
  return true;
}

bool bootLogoUploadEnd() {
  if (!g_uploading || !g_upFile) {
    abortUpload();
    return false;
  }
  g_upFile.close();
  const bool complete = (g_upWritten == g_upExpected);
  g_uploading = false;
  if (!complete) {
    abortUpload();
    return false;
  }
  if (LittleFS.exists(kLogoPath)) {
    LittleFS.remove(kLogoPath);
  }
  if (!LittleFS.rename(kLogoTmpPath, kLogoPath)) {
    return false;
  }
  return bootLogoLoad();
}

bool bootLogoClear() {
  abortUpload();
  g_logo.valid = false;
  g_logo.fmt = LOGO_FMT_NONE;
  g_logo.len = 0;
  if (statsFsReady() && LittleFS.exists(kLogoPath)) {
    LittleFS.remove(kLogoPath);
  }
  return true;
}

void bootLogoPrintInfo() {
  Serial.print(F("LOGO custom="));
  Serial.print(g_logo.valid ? 1 : 0);
  Serial.print(F(" fmt="));
  Serial.print(g_logo.fmt == LOGO_FMT_JPG
                   ? "jpg"
                   : (g_logo.fmt == LOGO_FMT_MONO ? "mono" : "none"));
  Serial.print(F(" w="));
  Serial.print(g_logo.valid ? g_logo.w : 0);
  Serial.print(F(" h="));
  Serial.print(g_logo.valid ? g_logo.h : 0);
  Serial.print(F(" len="));
  Serial.println(g_logo.valid ? g_logo.len : 0);
}
