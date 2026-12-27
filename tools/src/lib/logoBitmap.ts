export interface LogoBitmapResult {
  w: number
  h: number
  bytes: Uint8Array
  previewDataUrl: string
}

/**
 * Convert an HTMLImageElement into a packed 1-bit MSB-first monochrome bitmap
 * compatible with LovyanGFX drawBitmap() and Enduro RP2040 /logo.bin.
 */
export function convertImageTo1Bit(
  img: HTMLImageElement,
  maxDim: number,
  threshold: number,
  invert: boolean,
  dither: boolean,
  tintHex: string,
): LogoBitmapResult {
  const clampedMax = Math.max(24, Math.min(160, Math.round(maxDim)))
  const scale = Math.min(clampedMax / Math.max(1, img.width), clampedMax / Math.max(1, img.height))
  const w = Math.max(8, Math.min(160, Math.round(img.width * scale)))
  const h = Math.max(8, Math.min(160, Math.round(img.height * scale)))

  const off = document.createElement('canvas')
  off.width = w
  off.height = h
  const ctx = off.getContext('2d')!
  ctx.fillStyle = invert ? '#ffffff' : '#000000'
  ctx.fillRect(0, 0, w, h)
  ctx.drawImage(img, 0, 0, w, h)

  const imgData = ctx.getImageData(0, 0, w, h)
  const gray = new Float32Array(w * h)
  for (let i = 0; i < w * h; i++) {
    const r = imgData.data[i * 4]
    const g = imgData.data[i * 4 + 1]
    const b = imgData.data[i * 4 + 2]
    const a = imgData.data[i * 4 + 3] / 255
    const lum = (0.299 * r + 0.587 * g + 0.114 * b) * a
    gray[i] = invert ? 255 - lum : lum
  }

  const rowStride = Math.ceil(w / 8)
  const bytes = new Uint8Array(rowStride * h)

  const prev = document.createElement('canvas')
  prev.width = w
  prev.height = h
  const pctx = prev.getContext('2d')!
  pctx.fillStyle = '#000000'
  pctx.fillRect(0, 0, w, h)
  pctx.fillStyle = tintHex

  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      const idx = y * w + x
      const oldVal = gray[idx]
      const on = oldVal >= threshold
      if (on) {
        bytes[y * rowStride + (x >> 3)] |= 0x80 >> (x & 7)
        pctx.fillRect(x, y, 1, 1)
      }
      if (dither) {
        const err = oldVal - (on ? 255 : 0)
        if (x + 1 < w) gray[idx + 1] += err * (7 / 16)
        if (y + 1 < h) {
          if (x > 0) gray[idx + w - 1] += err * (3 / 16)
          gray[idx + w] += err * (5 / 16)
          if (x + 1 < w) gray[idx + w + 1] += err * (1 / 16)
        }
      }
    }
  }

  return { w, h, bytes, previewDataUrl: prev.toDataURL('image/png') }
}

export function exportLogoCpp(w: number, h: number, bytes: Uint8Array): string {
  const lines: string[] = [
    `// Enduro 1-bit Boot Logo (${w}x${h}, ${bytes.length} bytes)`,
    `static constexpr uint16_t kCustomLogoW = ${w};`,
    `static constexpr uint16_t kCustomLogoH = ${h};`,
    `static const uint8_t kCustomLogoBits[${bytes.length}] = {`,
  ]
  for (let i = 0; i < bytes.length; i += 16) {
    const chunk = Array.from(bytes.subarray(i, i + 16))
      .map((b) => '0x' + b.toString(16).toUpperCase().padStart(2, '0'))
      .join(', ')
    lines.push(`  ${chunk},`)
  }
  lines.push('};')
  return lines.join('\n')
}
