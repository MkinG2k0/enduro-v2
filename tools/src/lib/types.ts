export const UI_SIZE = 360
export const UI_CX = 180
export const UI_CY = 180
export const UI_RING_R = 177

export type SelectionId =
  | 'rpmArc'
  | 'spdArc'
  | 'speed'
  | 'rpm'
  | 'gear'
  | 'hb'
  | 'outerRing'
  | 'device'
  | 'colors'
  | 'console'

export type StudioMode = 'edit' | 'live' | 'demo'

export interface ClusterConfig {
  /* RPM arc */
  rpmMax: number
  rpmWarn: number
  rpmRed: number
  rpmDiv: number
  rOut: number
  thick: number
  start: number
  sweep: number
  gap: number
  step: number
  rev: boolean
  sym: boolean
  showOuterRing: boolean
  ticks: boolean
  showArc: boolean
  /* Visibility */
  showRpm: boolean
  showSpeed: boolean
  showGear: boolean
  showHb: boolean
  /* Typography */
  fontId: number
  szSpeed: number
  szRpm: number
  szGear: number
  szBoot: number
  /* Positions */
  rpmX: number
  rpmY: number
  spdX: number
  spdY: number
  gearX: number
  gearY: number
  /* High beam arc */
  hbCenter: number
  hbSweep: number
  hbROut: number
  hbThick: number
  /* Boot */
  bootAnim: boolean
  bootShowVer: boolean
  bootHoldMs: number
  bootStepMs: number
  /* Shift-light cutoff */
  cutOffEn: boolean
  rpmCutOff: number
  cutOffMs: number
  /* Speed arc */
  showSpdArc: boolean
  spdMax: number
  spdWarn: number
  spdRed: number
  spdDiv: number
  spdROut: number
  spdThick: number
  spdStart: number
  spdSweep: number
  spdGap: number
  spdStep: number
  spdRev: boolean
  spdSym: boolean
  spdTicks: boolean
  spdMono: boolean
  spdColor: number /* RGB565 */
  /* v18: hardware & calibration */
  rotation: 0 | 1 | 2 | 3
  wheelRadiusMm: number
  spdPpr: number
  rpmPpr: number
  /* v18: full RGB565 palette */
  colBg: number
  colRing: number
  colTrack: number
  colOk: number
  colWarn: number
  colErr: number
  colText: number
  colDim: number
  colAccent: number
  colHb: number
}

export interface PreviewState {
  prevRpm: number
  prevSpd: number
  prevGear: number
  prevHb: boolean
}

export interface FontMeta {
  id: number
  name: string
  family: string
  pixel: boolean
  base: number
  weight: string
}

export const FONT_OPTIONS: FontMeta[] = [
  { id: 0, name: 'Font0 5×7', family: 'ui-monospace, monospace', pixel: true, base: 8, weight: '700' },
  { id: 1, name: 'TomThumb', family: 'ui-monospace, monospace', pixel: true, base: 5, weight: '700' },
  { id: 2, name: 'FreeMono 12', family: "'Courier New', Courier, monospace", pixel: false, base: 12, weight: '400' },
  { id: 3, name: 'FreeMono Bold 12', family: "'Courier New', Courier, monospace", pixel: false, base: 12, weight: '700' },
  { id: 4, name: 'FreeSans 12', family: 'Arial, Helvetica, sans-serif', pixel: false, base: 12, weight: '400' },
  { id: 5, name: 'FreeSans Bold 12', family: 'Arial, Helvetica, sans-serif', pixel: false, base: 12, weight: '700' },
  { id: 6, name: 'FreeSans 18', family: 'Arial, Helvetica, sans-serif', pixel: false, base: 18, weight: '400' },
  { id: 7, name: 'FreeSans Bold 18', family: 'Arial, Helvetica, sans-serif', pixel: false, base: 18, weight: '700' },
]

export interface TirePreset {
  label: string
  radiusMm: number
  note: string
}

export const TIRE_PRESETS: TirePreset[] = [
  { label: '21" Эндуро (90/90-21)', radiusMm: 347, note: '≈ 2.18 м' },
  { label: '21" Кросс (80/100-21)', radiusMm: 346, note: '≈ 2.17 м' },
  { label: '19" Переднее (70/100-19)', radiusMm: 311, note: '≈ 1.95 м' },
  { label: '18" Заднее (110/100-18)', radiusMm: 339, note: '≈ 2.13 м' },
  { label: '17" Мотард (120/70-17)', radiusMm: 300, note: '≈ 1.88 м' },
  { label: '17" Питбайк (100/80-17)', radiusMm: 296, note: '≈ 1.86 м' },
]

export const PALETTE_FIELDS: { key: keyof ClusterConfig; label: string; desc: string }[] = [
  { key: 'colBg', label: 'Фон (BG)', desc: 'Основной цвет экрана' },
  { key: 'colText', label: 'Текст (TEXT)', desc: 'Скорость и вспышка отсечки' },
  { key: 'colDim', label: 'Вторичный (DIM)', desc: 'Цифры RPM и версия' },
  { key: 'colAccent', label: 'Акцент / N (ACCENT)', desc: 'Индикатор нейтрали' },
  { key: 'colOk', label: 'Норма (OK)', desc: 'Зелёная зона и передачи 1–6' },
  { key: 'colWarn', label: 'Предупреждение (WARN)', desc: 'Жёлтая зона шкалы' },
  { key: 'colErr', label: 'Красная зона (ERR)', desc: 'Красная зона и ошибка передачи' },
  { key: 'colHb', label: 'Дальний свет (HB)', desc: 'Дуга индикатора HB' },
  { key: 'colTrack', label: 'Трек (TRACK)', desc: 'Фоновая пустая шкала' },
  { key: 'colRing', label: 'Кольцо (RING)', desc: 'Внешнее декоративное кольцо' },
]

/* Exact mirror of src/ui_config.cpp kUiDefaults (v18) */
export const DEFAULTS: ClusterConfig = {
  rpmMax: 12000,
  rpmWarn: 5000,
  rpmRed: 8000,
  rpmDiv: 1000,
  rOut: 165,
  thick: 15,
  start: 220,
  sweep: 260,
  gap: 3.5,
  step: 2,
  rev: false,
  sym: false,
  showOuterRing: false,
  ticks: true,
  showArc: true,
  showRpm: true,
  showSpeed: true,
  showGear: true,
  showHb: true,
  fontId: 7,
  szSpeed: 3.05,
  szRpm: 0.8,
  szGear: 1.8,
  szBoot: 1.0,
  rpmX: 180,
  rpmY: 72,
  spdX: 180,
  spdY: 180,
  gearX: 180,
  gearY: 260,
  hbCenter: -90,
  hbSweep: 40,
  hbROut: 165,
  hbThick: 10,
  bootAnim: false,
  bootShowVer: true,
  bootHoldMs: 400,
  bootStepMs: 12,
  cutOffEn: false,
  rpmCutOff: 8000,
  cutOffMs: 120,
  showSpdArc: true,
  spdMax: 200,
  spdWarn: 120,
  spdRed: 160,
  spdDiv: 20,
  spdROut: 140,
  spdThick: 8,
  spdStart: 220,
  spdSweep: 260,
  spdGap: 0,
  spdStep: 2,
  spdRev: false,
  spdSym: false,
  spdTicks: false,
  spdMono: true,
  spdColor: 0xffff,
  rotation: 0,
  wheelRadiusMm: 347,
  spdPpr: 1,
  rpmPpr: 1.0,
  colBg: 0x0000,
  colRing: 0x4208,
  colTrack: 0x2104,
  colOk: 0x07e0,
  colWarn: 0xffe0,
  colErr: 0xf800,
  colText: 0xffff,
  colDim: 0x7bef,
  colAccent: 0x07ff,
  colHb: 0x5cdf,
}

export const DEFAULT_PREVIEW: PreviewState = {
  prevRpm: 6500,
  prevSpd: 72,
  prevGear: 0,
  prevHb: false,
}

export const BUILTIN_PROFILES: Record<string, ClusterConfig> = {
  'Плата · дефолт': { ...DEFAULTS },
  'Плата · отсечка': {
    ...DEFAULTS,
    cutOffEn: true,
    rpmCutOff: 8000,
    cutOffMs: 120,
    ticks: true,
  },
  'Мотард · 17" неон': {
    ...DEFAULTS,
    wheelRadiusMm: 300,
    spdMax: 160,
    spdMono: false,
    spdWarn: 90,
    spdRed: 130,
    colOk: 0x07ff,
    colWarn: 0xfd20,
    colErr: 0xf81f,
    colAccent: 0x07e0,
    showOuterRing: true,
  },
  'Минимал · эндуро': {
    ...DEFAULTS,
    showSpdArc: false,
    showRpm: false,
    szSpeed: 3.4,
    spdY: 170,
    gearY: 256,
    ticks: false,
    gap: 2,
    showOuterRing: true,
  },
  'Пустой экран': {
    ...DEFAULTS,
    showArc: false,
    showRpm: false,
    showSpeed: false,
    showGear: false,
    showHb: false,
    showSpdArc: false,
    showOuterRing: false,
    bootAnim: false,
    bootShowVer: false,
    cutOffEn: false,
  },
}

export function rgb565ToHex(c: number): string {
  const v = (c >>> 0) & 0xffff
  const r = Math.round(((v >> 11) & 31) * 255 / 31)
  const g = Math.round(((v >> 5) & 63) * 255 / 63)
  const b = Math.round((v & 31) * 255 / 31)
  return '#' + [r, g, b].map((x) => x.toString(16).padStart(2, '0')).join('')
}

export function hexToRgb565(hex: string): number {
  const clean = (hex || '#ffffff').replace('#', '').trim()
  const full = clean.length === 3 ? clean.split('').map((ch) => ch + ch).join('') : clean
  if (!/^[0-9a-fA-F]{6}$/.test(full)) return 0xffff
  const r = parseInt(full.slice(0, 2), 16)
  const g = parseInt(full.slice(2, 4), 16)
  const b = parseInt(full.slice(4, 6), 16)
  return (((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)) & 0xffff
}

export function formatHex565(c: number): string {
  return '0x' + ((c >>> 0) & 0xffff).toString(16).toUpperCase().padStart(4, '0')
}

export function clampNum(v: number, lo: number, hi: number): number {
  if (!Number.isFinite(v)) return lo
  return Math.max(lo, Math.min(hi, v))
}

export function wheelCircumferenceM(radiusMm: number): number {
  return 2 * Math.PI * (radiusMm / 1000)
}
