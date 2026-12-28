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
  | 'widget'
  | 'outerRing'
  | 'device'
  | 'diag'
  | 'blackbox'
  | 'logo'
  | 'colors'
  | 'console'

export type StudioMode = 'edit' | 'live' | 'demo'

export type PreviewScreen = 0 | 1 | 2 /* 0=MAIN, 1=TRIP, 2=DIAG */

export type ThemeId = 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14

export type CustomThemeId = Exclude<ThemeId, 0>

export const CUSTOM_THEME_IDS: CustomThemeId[] = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]

export interface ThemeOverride {
  enabled: boolean
  bg: number
  surface: number
  border: number
  ring: number
  track: number
  text: number
  dim: number
  accent: number
  ok: number
  warn: number
  err: number
  hb: number
  cardRadius: number /* 0..24 px */
  /* Per-element drag offsets (-120..120 px) & scale (50..160 %) */
  spdDx?: number
  spdDy?: number
  rpmDx?: number
  rpmDy?: number
  gearDx?: number
  gearDy?: number
  widDx?: number
  widDy?: number
  hbDx?: number
  hbDy?: number
  spdPct?: number
  rpmPct?: number
  gearPct?: number
  widPct?: number
}

export type ThemeCustomMap = Partial<Record<CustomThemeId, ThemeOverride>>

export type ThemeColorKey =
  | 'bg'
  | 'surface'
  | 'border'
  | 'ring'
  | 'track'
  | 'text'
  | 'dim'
  | 'accent'
  | 'ok'
  | 'warn'
  | 'err'
  | 'hb'

export const THEME_COLOR_FIELDS: {
  key: ThemeColorKey
  group: 'surfaces' | 'text' | 'zones'
  label: string
  desc: string
}[] = [
  { key: 'bg', group: 'surfaces', label: 'Фон экрана', desc: 'Основная заливка' },
  { key: 'surface', group: 'surfaces', label: 'Карточки / поды', desc: 'Плашки, бейджи и Trip/Diag' },
  { key: 'border', group: 'surfaces', label: 'Рамка карточек', desc: 'Обводка и разделители' },
  { key: 'ring', group: 'surfaces', label: 'Кольцо / безель', desc: 'Внешний декор и риски' },
  { key: 'track', group: 'surfaces', label: 'Пустой трек', desc: 'Фон незаполненных шкал' },
  { key: 'text', group: 'text', label: 'Основной текст', desc: 'Скорость и значения' },
  { key: 'dim', group: 'text', label: 'Подписи', desc: 'KM/H, RPM и единицы' },
  { key: 'accent', group: 'text', label: 'Акцент / N', desc: 'Нейтраль и главный акцент' },
  { key: 'ok', group: 'zones', label: 'Норма', desc: 'Низкие обороты и передачи' },
  { key: 'warn', group: 'zones', label: 'Внимание', desc: 'Средние/жёлтые обороты' },
  { key: 'err', group: 'zones', label: 'Красная зона / REC', desc: 'Отсечка и индикатор записи' },
  { key: 'hb', group: 'zones', label: 'Дальний свет', desc: 'Кружок и подложка HB' },
]

export interface ThemeHarmonyPreset {
  name: string
  swatches: [string, string, string]
  colors: Partial<Record<ThemeColorKey, string>>
}

export const THEME_HARMONY_PRESETS: ThemeHarmonyPreset[] = [
  {
    name: 'Неон циан',
    swatches: ['#22d3ee', '#c084fc', '#f43f5e'],
    colors: { bg: '#000000', surface: '#121422', border: '#38345c', ring: '#2e3654', track: '#15192b', text: '#ffffff', dim: '#94a3b8', accent: '#22d3ee', ok: '#c084fc', warn: '#e879f9', err: '#f43f5e', hb: '#22d3ee' },
  },
  {
    name: 'KTM оранж',
    swatches: ['#ff6b00', '#ffb800', '#ff2a2a'],
    colors: { bg: '#000000', surface: '#16161a', border: '#40362e', ring: '#3a3a42', track: '#1d1f26', text: '#ffffff', dim: '#9ca3af', accent: '#ff6b00', ok: '#ff8c18', warn: '#ffb800', err: '#ff2a2a', hb: '#ff6b00' },
  },
  {
    name: 'Матрица',
    swatches: ['#22ff66', '#ffe600', '#00e5ff'],
    colors: { bg: '#000000', surface: '#0d1f15', border: '#22ff66', ring: '#163a24', track: '#13261a', text: '#ffffff', dim: '#70b088', accent: '#00e5ff', ok: '#22ff66', warn: '#ffe600', err: '#ff2a3b', hb: '#22ff66' },
  },
  {
    name: 'Nothing red',
    swatches: ['#ffffff', '#d71921', '#383838'],
    colors: { bg: '#000000', surface: '#141414', border: '#383838', ring: '#2a2a2a', track: '#222222', text: '#ffffff', dim: '#9a9a9a', accent: '#d71921', ok: '#ffffff', warn: '#ffffff', err: '#d71921', hb: '#d71921' },
  },
  {
    name: 'Айс блю',
    swatches: ['#38bdf8', '#818cf8', '#f43f5e'],
    colors: { bg: '#000000', surface: '#0f172a', border: '#1e3a5f', ring: '#1e293b', track: '#172036', text: '#f8fafc', dim: '#7dd3fc', accent: '#38bdf8', ok: '#34d399', warn: '#fbbf24', err: '#f43f5e', hb: '#38bdf8' },
  },
  {
    name: 'Янтарь ретро',
    swatches: ['#f59e0b', '#fcd34d', '#ef4444'],
    colors: { bg: '#000000', surface: '#1a140b', border: '#4d3719', ring: '#382814', track: '#261d10', text: '#fffbeb', dim: '#b48a4e', accent: '#f59e0b', ok: '#fbbf24', warn: '#f97316', err: '#ef4444', hb: '#f59e0b' },
  },
]

export interface ThemeMeta {
  id: ThemeId
  name: string
  short: string
  desc: string
  swatches: [string, string, string]
}

export const THEME_OPTIONS: ThemeMeta[] = [
  {
    id: 0,
    name: 'Classic',
    short: 'Конструктор',
    desc: 'Ручная расстановка всех слоёв, дуг и палитры RGB565',
    swatches: ['#00ff00', '#ffff00', '#ff0000'],
  },
  {
    id: 1,
    name: 'Apex Halo',
    short: 'Чистый градиент',
    desc: 'Скруглённая градиентная дуга RPM с бегунком-кометой и кольцом передачи',
    swatches: ['#00e5a0', '#38bdf8', '#ff3b5c'],
  },
  {
    id: 2,
    name: 'Tactical Pill',
    short: 'Тёмные капсулы',
    desc: 'Спортивные капсулы, 2 боковые дуги и риски по ободку',
    swatches: ['#a855f7', '#38bdf8', '#181c26'],
  },
  {
    id: 3,
    name: 'Pixel Pods',
    short: 'Органичные поды',
    desc: 'Мягкие мятные плашки, круглый под передачи с кольцом и бегунки',
    swatches: ['#86efac', '#d9f99d', '#0f2218'],
  },
  {
    id: 4,
    name: 'Rally Horizon',
    short: 'Эндуро / Dakar',
    desc: 'Верхний 180° тахометр, крупная скорость и яркий бейдж передачи',
    swatches: ['#ff6b00', '#f59e0b', '#ff2a2a'],
  },
  {
    id: 5,
    name: 'Neon Split',
    short: 'Неон-дуги',
    desc: 'Две широкие градиентные дуги циан/фиолет и неоновое кольцо передачи',
    swatches: ['#22d3ee', '#c084fc', '#f43f5e'],
  },
  {
    id: 6,
    name: 'Pixel 8-Bit',
    short: '8-бит без дуг',
    desc: 'Честный квадратный пиксель-арт, прямая шкала RPM и крупная передача',
    swatches: ['#22ff66', '#ffe600', '#2563eb'],
  },
  {
    id: 7,
    name: 'Nothing Glyph',
    short: 'Nothing · Ndot',
    desc: 'Точечная матрица Ndot, 3-рядная LED-дуга RPM и контурные карточки Nothing',
    swatches: ['#ffffff', '#d71921', '#141414'],
  },
  {
    id: 8,
    name: 'Nothing Modular',
    short: 'Модульная сетка',
    desc: 'Плитки Nothing OS 3.0 без дуг: сквиркл скорости, красный круг передачи, белая пилюля',
    swatches: ['#efeded', '#d71921', '#1a1a1a'],
  },
  {
    id: 9,
    name: 'Nothing Chrono',
    short: 'Стрелка RPM',
    desc: 'Швейцарский безель 60 рисок с красной стрелкой RPM, Ndot-скорость и чипы снизу',
    swatches: ['#efeded', '#d71921', '#000000'],
  },
  {
    id: 10,
    name: 'Nothing Contrast',
    short: 'Триколор-блоки',
    desc: '2-рядная LED-дуга и сплошные контурные блоки: красная передача + белые часы',
    swatches: ['#f0f0ee', '#d71921', '#000000'],
  },
  {
    id: 11,
    name: 'Nothing Daylight',
    short: 'Белый дневной',
    desc: 'Инвертированный молочно-белый циферблат для солнца с красной стрелкой и чёрными чипами',
    swatches: ['#f2f2f0', '#d71921', '#111111'],
  },
  {
    id: 12,
    name: 'Nothing Matrix',
    short: 'Матрица 3×20',
    desc: 'Прямоугольная 3×20 матрица RPM, белая пилюля скорости и красный круг передачи',
    swatches: ['#f0f0ee', '#d71921', '#161616'],
  },
  {
    id: 13,
    name: 'Nothing Orbit',
    short: '270° + круги',
    desc: 'Длинное 270° dot-кольцо RPM, скорость по центру и 6 накопительных кругов передач без часов',
    swatches: ['#f0f0ee', '#d71921', '#222222'],
  },
  {
    id: 14,
    name: 'Nothing Dual',
    short: '2 кольца 340°',
    desc: 'Два полных 340° dot-кольца (2-рядный RPM + скорость) и 6 кругов передач по нижней полудуге',
    swatches: ['#f0f0ee', '#d71921', '#d8d8d4'],
  },
]

export const WIDGET_OPTIONS: { id: number; label: string; sample: string }[] = [
  { id: 0, label: 'Моточасы', sample: '12.4 H' },
  { id: 1, label: 'Trip A (км)', sample: 'A 45.2' },
  { id: 2, label: 'Trip B (км)', sample: 'B 128.0' },
  { id: 3, label: 'Одометр (ODO)', sample: 'ODO 1420' },
  { id: 4, label: 'Макс. скорость', sample: 'MAX 112' },
  { id: 5, label: 'Время поездки', sample: '01:24' },
  { id: 6, label: 'До ТО (Сервис)', sample: 'SVC 2.6h' },
]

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
  /* v19: backlight PWM, widget slot, service interval, boot logo, blackbox */
  brightDay: number
  brightNight: number
  nightMode: boolean
  nightAutoHb: boolean
  showWidget: boolean
  widgetMode: number
  widgetX: number
  widgetY: number
  szWidget: number
  serviceIntHr: number
  bootLogo: boolean
  logAuto: boolean
  logHz: number
  /* v20: visual themes & smooth animations */
  themeId: ThemeId
  smoothAnim: boolean
  /* v21..v24: full per-theme editor overrides (themes 1..12) */
  themeCustom: ThemeCustomMap
  /* v22: custom text format templates (empty = theme default) */
  fmtRpm: string
  fmtSpd: string
  fmtGear: string
  fmtWid: string
  /* v23: optional card header captions (GEAR / HOURS) */
  showGearLbl: boolean
  showWidLbl: boolean
}

export interface PreviewState {
  prevRpm: number
  prevSpd: number
  prevGear: number
  prevHb: boolean
}

export interface DiagTelemetry {
  rpm: number
  rpmHz: number
  rpmP: number
  spd: number
  spdHz: number
  spdP: number
  gMask: number
  gear: number
  hb: boolean
  btn: number
  bike: boolean
  usb: boolean
  scr: number
  rec: boolean
  bl: number
  updatedAt: number
}

export interface BoardStats {
  engSec: number
  svcInt: number
  svcLast: number
  svcRemSec: number
  odoM: number
  tripAM: number
  tripBM: number
  rideSec: number
  maxSpd: number
  maxRpm: number
  avgSpd: number
}

export interface BlackboxFile {
  name: string
  bytes: number
}

export interface BlackboxInfo {
  rec: boolean
  file: string
  recs: number
  files: number
  usedKB: number
  freeKB: number
}

export interface BlackboxRow {
  ms: number
  rpm: number
  spd: number
  gear: number
  hb: number
  tripM: number
  engSec: number
}

export interface FontMeta {
  id: number
  name: string
  family: string
  pixel: boolean
  smooth?: boolean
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
  { id: 8, name: 'Roboto Bold (гладкий)', family: "'Roboto', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '700' },
  { id: 9, name: 'Roboto Medium (гладкий)', family: "'Roboto', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '500' },
  { id: 10, name: 'Exo 2 Bold (гладкий спорт)', family: "'Exo 2', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '700' },
  { id: 11, name: 'Chakra Petch Bold (гладкий техно)', family: "'Chakra Petch', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '700' },
  { id: 12, name: 'Orbitron Bold (гладкий сай-фай)', family: "'Orbitron', system-ui, sans-serif", pixel: false, smooth: true, base: 17, weight: '700' },
  { id: 13, name: 'DIN / Bahnschrift Bold (гладкий)', family: "'Bahnschrift', 'DIN Alternate', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '700' },
  { id: 14, name: 'Russo One (гладкий эндуро)', family: "'Russo One', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '400' },
  { id: 15, name: 'Montserrat Bold (гладкий)', family: "'Montserrat', system-ui, sans-serif", pixel: false, smooth: true, base: 18, weight: '700' },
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
  { key: 'colBg', label: 'Фон', desc: 'Основной цвет экрана' },
  { key: 'colText', label: 'Текст', desc: 'Скорость и вспышка отсечки' },
  { key: 'colDim', label: 'Вторичный', desc: 'Цифры оборотов, виджет и версия' },
  { key: 'colAccent', label: 'Акцент / Нейтраль', desc: 'Индикатор нейтрали и Trip' },
  { key: 'colOk', label: 'Норма', desc: 'Зелёная зона и передачи 1–6' },
  { key: 'colWarn', label: 'Предупреждение', desc: 'Жёлтая зона шкалы и сервис' },
  { key: 'colErr', label: 'Красная зона', desc: 'Красная зона, ошибка и REC' },
  { key: 'colHb', label: 'Дальний свет', desc: 'Дуга индикатора дальнего света' },
  { key: 'colTrack', label: 'Фон шкалы', desc: 'Фоновая пустая шкала' },
  { key: 'colRing', label: 'Внешнее кольцо', desc: 'Внешнее декоративное кольцо' },
]

/* Exact mirror of src/ui_config.cpp kUiDefaults (v20) */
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
  fontId: 8,
  szSpeed: 3.05,
  szRpm: 0.8,
  szGear: 1.8,
  szBoot: 1.0,
  rpmX: 180,
  rpmY: 72,
  spdX: 180,
  spdY: 176,
  gearX: 180,
  gearY: 248,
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
  brightDay: 100,
  brightNight: 35,
  nightMode: false,
  nightAutoHb: false,
  showWidget: true,
  widgetMode: 0,
  widgetX: 180,
  widgetY: 312,
  szWidget: 0.72,
  serviceIntHr: 15,
  bootLogo: true,
  logAuto: true,
  logHz: 2,
  themeId: 7,
  smoothAnim: true,
  themeCustom: {},
  fmtRpm: '${value_1} RPM',
  fmtSpd: '',
  fmtGear: '',
  fmtWid: '',
  showGearLbl: true,
  showWidLbl: true,
}

export const DEFAULT_PREVIEW: PreviewState = {
  prevRpm: 6500,
  prevSpd: 72,
  prevGear: 0,
  prevHb: false,
}

export const DEFAULT_STATS: BoardStats = {
  engSec: 44640, /* 12.4 h demo sample */
  svcInt: 15,
  svcLast: 0,
  svcRemSec: 9360, /* 2.6 h left */
  odoM: 1420300,
  tripAM: 45200,
  tripBM: 128000,
  rideSec: 5040,
  maxSpd: 112,
  maxRpm: 9800,
  avgSpd: 38,
}

export const BUILTIN_PROFILES: Record<string, ClusterConfig> = {
  'Тема · Nothing Glyph (дефолт)': { ...DEFAULTS, themeId: 7, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Modular': { ...DEFAULTS, themeId: 8, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Chrono': { ...DEFAULTS, themeId: 9, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Contrast': { ...DEFAULTS, themeId: 10, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Daylight': { ...DEFAULTS, themeId: 11, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Matrix': { ...DEFAULTS, themeId: 12, smoothAnim: true, fmtRpm: '' },
  'Тема · Nothing Orbit': { ...DEFAULTS, themeId: 13, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Nothing Dual': { ...DEFAULTS, themeId: 14, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Pixel 8-Bit': { ...DEFAULTS, themeId: 6, smoothAnim: true, fmtRpm: '' },
  'Тема · Apex Halo': { ...DEFAULTS, themeId: 1, smoothAnim: true, fmtRpm: '' },
  'Тема · Tactical Pill': { ...DEFAULTS, themeId: 2, smoothAnim: true, fmtRpm: '' },
  'Тема · Pixel Pods': { ...DEFAULTS, themeId: 3, smoothAnim: true, fmtRpm: '${value_1} RPM' },
  'Тема · Rally Horizon': { ...DEFAULTS, themeId: 4, smoothAnim: true, fmtRpm: '' },
  'Тема · Neon Split': { ...DEFAULTS, themeId: 5, smoothAnim: true, fmtRpm: '' },
  'Classic · дефолт': { ...DEFAULTS, themeId: 0, fmtRpm: '' },
  'Classic · отсечка': {
    ...DEFAULTS,
    themeId: 0,
    fmtRpm: '',
    cutOffEn: true,
    rpmCutOff: 8000,
    cutOffMs: 120,
    ticks: true,
  },
  'Спорт · Chakra Petch (гладкий)': {
    ...DEFAULTS,
    themeId: 0,
    fmtRpm: '',
    fontId: 11,
    szSpeed: 3.05,
    szRpm: 0.8,
    szGear: 1.8,
    cutOffEn: true,
    rpmCutOff: 8500,
    colAccent: 0x07ff,
    showOuterRing: true,
  },
  'Сай-фай · Orbitron (гладкий)': {
    ...DEFAULTS,
    themeId: 0,
    fmtRpm: '',
    fontId: 12,
    szSpeed: 2.8,
    szRpm: 0.75,
    szGear: 1.7,
    cutOffEn: true,
    rpmCutOff: 8500,
    colAccent: 0x07ff,
  },
  'Мотард · 17" неон': {
    ...DEFAULTS,
    themeId: 0,
    fmtRpm: '',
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
    themeId: 0,
    fmtRpm: '',
    showSpdArc: false,
    showRpm: false,
    szSpeed: 3.4,
    spdY: 168,
    gearY: 248,
    ticks: false,
    gap: 2,
    showOuterRing: true,
  },
  'Ночной трейл': {
    ...DEFAULTS,
    themeId: 0,
    fmtRpm: '',
    nightMode: true,
    brightNight: 30,
    colOk: 0x04E0,
    colWarn: 0xC400,
    colErr: 0xC000,
    colText: 0xDEFB,
    colAccent: 0x05BF,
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

export function formatUiTemplate(
  tmpl: string | undefined,
  primary: string,
  rpm: number,
  spd: number,
  gear: number,
  stats?: BoardStats,
  widVal?: string,
): string {
  if (!tmpl) return primary
  const rpmQ = Math.floor(Math.max(0, rpm) / 50) * 50
  const spdC = Math.max(0, Math.min(999, Math.round(spd)))
  const gStr = gear < 0 || gear > 6 ? '-' : gear === 0 ? 'N' : String(gear)
  return tmpl.replace(/\$\{([^}]+)\}/g, (_m, rawTok: string) => {
    const tok = rawTok.trim().toLowerCase()
    if (tok === 'value_1' || tok === 'value' || tok === 'val' || tok === 'v') return primary
    if (tok === 'rpm') return String(rpmQ)
    if (tok === 'rpm_k') {
      const tenths = Math.floor((rpmQ + 50) / 100)
      return `${Math.floor(tenths / 10)}.${tenths % 10}`
    }
    if (tok === 'spd' || tok === 'speed') return String(spdC)
    if (tok === 'gear') return gStr
    if (tok === 'wid' || tok === 'widget') return widVal ?? ''
    if (stats) {
      if (tok === 'hrs' || tok === 'hours') {
        const t = Math.floor(stats.engSec / 360)
        return `${Math.floor(t / 10)}.${t % 10}`
      }
      if (tok === 'odo') return String(Math.floor(stats.odoM / 1000))
      if (tok === 'tripa') {
        const hm = Math.floor(stats.tripAM / 100)
        return `${Math.floor(hm / 10)}.${hm % 10}`
      }
      if (tok === 'tripb') {
        const hm = Math.floor(stats.tripBM / 100)
        return `${Math.floor(hm / 10)}.${hm % 10}`
      }
      if (tok === 'maxspd') return String(stats.maxSpd)
      if (tok === 'svc') {
        if (stats.svcRemSec <= 0) return 'DUE!'
        const rt = Math.floor(stats.svcRemSec / 360)
        return `${Math.floor(rt / 10)}.${rt % 10}`
      }
    }
    return ''
  })
}

export function diffConfigKeys(a: ClusterConfig, b: ClusterConfig): (keyof ClusterConfig)[] {
  const keys = Object.keys(DEFAULTS) as (keyof ClusterConfig)[]
  const changed: (keyof ClusterConfig)[] = []
  for (const k of keys) {
    if (k === 'themeCustom') {
      if (JSON.stringify(a.themeCustom ?? {}) !== JSON.stringify(b.themeCustom ?? {})) {
        changed.push(k)
      }
      continue
    }
    const va = a[k]
    const vb = b[k]
    if (typeof va === 'number' && typeof vb === 'number') {
      if (Math.abs(va - vb) > 0.005) changed.push(k)
    } else if (va !== vb) {
      changed.push(k)
    }
  }
  return changed
}
