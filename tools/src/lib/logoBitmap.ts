export interface LogoBitmapResult {
  w: number
  h: number
  bytes: Uint8Array
  previewDataUrl: string
}

export interface LogoJpgResult {
  w: number
  h: number
  bytes: Uint8Array
  quality: number
  previewDataUrl: string
}

export const LOGO_JPG_MAX_BYTES = 49152 /* 48 KB */

/**
 * Convert an image (PNG/JPG/WebP/SVG) into a compressed full-color JPEG
 * sized for GC9B72 (up to 360x360) with optional circular crop on pure black bg.
 * Automatically lowers quality if needed to stay under 48 KB.
 */
export async function convertImageToJpg(
  img: HTMLImageElement,
  maxDim: number,
  qualityPct: number,
  circleCrop: boolean,
  bgHex = '#000000',
): Promise<LogoJpgResult> {
  const clampedMax = Math.max(48, Math.min(360, Math.round(maxDim)))
  let w: number
  let h: number
  if (circleCrop) {
    w = clampedMax
    h = clampedMax
  } else {
    const scale = Math.min(clampedMax / Math.max(1, img.width), clampedMax / Math.max(1, img.height))
    w = Math.max(16, Math.min(360, Math.round(img.width * scale)))
    h = Math.max(16, Math.min(360, Math.round(img.height * scale)))
  }

  const canvas = document.createElement('canvas')
  canvas.width = w
  canvas.height = h
  const ctx = canvas.getContext('2d')!
  ctx.fillStyle = bgHex
  ctx.fillRect(0, 0, w, h)

  ctx.save()
  if (circleCrop) {
    ctx.beginPath()
    ctx.arc(w / 2, h / 2, Math.min(w, h) / 2, 0, Math.PI * 2)
    ctx.clip()
    /* Cover fit inside circle */
    const coverScale = Math.max(w / Math.max(1, img.width), h / Math.max(1, img.height))
    const dw = img.width * coverScale
    const dh = img.height * coverScale
    ctx.drawImage(img, (w - dw) / 2, (h - dh) / 2, dw, dh)
  } else {
    ctx.drawImage(img, 0, 0, w, h)
  }
  ctx.restore()

  const toBlob = (q: number) =>
    new Promise<Blob>((resolve, reject) => {
      canvas.toBlob((b) => (b ? resolve(b) : reject(new Error('JPEG encode failed'))), 'image/jpeg', q)
    })

  let q = Math.max(0.25, Math.min(0.96, qualityPct / 100))
  let blob = await toBlob(q)
  while (blob.size > LOGO_JPG_MAX_BYTES && q > 0.25) {
    q = Math.max(0.25, Number((q - 0.08).toFixed(2)))
    blob = await toBlob(q)
  }

  const bytes = new Uint8Array(await blob.arrayBuffer())
  const previewDataUrl = canvas.toDataURL('image/jpeg', q)
  return { w, h, bytes, quality: Math.round(q * 100), previewDataUrl }
}

/**
 * Convert an HTMLImageElement into a packed 1-bit MSB-first monochrome/vector stencil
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

export function exportLogoCpp(w: number, h: number, bytes: Uint8Array, isJpg = false): string {
  const lines: string[] = [
    `// Enduro Boot Logo (${isJpg ? 'Full-color JPEG' : '1-bit Mono'}, ${w}x${h}, ${bytes.length} bytes)`,
    `static constexpr uint16_t kCustomLogoW = ${w};`,
    `static constexpr uint16_t kCustomLogoH = ${h};`,
    `static const uint8_t kCustomLogoData[${bytes.length}] = {`,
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
