import {
  BoardStats,
  ClusterConfig,
  CustomThemeId,
  DiagTelemetry,
  FONT_OPTIONS,
  PreviewState,
  SelectionId,
  ThemeId,
  UI_CX,
  UI_CY,
  UI_RING_R,
  UI_SIZE,
  formatUiTemplate,
  rgb565ToHex,
} from './types'
import type { LayerBox } from './renderCluster'

export interface ThemeAnimState {
  rpm: number
  spd: number
  gearAnim: number /* 0..1 */
  timeSec: number
}

interface ThemeVisualStyle {
  bg: string
  surface: string
  surfaceAlt: string
  border: string
  ring: string
  track: string
  text: string
  dim: string
  accent: string
  ok: string
  warn: string
  err: string
  hb: string
  cardRadius: number
  bezelTicks: boolean
  splitBars: boolean
  headerPill: boolean
  solidHeaderBar: boolean
}

const D2R = Math.PI / 180

function clamp(v: number, lo: number, hi: number): number {
  return Math.max(lo, Math.min(hi, v))
}

function lerp(a: number, b: number, t: number): number {
  return a + (b - a) * t
}

function hexToRgb(hex: string): [number, number, number] {
  const n = parseInt(hex.slice(1), 16)
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255]
}

function lerpColor(c1: string, c2: string, t: number): string {
  const a = hexToRgb(c1)
  const b = hexToRgb(c2)
  const r = Math.round(lerp(a[0], b[0], t))
  const g = Math.round(lerp(a[1], b[1], t))
  const bl = Math.round(lerp(a[2], b[2], t))
  return `rgb(${r},${g},${bl})`
}

function sampleGradient(stops: [number, string][], t: number): string {
  const u = clamp(t, 0, 1)
  for (let i = 0; i < stops.length - 1; i++) {
    const [p0, c0] = stops[i]
    const [p1, c1] = stops[i + 1]
    if (u >= p0 && u <= p1) {
      return lerpColor(c0, c1, (u - p0) / Math.max(0.0001, p1 - p0))
    }
  }
  return stops[stops.length - 1][1]
}

function toCanvasRad(mathDeg: number): number {
  return -mathDeg * D2R
}

function polar(r: number, mathDeg: number): [number, number] {
  const rad = mathDeg * D2R
  return [UI_CX + Math.cos(rad) * r, UI_CY - Math.sin(rad) * r]
}

function themeFontFamily(c: ClusterConfig): string {
  const f = FONT_OPTIONS[c.fontId] ?? FONT_OPTIONS[8]
  if (f.pixel) return "'Roboto', system-ui, sans-serif"
  return f.family
}

function gearText(g: number): string {
  if (g < 0 || g > 6) return '-'
  return g === 0 ? 'N' : String(g)
}

function fmtRpmText(
  c: ClusterConfig,
  rpmShown: number,
  defaultStr: string,
  spd: number,
  gear: number,
  stats: BoardStats,
  widVal: string,
): string {
  if (!c.fmtRpm) return defaultStr
  return formatUiTemplate(c.fmtRpm, String(rpmShown), rpmShown, spd, gear, stats, widVal)
}

function fmtSpdText(
  c: ClusterConfig,
  spdInt: number,
  rpmShown: number,
  gear: number,
  stats: BoardStats,
  widVal: string,
): string {
  if (!c.fmtSpd) return String(spdInt)
  return formatUiTemplate(c.fmtSpd, String(spdInt), rpmShown, spdInt, gear, stats, widVal)
}

function fmtGearText(
  c: ClusterConfig,
  gear: number,
  rpmShown: number,
  spd: number,
  stats: BoardStats,
  widVal: string,
): string {
  const base = gearText(gear)
  if (!c.fmtGear) return base
  return formatUiTemplate(c.fmtGear, base, rpmShown, spd, gear, stats, widVal)
}

function fmtWidText(
  c: ClusterConfig,
  baseWid: string,
  rpmShown: number,
  spd: number,
  gear: number,
  stats: BoardStats,
): string {
  if (!c.fmtWid) return baseWid
  return formatUiTemplate(c.fmtWid, baseWid, rpmShown, spd, gear, stats, baseWid)
}

export function getBaseThemeStyle(themeId: ThemeId): ThemeVisualStyle {
  switch (themeId) {
    case 1: /* Apex Halo */
      return {
        bg: '#000000',
        surface: '#11151c',
        surfaceAlt: '#162220',
        border: '#26303e',
        ring: '#1e2a36',
        track: '#181c24',
        text: '#ffffff',
        dim: '#8490a6',
        accent: '#38bdf8',
        ok: '#10e098',
        warn: '#fbbf24',
        err: '#ff3b5c',
        hb: '#38bdf8',
        cardRadius: 10,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 2: /* Tactical Pill */
      return {
        bg: '#000000',
        surface: '#12151c',
        surfaceAlt: '#181d28',
        border: '#2a3040',
        ring: '#2c3244',
        track: '#1a1728',
        text: '#ffffff',
        dim: '#7b8599',
        accent: '#38bdf8',
        ok: '#a855f7',
        warn: '#f59e0b',
        err: '#ef4444',
        hb: '#a855f7',
        cardRadius: 12,
        bezelTicks: true,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 3: /* Pixel Pods */
      return {
        bg: '#000000',
        surface: '#0f2218',
        surfaceAlt: '#132a1e',
        border: '#204a34',
        ring: '#1a3828',
        track: '#163022',
        text: '#e0faaa',
        dim: '#6eb28a',
        accent: '#7dd3fc',
        ok: '#86efac',
        warn: '#facc15',
        err: '#ff5c5c',
        hb: '#86efac',
        cardRadius: 13,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 4: /* Rally Horizon */
      return {
        bg: '#000000',
        surface: '#16161a',
        surfaceAlt: '#221c16',
        border: '#40362e',
        ring: '#3a3a42',
        track: '#1d1f26',
        text: '#ffffff',
        dim: '#8e94a2',
        accent: '#ff6b00',
        ok: '#ff8c18',
        warn: '#ffb800',
        err: '#ff2a2a',
        hb: '#ff6b00',
        cardRadius: 8,
        bezelTicks: false,
        splitBars: false,
        headerPill: false,
        solidHeaderBar: true,
      }
    case 5: /* Neon Split */
      return {
        bg: '#000000',
        surface: '#121422',
        surfaceAlt: '#1a162c',
        border: '#38345c',
        ring: '#2e3654',
        track: '#15192b',
        text: '#ffffff',
        dim: '#94a3b8',
        accent: '#22d3ee',
        ok: '#c084fc',
        warn: '#e879f9',
        err: '#f43f5e',
        hb: '#22d3ee',
        cardRadius: 10,
        bezelTicks: false,
        splitBars: true,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 6: /* Pixel 8-Bit */
      return {
        bg: '#000000',
        surface: '#0d1f15',
        surfaceAlt: '#132c1d',
        border: '#22ff66',
        ring: '#163a24',
        track: '#13261a',
        text: '#ffffff',
        dim: '#70b088',
        accent: '#00e5ff',
        ok: '#22ff66',
        warn: '#ffe600',
        err: '#ff2a3b',
        hb: '#22ff66',
        cardRadius: 0,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 7: /* Nothing Glyph */
      return {
        bg: '#000000',
        surface: '#141414',
        surfaceAlt: '#1e1e1e',
        border: '#383838',
        ring: '#2a2a2a',
        track: '#222222',
        text: '#ffffff',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#ffffff',
        warn: '#ffffff',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 12,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 8: /* Nothing Modular */
      return {
        bg: '#000000',
        surface: '#1a1a1a',
        surfaceAlt: '#262626',
        border: '#2e2e2e',
        ring: '#242424',
        track: '#262626',
        text: '#efefed',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#efefed',
        warn: '#efefed',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 22,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 9: /* Nothing Chrono */
      return {
        bg: '#000000',
        surface: '#181818',
        surfaceAlt: '#242424',
        border: '#303030',
        ring: '#efefed',
        track: '#2a2a2a',
        text: '#efefed',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#efefed',
        warn: '#efefed',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 20,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 10: /* Nothing Contrast */
      return {
        bg: '#000000',
        surface: '#161616',
        surfaceAlt: '#222222',
        border: '#303030',
        ring: '#262626',
        track: '#242424',
        text: '#f0f0ee',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#f0f0ee',
        warn: '#f0f0ee',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 14,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 11: /* Nothing Daylight */
      return {
        bg: '#f2f2f0',
        surface: '#e2e2de',
        surfaceAlt: '#d6d6d2',
        border: '#c6c6c0',
        ring: '#111111',
        track: '#d0d0cc',
        text: '#111111',
        dim: '#62625e',
        accent: '#d71921',
        ok: '#111111',
        warn: '#111111',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 20,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 12: /* Nothing Matrix */
      return {
        bg: '#000000',
        surface: '#161616',
        surfaceAlt: '#222222',
        border: '#2c2c2c',
        ring: '#242424',
        track: '#2a2a2a',
        text: '#f0f0ee',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#f0f0ee',
        warn: '#f0f0ee',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 24,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 13: /* Nothing Orbit */
      return {
        bg: '#000000',
        surface: '#141414',
        surfaceAlt: '#1e1e1e',
        border: '#2c2c2c',
        ring: '#222222',
        track: '#222222',
        text: '#f0f0ee',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#f0f0ee',
        warn: '#f0f0ee',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 16,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 14: /* Nothing Dual */
    default:
      return {
        bg: '#000000',
        surface: '#141414',
        surfaceAlt: '#1e1e1e',
        border: '#1e1e1e',
        ring: '#242424',
        track: '#222222',
        text: '#f0f0ee',
        dim: '#9a9a9a',
        accent: '#d71921',
        ok: '#f0f0ee',
        warn: '#d8d8d4',
        err: '#d71921',
        hb: '#d71921',
        cardRadius: 16,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
  }
}

export function getThemeStyle(themeId: ThemeId, config?: ClusterConfig): ThemeVisualStyle {
  const base = getBaseThemeStyle(themeId)
  if (themeId === 0 || !config) return base
  const ov = config.themeCustom?.[themeId as CustomThemeId]
  if (!ov || !ov.enabled) return base
  const surface = rgb565ToHex(ov.surface)
  const text = rgb565ToHex(ov.text)
  return {
    ...base,
    bg: rgb565ToHex(ov.bg),
    surface,
    surfaceAlt: lerpColor(surface, text, 0.08),
    border: rgb565ToHex(ov.border),
    ring: rgb565ToHex(ov.ring),
    track: rgb565ToHex(ov.track),
    text,
    dim: rgb565ToHex(ov.dim),
    accent: rgb565ToHex(ov.accent),
    ok: rgb565ToHex(ov.ok),
    warn: rgb565ToHex(ov.warn),
    err: rgb565ToHex(ov.err),
    hb: rgb565ToHex(ov.hb),
    cardRadius: Math.max(0, Math.min(24, Math.round(ov.cardRadius))),
  }
}

export interface ThemeLayoutState {
  spdDx: number
  spdDy: number
  rpmDx: number
  rpmDy: number
  gearDx: number
  gearDy: number
  widDx: number
  widDy: number
  hbDx: number
  hbDy: number
  spdMul: number
  rpmMul: number
  gearMul: number
  widMul: number
}

export function getThemeLayout(themeId: ThemeId, config?: ClusterConfig): ThemeLayoutState {
  const ov = themeId !== 0 && config?.themeCustom?.[themeId as CustomThemeId]
  if (!ov || !ov.enabled) {
    return {
      spdDx: 0,
      spdDy: 0,
      rpmDx: 0,
      rpmDy: 0,
      gearDx: 0,
      gearDy: 0,
      widDx: 0,
      widDy: 0,
      hbDx: 0,
      hbDy: 0,
      spdMul: 1,
      rpmMul: 1,
      gearMul: 1,
      widMul: 1,
    }
  }
  const mul = (v?: number) => (!v || v <= 0 ? 1 : clamp(v, 50, 160) / 100)
  return {
    spdDx: clamp(Math.round(ov.spdDx ?? 0), -120, 120),
    spdDy: clamp(Math.round(ov.spdDy ?? 0), -120, 120),
    rpmDx: clamp(Math.round(ov.rpmDx ?? 0), -120, 120),
    rpmDy: clamp(Math.round(ov.rpmDy ?? 0), -120, 120),
    gearDx: clamp(Math.round(ov.gearDx ?? 0), -120, 120),
    gearDy: clamp(Math.round(ov.gearDy ?? 0), -120, 120),
    widDx: clamp(Math.round(ov.widDx ?? 0), -120, 120),
    widDy: clamp(Math.round(ov.widDy ?? 0), -120, 120),
    hbDx: clamp(Math.round(ov.hbDx ?? 0), -120, 120),
    hbDy: clamp(Math.round(ov.hbDy ?? 0), -120, 120),
    spdMul: mul(ov.spdPct),
    rpmMul: mul(ov.rpmPct),
    gearMul: mul(ov.gearPct),
    widMul: mul(ov.widPct),
  }
}

/** Accurate clickable & draggable hitboxes for every theme (#1..#12) on the 360×360 canvas. */
export function getThemeBoxes(themeId: ThemeId, config?: ClusterConfig): Partial<Record<SelectionId, LayerBox>> {
  const tl = getThemeLayout(themeId, config)
  const showSpeed = config ? config.showSpeed : true
  const showRpm = config ? config.showRpm : true
  const showGear = config ? config.showGear : true
  const showWidget = config ? config.showWidget : true
  const showHb = config ? config.showHb : true
  const showArc = config ? config.showArc : true
  const showSpdArc = config ? config.showSpdArc : true
  const showOuterRing = config ? config.showOuterRing : true

  const mk = (
    id: SelectionId,
    x: number,
    y: number,
    w: number,
    h: number,
    dx = 0,
    dy = 0,
    draggable = false,
    resizable = false,
    mul = 1,
  ): LayerBox => {
    const cx = x + dx + w / 2
    const cy = y + dy + h / 2
    const sw = Math.max(16, w * mul)
    const sh = Math.max(14, h * mul)
    return {
      id,
      x: cx - sw / 2,
      y: cy - sh / 2,
      w: sw,
      h: sh,
      cx,
      cy,
      draggable,
      resizable,
    }
  }
  const out: Partial<Record<SelectionId, LayerBox>> = {}
  const add = (cond: boolean, box: LayerBox) => {
    if (cond) out[box.id] = box
  }
  add(showOuterRing, mk('outerRing', 3, 3, 354, 354))
  switch (themeId) {
    case 1: /* Apex Halo */
      add(showArc, mk('rpmArc', 18, 18, 324, 324))
      add(showRpm, mk('rpm', 126, 72, 108, 42, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 96, 126, 168, 104, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 150, 244, 60, 60, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showHb, mk('hb', 230, 258, 32, 32, tl.hbDx, tl.hbDy, true, false))
      add(showWidget, mk('widget', 120, 308, 120, 28, tl.widDx, tl.widDy, true, true, tl.widMul))
      return out
    case 2: /* Tactical Pill */
      add(showArc, mk('rpmArc', 16, 60, 68, 240))
      add(showSpdArc, mk('spdArc', 276, 60, 68, 240))
      add(showGear, mk('gear', 152, 56, 56, 56, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showHb, mk('hb', 214, 66, 36, 34, tl.hbDx, tl.hbDy, true, false))
      add(showSpeed, mk('speed', 114, 138, 168, 82, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showRpm, mk('rpm', 86, 248, 94, 42, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showWidget, mk('widget', 184, 248, 94, 42, tl.widDx, tl.widDy, true, true, tl.widMul))
      return out
    case 3: /* Pixel Pods */
      add(showArc, mk('rpmArc', 16, 16, 328, 140))
      add(showSpdArc, mk('spdArc', 64, 280, 232, 72))
      add(showRpm, mk('rpm', 112, 52, 136, 36, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 36, 128, 174, 96, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 222, 128, 96, 96, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 96, 256, 116, 38, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 219, 256, 38, 38, tl.hbDx, tl.hbDy, true, false))
      return out
    case 4: /* Rally Horizon */
      add(showArc, mk('rpmArc', 16, 16, 328, 164))
      add(showSpeed, mk('speed', 48, 140, 168, 88, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 232, 140, 60, 88, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 78, 266, 100, 44, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showRpm, mk('rpm', 186, 266, 92, 44, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showHb, mk('hb', 158, 306, 44, 24, tl.hbDx, tl.hbDy, true, false))
      return out
    case 5: /* Neon Split */
      add(showArc, mk('rpmArc', 16, 16, 328, 180))
      add(showSpdArc, mk('spdArc', 64, 280, 232, 72))
      add(showRpm, mk('rpm', 124, 74, 112, 42, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 94, 132, 172, 84, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 100, 224, 64, 64, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 170, 236, 116, 24, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 170, 260, 112, 18, tl.hbDx, tl.hbDy, true, false))
      return out
    case 6: /* Pixel 8-Bit */
      add(showRpm, mk('rpm', 70, 40, 220, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showArc, mk('rpmArc', 46, 78, 268, 38))
      add(showSpeed, mk('speed', 38, 126, 168, 116, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 216, 126, 96, 116, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 64, 274, 144, 34, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 216, 270, 62, 42, tl.hbDx, tl.hbDy, true, false))
      return out
    case 7: /* Nothing Glyph */
      add(showArc, mk('rpmArc', 10, 10, 340, 168))
      add(showRpm, mk('rpm', 72, 86, 216, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 62, 120, 236, 94, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 96, 264, 56, 64, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 194, 240, 118, 60, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 194, 307, 24, 24, tl.hbDx, tl.hbDy, true, false))
      return out
    case 8: /* Nothing Modular */
      add(showRpm, mk('rpm', 86, 50, 188, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showArc, mk('rpmArc', 76, 84, 208, 26))
      add(showSpeed, mk('speed', 46, 121, 138, 106, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 206, 121, 106, 106, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 83, 246, 134, 52, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 226, 246, 52, 52, tl.hbDx, tl.hbDy, true, false))
      return out
    case 9: /* Nothing Chrono */
    case 11: /* Nothing Daylight */
      add(showArc, mk('rpmArc', 10, 10, 340, 340))
      add(showRpm, mk('rpm', 88, 92, 184, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 70, 132, 220, 88, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 78, 238, 48, 48, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 128, 240, 104, 44, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 236, 240, 44, 44, tl.hbDx, tl.hbDy, true, false))
      return out
    case 10: /* Nothing Contrast */
      add(showArc, mk('rpmArc', 10, 10, 340, 168))
      add(showRpm, mk('rpm', 72, 86, 216, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 62, 120, 236, 94, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 82, 250, 84, 72, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 194, 252, 112, 32, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 198, 296, 24, 24, tl.hbDx, tl.hbDy, true, false))
      return out
    case 12: /* Nothing Matrix */
      add(showRpm, mk('rpm', 92, 40, 176, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showArc, mk('rpmArc', 68, 78, 224, 38))
      add(showSpeed, mk('speed', 35, 132, 182, 96, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 225, 131, 98, 98, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showWidget, mk('widget', 87, 249, 126, 50, tl.widDx, tl.widDy, true, true, tl.widMul))
      add(showHb, mk('hb', 225, 249, 50, 50, tl.hbDx, tl.hbDy, true, false))
      return out
    case 13: /* Nothing Orbit (270° RPM + 6 progressive gear orbs, no clock) */
      add(showArc, mk('rpmArc', 10, 10, 340, 340))
      add(showRpm, mk('rpm', 76, 100, 208, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 62, 137, 236, 94, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 16, 212, 132, 132, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showHb, mk('hb', 168, 254, 24, 24, tl.hbDx, tl.hbDy, true, false))
      return out
    case 14: /* Nothing Dual (340° 2-row RPM + 340° Speed dots + 6 lower-half gear orbs) */
      add(showArc, mk('rpmArc', 10, 10, 340, 340))
      add(showSpdArc, mk('spdArc', 36, 36, 288, 288))
      add(showRpm, mk('rpm', 86, 88, 188, 32, tl.rpmDx, tl.rpmDy, true, true, tl.rpmMul))
      add(showSpeed, mk('speed', 77, 124, 206, 80, tl.spdDx, tl.spdDy, true, true, tl.spdMul))
      add(showGear, mk('gear', 60, 212, 240, 98, tl.gearDx, tl.gearDy, true, true, tl.gearMul))
      add(showHb, mk('hb', 170, 224, 20, 20, tl.hbDx, tl.hbDy, true, false))
      return out
    default:
      return {}
  }
}

function formatThemeWidget(
  mode: number,
  st: BoardStats,
  th: ThemeVisualStyle,
): { text: string; label: string; color: string } {
  const svcDue = st.svcRemSec <= 0
  switch (mode) {
    case 0: {
      const t = Math.floor(st.engSec / 360)
      return { text: `${Math.floor(t / 10)}.${t % 10} H`, label: 'MOTO HRS', color: svcDue ? th.warn : th.text }
    }
    case 1: {
      const hm = Math.floor(st.tripAM / 100)
      return { text: `A ${Math.floor(hm / 10)}.${hm % 10}`, label: 'TRIP A', color: th.accent }
    }
    case 2: {
      const hm = Math.floor(st.tripBM / 100)
      return { text: `B ${Math.floor(hm / 10)}.${hm % 10}`, label: 'TRIP B', color: th.accent }
    }
    case 3:
      return { text: `${Math.floor(st.odoM / 1000)} km`, label: 'ODO', color: th.text }
    case 4:
      return { text: `MAX ${st.maxSpd}`, label: 'MAX SPD', color: th.warn }
    case 5: {
      const mins = Math.floor(st.rideSec / 60)
      return {
        text: `${String(Math.floor(mins / 60)).padStart(2, '0')}:${String(mins % 60).padStart(2, '0')}`,
        label: 'RIDE TIME',
        color: th.text,
      }
    }
    case 6:
    default: {
      if (svcDue) return { text: 'SVC DUE!', label: 'SERVICE', color: th.err }
      const remT = Math.floor(st.svcRemSec / 360)
      return {
        text: `SVC ${Math.floor(remT / 10)}.${remT % 10}h`,
        label: 'SERVICE',
        color: remT <= 20 ? th.warn : th.ok,
      }
    }
  }
}

function drawRoundedArc(
  ctx: CanvasRenderingContext2D,
  r: number,
  width: number,
  startMathDeg: number,
  sweepDeg: number,
  color: string,
) {
  if (sweepDeg <= 0.1) return
  ctx.save()
  ctx.strokeStyle = color
  ctx.lineWidth = width
  ctx.lineCap = 'round'
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, r, toCanvasRad(startMathDeg), toCanvasRad(startMathDeg - sweepDeg), false)
  ctx.stroke()
  ctx.restore()
}

function drawGradientRoundedArc(
  ctx: CanvasRenderingContext2D,
  r: number,
  width: number,
  startMathDeg: number,
  totalSweepDeg: number,
  frac: number,
  stops: [number, string][],
  ccw = false,
  glowColor?: string,
) {
  const f = clamp(frac, 0, 1)
  if (f <= 0.004) return
  const activeSweep = totalSweepDeg * f
  const segs = Math.max(8, Math.ceil(activeSweep / 3.5))
  ctx.save()
  if (glowColor) {
    ctx.shadowColor = glowColor
    ctx.shadowBlur = 12
  }
  ctx.lineWidth = width
  for (let i = 0; i < segs; i++) {
    const t0 = i / segs
    const t1 = (i + 1) / segs
    const gT = ((t0 + t1) * 0.5) * f
    ctx.strokeStyle = sampleGradient(stops, gT)
    ctx.lineCap = i === 0 || i === segs - 1 ? 'round' : 'butt'
    ctx.beginPath()
    if (!ccw) {
      const a0 = startMathDeg - t0 * activeSweep
      const a1 = startMathDeg - t1 * activeSweep
      ctx.arc(UI_CX, UI_CY, r, toCanvasRad(a0), toCanvasRad(a1 - (i < segs - 1 ? 0.5 : 0)), false)
    } else {
      const a0 = startMathDeg + t0 * activeSweep
      const a1 = startMathDeg + t1 * activeSweep
      ctx.arc(UI_CX, UI_CY, r, toCanvasRad(a1 + (i < segs - 1 ? 0.5 : 0)), toCanvasRad(a0), false)
    }
    ctx.stroke()
  }
  ctx.restore()
}

function drawHeadlightIcon(ctx: CanvasRenderingContext2D, x: number, y: number, scale: number, color: string) {
  ctx.save()
  ctx.beginPath()
  ctx.arc(x, y, 7 * scale, 0, Math.PI * 2)
  ctx.fillStyle = color
  ctx.fill()
  ctx.restore()
}

function drawBezelDecor(ctx: CanvasRenderingContext2D, c: ClusterConfig, themeId: ThemeId) {
  if (!c.showOuterRing) return
  const th = getThemeStyle(themeId, c)
  if (themeId === 2) {
    ctx.save()
    for (let i = 0; i < 60; i++) {
      const deg = 90 - i * 6
      const maj = i % 5 === 0
      const [x0, y0] = polar(176, deg)
      const [x1, y1] = polar(maj ? 168 : 171, deg)
      const left = deg < -90 || deg > 90
      const base = left ? th.ok : th.accent
      ctx.strokeStyle = maj ? base : lerpColor(th.bg, base, 0.38)
      ctx.lineWidth = maj ? 2 : 1.1
      ctx.beginPath()
      ctx.moveTo(x0, y0)
      ctx.lineTo(x1, y1)
      ctx.stroke()
    }
    ctx.restore()
  } else if (themeId === 5) {
    ctx.save()
    for (const deg of [198, -18, -42, -138]) {
      const [x0, y0] = polar(144, deg)
      const [x1, y1] = polar(160, deg)
      ctx.strokeStyle = th.text
      ctx.lineWidth = 4
      ctx.lineCap = 'round'
      ctx.beginPath()
      ctx.moveTo(x0, y0)
      ctx.lineTo(x1, y1)
      ctx.stroke()
    }
    ctx.restore()
  } else if (themeId === 6) {
    ctx.save()
    ctx.fillStyle = lerpColor(th.bg, th.ok, 0.35)
    for (let x = 112; x <= 248; x += 8) {
      ctx.fillRect(x, 18, 4, 4)
      ctx.fillRect(x, 338, 4, 4)
    }
    ctx.restore()
  } else if (themeId === 7) {
    ctx.save()
    for (let i = 0; i < 60; i++) {
      const deg = 90 - i * 6
      const [dx, dy] = polar(173, deg)
      const maj = i % 5 === 0
      ctx.fillStyle = maj ? lerpColor(th.ring, th.text, 0.28) : th.ring
      ctx.beginPath()
      ctx.arc(dx, dy, maj ? 2 : 1.1, 0, Math.PI * 2)
      ctx.fill()
    }
    ctx.restore()
  }
}

/* ==================== MAIN SCREEN THEME RENDERERS ==================== */

function renderApexHalo(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(1, c)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const pulse = cut ? (cutBright ? 1 : 0.25) : 0

  const radBg = ctx.createRadialGradient(UI_CX, UI_CY - 10, 10, UI_CX, UI_CY, 165)
  radBg.addColorStop(0, cut ? `rgba(255,45,45,${0.14 + pulse * 0.14})` : 'rgba(16,185,129,0.06)')
  radBg.addColorStop(1, 'rgba(0,0,0,0)')
  ctx.fillStyle = radBg
  ctx.fillRect(0, 0, UI_SIZE, UI_SIZE)

  const rArc = 154
  if (c.showOuterRing) {
    ctx.save()
    ctx.strokeStyle = th.ring
    ctx.lineWidth = 1.5
    ctx.beginPath()
    ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
    ctx.stroke()
    ctx.restore()
  }
  if (c.showArc) {
    drawRoundedArc(ctx, rArc, 16, 220, 260, th.track)

    ctx.save()
    for (let i = 0; i <= 12; i++) {
      const deg = 220 - (i / 12) * 260
      const maj = i % 2 === 0
      const [x0, y0] = polar(138, deg)
      const [x1, y1] = polar(maj ? 131 : 134, deg)
      const lit = i / 12 <= rpmFrac + 0.01
      ctx.strokeStyle = lit ? (i >= 10 ? th.err : i >= 8 ? th.warn : th.ok) : th.border
      ctx.lineWidth = maj ? 2.2 : 1.4
      ctx.lineCap = 'round'
      ctx.beginPath()
      ctx.moveTo(x0, y0)
      ctx.lineTo(x1, y1)
      ctx.stroke()
    }
    ctx.restore()
  }

  const stops: [number, string][] = cut
    ? [
        [0, th.warn],
        [0.6, th.err],
        [1, cutBright ? th.text : th.err],
      ]
    : [
        [0, th.ok],
        [0.5, th.accent],
        [0.78, th.warn],
        [1, th.err],
      ]
  if (c.showArc) {
    drawGradientRoundedArc(ctx, rArc, 16, 220, 260, rpmFrac, stops, false, cut ? th.err : th.ok)

    if (rpmFrac > 0.01) {
      const [tx, ty] = polar(rArc, 220 - rpmFrac * 260)
      ctx.save()
      ctx.shadowColor = th.text
      ctx.shadowBlur = 12
      ctx.fillStyle = th.text
      ctx.beginPath()
      ctx.arc(tx, ty, 5.5, 0, Math.PI * 2)
      ctx.fill()
      ctx.restore()
    }
  }

  /* Top RPM + REC dot */
  const tl = getThemeLayout(1, c)
  const wBase1 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown1 = Math.round(anim.rpm / 50) * 50
  const spdInt1 = Math.round(anim.spd)
  if (c.showRpm) {
    ctx.save()
    ctx.font = `600 ${Math.round(18 * tl.rpmMul)}px ${ff}`
    ctx.fillStyle = cut ? th.err : th.dim
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtRpmText(c, rpmShown1, String(rpmShown1), spdInt1, p.prevGear, stats, wBase1.text), UI_CX + tl.rpmDx, 87 + tl.rpmDy)
    if (!c.fmtRpm) {
      ctx.font = `600 10px ${ff}`
      ctx.fillStyle = th.dim
      ctx.fillText('RPM', UI_CX + tl.rpmDx, 105 + tl.rpmDy)
      ctx.fillStyle = th.err
      ctx.globalAlpha = 0.45 + 0.55 * (0.5 + 0.5 * Math.sin(anim.timeSec * 3.5))
      ctx.beginPath()
      ctx.arc(UI_CX + 56 + tl.rpmDx, 87 + tl.rpmDy, 3.8, 0, Math.PI * 2)
      ctx.fill()
    }
    ctx.restore()
  }

  /* Center Speed + Speed micro-bar */
  if (c.showSpeed) {
    ctx.save()
    ctx.font = `800 ${Math.round(92 * tl.spdMul)}px ${ff}`
    ctx.fillStyle = th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtSpdText(c, spdInt1, rpmShown1, p.prevGear, stats, wBase1.text), UI_CX + tl.spdDx, 172 + tl.spdDy)

    ctx.fillStyle = th.track
    ctx.beginPath()
    ctx.roundRect(UI_CX - 46 + tl.spdDx, 224 + tl.spdDy, 92, 4, 2)
    ctx.fill()
    if (spdFrac > 0.02) {
      ctx.fillStyle = th.accent
      ctx.beginPath()
      ctx.roundRect(UI_CX - 46 + tl.spdDx, 224 + tl.spdDy, Math.max(4, 92 * spdFrac), 4, 2)
      ctx.fill()
    }
    ctx.restore()
  }

  /* Gear circle pod */
  if (c.showGear) {
    const gScale = (1 + anim.gearAnim * 0.14) * tl.gearMul
    const isN = p.prevGear === 0
    const ringCol = isN ? th.accent : cut ? th.err : th.ok
    ctx.save()
    ctx.translate(UI_CX + tl.gearDx, 274 + tl.gearDy)
    ctx.scale(gScale, gScale)
    ctx.fillStyle = lerpColor(th.bg, ringCol, 0.18)
    ctx.beginPath()
    ctx.arc(0, 0, 27, 0, Math.PI * 2)
    ctx.fill()
    ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(ringCol, th.text, anim.gearAnim * 0.7) : ringCol
    ctx.lineWidth = 2.2 + anim.gearAnim * 2
    ctx.stroke()
    ctx.font = `800 30px ${ff}`
    ctx.fillStyle = isN ? th.accent : th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtGearText(c, p.prevGear, rpmShown1, spdInt1, stats, wBase1.text), 0, 1)
    ctx.restore()
  }

  /* Bottom HB arc + icon */
  if (c.showHb) {
    drawRoundedArc(ctx, 167, 5, -72, 36, p.prevHb ? th.hb : th.track)
    if (p.prevHb) drawHeadlightIcon(ctx, UI_CX + 66 + tl.hbDx, 274 + tl.hbDy, 0.9, th.hb)
  }

  /* Widget */
  if (c.showWidget) {
    ctx.save()
    ctx.font = `600 ${Math.round(14 * tl.widMul)}px ${ff}`
    ctx.fillStyle = wBase1.color
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtWidText(c, wBase1.text, rpmShown1, spdInt1, p.prevGear, stats), UI_CX + tl.widDx, 322 + tl.widDy)
    ctx.restore()
  }
}

function renderTacticalPill(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(2, c)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const nightActive = c.nightMode || (c.nightAutoHb && p.prevHb)

  drawBezelDecor(ctx, c, 2)

  /* Left RPM arc */
  if (c.showArc) {
    drawRoundedArc(ctx, 152, 12, 228, 96, th.track)
    const rpmStops: [number, string][] = cut
      ? [
          [0, th.ok],
          [0.6, th.err],
          [1, cutBright ? th.text : th.err],
        ]
      : [
          [0, th.ok],
          [0.6, lerpColor(th.ok, th.accent, 0.35)],
          [0.82, th.warn],
          [1, th.err],
        ]
    drawGradientRoundedArc(ctx, 152, 12, 228, 96, rpmFrac, rpmStops, false, cut ? th.err : th.ok)
  }

  /* Right Speed arc (bottom-up CCW) */
  if (c.showSpdArc) {
    drawRoundedArc(ctx, 152, 12, 48, 96, th.track)
    drawGradientRoundedArc(
      ctx,
      152,
      12,
      -48,
      96,
      spdFrac,
      [
        [0, lerpColor(th.ok, th.accent, 0.45)],
        [0.65, th.accent],
        [1, lerpColor(th.accent, th.text, 0.35)],
      ],
      true,
      th.accent,
    )
  }

  /* Top Gear Capsule */
  ctx.save()
  ctx.fillStyle = th.surface
  ctx.strokeStyle = th.border
  ctx.lineWidth = 1.2
  ctx.beginPath()
  ctx.roundRect(104, 62, 152, 42, th.cardRadius)
  ctx.fill()
  ctx.stroke()

  const tl2 = getThemeLayout(2, c)
  const wBase2 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown2 = Math.round(anim.rpm / 50) * 50
  const spdInt2 = Math.round(anim.spd)
  if (c.showGear) {
    const gScale = (1 + anim.gearAnim * 0.1) * tl2.gearMul
    ctx.fillStyle = p.prevGear === 0 ? lerpColor(th.surface, th.accent, 0.18) : th.surfaceAlt
    ctx.beginPath()
    ctx.roundRect(152 + tl2.gearDx, 54 + tl2.gearDy, 56, 54, th.cardRadius)
    ctx.fill()
    ctx.strokeStyle =
      anim.gearAnim > 0.2
        ? th.text
        : p.prevGear === 0
          ? th.accent
          : cut
            ? th.err
            : th.border
    ctx.stroke()

    ctx.translate(UI_CX + tl2.gearDx, 82 + tl2.gearDy)
    ctx.scale(gScale, gScale)
    ctx.font = `800 32px ${ff}`
    ctx.fillStyle = p.prevGear === 0 ? th.accent : th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtGearText(c, p.prevGear, rpmShown2, spdInt2, stats, wBase2.text), 0, 1)
  }
  ctx.restore()

  ctx.save()
  ctx.font = `700 10px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  if (c.showGear) ctx.fillText('GEAR', 128 + tl2.gearDx, 83 + tl2.gearDy)
  if (c.showHb) drawHeadlightIcon(ctx, 232 + tl2.hbDx, 83 + tl2.hbDy, 0.85, p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.35))
  ctx.restore()

  /* Center Dark Speed Capsule */
  ctx.save()
  ctx.fillStyle = th.surface
  ctx.strokeStyle = cut ? (cutBright ? th.text : th.err) : th.border
  ctx.lineWidth = cut ? 2.2 : 1.3
  ctx.beginPath()
  ctx.roundRect(62, 128, 236, 102, Math.min(24, th.cardRadius + 4))
  ctx.fill()
  ctx.stroke()

  const badges = [
    { txt: 'KMH', on: true, bg: th.text, fg: th.bg },
    { txt: 'REC', on: c.logAuto, bg: th.err, fg: th.text },
    { txt: 'NITE', on: nightActive, bg: th.accent, fg: th.bg },
  ]
  badges.forEach((b, idx) => {
    const by = 144 + idx * 24
    ctx.fillStyle = b.on ? b.bg : th.track
    ctx.beginPath()
    ctx.roundRect(74, by, 34, 18, 5)
    ctx.fill()
    ctx.font = `800 9px ${ff}`
    ctx.fillStyle = b.on ? b.fg : th.dim
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(b.txt, 91, by + 9.5)
  })

  if (c.showSpeed) {
    ctx.font = `800 ${Math.round(76 * tl2.spdMul)}px ${ff}`
    ctx.fillStyle = th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtSpdText(c, spdInt2, rpmShown2, p.prevGear, stats, wBase2.text), 198 + tl2.spdDx, 181 + tl2.spdDy)
  }
  ctx.restore()

  /* Bottom 2-column strip */
  ctx.save()
  if (c.showRpm) {
    ctx.font = `700 ${Math.round(19 * tl2.rpmMul)}px ${ff}`
    ctx.fillStyle = cut ? th.err : th.ok
    ctx.textAlign = 'right'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtRpmText(c, rpmShown2, String(rpmShown2), spdInt2, p.prevGear, stats, wBase2.text), 166 + tl2.rpmDx, 258 + tl2.rpmDy)
    if (!c.fmtRpm) {
      ctx.font = `600 10px ${ff}`
      ctx.fillStyle = th.dim
      ctx.fillText('RPM', 166 + tl2.rpmDx, 277 + tl2.rpmDy)
    }
  }

  ctx.strokeStyle = th.border
  ctx.lineWidth = 1.5
  ctx.beginPath()
  ctx.moveTo(UI_CX, 248)
  ctx.lineTo(UI_CX, 282)
  ctx.stroke()

  if (c.showWidget) {
    ctx.font = `700 ${Math.round(18 * tl2.widMul)}px ${ff}`
    ctx.fillStyle = wBase2.color
    ctx.textAlign = 'left'
    ctx.fillText(fmtWidText(c, wBase2.text, rpmShown2, spdInt2, p.prevGear, stats), 192 + tl2.widDx, 258 + tl2.widDy)
    ctx.font = `600 10px ${ff}`
    ctx.fillStyle = th.dim
    ctx.fillText(wBase2.label, 192 + tl2.widDx, 277 + tl2.widDy)
  }

  ctx.fillStyle = th.surface
  ctx.beginPath()
  ctx.roundRect(142, 300, 76, 22, 11)
  ctx.fill()
  ctx.font = `700 10px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'center'
  ctx.fillText('ENDURO', UI_CX, 311.5)
  ctx.restore()
}

function renderPixelPods(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(3, c)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const accent = cut ? th.err : rpmFrac > 0.72 ? th.warn : th.ok
  const tintBg = cut ? lerpColor(th.bg, th.err, 0.2) : th.surface
  const trackCol = cut ? lerpColor(th.bg, th.err, 0.3) : th.track

  if (c.showOuterRing) {
    ctx.save()
    ctx.strokeStyle = th.ring
    ctx.lineWidth = 1.5
    ctx.beginPath()
    ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
    ctx.stroke()
    ctx.restore()
  }

  /* Top RPM arc + bead */
  if (c.showArc) {
    drawRoundedArc(ctx, 160, 8, 162, 144, trackCol)
    drawRoundedArc(ctx, 160, 8, 162, 144 * rpmFrac, accent)
    if (rpmFrac > 0.01) {
      const [tx, ty] = polar(160, 162 - 144 * rpmFrac)
      ctx.fillStyle = th.text
      ctx.beginPath()
      ctx.arc(tx, ty, 4.5, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* Bottom Speed arc + bead */
  if (c.showSpdArc) {
    drawRoundedArc(ctx, 160, 6, -45, 90, th.track)
    if (spdFrac > 0.01) {
      const sw = 90 * spdFrac
      ctx.save()
      ctx.strokeStyle = th.ok
      ctx.lineWidth = 6
      ctx.lineCap = 'round'
      ctx.beginPath()
      ctx.arc(UI_CX, UI_CY, 160, toCanvasRad(-135 + sw), toCanvasRad(-135), false)
      ctx.stroke()
      const [bx, by] = polar(160, -135 + sw)
      ctx.fillStyle = th.text
      ctx.beginPath()
      ctx.arc(bx, by, 3.6, 0, Math.PI * 2)
      ctx.fill()
      ctx.restore()
    }
  }

  /* Top RPM */
  const tl3 = getThemeLayout(3, c)
  const wBase3 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown3 = Math.round(anim.rpm / 50) * 50
  const spdInt3 = Math.round(anim.spd)
  if (c.showRpm) {
    ctx.save()
    ctx.font = `700 ${Math.round(17 * tl3.rpmMul)}px ${ff}`
    ctx.fillStyle = accent
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtRpmText(c, rpmShown3, `${rpmShown3} RPM`, spdInt3, p.prevGear, stats, wBase3.text), UI_CX + tl3.rpmDx, 70 + tl3.rpmDy)
    ctx.restore()
  }

  /* Main Speed Pill Pod */
  if (c.showSpeed) {
    ctx.save()
    ctx.fillStyle = tintBg
    ctx.beginPath()
    ctx.roundRect(36 + tl3.spdDx, 128 + tl3.spdDy, 174, 96, 46)
    ctx.fill()
    if (cut) {
      ctx.strokeStyle = cutBright ? th.text : th.err
      ctx.lineWidth = 2.2
      ctx.stroke()
    }
    ctx.font = `800 ${Math.round(66 * tl3.spdMul)}px ${ff}`
    ctx.fillStyle = cut ? lerpColor(th.err, th.text, 0.55) : th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtSpdText(c, spdInt3, rpmShown3, p.prevGear, stats, wBase3.text), 123 + tl3.spdDx, 174 + tl3.spdDy)
    if (!c.fmtSpd) {
      ctx.font = `700 11px ${ff}`
      ctx.fillStyle = cut ? th.err : th.ok
      ctx.fillText('KM/H', 123 + tl3.spdDx, 210 + tl3.spdDy)
    }
    ctx.restore()
  }

  /* Right Circular Gear Pod */
  const gx = 266 + tl3.gearDx
  const gy = 176 + tl3.gearDy
  const gr = 45
  const isN = p.prevGear === 0
  const gScale = (1 + anim.gearAnim * 0.1) * tl3.gearMul
  if (c.showGear) {
    ctx.save()
    ctx.translate(gx, gy)
    ctx.scale(gScale, gScale)
    ctx.fillStyle = isN ? lerpColor(th.bg, th.accent, 0.16) : tintBg
    ctx.beginPath()
    ctx.arc(0, 0, gr, 0, Math.PI * 2)
    ctx.fill()

    ctx.strokeStyle = isN ? lerpColor(th.bg, th.accent, 0.3) : trackCol
    ctx.lineWidth = 7
    ctx.lineCap = 'round'
    ctx.beginPath()
    ctx.arc(0, 0, gr - 4, toCanvasRad(220), toCanvasRad(-40), false)
    ctx.stroke()

    const gFrac = isN ? 1 : clamp(p.prevGear / 6, 0, 1)
    const gCol = isN ? th.accent : accent
    ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(gCol, th.text, anim.gearAnim * 0.6) : gCol
    ctx.beginPath()
    ctx.arc(0, 0, gr - 4, toCanvasRad(220), toCanvasRad(220 - 260 * gFrac), false)
    ctx.stroke()

    const beadRad = (220 - 260 * gFrac) * D2R
    ctx.fillStyle = th.text
    ctx.beginPath()
    ctx.arc(Math.cos(beadRad) * (gr - 4), -Math.sin(beadRad) * (gr - 4), 3.6, 0, Math.PI * 2)
    ctx.fill()

    ctx.font = `800 34px ${ff}`
    ctx.fillStyle = isN ? th.accent : th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(gearText(p.prevGear), 0, -3)
    ctx.font = `700 9px ${ff}`
    ctx.fillStyle = th.dim
    ctx.fillText('GEAR', 0, 23)
    ctx.restore()
  }

  /* Bottom Widget Pill + HB Circle Pod */
  ctx.save()
  if (c.showWidget) {
    ctx.fillStyle = th.surface
    ctx.beginPath()
    ctx.roundRect(96 + tl3.widDx, 256 + tl3.widDy, 116, 38, 19)
    ctx.fill()
    ctx.font = `700 ${Math.round(15 * tl3.widMul)}px ${ff}`
    ctx.fillStyle = wBase3.color
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtWidText(c, wBase3.text, rpmShown3, spdInt3, p.prevGear, stats), 154 + tl3.widDx, 275 + tl3.widDy)
  }

  if (c.showHb) {
    ctx.fillStyle = p.prevHb ? lerpColor(th.surface, th.hb, 0.24) : th.surface
    ctx.beginPath()
    ctx.arc(238 + tl3.hbDx, 275 + tl3.hbDy, 19, 0, Math.PI * 2)
    ctx.fill()
    drawHeadlightIcon(ctx, 238 + tl3.hbDx, 275 + tl3.hbDy, 0.85, p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.36))
  }
  ctx.restore()
}

function renderRallyHorizon(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(4, c)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  if (c.showOuterRing) {
    ctx.save()
    ctx.strokeStyle = th.ring
    ctx.lineWidth = 1.5
    ctx.beginPath()
    ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
    ctx.stroke()
    ctx.restore()
  }

  /* Top 180° segmented rally tach */
  if (c.showArc) {
    const segCount = 24
    const gap = 2.2
    const segSweep = (180 - (segCount - 1) * gap) / segCount
    ctx.save()
    for (let i = 0; i < segCount; i++) {
      const t = (i + 1) / segCount
      const a0 = 180 - i * (segSweep + gap)
      const a1 = a0 - segSweep
      const lit = i / segCount < rpmFrac
      let col = th.track
      if (lit) {
        if (cut) col = cutBright ? th.text : th.err
        else if (t > 0.83) col = th.err
        else if (t > 0.65) col = lerpColor(th.accent, th.err, 0.32)
        else col = lerpColor(th.warn, th.accent, t / 0.65)
      }
      const extraR = (i / segCount) * 5
      ctx.strokeStyle = col
      ctx.lineWidth = 24 + extraR * 0.45
      ctx.lineCap = 'butt'
      ctx.beginPath()
      ctx.arc(UI_CX, UI_CY, 148 + extraR * 0.2, toCanvasRad(a0), toCanvasRad(a1), false)
      ctx.stroke()
    }
    ctx.restore()

    /* Scale numbers 2..10 */
    ctx.save()
    ctx.font = `700 11px ${ff}`
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    for (let k = 2; k <= 10; k += 2) {
      const [tx, ty] = polar(118, 180 - (k / 12) * 180)
      ctx.fillStyle = k >= 10 ? th.err : th.dim
      ctx.fillText(String(k), tx, ty)
    }
    ctx.restore()

    /* Top shift-light halo */
    if (rpmFrac > 0.82 || cut) {
      drawRoundedArc(ctx, 172, 4, 120, 60, cut ? (cutBright ? th.text : th.err) : th.accent)
    }
  }

  /* Left giant Speed + Right vertical KTM Gear Badge */
  const tl4 = getThemeLayout(4, c)
  const wBase4 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown4 = Math.round(anim.rpm / 50) * 50
  const spdInt4 = Math.round(anim.spd)
  ctx.save()
  if (c.showSpeed) {
    ctx.font = `900 ${Math.round(90 * tl4.spdMul)}px ${ff}`
    ctx.fillStyle = th.text
    ctx.textAlign = 'right'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtSpdText(c, spdInt4, rpmShown4, p.prevGear, stats, wBase4.text), 212 + tl4.spdDx, 184 + tl4.spdDy)
    if (!c.fmtSpd) {
      ctx.font = `700 11px ${ff}`
      ctx.fillStyle = th.dim
      ctx.fillText('KM/H', 208 + tl4.spdDx, 232 + tl4.spdDy)
    }
  }

  if (c.showGear) {
    const gScale = (1 + anim.gearAnim * 0.1) * tl4.gearMul
    const isN = p.prevGear === 0
    const baseBadge = isN ? lerpColor(th.hb, th.accent, 0.24) : cut ? th.err : th.accent
    const gCol = anim.gearAnim > 0.2 ? lerpColor(baseBadge, th.text, anim.gearAnim * 0.45) : baseBadge
    ctx.translate(262 + tl4.gearDx, 184 + tl4.gearDy)
    ctx.scale(gScale, gScale)
    ctx.fillStyle = gCol
    ctx.beginPath()
    ctx.roundRect(-30, -44, 60, 88, Math.min(20, th.cardRadius + 4))
    ctx.fill()
    ctx.font = `900 48px ${ff}`
    ctx.fillStyle = th.bg
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtGearText(c, p.prevGear, rpmShown4, spdInt4, stats, wBase4.text), 0, -4)
    ctx.font = `800 9px ${ff}`
    ctx.fillStyle = th.bg
    ctx.globalAlpha = 0.72
    ctx.fillText(isN ? 'NEUT' : 'GEAR', 0, 31)
    ctx.globalAlpha = 1
  }
  ctx.restore()

  /* Horizon line */
  ctx.save()
  ctx.strokeStyle = th.border
  ctx.lineWidth = 1.5
  ctx.beginPath()
  ctx.moveTo(54, 254)
  ctx.lineTo(306, 254)
  ctx.stroke()

  if (c.showWidget) {
    ctx.font = `700 ${Math.round(17 * tl4.widMul)}px ${ff}`
    ctx.fillStyle = wBase4.color
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtWidText(c, wBase4.text, rpmShown4, spdInt4, p.prevGear, stats), 82 + tl4.widDx, 282 + tl4.widDy)
    ctx.font = `600 10px ${ff}`
    ctx.fillStyle = th.dim
    ctx.fillText(wBase4.label, 82 + tl4.widDx, 302 + tl4.widDy)
  }

  if (c.showRpm) {
    ctx.font = `700 ${Math.round(17 * tl4.rpmMul)}px ${ff}`
    ctx.fillStyle = cut ? th.err : th.ok
    ctx.textAlign = 'right'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtRpmText(c, rpmShown4, String(rpmShown4), spdInt4, p.prevGear, stats, wBase4.text), 274 + tl4.rpmDx, 282 + tl4.rpmDy)
    if (!c.fmtRpm) {
      ctx.font = `600 10px ${ff}`
      ctx.fillStyle = th.dim
      ctx.fillText('RPM', 274 + tl4.rpmDx, 302 + tl4.rpmDy)
    }
  }

  if (c.showHb) {
    ctx.fillStyle = p.prevHb ? lerpColor(th.surface, th.hb, 0.25) : th.surface
    ctx.beginPath()
    ctx.roundRect(UI_CX - 22 + tl4.hbDx, 306 + tl4.hbDy, 44, 24, 12)
    ctx.fill()
    drawHeadlightIcon(ctx, UI_CX + tl4.hbDx, 318 + tl4.hbDy, 0.85, p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.36))
  }
  ctx.restore()
}

function renderNeonSplit(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(5, c)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  drawBezelDecor(ctx, c, 5)

  /* Top 196° RPM gradient arc */
  if (c.showArc) {
    drawRoundedArc(ctx, 152, 18, 188, 196, th.track)
    const rpmStops: [number, string][] = cut
      ? [
          [0, th.accent],
          [0.5, th.warn],
          [1, cutBright ? th.text : th.err],
        ]
      : [
          [0, th.accent],
          [0.45, lerpColor(th.accent, th.ok, 0.5)],
          [0.8, th.warn],
          [1, th.err],
        ]
    drawGradientRoundedArc(ctx, 152, 18, 188, 196, rpmFrac, rpmStops, false, cut ? th.err : th.ok)
  }

  /* Bottom 76° Speed gradient arc */
  if (c.showSpdArc) {
    drawRoundedArc(ctx, 152, 16, -52, 76, th.track)
    drawGradientRoundedArc(
      ctx,
      152,
      16,
      -128,
      76,
      spdFrac,
      [
        [0, lerpColor(th.bg, th.accent, 0.55)],
        [0.6, th.accent],
        [1, lerpColor(th.accent, th.text, 0.35)],
      ],
      true,
      th.accent,
    )
  }

  /* Top RPM */
  const tl5 = getThemeLayout(5, c)
  const wBase5 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown5 = Math.round(anim.rpm / 50) * 50
  const spdInt5 = Math.round(anim.spd)
  if (c.showRpm) {
    ctx.save()
    ctx.font = `700 ${Math.round(19 * tl5.rpmMul)}px ${ff}`
    ctx.fillStyle = cut ? th.err : lerpColor(th.ok, th.text, 0.35)
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtRpmText(c, rpmShown5, String(rpmShown5), spdInt5, p.prevGear, stats, wBase5.text), UI_CX + tl5.rpmDx, 90 + tl5.rpmDy)
    if (!c.fmtRpm) {
      ctx.font = `600 10px ${ff}`
      ctx.fillStyle = th.dim
      ctx.fillText('RPM', UI_CX + tl5.rpmDx, 108 + tl5.rpmDy)
    }
    ctx.restore()
  }

  /* Center Speed */
  if (c.showSpeed) {
    ctx.save()
    ctx.font = `800 ${Math.round(86 * tl5.spdMul)}px ${ff}`
    ctx.fillStyle = th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtSpdText(c, spdInt5, rpmShown5, p.prevGear, stats, wBase5.text), UI_CX - 4 + tl5.spdDx, 174 + tl5.spdDy)
    if (!c.fmtSpd) {
      ctx.font = `700 11px ${ff}`
      ctx.fillStyle = th.accent
      ctx.textAlign = 'left'
      ctx.fillText('KM/H', 262 + tl5.spdDx, 194 + tl5.spdDy)
    }
    ctx.restore()
  }

  /* Bottom Gear Neon Ring */
  if (c.showGear) {
    const gScale = (1 + anim.gearAnim * 0.14) * tl5.gearMul
    const isN = p.prevGear === 0
    const ringCol = isN ? th.accent : cut ? th.err : th.ok
    ctx.save()
    ctx.translate(132 + tl5.gearDx, 256 + tl5.gearDy)
    ctx.scale(gScale, gScale)
    ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(ringCol, th.text, anim.gearAnim * 0.7) : ringCol
    ctx.lineWidth = 3
    ctx.shadowColor = ringCol
    ctx.shadowBlur = 10
    ctx.beginPath()
    ctx.arc(0, 0, 24, 0, Math.PI * 2)
    ctx.stroke()
    ctx.shadowBlur = 0
    ctx.font = `800 28px ${ff}`
    ctx.fillStyle = th.text
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtGearText(c, p.prevGear, rpmShown5, spdInt5, stats, wBase5.text), 0, 1)
    ctx.restore()
  }

  /* Bottom right Widget + HB status */
  ctx.save()
  if (c.showWidget) {
    ctx.font = `700 ${Math.round(17 * tl5.widMul)}px ${ff}`
    ctx.fillStyle = wBase5.color
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtWidText(c, wBase5.text, rpmShown5, spdInt5, p.prevGear, stats), 172 + tl5.widDx, 248 + tl5.widDy)
  }
  if (c.showHb) {
    ctx.font = `600 10px ${ff}`
    ctx.fillStyle = p.prevHb ? th.hb : c.logAuto ? th.err : th.dim
    ctx.textAlign = 'left'
    ctx.fillText(p.prevHb ? 'HIGH BEAM ON' : c.logAuto ? 'REC TELEMETRY' : 'ENDURO READY', 172 + tl5.hbDx, 268 + tl5.hbDy)
  }
  ctx.restore()
}

/* ==================== SHARED 5x7 BITMAP & NDOT MATRIX FONT ==================== */

const BMP_FONT_5X7: Record<string, number[]> = {
  '0': [0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
  '1': [0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e],
  '2': [0x0e, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1f],
  '3': [0x0e, 0x11, 0x01, 0x06, 0x01, 0x11, 0x0e],
  '4': [0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02],
  '5': [0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e],
  '6': [0x0e, 0x10, 0x1e, 0x11, 0x11, 0x11, 0x0e],
  '7': [0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08],
  '8': [0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e],
  '9': [0x0e, 0x11, 0x11, 0x0f, 0x01, 0x11, 0x0e],
  A: [0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11],
  B: [0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e],
  C: [0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e],
  D: [0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e],
  E: [0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f],
  F: [0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10],
  G: [0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f],
  H: [0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11],
  I: [0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e],
  J: [0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0c],
  K: [0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11],
  L: [0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f],
  M: [0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11],
  N: [0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11],
  O: [0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
  P: [0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10],
  Q: [0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d],
  R: [0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11],
  S: [0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e],
  T: [0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04],
  U: [0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
  V: [0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04],
  W: [0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11],
  X: [0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11],
  Y: [0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04],
  Z: [0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f],
  '.': [0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x0c],
  ':': [0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x0c, 0x00],
  '/': [0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10],
  '-': [0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00],
  '!': [0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04],
  ' ': [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00],
}

function measurePixelBmpW(txt: string, scale: number): number {
  let w = 0
  for (const ch of txt.toUpperCase()) {
    if (ch === ' ') w += scale * 3
    else if (ch === '.' || ch === ':' || ch === '!') w += scale * 4
    else w += scale * 6
  }
  return w > scale ? w - scale : w
}

function drawPixelBmpStr(
  ctx: CanvasRenderingContext2D,
  x: number,
  y: number,
  txt: string,
  scale: number,
  color: string,
  shadowColor?: string,
) {
  let cx = Math.round(x)
  const sy = Math.round(y)
  for (const ch of txt.toUpperCase()) {
    if (ch === ' ') {
      cx += scale * 3
      continue
    }
    const rows = BMP_FONT_5X7[ch] ?? BMP_FONT_5X7[' ']
    const adv = ch === '.' || ch === ':' || ch === '!' ? scale * 4 : scale * 6
    if (shadowColor) {
      const sh = Math.max(2, Math.floor(scale / 3))
      ctx.fillStyle = shadowColor
      for (let r = 0; r < 7; r++) {
        const bits = rows[r]
        for (let c = 0; c < 5; c++) {
          if (bits & (0x10 >> c)) {
            ctx.fillRect(cx + c * scale + sh, sy + r * scale + sh, scale, scale)
          }
        }
      }
    }
    ctx.fillStyle = color
    for (let r = 0; r < 7; r++) {
      const bits = rows[r]
      for (let c = 0; c < 5; c++) {
        if (bits & (0x10 >> c)) {
          ctx.fillRect(cx + c * scale, sy + r * scale, scale, scale)
        }
      }
    }
    cx += adv
  }
}

function measureNdotBmpW(txt: string, pitch: number, dotR: number): number {
  let w = 0
  for (const ch of txt.toUpperCase()) {
    if (ch === ' ') w += pitch * 3
    else if (ch === '.' || ch === ':' || ch === '!') w += pitch * 4
    else w += pitch * 6
  }
  return w > 0 ? w - pitch * 2 + dotR * 2 : 0
}

function drawNdotBmpStr(
  ctx: CanvasRenderingContext2D,
  x: number,
  y: number,
  txt: string,
  pitch: number,
  dotR: number,
  color: string,
) {
  let cx = x
  ctx.fillStyle = color
  for (const ch of txt.toUpperCase()) {
    if (ch === ' ') {
      cx += pitch * 3
      continue
    }
    const rows = BMP_FONT_5X7[ch] ?? BMP_FONT_5X7[' ']
    const adv = ch === '.' || ch === ':' || ch === '!' ? pitch * 4 : pitch * 6
    for (let r = 0; r < 7; r++) {
      const bits = rows[r]
      for (let c = 0; c < 5; c++) {
        if (bits & (0x10 >> c)) {
          ctx.beginPath()
          ctx.arc(cx + c * pitch + dotR, y + r * pitch + dotR, dotR, 0, Math.PI * 2)
          ctx.fill()
        }
      }
    }
    cx += adv
  }
}

function fillSteppedBox(
  ctx: CanvasRenderingContext2D,
  x: number,
  y: number,
  w: number,
  h: number,
  step: number,
  color: string,
) {
  ctx.fillStyle = color
  ctx.fillRect(x + step, y, w - step * 2, h)
  ctx.fillRect(x, y + step, w, h - step * 2)
}

function renderPixelRetro(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(6, c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  drawBezelDecor(ctx, c, 6)

  /* Top numeric RPM + stepped-pixel REC dot */
  const tl6 = getThemeLayout(6, c)
  const wBase6 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown6 = Math.round(anim.rpm / 50) * 50
  const spdInt6 = Math.round(clamp(anim.spd, 0, 999))
  if (c.showRpm) {
    const numSc = clamp(Math.round(4 * tl6.rpmMul), 2, 6)
    const lblSc = clamp(Math.round(3 * tl6.rpmMul), 2, 5)
    const dotSz = clamp(Math.round(12 * tl6.rpmMul), 6, 18)
    if (c.fmtRpm) {
      const rTxt = fmtRpmText(c, rpmShown6, String(rpmShown6), spdInt6, p.prevGear, stats, wBase6.text)
      let sc = numSc
      while (sc > 2 && measurePixelBmpW(rTxt, sc) > 250) sc--
      const tw = measurePixelBmpW(rTxt, sc)
      drawPixelBmpStr(ctx, Math.round(UI_CX - tw / 2) + tl6.rpmDx, Math.round(56 - (7 * sc) / 2) + tl6.rpmDy, rTxt, sc, cut ? th.err : th.text)
    } else {
      const rpmStr = String(rpmShown6)
      const numW = measurePixelBmpW(rpmStr, numSc)
      const lblW = measurePixelBmpW('RPM', lblSc)
      const totalW = numW + 10 + lblW + 10 + dotSz
      const topX0 = Math.round(180 - totalW / 2) + tl6.rpmDx
      const topY = Math.round(56 - (7 * numSc) / 2) + tl6.rpmDy
      drawPixelBmpStr(ctx, topX0, topY, rpmStr, numSc, cut ? th.err : th.text)
      drawPixelBmpStr(ctx, topX0 + numW + 10, topY + Math.max(0, 7 * (numSc - lblSc)), 'RPM', lblSc, th.dim)

      const recBlink = Math.sin(anim.timeSec * 4) >= 0
      const recCol = c.logAuto ? (recBlink ? th.err : lerpColor(th.bg, th.err, 0.5)) : th.track
      fillSteppedBox(ctx, topX0 + numW + 10 + lblW + 10, Math.round(56 - dotSz / 2) + tl6.rpmDy, dotSz, dotSz, Math.max(2, Math.round(dotSz / 4)), recCol)
    }
  }

  /* Top 14-segment horizontal square-pixel RPM bar (NO ARCS) */
  if (c.showArc) {
    const segs = 14
    const rpmMax = Math.max(100, c.rpmMax)
    const warnIdx = Math.round(clamp(c.rpmWarn / rpmMax, 0.48, 0.72) * segs)
    const redIdx = Math.max(warnIdx + 2, Math.round(clamp(c.rpmRed / rpmMax, 0.65, 0.86) * segs))
    const litCnt = Math.round(rpmFrac * segs)
    for (let i = 0; i < segs; i++) {
      let col = th.track
      if (i < litCnt) {
        if (i >= redIdx) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else if (i >= warnIdx) col = th.warn
        else col = th.ok
      }
      ctx.fillStyle = col
      ctx.fillRect(49 + i * 19, 82, 15, 30)
    }
  }

  /* Center-left giant 8-bit Speed + KM/H */
  if (c.showSpeed) {
    const spdStr = fmtSpdText(c, spdInt6, rpmShown6, p.prevGear, stats, wBase6.text)
    const baseSc = spdStr.length >= 3 ? 9 : 12
    let spdScale = clamp(Math.round(baseSc * tl6.spdMul), 5, 16)
    const maxW = clamp(Math.round(168 * tl6.spdMul), 92, 224)
    while (spdScale > 3 && measurePixelBmpW(spdStr, spdScale) > maxW - 6) spdScale--
    const sw = measurePixelBmpW(spdStr, spdScale)
    const sh = 7 * spdScale
    const sx = Math.round(122 - sw / 2) + tl6.spdDx
    const sy = Math.round(172 - sh / 2) + tl6.spdDy
    drawPixelBmpStr(ctx, sx, sy, spdStr, spdScale, th.text, lerpColor(th.bg, th.ok, 0.24))
    if (!c.fmtSpd) {
      const kmhSc = clamp(Math.round(3 * tl6.spdMul), 2, 5)
      const kmhW = measurePixelBmpW('KM/H', kmhSc)
      drawPixelBmpStr(ctx, Math.round(166 - kmhW / 2) + tl6.spdDx, sy + sh + Math.max(4, Math.round(8 * tl6.spdMul)), 'KM/H', kmhSc, th.ok)
    }
  }

  /* Center-right giant stepped-corner Gear block */
  if (c.showGear) {
    const isN = p.prevGear === 0
    let gearBg = isN ? th.accent : cut ? th.err : th.ok
    if (cut && cutBright) gearBg = th.text
    else if (anim.gearAnim > 0.15) gearBg = lerpColor(gearBg, th.text, anim.gearAnim * 0.55)
    const bw = Math.round(96 * tl6.gearMul)
    const bh = Math.round(116 * tl6.gearMul)
    const bx = Math.round(264 - bw / 2) + tl6.gearDx
    const by = Math.round(184 - bh / 2) + tl6.gearDy
    const step = clamp(Math.round(6 * tl6.gearMul), 3, 10)
    fillSteppedBox(ctx, bx, by, bw, bh, step, gearBg)

    const gStr = gearText(p.prevGear)
    const gSc = clamp(Math.round(10 * tl6.gearMul), 5, 16)
    const gw = measurePixelBmpW(gStr, gSc)
    drawPixelBmpStr(ctx, Math.round(bx + (bw - gw) / 2), Math.round(by + bh * 0.12), gStr, gSc, th.bg)
    const gLbl = isN ? 'NEUT' : 'GEAR'
    const glSc = clamp(Math.round(2 * tl6.gearMul), 1, 4)
    const glw = measurePixelBmpW(gLbl, glSc)
    drawPixelBmpStr(ctx, Math.round(bx + (bw - glw) / 2), Math.round(by + bh - 7 * glSc - bh * 0.08), gLbl, glSc, th.bg)
  }

  /* Horizontal square-pixel divider */
  ctx.fillStyle = th.ok
  for (let x = 58; x <= 298; x += 8) {
    ctx.fillRect(x, 254, 4, 4)
  }

  /* Bottom-left 8-bit Widget */
  if (c.showWidget) {
    const wTxt = fmtWidText(c, wBase6.text, rpmShown6, spdInt6, p.prevGear, stats)
    const baseWSc = wTxt.length <= 7 ? 3 : 2
    let wScale = clamp(Math.round(baseWSc * tl6.widMul), 1, 5)
    const maxWW = clamp(Math.round(144 * tl6.widMul), 84, 210)
    while (wScale > 1 && measurePixelBmpW(wTxt, wScale) > maxWW - 6) wScale--
    const ww = measurePixelBmpW(wTxt, wScale)
    const wh = 7 * wScale
    const wx = Math.round(136 - ww / 2) + tl6.widDx
    drawPixelBmpStr(ctx, wx, Math.round(291 - wh / 2) + tl6.widDy, wTxt, wScale, wBase6.color)
  }

  /* Bottom-right sharp pixel High-Beam badge */
  if (c.showHb) {
    const hbBg = p.prevHb ? lerpColor(th.surface, th.hb, 0.24) : th.surface
    const hbFg = p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.35)
    fillSteppedBox(ctx, 216 + tl6.hbDx, 270 + tl6.hbDy, 62, 42, 4, hbBg)
    ctx.fillStyle = hbFg
    ctx.beginPath()
    ctx.arc(216 + 31 + tl6.hbDx, 270 + 21 + tl6.hbDy, 9, 0, Math.PI * 2)
    ctx.fill()
  }
}

/* Exact 4-arc tangent circle-conforming Nothing OS lower card (zero outer kink) */
function drawNothingCurvedCardCanvas(
  ctx: CanvasRenderingContext2D,
  side: 'left' | 'right',
  y0: number,
  xInner: number,
  r: number,
  clipR: number,
  fill: string,
  stroke: string,
) {
  const R = clipR - 0.8
  const yTop = y0 + 0.8
  const cr = clamp(r, 2, 22)
  const rInner = R - cr
  const dyTo = yTop + cr - UI_CY
  const dxTo = Math.sqrt(Math.max(1, rInner * rInner - dyTo * dyTo))

  ctx.save()
  ctx.beginPath()
  if (side === 'left') {
    const xi = xInner - 0.8
    const tiX = xi - cr
    const tiY = yTop + cr
    const biX = xi - cr
    const dxBi = UI_CX - biX
    const biY = UI_CY + Math.sqrt(Math.max(1, rInner * rInner - dxBi * dxBi))
    const angBi = Math.atan2(biY - UI_CY, biX - UI_CX)
    const toX = UI_CX - dxTo
    const toY = yTop + cr
    const angTo = Math.atan2(toY - UI_CY, toX - UI_CX)

    ctx.arc(tiX, tiY, cr, -Math.PI / 2, 0)
    ctx.arc(biX, biY, cr, 0, angBi)
    ctx.arc(UI_CX, UI_CY, R, angBi, angTo)
    ctx.arc(toX, toY, cr, angTo, -Math.PI / 2)
  } else {
    const xi = xInner + 0.8
    const toX = UI_CX + dxTo
    const toY = yTop + cr
    const angTo = Math.atan2(toY - UI_CY, toX - UI_CX)
    const biX = xi + cr
    const dxBi = biX - UI_CX
    const biY = UI_CY + Math.sqrt(Math.max(1, rInner * rInner - dxBi * dxBi))
    const angBi = Math.atan2(biY - UI_CY, biX - UI_CX)
    const tiX = xi + cr
    const tiY = yTop + cr

    ctx.arc(toX, toY, cr, -Math.PI / 2, angTo)
    ctx.arc(UI_CX, UI_CY, R, angTo, angBi)
    ctx.arc(biX, biY, cr, angBi, Math.PI)
    ctx.arc(tiX, tiY, cr, Math.PI, Math.PI * 1.5)
  }
  ctx.closePath()
  ctx.fillStyle = fill
  ctx.fill()
  ctx.strokeStyle = stroke
  ctx.lineWidth = 1.6
  ctx.stroke()
  ctx.restore()
}

function renderNothingGlyph(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(7, c)
  const ff = themeFontFamily(c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.65, 0.88)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  drawBezelDecor(ctx, c, 7)

  /* Top 3-row Glyph LED dot-matrix RPM arch */
  if (c.showArc) {
    const cols = 36
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    const rows = [145, 156, 167]
    for (let i = 0; i < cols; i++) {
      const deg = 190 - (i / (cols - 1)) * 200
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      ctx.fillStyle = col
      for (const r of rows) {
        const [px, py] = polar(r, deg)
        ctx.beginPath()
        ctx.arc(px, py, 4.1, 0, Math.PI * 2)
        ctx.fill()
      }
    }
  }

  /* Upper RPM numeric in Nothing Ndot dot-matrix glyphs (supports custom text template) */
  const tl7 = getThemeLayout(7, c)
  const wBase7 = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown7 = Math.round(anim.rpm / 50) * 50
  const spdInt7 = Math.round(clamp(anim.spd, 0, 999))
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown7, `${rpmShown7} RPM`, spdInt7, p.prevGear, stats, wBase7.text)
    const maxRw = clamp(Math.round(216 * tl7.rpmMul), 132, 276)
    let rPitch = clamp(Math.round(4 * tl7.rpmMul), 2, 7)
    let rDotR = clamp(Math.round(1 * tl7.rpmMul), 1, 3)
    while (rPitch > 2 && measureNdotBmpW(rTxt, rPitch, rDotR) > maxRw - 6) {
      rPitch--
      rDotR = Math.max(1, Math.floor((rPitch * 35) / 100))
    }
    const rwPx = measureNdotBmpW(rTxt, rPitch, rDotR)
    const rhPx = 6 * rPitch + rDotR * 2
    const rx = Math.round(UI_CX - rwPx / 2) + tl7.rpmDx
    const ry = Math.round(102 - rhPx / 2) + tl7.rpmDy
    const rCol = cut ? th.err : lerpColor(th.dim, th.text, 0.59)
    drawNdotBmpStr(ctx, rx, ry, rTxt, rPitch, rDotR === 1 ? 1.25 : rDotR, rCol)
  }

  /* Center MASSIVE Ndot circular-dot-matrix Speed (wide 236px box fits 3 digits at full size) */
  if (c.showSpeed) {
    const spdStr = fmtSpdText(c, spdInt7, rpmShown7, p.prevGear, stats, wBase7.text)
    const maxSwBox = clamp(Math.round(236 * tl7.spdMul), 116, 268)
    let pitch = clamp(Math.round(13 * tl7.spdMul), 6, 17)
    let dotR = clamp(Math.round(5 * tl7.spdMul), 2, 7)
    while (pitch > 4 && measureNdotBmpW(spdStr, pitch, dotR) > maxSwBox - 6) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 4) / 10))
    }
    const sw = measureNdotBmpW(spdStr, pitch, dotR)
    const sh = 6 * pitch + dotR * 2
    const sx = Math.round(UI_CX - sw / 2) + tl7.spdDx
    const sy = Math.round(167 - sh / 2) + tl7.spdDy
    drawNdotBmpStr(ctx, sx, sy, spdStr, pitch, dotR, th.text)
  }

  /* Full-width dotted hairline separator */
  ctx.fillStyle = th.border
  for (let x = 36; x <= 324; x += 8) {
    ctx.beginPath()
    ctx.arc(x, 224, 1.4, 0, Math.PI * 2)
    ctx.fill()
  }

  /* Two mirror-symmetric circle-conforming Nothing OS bottom cards */
  drawNothingCurvedCardCanvas(ctx, 'left', 234, 174, th.cardRadius, 168, th.surface, th.border)
  drawNothingCurvedCardCanvas(ctx, 'right', 234, 186, th.cardRadius, 168, th.surface, th.border)

  /* Left Card: optional GEAR caption (no dot) + optically centered Ndot gear digit */
  if (c.showGear) {
    if (c.showGearLbl) {
      ctx.save()
      ctx.font = `600 12px ${ff}`
      ctx.fillStyle = th.dim
      ctx.textAlign = 'left'
      ctx.textBaseline = 'middle'
      ctx.fillText('GEAR', 56, 252)
      ctx.restore()
    }

    let gearCol = th.text
    if (cut && !cutBright) gearCol = th.err
    else if (anim.gearAnim > 0.15) gearCol = lerpColor(th.text, th.accent, anim.gearAnim * 0.65)
    const gStr = gearText(p.prevGear)
    const gPitch = clamp(Math.round(7 * tl7.gearMul), 4, 11)
    const gDotR = clamp(Math.round(3 * tl7.gearMul), 2, 5)
    const gw = measureNdotBmpW(gStr, gPitch, gDotR)
    const gh = 6 * gPitch + gDotR * 2
    const gearCy = c.showGearLbl ? 296 : 286
    drawNdotBmpStr(ctx, Math.round(124 - gw / 2) + tl7.gearDx, Math.round(gearCy - gh / 2) + tl7.gearDy, gStr, gPitch, gDotR, gearCol)
  }

  /* Right Card: optional HOURS caption (no REC dot) + Widget value + HB circle (x=198 axis) */
  ctx.save()
  if (c.showWidget) {
    if (c.showWidLbl) {
      ctx.font = `600 12px ${ff}`
      ctx.fillStyle = th.dim
      ctx.textAlign = 'left'
      ctx.textBaseline = 'middle'
      ctx.fillText(wBase7.label === 'MOTO HRS' ? 'HOURS' : wBase7.label, 198 + tl7.widDx, 252 + tl7.widDy)
    }

    const widCy = c.showWidLbl ? 285 : c.showHb ? 273 : 287
    ctx.font = `700 ${Math.round(21 * tl7.widMul)}px ${ff}`
    ctx.fillStyle = wBase7.color === th.err ? th.err : th.text
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(fmtWidText(c, wBase7.text, rpmShown7, spdInt7, p.prevGear, stats), 198 + tl7.widDx, widCy + tl7.widDy)
  }

  if (c.showHb) {
    drawHeadlightIcon(ctx, 206 + tl7.hbDx, 319 + tl7.hbDy, 1.0, p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.32))
  }
  ctx.restore()
}

/* ==================== NOTHING OS 3.0 PACK (#8..#12) ==================== */

function drawThickRadialBarCanvas(
  ctx: CanvasRenderingContext2D,
  r0: number,
  r1: number,
  deg: number,
  halfW: number,
  color: string,
) {
  const rad = deg * D2R
  const cs = Math.cos(rad)
  const sn = Math.sin(rad)
  const px = -sn * halfW
  const py = -cs * halfW
  const x0 = UI_CX + cs * r0
  const y0 = UI_CY - sn * r0
  const x1 = UI_CX + cs * r1
  const y1 = UI_CY - sn * r1
  ctx.save()
  ctx.fillStyle = color
  ctx.beginPath()
  ctx.moveTo(x0 - px, y0 - py)
  ctx.lineTo(x0 + px, y0 + py)
  ctx.lineTo(x1 + px, y1 + py)
  ctx.lineTo(x1 - px, y1 - py)
  ctx.closePath()
  ctx.fill()
  ctx.restore()
}

function drawNdotCenteredBox(
  ctx: CanvasRenderingContext2D,
  cx: number,
  cy: number,
  w: number,
  h: number,
  txt: string,
  pitch: number,
  dotR: number,
  fg: string,
  bg?: string,
  pillR = 0,
  isCircle = false,
) {
  if (bg) {
    ctx.save()
    ctx.fillStyle = bg
    if (isCircle) {
      ctx.beginPath()
      ctx.arc(cx, cy, Math.min(w, h) / 2 - 1, 0, Math.PI * 2)
      ctx.fill()
    } else if (pillR > 0) {
      ctx.beginPath()
      ctx.roundRect(cx - w / 2, cy - h / 2, w, h, pillR)
      ctx.fill()
    } else {
      ctx.fillRect(cx - w / 2, cy - h / 2, w, h)
    }
    ctx.restore()
  }
  const tw = measureNdotBmpW(txt, pitch, dotR)
  const thPx = 6 * pitch + dotR * 2
  const tx = Math.round(cx - tw / 2)
  const ty = Math.round(cy - thPx / 2)
  drawNdotBmpStr(ctx, tx, ty, txt, pitch, dotR === 1 ? 1.25 : dotR, fg)
}

function renderNothingModular(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(8, c)
  const tl = getThemeLayout(8, c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.62, 0.86)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* Top 2-row horizontal dot-matrix RPM bar (22 cols) */
  if (c.showArc) {
    const cols = 22
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    for (let i = 0; i < cols; i++) {
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      const x = 86 + i * 9
      ctx.fillStyle = col
      ctx.beginPath()
      ctx.arc(x, 92, 3.1, 0, Math.PI * 2)
      ctx.arc(x, 102, 3.1, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* Top Ndot RPM readout */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown} RPM`, spdInt, p.prevGear, stats, wBase.text)
    const rw = clamp(Math.round(188 * tl.rpmMul), 120, 250)
    let pitch = clamp(Math.round(3 * tl.rpmMul), 2, 6)
    const dotR = clamp(Math.round(1 * tl.rpmMul), 1, 2)
    while (pitch > 2 && measureNdotBmpW(rTxt, pitch, dotR) > rw - 6) pitch--
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 66 + tl.rpmDy, rw, 6 * pitch + dotR * 2 + 6, rTxt, pitch, dotR, cut ? th.err : th.text)
  }

  /* Middle-left deep charcoal squircle with crisp white Ndot Speed */
  if (c.showSpeed) {
    const sTxt = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const bw = clamp(Math.round(138 * tl.spdMul), 84, 196)
    const bh = clamp(Math.round(106 * tl.spdMul), 64, 148)
    let pitch = clamp(Math.round(10 * tl.spdMul), 5, 14)
    let dotR = clamp(Math.round(4 * tl.spdMul), 2, 6)
    while (pitch > 4 && measureNdotBmpW(sTxt, pitch, dotR) > bw - 18) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 38) / 100))
    }
    const rad = clamp(th.cardRadius, 0, Math.floor(Math.min(bw, bh) / 2))
    drawNdotCenteredBox(ctx, 115 + tl.spdDx, 174 + tl.spdDy, bw, bh, sTxt, pitch, dotR, th.text, th.surface, rad)
  }

  /* Middle-right bold solid Nothing Red circle with huge white Ndot Gear */
  if (c.showGear) {
    const isN = p.prevGear === 0
    let fillCol = isN ? th.text : th.accent
    let fgCol = isN ? th.bg : th.text
    if (cut && c.cutOffEn && cutBright) {
      fillCol = th.text
      fgCol = th.err
    } else if (anim.gearAnim > 0.15 && !isN) {
      fillCol = lerpColor(th.accent, th.text, anim.gearAnim * 0.55)
    }
    const sz = clamp(Math.round(106 * tl.gearMul), 64, 140)
    let pitch = clamp(Math.round(8 * tl.gearMul), 4, 12)
    let dotR = clamp(Math.round(3 * tl.gearMul), 2, 5)
    const gTxt = fmtGearText(c, p.prevGear, rpmShown, spdInt, stats, wBase.text)
    while (pitch > 2 && measureNdotBmpW(gTxt, pitch, dotR) > sz - 18) {
      pitch--
      dotR = Math.max(1, Math.floor((pitch * 38) / 100))
    }
    drawNdotCenteredBox(ctx, 259 + tl.gearDx, 174 + tl.gearDy, sz, sz, gTxt, pitch, dotR, fgCol, fillCol, 0, true)
  }

  /* Bottom-left stark off-white inverted stadium pill with black Ndot widget */
  if (c.showWidget) {
    const wTxt = fmtWidText(c, wBase.text, rpmShown, spdInt, p.prevGear, stats)
    const ww = clamp(Math.round(134 * tl.widMul), 84, 196)
    const wh = clamp(Math.round(52 * tl.widMul), 32, 72)
    let pitch = clamp(Math.round(3 * tl.widMul), 2, 5)
    const dotR = clamp(Math.round(1 * tl.widMul), 1, 2)
    while (pitch > 2 && measureNdotBmpW(wTxt, pitch, dotR) > ww - 18) pitch--
    const pillFg = wBase.color === th.err ? th.err : th.bg
    drawNdotCenteredBox(ctx, 150 + tl.widDx, 272 + tl.widDy, ww, wh, wTxt, pitch, dotR, pillFg, th.text, wh / 2)
  }

  /* Bottom-right solid charcoal circle with crisp red HB dot */
  if (c.showHb) {
    const hbx = 252 + tl.hbDx
    const hby = 272 + tl.hbDy
    ctx.save()
    ctx.fillStyle = th.surface
    ctx.beginPath()
    ctx.arc(hbx, hby, 25, 0, Math.PI * 2)
    ctx.fill()
    ctx.fillStyle = p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.24)
    ctx.beginPath()
    ctx.arc(hbx, hby, 9, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }
}

function renderNothingChrono(
  ctx: CanvasRenderingContext2D,
  themeId: 9 | 11,
  daylight: boolean,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(themeId, c)
  const tl = getThemeLayout(themeId, c)
  const ff = themeFontFamily(c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* 60 Swiss radial perimeter ticks + sharp Nothing Red needle */
  if (c.showArc) {
    for (let i = 0; i < 60; i++) {
      const deg = 90 - i * 6
      const major = i % 5 === 0
      const inRed = i >= 11 && i <= 21
      drawThickRadialBarCanvas(ctx, major ? 151 : 158, 169, deg, major ? 1.6 : 1.0, inRed ? th.err : th.ok)
    }
    const needleDeg = 220 - rpmFrac * 260
    const nCol = cut && c.cutOffEn && cutBright ? th.text : th.accent
    drawThickRadialBarCanvas(ctx, 128, 169, needleDeg, 2.1, nCol)
  }

  /* Upper center Ndot RPM readout */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown} RPM`, spdInt, p.prevGear, stats, wBase.text)
    const rw = clamp(Math.round(184 * tl.rpmMul), 120, 240)
    let pitch = clamp(Math.round(3 * tl.rpmMul), 2, 6)
    const dotR = clamp(Math.round(1 * tl.rpmMul), 1, 2)
    while (pitch > 2 && measureNdotBmpW(rTxt, pitch, dotR) > rw - 6) pitch--
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 108 + tl.rpmDy, rw, 6 * pitch + dotR * 2 + 6, rTxt, pitch, dotR, cut ? th.err : th.text)
  }

  /* Dead-center massive Ndot Speed */
  if (c.showSpeed) {
    const sTxt = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const swBox = clamp(Math.round(220 * tl.spdMul), 112, 256)
    let pitch = clamp(Math.round(12 * tl.spdMul), 5, 16)
    let dotR = clamp(Math.round(5 * tl.spdMul), 2, 7)
    while (pitch > 4 && measureNdotBmpW(sTxt, pitch, dotR) > swBox - 6) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 4) / 10))
    }
    drawNdotCenteredBox(ctx, UI_CX + tl.spdDx, 176 + tl.spdDy, swBox, 6 * pitch + dotR * 2 + 8, sTxt, pitch, dotR, th.text)
  }

  /* Lower row: Gear circle (left) + Widget pill (center) + HB circle (right) */
  if (c.showGear) {
    const isN = p.prevGear === 0
    let fillCol = daylight ? (isN ? th.accent : th.ring) : isN ? th.text : th.accent
    let fgCol = daylight ? th.bg : isN ? th.bg : th.text
    if (cut && c.cutOffEn && cutBright) {
      fillCol = th.err
      fgCol = daylight ? th.bg : th.text
    }
    const sz = clamp(Math.round(48 * tl.gearMul), 34, 72)
    let pitch = clamp(Math.round(4 * tl.gearMul), 2, 6)
    let dotR = clamp(Math.round(1 * tl.gearMul), 1, 3)
    const gTxt = fmtGearText(c, p.prevGear, rpmShown, spdInt, stats, wBase.text)
    while (pitch > 2 && measureNdotBmpW(gTxt, pitch, dotR) > sz - 10) {
      pitch--
      dotR = 1
    }
    drawNdotCenteredBox(ctx, 102 + tl.gearDx, 262 + tl.gearDy, sz, sz, gTxt, pitch, dotR, fgCol, fillCol, 0, true)
  }

  if (c.showWidget) {
    const wTxt = fmtWidText(c, wBase.text, rpmShown, spdInt, p.prevGear, stats)
    const ww = clamp(Math.round(104 * tl.widMul), 72, 152)
    const wh = clamp(Math.round(44 * tl.widMul), 30, 62)
    const pillBg = daylight ? th.accent : th.text
    const pillFg = th.bg
    if (daylight) {
      let pitch = clamp(Math.round(3 * tl.widMul), 2, 4)
      const dotR = 1
      while (pitch > 2 && measureNdotBmpW(wTxt, pitch, dotR) > ww - 14) pitch--
      drawNdotCenteredBox(ctx, 180 + tl.widDx, 262 + tl.widDy, ww, wh, wTxt, pitch, dotR, pillFg, pillBg, wh / 2)
    } else {
      ctx.save()
      ctx.fillStyle = pillBg
      ctx.beginPath()
      ctx.roundRect(180 + tl.widDx - ww / 2, 262 + tl.widDy - wh / 2, ww, wh, wh / 2)
      ctx.fill()
      ctx.font = `700 ${Math.round(17 * tl.widMul)}px ${ff}`
      ctx.fillStyle = pillFg
      ctx.textAlign = 'center'
      ctx.textBaseline = 'middle'
      ctx.fillText(wTxt, 180 + tl.widDx, 262 + tl.widDy)
      ctx.restore()
    }
  }

  if (c.showHb) {
    const hbx = 258 + tl.hbDx
    const hby = 262 + tl.hbDy
    ctx.save()
    if (daylight) {
      ctx.fillStyle = th.ring
      ctx.beginPath()
      ctx.arc(hbx, hby, 21, 0, Math.PI * 2)
      ctx.fill()
      ctx.fillStyle = p.prevHb ? th.hb : lerpColor(th.ring, th.dim, 0.27)
      ctx.beginPath()
      ctx.arc(hbx, hby, 8, 0, Math.PI * 2)
      ctx.fill()
    } else {
      ctx.fillStyle = th.surface
      ctx.beginPath()
      ctx.arc(hbx, hby, 14, 0, Math.PI * 2)
      ctx.fill()
      ctx.fillStyle = p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.24)
      ctx.beginPath()
      ctx.arc(hbx, hby, 8, 0, Math.PI * 2)
      ctx.fill()
    }
    ctx.restore()
  }
}

function renderNothingContrast(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(10, c)
  const tl = getThemeLayout(10, c)
  const ff = themeFontFamily(c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.62, 0.86)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* Top 2-row circular LED dot-matrix RPM arch (32 bold cols) */
  if (c.showArc) {
    const cols = 32
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    const rows = [152, 165]
    for (let i = 0; i < cols; i++) {
      const deg = 190 - (i / (cols - 1)) * 200
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      ctx.fillStyle = col
      for (const r of rows) {
        const [px, py] = polar(r, deg)
        ctx.beginPath()
        ctx.arc(px, py, 5, 0, Math.PI * 2)
        ctx.fill()
      }
    }
  }

  /* Upper Ndot RPM readout */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown} RPM`, spdInt, p.prevGear, stats, wBase.text)
    const maxRw = clamp(Math.round(216 * tl.rpmMul), 132, 276)
    let rPitch = clamp(Math.round(4 * tl.rpmMul), 2, 7)
    let rDotR = clamp(Math.round(1 * tl.rpmMul), 1, 3)
    while (rPitch > 2 && measureNdotBmpW(rTxt, rPitch, rDotR) > maxRw - 6) {
      rPitch--
      rDotR = Math.max(1, Math.floor((rPitch * 35) / 100))
    }
    const rCol = cut ? th.err : lerpColor(th.dim, th.text, 0.63)
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 102 + tl.rpmDy, maxRw, 6 * rPitch + rDotR * 2 + 6, rTxt, rPitch, rDotR, rCol)
  }

  /* Center giant wide Ndot Speed */
  if (c.showSpeed) {
    const spdStr = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const maxSwBox = clamp(Math.round(236 * tl.spdMul), 116, 268)
    let pitch = clamp(Math.round(13 * tl.spdMul), 6, 17)
    let dotR = clamp(Math.round(5 * tl.spdMul), 2, 7)
    while (pitch > 4 && measureNdotBmpW(spdStr, pitch, dotR) > maxSwBox - 6) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 4) / 10))
    }
    drawNdotCenteredBox(ctx, UI_CX + tl.spdDx, 167 + tl.spdDy, maxSwBox, 6 * pitch + dotR * 2 + 8, spdStr, pitch, dotR, th.text)
  }

  /* Subtle horizontal dotted divider */
  ctx.fillStyle = th.border
  for (let x = 112; x <= 248; x += 8) {
    ctx.beginPath()
    ctx.arc(x, 224, 1.2, 0, Math.PI * 2)
    ctx.fill()
  }

  /* Two bold borderless solid curved cards: Left = Nothing Red, Right = Stark White */
  drawNothingCurvedCardCanvas(ctx, 'left', 234, 174, th.cardRadius, 168, th.accent, th.accent)
  drawNothingCurvedCardCanvas(ctx, 'right', 234, 186, th.cardRadius, 168, th.text, th.text)

  /* Left SOLID RED card: crisp white Ndot Gear */
  if (c.showGear) {
    const gTxt = fmtGearText(c, p.prevGear, rpmShown, spdInt, stats, wBase.text)
    const gwBox = clamp(Math.round(84 * tl.gearMul), 48, 112)
    let gPitch = clamp(Math.round(8 * tl.gearMul), 4, 11)
    let gDotR = clamp(Math.round(3 * tl.gearMul), 2, 5)
    while (gPitch > 2 && measureNdotBmpW(gTxt, gPitch, gDotR) > gwBox - 6) {
      gPitch--
      gDotR = Math.max(1, Math.floor((gPitch * 38) / 100))
    }
    const fg = cut && cutBright ? th.bg : th.text
    drawNdotCenteredBox(ctx, 124 + tl.gearDx, 286 + tl.gearDy, gwBox, 6 * gPitch + gDotR * 2 + 6, gTxt, gPitch, gDotR, fg)
  }

  /* Right SOLID WHITE card: bold pure-black Widget value + red HB dot */
  if (c.showWidget) {
    const wTxt = fmtWidText(c, wBase.text, rpmShown, spdInt, p.prevGear, stats)
    const valCol = wBase.color === th.err ? th.err : th.bg
    ctx.save()
    ctx.font = `700 ${Math.round(21 * tl.widMul)}px ${ff}`
    ctx.fillStyle = valCol
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(wTxt, 198 + tl.widDx, 268 + tl.widDy)
    ctx.restore()
  }

  if (c.showHb) {
    ctx.save()
    ctx.fillStyle = p.prevHb ? th.hb : lerpColor(th.text, th.dim, 0.29)
    ctx.beginPath()
    ctx.arc(210 + tl.hbDx, 308 + tl.hbDy, 9, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }
}

function renderNothingMatrix(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(12, c)
  const tl = getThemeLayout(12, c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.62, 0.86)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* Top Ndot RPM value above the matrix pill */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown}`, spdInt, p.prevGear, stats, wBase.text)
    const rw = clamp(Math.round(176 * tl.rpmMul), 112, 236)
    let pitch = clamp(Math.round(3 * tl.rpmMul), 2, 6)
    const dotR = clamp(Math.round(1 * tl.rpmMul), 1, 2)
    while (pitch > 2 && measureNdotBmpW(rTxt, pitch, dotR) > rw - 6) pitch--
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 56 + tl.rpmDy, rw, 6 * pitch + dotR * 2 + 6, rTxt, pitch, dotR, cut ? th.err : th.text)
  }

  /* Top dark charcoal capsule + 3x20 dot-matrix RPM grid */
  if (c.showArc) {
    ctx.save()
    ctx.fillStyle = th.surface
    ctx.beginPath()
    ctx.roundRect(68, 78, 224, 38, 19)
    ctx.fill()
    ctx.restore()

    const cols = 20
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    for (let i = 0; i < cols; i++) {
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      const x = 95 + i * 9
      ctx.fillStyle = col
      ctx.beginPath()
      ctx.arc(x, 88, 3.1, 0, Math.PI * 2)
      ctx.arc(x, 97, 3.1, 0, Math.PI * 2)
      ctx.arc(x, 106, 3.1, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* Middle-left STARK WHITE stadium pill with pure-black Ndot Speed */
  if (c.showSpeed) {
    const sTxt = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const bw = clamp(Math.round(182 * tl.spdMul), 104, 224)
    const bh = clamp(Math.round(96 * tl.spdMul), 60, 134)
    let pitch = clamp(Math.round(9 * tl.spdMul), 5, 13)
    let dotR = clamp(Math.round(3 * tl.spdMul), 2, 5)
    while (pitch > 4 && measureNdotBmpW(sTxt, pitch, dotR) > bw - 24) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 36) / 100))
    }
    const rad = Math.min(Math.floor(bh / 2), Math.max(12, th.cardRadius * 2))
    drawNdotCenteredBox(ctx, 126 + tl.spdDx, 180 + tl.spdDy, bw, bh, sTxt, pitch, dotR, th.bg, th.text, rad)
  }

  /* Middle-right bold solid Nothing Red circle with huge white Ndot Gear */
  if (c.showGear) {
    const isN = p.prevGear === 0
    let fillCol = isN ? th.text : th.accent
    let fgCol = isN ? th.bg : th.text
    if (cut && c.cutOffEn && cutBright) {
      fillCol = th.text
      fgCol = th.err
    }
    const sz = clamp(Math.round(98 * tl.gearMul), 62, 132)
    let pitch = clamp(Math.round(8 * tl.gearMul), 4, 11)
    let dotR = clamp(Math.round(3 * tl.gearMul), 2, 5)
    const gTxt = fmtGearText(c, p.prevGear, rpmShown, spdInt, stats, wBase.text)
    while (pitch > 2 && measureNdotBmpW(gTxt, pitch, dotR) > sz - 16) {
      pitch--
      dotR = Math.max(1, Math.floor((pitch * 38) / 100))
    }
    drawNdotCenteredBox(ctx, 274 + tl.gearDx, 180 + tl.gearDy, sz, sz, gTxt, pitch, dotR, fgCol, fillCol, 0, true)
  }

  /* Bottom-left dark charcoal stadium pill with crisp white Ndot widget */
  if (c.showWidget) {
    const wTxt = fmtWidText(c, wBase.text, rpmShown, spdInt, p.prevGear, stats)
    const ww = clamp(Math.round(126 * tl.widMul), 82, 188)
    const wh = clamp(Math.round(50 * tl.widMul), 32, 68)
    let pitch = clamp(Math.round(3 * tl.widMul), 2, 5)
    const dotR = clamp(Math.round(1 * tl.widMul), 1, 2)
    while (pitch > 2 && measureNdotBmpW(wTxt, pitch, dotR) > ww - 18) pitch--
    const pillFg = wBase.color === th.err ? th.err : th.text
    drawNdotCenteredBox(ctx, 150 + tl.widDx, 274 + tl.widDy, ww, wh, wTxt, pitch, dotR, pillFg, th.surface, wh / 2)
  }

  /* Bottom-right dark charcoal circle with crisp red HB dot */
  if (c.showHb) {
    const hbx = 250 + tl.hbDx
    const hby = 274 + tl.hbDy
    ctx.save()
    ctx.fillStyle = th.surface
    ctx.beginPath()
    ctx.arc(hbx, hby, 24, 0, Math.PI * 2)
    ctx.fill()
    ctx.fillStyle = p.prevHb ? th.hb : lerpColor(th.surface, th.dim, 0.24)
    ctx.beginPath()
    ctx.arc(hbx, hby, 9, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }
}

function renderNothingOrbit(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(13, c)
  const tl = getThemeLayout(13, c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.62, 0.86)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* Extended 270° 2-row dot-matrix RPM ring (180° clockwise to -90°, 43 cols) */
  if (c.showArc) {
    const cols = 43
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    const rows = [152, 165]
    for (let i = 0; i < cols; i++) {
      const deg = 180 - (i / (cols - 1)) * 270
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      ctx.fillStyle = col
      for (const r of rows) {
        const [px, py] = polar(r, deg)
        ctx.beginPath()
        ctx.arc(px, py, 5, 0, Math.PI * 2)
        ctx.fill()
      }
    }
  }

  /* Upper Ndot RPM readout */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown} RPM`, spdInt, p.prevGear, stats, wBase.text)
    const maxRw = clamp(Math.round(208 * tl.rpmMul), 124, 268)
    let rPitch = clamp(Math.round(4 * tl.rpmMul), 2, 7)
    let rDotR = clamp(Math.round(1 * tl.rpmMul), 1, 3)
    while (rPitch > 2 && measureNdotBmpW(rTxt, rPitch, rDotR) > maxRw - 6) {
      rPitch--
      rDotR = Math.max(1, Math.floor((rPitch * 35) / 100))
    }
    const rCol = cut ? th.err : lerpColor(th.dim, th.text, 0.69)
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 116 + tl.rpmDy, maxRw, 6 * rPitch + rDotR * 2 + 6, rTxt, rPitch, rDotR, rCol)
  }

  /* Dead-center massive Ndot Speed */
  if (c.showSpeed) {
    const spdStr = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const maxSwBox = clamp(Math.round(236 * tl.spdMul), 116, 268)
    let pitch = clamp(Math.round(13 * tl.spdMul), 6, 17)
    let dotR = clamp(Math.round(5 * tl.spdMul), 2, 7)
    while (pitch > 4 && measureNdotBmpW(spdStr, pitch, dotR) > maxSwBox - 6) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 4) / 10))
    }
    drawNdotCenteredBox(ctx, UI_CX + tl.spdDx, 184 + tl.spdDy, maxSwBox, 6 * pitch + dotR * 2 + 8, spdStr, pitch, dotR, th.text)
  }

  /* Bottom-left quarter arc (-164° -> -106°): 6 progressive gear circles (1..6) */
  if (c.showGear) {
    const orbR = clamp(Math.round(11 * tl.gearMul), 7, 16)
    const gLit = p.prevGear > 0 && p.prevGear <= 6 ? p.prevGear : 0
    const isN = p.prevGear === 0
    for (let i = 0; i < 6; i++) {
      const deg = -164 + (i / 5) * 58
      const [bx, by] = polar(158.5, deg)
      const gx = bx + tl.gearDx
      const gy = by + tl.gearDy
      let col = th.ring
      if (i < gLit) {
        if (cut && c.cutOffEn && cutBright) col = th.text
        else if (anim.gearAnim > 0.15 && i === gLit - 1) col = lerpColor(th.accent, th.text, anim.gearAnim * 0.5)
        else col = th.accent
      } else if (isN && i === 0) {
        col = th.bg
      }
      ctx.save()
      ctx.fillStyle = col
      ctx.beginPath()
      ctx.arc(gx, gy, orbR, 0, Math.PI * 2)
      ctx.fill()
      if (isN && i === 0) {
        ctx.strokeStyle = th.text
        ctx.lineWidth = 2
        ctx.beginPath()
        ctx.arc(gx, gy, orbR - 0.5, 0, Math.PI * 2)
        ctx.stroke()
        ctx.fillStyle = th.text
        ctx.beginPath()
        ctx.arc(gx, gy, Math.max(2, orbR / 3), 0, Math.PI * 2)
        ctx.fill()
      }
      ctx.restore()
    }
  }

  /* Subtle minimal HB dot below speed (no clock / hours card) */
  if (c.showHb) {
    const hbx = UI_CX + tl.hbDx
    const hby = 266 + tl.hbDy
    ctx.save()
    ctx.fillStyle = p.prevHb ? th.hb : th.track
    ctx.beginPath()
    ctx.arc(hbx, hby, p.prevHb ? 7 : 5, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }
}

function renderNothingDual(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  const th = getThemeStyle(14, c)
  const tl = getThemeLayout(14, c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.62, 0.86)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const spdMax = Math.max(20, c.spdMax)
  const spdFrac = clamp(anim.spd / spdMax, 0, 1)
  const wBase = formatThemeWidget(c.widgetMode, stats, th)
  const rpmShown = Math.round(anim.rpm / 50) * 50
  const spdInt = Math.round(clamp(anim.spd, 0, 999))

  /* 1) Full 340° 2-row outer RPM dot ring (54 cols) */
  if (c.showArc) {
    const cols = 54
    const redCol = Math.round(redFrac * cols)
    const litCnt = Math.round(rpmFrac * cols)
    const rows = [154, 165]
    for (let i = 0; i < cols; i++) {
      const deg = 260 - (i / (cols - 1)) * 340
      let col = th.track
      if (i < litCnt) {
        if (i >= redCol) col = cut && c.cutOffEn && cutBright ? th.text : th.err
        else col = th.ok
      }
      ctx.fillStyle = col
      for (const r of rows) {
        const [px, py] = polar(r, deg)
        ctx.beginPath()
        ctx.arc(px, py, 4.1, 0, Math.PI * 2)
        ctx.fill()
      }
    }
  }

  /* 2) Full 340° inner Speed dot ring (50 cols at r=139) */
  if (c.showSpdArc) {
    const cols = 50
    const litCnt = Math.round(spdFrac * cols)
    for (let i = 0; i < cols; i++) {
      const deg = 260 - (i / (cols - 1)) * 340
      const [px, py] = polar(139, deg)
      ctx.fillStyle = i < litCnt ? th.warn : th.border
      ctx.beginPath()
      ctx.arc(px, py, 3.1, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* 3) Upper-center Ndot RPM readout */
  if (c.showRpm) {
    const rTxt = fmtRpmText(c, rpmShown, `${rpmShown} RPM`, spdInt, p.prevGear, stats, wBase.text)
    const maxRw = clamp(Math.round(188 * tl.rpmMul), 116, 240)
    let rPitch = clamp(Math.round(3 * tl.rpmMul), 2, 6)
    const rDotR = clamp(Math.round(1 * tl.rpmMul), 1, 2)
    while (rPitch > 2 && measureNdotBmpW(rTxt, rPitch, rDotR) > maxRw - 6) rPitch--
    const rCol = cut ? th.err : lerpColor(th.dim, th.text, 0.69)
    drawNdotCenteredBox(ctx, UI_CX + tl.rpmDx, 104 + tl.rpmDy, maxRw, 6 * rPitch + rDotR * 2 + 6, rTxt, rPitch, rDotR, rCol)
  }

  /* 4) Center bold Ndot Speed */
  if (c.showSpeed) {
    const spdStr = fmtSpdText(c, spdInt, rpmShown, p.prevGear, stats, wBase.text)
    const maxSwBox = clamp(Math.round(206 * tl.spdMul), 108, 248)
    let pitch = clamp(Math.round(11 * tl.spdMul), 5, 15)
    let dotR = clamp(Math.round(4 * tl.spdMul), 2, 6)
    while (pitch > 4 && measureNdotBmpW(spdStr, pitch, dotR) > maxSwBox - 6) {
      pitch--
      dotR = Math.max(2, Math.floor((pitch * 38) / 100))
    }
    drawNdotCenteredBox(ctx, UI_CX + tl.spdDx, 164 + tl.spdDy, maxSwBox, 6 * pitch + dotR * 2 + 8, spdStr, pitch, dotR, th.text)
  }

  /* 5) Lower half of inner circle (-155° -> -25°, r=115): 6 bold progressive gear circles */
  if (c.showGear) {
    const orbR = clamp(Math.round(13 * tl.gearMul), 8, 18)
    const gLit = p.prevGear > 0 && p.prevGear <= 6 ? p.prevGear : 0
    const isN = p.prevGear === 0
    for (let i = 0; i < 6; i++) {
      const deg = -155 + (i / 5) * 130
      const [bx, by] = polar(115, deg)
      const gx = bx + tl.gearDx
      const gy = by + tl.gearDy
      let col = th.ring
      if (i < gLit) {
        if (cut && c.cutOffEn && cutBright) col = th.text
        else if (anim.gearAnim > 0.15 && i === gLit - 1) col = lerpColor(th.accent, th.text, anim.gearAnim * 0.5)
        else col = th.accent
      } else if (isN && i === 0) {
        col = th.bg
      }
      ctx.save()
      ctx.fillStyle = col
      ctx.beginPath()
      ctx.arc(gx, gy, orbR, 0, Math.PI * 2)
      ctx.fill()
      if (isN && i === 0) {
        ctx.strokeStyle = th.text
        ctx.lineWidth = 2
        ctx.beginPath()
        ctx.arc(gx, gy, orbR - 0.5, 0, Math.PI * 2)
        ctx.stroke()
        ctx.fillStyle = th.text
        ctx.beginPath()
        ctx.arc(gx, gy, Math.max(2, orbR / 3), 0, Math.PI * 2)
        ctx.fill()
      }
      ctx.restore()
    }
  }

  /* 6) Subtle minimal HB dot below speed */
  if (c.showHb) {
    const hbx = UI_CX + tl.hbDx
    const hby = 234 + tl.hbDy
    ctx.save()
    ctx.fillStyle = p.prevHb ? th.hb : th.track
    ctx.beginPath()
    ctx.arc(hbx, hby, p.prevHb ? 6 : 4, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }
}

export function renderThemedMain(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  stats: BoardStats,
  anim: ThemeAnimState,
  cutBright: boolean,
) {
  switch (c.themeId) {
    case 1:
      renderApexHalo(ctx, c, p, stats, anim, cutBright)
      break
    case 2:
      renderTacticalPill(ctx, c, p, stats, anim, cutBright)
      break
    case 3:
      renderPixelPods(ctx, c, p, stats, anim, cutBright)
      break
    case 4:
      renderRallyHorizon(ctx, c, p, stats, anim, cutBright)
      break
    case 5:
      renderNeonSplit(ctx, c, p, stats, anim, cutBright)
      break
    case 6:
      renderPixelRetro(ctx, c, p, stats, anim, cutBright)
      break
    case 7:
      renderNothingGlyph(ctx, c, p, stats, anim, cutBright)
      break
    case 8:
      renderNothingModular(ctx, c, p, stats, anim, cutBright)
      break
    case 9:
      renderNothingChrono(ctx, 9, false, c, p, stats, anim, cutBright)
      break
    case 10:
      renderNothingContrast(ctx, c, p, stats, anim, cutBright)
      break
    case 11:
      renderNothingChrono(ctx, 11, true, c, p, stats, anim, cutBright)
      break
    case 12:
      renderNothingMatrix(ctx, c, p, stats, anim, cutBright)
      break
    case 13:
      renderNothingOrbit(ctx, c, p, stats, anim, cutBright)
      break
    case 14:
      renderNothingDual(ctx, c, p, stats, anim, cutBright)
      break
    default:
      break
  }
}

/* ==================== THEMED TRIP & DIAG SCREENS ==================== */

function drawThemedSubHeader(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  th: ThemeVisualStyle,
  title: string,
  hint: string,
) {
  const ff = themeFontFamily(c)
  drawBezelDecor(ctx, c, c.themeId)
  if (!th.bezelTicks && !th.splitBars && c.themeId < 6) {
    ctx.strokeStyle = th.ring
    ctx.lineWidth = 1.5
    ctx.beginPath()
    ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
    ctx.stroke()
    drawRoundedArc(ctx, 172, 4, 128, 76, th.accent)
  }

  if (th.solidHeaderBar) {
    ctx.fillStyle = th.accent
    ctx.beginPath()
    ctx.roundRect(114, 28, 132, 30, 8)
    ctx.fill()
    ctx.font = `700 17px ${ff}`
    ctx.fillStyle = th.bg
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(title, UI_CX, 43)
    ctx.strokeStyle = th.border
    ctx.lineWidth = 1.2
    ctx.beginPath()
    ctx.moveTo(62, 65)
    ctx.lineTo(298, 65)
    ctx.stroke()
  } else {
    ctx.fillStyle = th.surface
    ctx.strokeStyle = th.border
    ctx.lineWidth = 1.2
    ctx.beginPath()
    ctx.roundRect(116, 28, 128, 30, th.cardRadius)
    ctx.fill()
    ctx.stroke()
    ctx.font = `700 17px ${ff}`
    ctx.fillStyle = th.accent
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(title, UI_CX, 43)
  }

  ctx.font = '10px ui-monospace, monospace'
  ctx.fillStyle = th.dim
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(hint, UI_CX, 330)
}

function drawThemedRow(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  th: ThemeVisualStyle,
  y: number,
  label: string,
  val: string,
  valCol: string,
) {
  const ff = themeFontFamily(c)
  const r = Math.min(12, th.cardRadius)
  ctx.fillStyle = th.surface
  ctx.beginPath()
  if (r === 0) {
    ctx.rect(52, y - 13, 256, 26)
  } else {
    ctx.roundRect(52, y - 13, 256, 26, r)
  }
  ctx.fill()
  if (c.themeId === 2 || c.themeId === 5 || c.themeId >= 6) {
    ctx.strokeStyle = th.border
    ctx.lineWidth = 1
    ctx.stroke()
  }
  ctx.font = `500 12px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'left'
  ctx.textBaseline = 'middle'
  ctx.fillText(label, 64, y)

  ctx.font = `600 15px ${ff}`
  ctx.fillStyle = valCol
  ctx.textAlign = 'right'
  ctx.fillText(val, 296, y)
}

export function renderThemedTripScreen(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  st: BoardStats,
  nightActive: boolean,
) {
  const th = getThemeStyle(c.themeId, c)
  drawThemedSubHeader(ctx, c, th, 'TRIP', 'B1:SCREEN   B2 HOLD:RESET')

  const hT = Math.floor(st.engSec / 360)
  const svcT = Math.max(0, Math.floor(st.svcRemSec / 360))
  const ta = Math.floor(st.tripAM / 100)
  const tb = Math.floor(st.tripBM / 100)
  const mins = Math.floor(st.rideSec / 60)

  const rows: [string, string, string][] = [
    ['HOURS', `${Math.floor(hT / 10)}.${hT % 10} h`, st.svcRemSec <= 0 ? th.warn : th.text],
    ['SERVICE', st.svcRemSec <= 0 ? 'DUE!' : `${Math.floor(svcT / 10)}.${svcT % 10} h`, st.svcRemSec <= 0 ? th.err : th.ok],
    ['ODO', `${Math.floor(st.odoM / 1000)} km`, th.text],
    ['TRIP A', `${Math.floor(ta / 10)}.${ta % 10} km`, th.accent],
    ['TRIP B', `${Math.floor(tb / 10)}.${tb % 10} km`, th.accent],
    ['MAX S/R', `${st.maxSpd} / ${st.maxRpm}`, th.warn],
    ['TIME/AVG', `${String(Math.floor(mins / 60)).padStart(2, '0')}:${String(mins % 60).padStart(2, '0')}  ${st.avgSpd}`, th.dim],
  ]

  rows.forEach(([lbl, val, col], idx) => {
    drawThemedRow(ctx, c, th, 86 + idx * 30, lbl, val, col)
  })

  /* Mini status pods */
  if (c.logAuto) {
    ctx.fillStyle = th.surfaceAlt
    ctx.beginPath()
    ctx.arc(146, 302, 11, 0, Math.PI * 2)
    ctx.fill()
    ctx.strokeStyle = th.err
    ctx.lineWidth = 1.4
    ctx.beginPath()
    ctx.arc(146, 302, 5.5, 0, Math.PI * 2)
    ctx.stroke()
    ctx.fillStyle = th.err
    ctx.beginPath()
    ctx.arc(146, 302, 2.5, 0, Math.PI * 2)
    ctx.fill()
  }
  if (nightActive) {
    ctx.fillStyle = th.surfaceAlt
    ctx.beginPath()
    ctx.arc(214, 302, 11, 0, Math.PI * 2)
    ctx.fill()
    ctx.fillStyle = th.accent
    ctx.beginPath()
    ctx.arc(214, 302, 5.5, 0, Math.PI * 2)
    ctx.fill()
    ctx.fillStyle = th.surfaceAlt
    ctx.beginPath()
    ctx.arc(217, 300, 4.5, 0, Math.PI * 2)
    ctx.fill()
  }
}

export function renderThemedDiagScreen(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  diag: DiagTelemetry | null,
) {
  const th = getThemeStyle(c.themeId, c)
  const ff = themeFontFamily(c)
  drawThemedSubHeader(ctx, c, th, 'DIAG', 'B1:SCREEN   B2:REC TOGGLE')

  const rpm = diag ? diag.rpm : p.prevRpm
  const rpmHz = diag ? diag.rpmHz : (p.prevRpm * c.rpmPpr) / 60
  const spd = diag ? diag.spd : p.prevSpd
  const spdHz = diag ? diag.spdHz : (p.prevSpd * c.spdPpr) / (3.6 * 2 * Math.PI * (c.wheelRadiusMm / 1000))
  const gMask = diag ? diag.gMask : p.prevGear >= 0 ? 1 << p.prevGear : 0

  const rows: [number, string, string, string][] = [
    [86, 'RPM GP0', `${rpm}  ${rpmHz.toFixed(1)}Hz`, th.ok],
    [116, 'SPD GP1', `${spd}  ${spdHz.toFixed(1)}Hz`, th.ok],
    [146, 'PULSES', `R:${diag?.rpmP ?? 0} S:${diag?.spdP ?? 0}`, th.text],
    [224, 'IN GP9-11', `HB:${(diag ? diag.hb : p.prevHb) ? 1 : 0} B1:${diag ? diag.btn & 1 : 0} B2:${diag ? (diag.btn >> 1) & 1 : 0}`, (diag ? diag.hb : p.prevHb) ? th.hb : th.text],
    [254, 'SOURCE', `${diag?.bike ? 'BIKE' : '-'} ${diag?.usb ? 'USB' : 'SIM'}`, th.accent],
    [284, 'FLASH', `${diag?.rec ? 'REC' : 'IDLE'} 8MB FS`, diag?.rec ? th.err : th.dim],
  ]

  for (const [y, lbl, val, col] of rows) {
    drawThemedRow(ctx, c, th, y, lbl, val, col)
  }

  /* Themed Gear Pills */
  const labels = ['N', '1', '2', '3', '4', '5', '6']
  const pillW = 32
  const gap = 4
  const startX = UI_CX - (7 * pillW + 6 * gap) / 2
  const pillR = th.cardRadius === 0 ? 0 : Math.min(13, Math.max(5, th.cardRadius))
  labels.forEach((lbl, i) => {
    const active = ((gMask >> i) & 1) !== 0
    const px = startX + i * (pillW + gap)
    ctx.fillStyle = active ? (i === 0 ? th.accent : th.ok) : th.surface
    ctx.beginPath()
    ctx.roundRect(px, 171, pillW, 28, pillR)
    ctx.fill()
    if (!active) {
      ctx.strokeStyle = th.border
      ctx.lineWidth = 1
      ctx.stroke()
    }
    ctx.font = `700 14px ${ff}`
    ctx.fillStyle = active ? th.bg : th.dim
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(lbl, px + pillW / 2, 185)
  })
}
