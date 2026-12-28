import {
  BlackboxFile,
  BlackboxInfo,
  BlackboxRow,
  BoardStats,
  ClusterConfig,
  CustomThemeId,
  DEFAULTS,
  DiagTelemetry,
  PreviewState,
  ThemeCustomMap,
  ThemeOverride,
  formatHex565,
} from './types'

export function encodeFmtStr(s: string | undefined, maxLen = 19): string {
  const clean = (s ?? '').replace(/[^\x20-\x7e]/g, '').slice(0, maxLen)
  return clean.replace(/[% =]/g, (ch) => '%' + ch.charCodeAt(0).toString(16).toUpperCase().padStart(2, '0'))
}

export function decodeFmtStr(raw: string, maxLen = 19): string {
  const decoded = raw.replace(/%([0-9a-fA-F]{2})/g, (_m, hex: string) => {
    const code = parseInt(hex, 16)
    return code >= 32 && code <= 126 ? String.fromCharCode(code) : ''
  })
  return decoded.replace(/[^\x20-\x7e]/g, '').slice(0, maxLen)
}

/* Every emitted command line stays well under firmware kLineMax (160 chars). */
export function buildUiLines(c: ClusterConfig): string[] {
  const b = (v: boolean) => (v ? 1 : 0)
  return [
    `UI rpmMax=${c.rpmMax} rpmWarn=${c.rpmWarn} rpmRed=${c.rpmRed} rpmDiv=${c.rpmDiv} rOut=${c.rOut} thick=${c.thick}`,
    `UI gap=${c.gap} start=${c.start} sweep=${c.sweep} step=${c.step} rev=${b(c.rev)} sym=${b(c.sym)}`,
    `UI outerRing=${b(c.showOuterRing)} ticks=${b(c.ticks)} showArc=${b(c.showArc)} showRpm=${b(c.showRpm)}`,
    `UI showSpeed=${b(c.showSpeed)} showGear=${b(c.showGear)} showHb=${b(c.showHb)} fontId=${c.fontId}`,
    `UI szSpeed=${c.szSpeed} szRpm=${c.szRpm} szGear=${c.szGear} szBoot=${c.szBoot}`,
    `UI spdX=${c.spdX} spdY=${c.spdY} rpmX=${c.rpmX} rpmY=${c.rpmY} gearX=${c.gearX} gearY=${c.gearY}`,
    `UI hbCenter=${c.hbCenter} hbSweep=${c.hbSweep} hbROut=${c.hbROut} hbThick=${c.hbThick}`,
    `UI bootAnim=${b(c.bootAnim)} bootShowVer=${b(c.bootShowVer)} bootHoldMs=${c.bootHoldMs} bootStepMs=${c.bootStepMs}`,
    `UI cutOffEn=${b(c.cutOffEn)} rpmCutOff=${c.rpmCutOff} cutOffMs=${c.cutOffMs}`,
    `UI showSpdArc=${b(c.showSpdArc)} spdRev=${b(c.spdRev)} spdSym=${b(c.spdSym)} spdTicks=${b(c.spdTicks)}`,
    `UI spdMax=${c.spdMax} spdWarn=${c.spdWarn} spdRed=${c.spdRed} spdDiv=${c.spdDiv}`,
    `UI spdROut=${c.spdROut} spdThick=${c.spdThick} spdGap=${c.spdGap} spdStart=${c.spdStart} spdSweep=${c.spdSweep}`,
    `UI spdStep=${c.spdStep} spdMono=${b(c.spdMono)} spdColor=${formatHex565(c.spdColor)}`,
    `UI rotation=${c.rotation} wheelRadiusMm=${c.wheelRadiusMm} spdPpr=${c.spdPpr} rpmPpr=${c.rpmPpr}`,
    `UI colBg=${formatHex565(c.colBg)} colRing=${formatHex565(c.colRing)} colTrack=${formatHex565(c.colTrack)}`,
    `UI colOk=${formatHex565(c.colOk)} colWarn=${formatHex565(c.colWarn)} colErr=${formatHex565(c.colErr)}`,
    `UI colText=${formatHex565(c.colText)} colDim=${formatHex565(c.colDim)} colAccent=${formatHex565(c.colAccent)}`,
    `UI colHb=${formatHex565(c.colHb)} brightDay=${c.brightDay} brightNight=${c.brightNight} nightMode=${b(c.nightMode)}`,
    `UI nightAutoHb=${b(c.nightAutoHb)} showWidget=${b(c.showWidget)} widgetMode=${c.widgetMode} widgetX=${c.widgetX}`,
    `UI widgetY=${c.widgetY} szWidget=${c.szWidget} serviceIntHr=${c.serviceIntHr} bootLogo=${b(c.bootLogo)}`,
    `UI logAuto=${b(c.logAuto)} logHz=${c.logHz} themeId=${c.themeId} smoothAnim=${b(c.smoothAnim)}`,
    `UI fmtRpm=${encodeFmtStr(c.fmtRpm, 19)} fmtSpd=${encodeFmtStr(c.fmtSpd, 19)}`,
    `UI fmtGear=${encodeFmtStr(c.fmtGear, 15)} fmtWid=${encodeFmtStr(c.fmtWid, 19)} showGearLbl=${b(c.showGearLbl)} showWidLbl=${b(c.showWidLbl)}`,
  ]
}

/* Emit TH <id> commands for all customized themes (each line well under 160 chars). */
export function buildThemeLines(c: ClusterConfig): string[] {
  const lines: string[] = []
  const map = c.themeCustom ?? {}
  for (const id of [1, 2, 3, 4, 5, 6, 7] as CustomThemeId[]) {
    const ov = map[id]
    if (!ov || !ov.enabled) continue
    lines.push(
      `TH ${id} en=1 bg=${formatHex565(ov.bg)} surf=${formatHex565(ov.surface)} bdr=${formatHex565(ov.border)} ring=${formatHex565(ov.ring)} trk=${formatHex565(ov.track)} txt=${formatHex565(ov.text)} dim=${formatHex565(ov.dim)}`,
    )
    lines.push(
      `TH ${id} acc=${formatHex565(ov.accent)} ok=${formatHex565(ov.ok)} warn=${formatHex565(ov.warn)} err=${formatHex565(ov.err)} hb=${formatHex565(ov.hb)} r=${Math.max(0, Math.min(24, Math.round(ov.cardRadius)))}`,
    )
    const clO = (v?: number) => Math.max(-120, Math.min(120, Math.round(v ?? 0)))
    const clP = (v?: number) => Math.max(50, Math.min(160, Math.round(v || 100)))
    lines.push(
      `TH ${id} sx=${clO(ov.spdDx)} sy=${clO(ov.spdDy)} rx=${clO(ov.rpmDx)} ry=${clO(ov.rpmDy)} gx=${clO(ov.gearDx)} gy=${clO(ov.gearDy)} wx=${clO(ov.widDx)} wy=${clO(ov.widDy)} hx=${clO(ov.hbDx)} hy=${clO(ov.hbDy)} sp=${clP(ov.spdPct)} rp=${clP(ov.rpmPct)} gp=${clP(ov.gearPct)} wp=${clP(ov.widPct)}`,
    )
  }
  return lines
}

export function buildThemeResetLine(id: CustomThemeId): string {
  return `TH ${id} reset`
}

export function buildSetLine(p: PreviewState): string {
  return `SET S=${Math.round(p.prevSpd)} R=${Math.round(p.prevRpm)} G=${p.prevGear} HB=${p.prevHb ? 1 : 0}`
}

const KEY_MAP: Record<string, keyof ClusterConfig> = {
  rpmMax: 'rpmMax',
  rpmWarn: 'rpmWarn',
  rpmRed: 'rpmRed',
  rpmDiv: 'rpmDiv',
  rOut: 'rOut',
  thick: 'thick',
  start: 'start',
  sweep: 'sweep',
  gap: 'gap',
  step: 'step',
  rev: 'rev',
  sym: 'sym',
  outerRing: 'showOuterRing',
  ticks: 'ticks',
  showArc: 'showArc',
  showRpm: 'showRpm',
  showSpeed: 'showSpeed',
  showGear: 'showGear',
  showHb: 'showHb',
  fontId: 'fontId',
  szSpeed: 'szSpeed',
  szRpm: 'szRpm',
  szGear: 'szGear',
  szBoot: 'szBoot',
  spdX: 'spdX',
  spdY: 'spdY',
  rpmX: 'rpmX',
  rpmY: 'rpmY',
  gearX: 'gearX',
  gearY: 'gearY',
  hbCenter: 'hbCenter',
  hbSweep: 'hbSweep',
  hbROut: 'hbROut',
  hbThick: 'hbThick',
  bootAnim: 'bootAnim',
  bootShowVer: 'bootShowVer',
  bootHoldMs: 'bootHoldMs',
  bootStepMs: 'bootStepMs',
  cutOffEn: 'cutOffEn',
  rpmCutOff: 'rpmCutOff',
  cutOffMs: 'cutOffMs',
  showSpdArc: 'showSpdArc',
  spdMax: 'spdMax',
  spdWarn: 'spdWarn',
  spdRed: 'spdRed',
  spdDiv: 'spdDiv',
  spdROut: 'spdROut',
  spdThick: 'spdThick',
  spdStart: 'spdStart',
  spdSweep: 'spdSweep',
  spdGap: 'spdGap',
  spdStep: 'spdStep',
  spdRev: 'spdRev',
  spdSym: 'spdSym',
  spdTicks: 'spdTicks',
  spdMono: 'spdMono',
  spdColor: 'spdColor',
  rotation: 'rotation',
  wheelRadiusMm: 'wheelRadiusMm',
  spdPpr: 'spdPpr',
  rpmPpr: 'rpmPpr',
  colBg: 'colBg',
  colRing: 'colRing',
  colTrack: 'colTrack',
  colOk: 'colOk',
  colWarn: 'colWarn',
  colErr: 'colErr',
  colText: 'colText',
  colDim: 'colDim',
  colAccent: 'colAccent',
  colHb: 'colHb',
  brightDay: 'brightDay',
  brightNight: 'brightNight',
  nightMode: 'nightMode',
  nightAutoHb: 'nightAutoHb',
  showWidget: 'showWidget',
  widgetMode: 'widgetMode',
  widgetX: 'widgetX',
  widgetY: 'widgetY',
  szWidget: 'szWidget',
  serviceIntHr: 'serviceIntHr',
  bootLogo: 'bootLogo',
  logAuto: 'logAuto',
  logHz: 'logHz',
  themeId: 'themeId',
  smoothAnim: 'smoothAnim',
  fmtRpm: 'fmtRpm',
  fmtSpd: 'fmtSpd',
  fmtGear: 'fmtGear',
  fmtWid: 'fmtWid',
  showGearLbl: 'showGearLbl',
  showWidLbl: 'showWidLbl',
}

export function parseKvTokens(line: string): Record<string, string> {
  const out: Record<string, string> = {}
  const parts = line.trim().split(/\s+/)
  for (const part of parts) {
    const idx = part.indexOf('=')
    if (idx > 0) {
      out[part.slice(0, idx)] = part.slice(idx + 1)
    }
  }
  return out
}

export function parseUiDumpLines(lines: string[]): ClusterConfig {
  const res: Record<string, unknown> = { ...DEFAULTS, themeCustom: {} }
  const themeCustom: ThemeCustomMap = {}
  for (const line of lines) {
    if (line.startsWith('THK ')) {
      const rest = line.slice(4).trim()
      const sp = rest.indexOf(' ')
      if (sp <= 0) continue
      const id = Number(rest.slice(0, sp))
      if (!(id >= 1 && id <= 7)) continue
      const tid = id as CustomThemeId
      const kv = parseKvTokens(rest.slice(sp + 1))
      const cur: ThemeOverride = themeCustom[tid] ?? {
        enabled: true,
        bg: 0x0000,
        surface: 0x10a2,
        border: 0x3186,
        ring: 0x2104,
        track: 0x18c3,
        text: 0xffff,
        dim: 0x7bef,
        accent: 0x07ff,
        ok: 0x07e0,
        warn: 0xffe0,
        err: 0xf800,
        hb: 0xf800,
        cardRadius: 10,
      }
      const pHex = (s?: string) => (s && (s.startsWith('0x') || s.startsWith('0X')) ? parseInt(s, 16) & 0xffff : Number(s ?? 0) & 0xffff)
      if ('en' in kv) cur.enabled = kv.en === '1'
      if ('bg' in kv) cur.bg = pHex(kv.bg)
      if ('surf' in kv) cur.surface = pHex(kv.surf)
      if ('bdr' in kv) cur.border = pHex(kv.bdr)
      if ('ring' in kv) cur.ring = pHex(kv.ring)
      if ('trk' in kv) cur.track = pHex(kv.trk)
      if ('txt' in kv) cur.text = pHex(kv.txt)
      if ('dim' in kv) cur.dim = pHex(kv.dim)
      if ('acc' in kv) cur.accent = pHex(kv.acc)
      if ('ok' in kv) cur.ok = pHex(kv.ok)
      if ('warn' in kv) cur.warn = pHex(kv.warn)
      if ('err' in kv) cur.err = pHex(kv.err)
      if ('hb' in kv) cur.hb = pHex(kv.hb)
      if ('r' in kv) cur.cardRadius = Math.max(0, Math.min(24, Number(kv.r) || 0))
      const pOff = (s: string) => Math.max(-120, Math.min(120, Math.round(Number(s) || 0)))
      const pPct = (s: string) => {
        const n = Math.round(Number(s) || 0)
        return n === 0 ? 100 : Math.max(50, Math.min(160, n))
      }
      if ('sx' in kv) cur.spdDx = pOff(kv.sx)
      if ('sy' in kv) cur.spdDy = pOff(kv.sy)
      if ('rx' in kv) cur.rpmDx = pOff(kv.rx)
      if ('ry' in kv) cur.rpmDy = pOff(kv.ry)
      if ('gx' in kv) cur.gearDx = pOff(kv.gx)
      if ('gy' in kv) cur.gearDy = pOff(kv.gy)
      if ('wx' in kv) cur.widDx = pOff(kv.wx)
      if ('wy' in kv) cur.widDy = pOff(kv.wy)
      if ('hx' in kv) cur.hbDx = pOff(kv.hx)
      if ('hy' in kv) cur.hbDy = pOff(kv.hy)
      if ('sp' in kv) cur.spdPct = pPct(kv.sp)
      if ('rp' in kv) cur.rpmPct = pPct(kv.rp)
      if ('gp' in kv) cur.gearPct = pPct(kv.gp)
      if ('wp' in kv) cur.widPct = pPct(kv.wp)
      themeCustom[tid] = cur
      continue
    }
    const kv = parseKvTokens(line.replace(/^UIK\s+/, ''))
    for (const [k, raw] of Object.entries(kv)) {
      const target = KEY_MAP[k]
      if (!target) continue
      const defVal = DEFAULTS[target]
      if (typeof defVal === 'boolean') {
        res[target] = raw === '1' || raw.toLowerCase() === 'true'
      } else if (typeof defVal === 'string') {
        const maxLen = target === 'fmtGear' ? 15 : 19
        res[target] = decodeFmtStr(raw, maxLen)
      } else if (raw.startsWith('0x') || raw.startsWith('0X')) {
        res[target] = parseInt(raw, 16) & 0xffff
      } else {
        const n = Number(raw)
        if (Number.isFinite(n)) res[target] = n
      }
    }
  }
  res.themeCustom = themeCustom
  return res as unknown as ClusterConfig
}

export function parseDiagLine(line: string): DiagTelemetry | null {
  if (!line.startsWith('DIAG ')) return null
  const kv = parseKvTokens(line.slice(5))
  return {
    rpm: Number(kv.rpm ?? 0),
    rpmHz: Number(kv.rpmHz ?? 0),
    rpmP: Number(kv.rpmP ?? 0),
    spd: Number(kv.spd ?? 0),
    spdHz: Number(kv.spdHz ?? 0),
    spdP: Number(kv.spdP ?? 0),
    gMask: Number(kv.gMask ?? 0),
    gear: Number(kv.gear ?? -1),
    hb: kv.hb === '1',
    btn: Number(kv.btn ?? 0),
    bike: kv.bike === '1',
    usb: kv.usb === '1',
    scr: Number(kv.scr ?? 0),
    rec: kv.rec === '1',
    bl: Number(kv.bl ?? 100),
    updatedAt: Date.now(),
  }
}

export function parseStatsLine(line: string): BoardStats | null {
  if (!line.startsWith('STATS ')) return null
  const kv = parseKvTokens(line.slice(6))
  return {
    engSec: Number(kv.engSec ?? 0),
    svcInt: Number(kv.svcInt ?? 15),
    svcLast: Number(kv.svcLast ?? 0),
    svcRemSec: Number(kv.svcRemSec ?? 0),
    odoM: Number(kv.odoM ?? 0),
    tripAM: Number(kv.tripAM ?? 0),
    tripBM: Number(kv.tripBM ?? 0),
    rideSec: Number(kv.rideSec ?? 0),
    maxSpd: Number(kv.maxSpd ?? 0),
    maxRpm: Number(kv.maxRpm ?? 0),
    avgSpd: Number(kv.avgSpd ?? 0),
  }
}

export function parseLogStatusLine(line: string): BlackboxInfo | null {
  if (!line.startsWith('LOG rec=')) return null
  const kv = parseKvTokens(line.slice(4))
  return {
    rec: kv.rec === '1',
    file: kv.file && kv.file !== '-' ? kv.file : '',
    recs: Number(kv.recs ?? 0),
    files: Number(kv.files ?? 0),
    usedKB: Number(kv.usedKB ?? 0),
    freeKB: Number(kv.freeKB ?? 0),
  }
}

export function parseLogDumpRow(line: string): BlackboxRow | null {
  if (!line.startsWith('LOGD ')) return null
  const body = line.slice(5).trim()
  if (body.startsWith('ms,')) return null
  const p = body.split(',')
  if (p.length < 7) return null
  return {
    ms: Number(p[0]),
    rpm: Number(p[1]),
    spd: Number(p[2]),
    gear: Number(p[3]),
    hb: Number(p[4]),
    tripM: Number(p[5]),
    engSec: Number(p[6]),
  }
}

export interface CapturedFrame {
  width: number
  height: number
  rgba: Uint8ClampedArray
  bytesRx: number
  elapsedMs: number
}

/** Decode PackBits-style RGB565 RLE stream into RGBA8888 pixel buffer. */
export function decodeScrBandRle(
  bytes: Uint8Array,
  outRgba: Uint8ClampedArray,
  pixelOffset: number,
  maxPixels: number,
): number {
  let pos = 0
  let pxWritten = 0
  const writePx = (rgb565: number) => {
    if (pxWritten >= maxPixels) return
    const o = (pixelOffset + pxWritten) * 4
    const r = ((rgb565 >> 11) & 31)
    const g = ((rgb565 >> 5) & 63)
    const b = (rgb565 & 31)
    outRgba[o] = (r << 3) | (r >> 2)
    outRgba[o + 1] = (g << 2) | (g >> 4)
    outRgba[o + 2] = (b << 3) | (b >> 2)
    outRgba[o + 3] = 255
    pxWritten++
  }

  while (pos < bytes.length && pxWritten < maxPixels) {
    const hdr = bytes[pos++]
    if (hdr & 0x80) {
      const count = (hdr & 0x7f) + 1
      if (pos + 1 >= bytes.length) break
      const rgb565 = bytes[pos] | (bytes[pos + 1] << 8)
      pos += 2
      for (let k = 0; k < count; k++) writePx(rgb565)
    } else {
      const count = (hdr & 0x7f) + 1
      for (let k = 0; k < count && pos + 1 < bytes.length; k++) {
        const rgb565 = bytes[pos] | (bytes[pos + 1] << 8)
        pos += 2
        writePx(rgb565)
      }
    }
  }
  return pxWritten
}

function b64ToBytes(b64: string): Uint8Array {
  const bin = atob(b64)
  const out = new Uint8Array(bin.length)
  for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i)
  return out
}

export function decodeScrLines(lines: string[], elapsedMs = 0): CapturedFrame | null {
  let width = 0
  let height = 0
  let bandH = 40
  let rgba: Uint8ClampedArray | null = null
  let curBand = -1
  let curB64 = ''
  let bytesRx = 0

  const flushBand = () => {
    if (!rgba || curBand < 0 || !curB64) return
    const raw = b64ToBytes(curB64)
    bytesRx += raw.length
    const y0 = curBand * bandH
    const rows = Math.min(bandH, height - y0)
    if (rows > 0) {
      decodeScrBandRle(raw, rgba, y0 * width, rows * width)
    }
    curB64 = ''
  }

  for (const line of lines) {
    if (line.startsWith('SCR BEGIN ')) {
      const p = line.slice(10).trim().split(/\s+/)
      width = Number(p[0] ?? 0)
      height = Number(p[1] ?? 0)
      bandH = Number(p[2] ?? 40)
      if (width > 0 && height > 0 && width <= 400 && height <= 400) {
        rgba = new Uint8ClampedArray(width * height * 4)
      }
    } else if (line.startsWith('SCRB ')) {
      flushBand()
      curBand = Number(line.slice(5).trim())
    } else if (line.startsWith('SCRD ')) {
      curB64 += line.slice(5).trim()
    }
  }
  flushBand()
  if (!rgba || width <= 0 || height <= 0) return null
  return { width, height, rgba, bytesRx, elapsedMs }
}

type SerialPortLike = {
  open(opts: { baudRate: number }): Promise<void>
  close(): Promise<void>
  readable: ReadableStream<Uint8Array> | null
  writable: WritableStream<Uint8Array> | null
}

export interface SerialCallbacks {
  onLog: (s: string) => void
  onStatus: (connected: boolean, msg: string, bad?: boolean) => void
  onDiag?: (d: DiagTelemetry) => void
  onStats?: (s: BoardStats) => void
  onLogStatus?: (info: BlackboxInfo) => void
}

type LineCollector = {
  match: (line: string) => boolean
  end: (line: string) => boolean
  lines: string[]
  resolve: (lines: string[]) => void
  reject: (err: Error) => void
  timer: number
}

export class EnduroSerial {
  private port: SerialPortLike | null = null
  private reader: ReadableStreamDefaultReader<Uint8Array> | null = null
  private writer: WritableStreamDefaultWriter<Uint8Array> | null = null
  private enc = new TextEncoder()
  private dec = new TextDecoder()
  private lineBuf = ''
  private cb: SerialCallbacks
  private collector: LineCollector | null = null
  private boardCustomThemes = new Set<CustomThemeId>()

  constructor(cb: SerialCallbacks) {
    this.cb = cb
  }

  get isConnected(): boolean {
    return this.writer !== null
  }

  async connect(): Promise<boolean> {
    const nav = navigator as unknown as { serial?: { requestPort(): Promise<SerialPortLike> } }
    if (!nav.serial) {
      this.cb.onStatus(false, 'Нужен Chrome или Edge с поддержкой Web Serial.', true)
      return false
    }
    try {
      this.port = await nav.serial.requestPort()
      await this.port.open({ baudRate: 115200 })
      this.writer = this.port.writable?.getWriter() ?? null
      this.reader = this.port.readable?.getReader() ?? null
      this.lineBuf = ''
      this.cb.onStatus(true, 'Подключено · 115200 бод')
      this.readLoop()
      return true
    } catch (err) {
      const msg = err instanceof Error ? err.message : String(err)
      this.cb.onStatus(false, `Ошибка подключения: ${msg}`, true)
      return false
    }
  }

  async disconnect(): Promise<void> {
    if (this.collector) {
      window.clearTimeout(this.collector.timer)
      this.collector.reject(new Error('Отключено'))
      this.collector = null
    }
    try {
      if (this.reader) {
        await this.reader.cancel()
        this.reader.releaseLock()
      }
    } catch {
      /* ignore */
    }
    try {
      if (this.writer) {
        this.writer.releaseLock()
      }
    } catch {
      /* ignore */
    }
    try {
      if (this.port) await this.port.close()
    } catch {
      /* ignore */
    }
    this.reader = null
    this.writer = null
    this.port = null
    this.boardCustomThemes.clear()
    this.cb.onStatus(false, 'Отключено')
  }

  private handleLine(raw: string) {
    const line = raw.trim()
    if (!line) return

    const diag = parseDiagLine(line)
    if (diag) this.cb.onDiag?.(diag)

    const stats = parseStatsLine(line)
    if (stats) this.cb.onStats?.(stats)

    const logSt = parseLogStatusLine(line)
    if (logSt) this.cb.onLogStatus?.(logSt)

    if (this.collector) {
      if (this.collector.end(line)) {
        const c = this.collector
        this.collector = null
        window.clearTimeout(c.timer)
        c.resolve(c.lines)
      } else if (this.collector.match(line)) {
        this.collector.lines.push(line)
      }
    }
  }

  private async readLoop(): Promise<void> {
    try {
      while (this.port && this.reader) {
        const { value, done } = await this.reader.read()
        if (done) break
        if (value) {
          const text = this.dec.decode(value)
          this.lineBuf += text
          const lines = this.lineBuf.split(/\r?\n/)
          this.lineBuf = lines.pop() ?? ''
          let logChunk = ''
          for (const l of lines) {
            if (!l.startsWith('SCRD ') && !l.startsWith('SCRB ')) {
              logChunk += l + '\n'
            }
            this.handleLine(l)
          }
          if (logChunk) {
            this.cb.onLog(logChunk)
          }
        }
      }
    } catch (err) {
      const e = err as { name?: string; message?: string }
      if (e?.name !== 'AbortError') {
        this.cb.onStatus(false, `Связь прервана: ${e?.message ?? String(err)}`, true)
      }
    }
  }

  async send(text: string, silent = false): Promise<void> {
    if (!this.writer) return
    const payload = text.endsWith('\n') ? text : text + '\n'
    await this.writer.write(this.enc.encode(payload))
    if (!silent) {
      this.cb.onLog(`> ${text.trim()}\n`)
    }
  }

  private collectCommand(
    cmd: string,
    match: (line: string) => boolean,
    end: (line: string) => boolean,
    timeoutMs = 3000,
    silent = false,
  ): Promise<string[]> {
    return new Promise((resolve, reject) => {
      if (!this.writer) {
        reject(new Error('Нет подключения'))
        return
      }
      if (this.collector) {
        window.clearTimeout(this.collector.timer)
        this.collector.reject(new Error('Прервано новым запросом'))
      }
      const timer = window.setTimeout(() => {
        if (this.collector) {
          this.collector = null
          reject(new Error(`Таймаут ответа на ${cmd}`))
        }
      }, timeoutMs)
      this.collector = { match, end, lines: [], resolve, reject, timer }
      this.send(cmd, silent).catch((err) => {
        if (this.collector) {
          window.clearTimeout(this.collector.timer)
          this.collector = null
        }
        reject(err instanceof Error ? err : new Error(String(err)))
      })
    })
  }

  get isBusy(): boolean {
    return this.collector !== null
  }

  async captureScreen(scale: 1 | 2 = 2): Promise<CapturedFrame> {
    const t0 = performance.now()
    const cmd = scale === 2 ? 'SCRSHOT 2' : 'SCRSHOT'
    const lines = await this.collectCommand(
      cmd,
      (l) => l.startsWith('SCR BEGIN ') || l.startsWith('SCRB ') || l.startsWith('SCRD '),
      (l) => l === 'SCR END' || l.startsWith('SCR ERR') || l === 'ERR',
      4500,
      true,
    )
    const elapsedMs = Math.round(performance.now() - t0)
    const frame = decodeScrLines(lines, elapsedMs)
    if (!frame) {
      throw new Error('Плата не вернула кадр SCRSHOT (обнови прошивку)')
    }
    return frame
  }

  async pullConfig(): Promise<ClusterConfig> {
    const lines = await this.collectCommand(
      'UI DUMP',
      (l) => l.startsWith('UIK ') || l.startsWith('THK '),
      (l) => l === 'UI END',
      3500,
    )
    const parsed = parseUiDumpLines(lines)
    this.boardCustomThemes.clear()
    for (const id of [1, 2, 3, 4, 5, 6, 7] as CustomThemeId[]) {
      if (parsed.themeCustom?.[id]?.enabled) {
        this.boardCustomThemes.add(id)
      }
    }
    return parsed
  }

  async listLogs(): Promise<BlackboxFile[]> {
    const lines = await this.collectCommand(
      'LOG LIST',
      (l) => l.startsWith('LOGF '),
      (l) => l === 'LOG END',
      3500,
    )
    return lines
      .map((l) => {
        const p = l.split(/\s+/)
        return { name: p[1] ?? '', bytes: Number(p[2] ?? 0) }
      })
      .filter((f) => f.name.length > 0)
      .sort((a, b) => b.name.localeCompare(a.name))
  }

  async dumpLog(filename: string): Promise<BlackboxRow[]> {
    const lines = await this.collectCommand(
      `LOG DUMP ${filename}`,
      (l) => l.startsWith('LOGD '),
      (l) => l === 'LOG END' || l === 'ERR',
      15000,
    )
    const rows: BlackboxRow[] = []
    for (const l of lines) {
      const r = parseLogDumpRow(l)
      if (r) rows.push(r)
    }
    return rows
  }

  async uploadLogo(
    w: number,
    h: number,
    color565: number,
    bytes: Uint8Array,
    onProgress?: (pct: number) => void,
  ): Promise<void> {
    await this.send(`LOGO BEGIN ${w} ${h} ${formatHex565(color565)}`)
    const chunkSize = 48 /* 96 hex chars + prefix < 160 */
    for (let i = 0; i < bytes.length; i += chunkSize) {
      const slice = bytes.subarray(i, Math.min(bytes.length, i + chunkSize))
      let hex = ''
      for (let j = 0; j < slice.length; j++) {
        hex += slice[j].toString(16).padStart(2, '0').toUpperCase()
      }
      await this.send(`LOGO DATA ${hex}`)
      onProgress?.(Math.min(99, Math.round(((i + slice.length) / bytes.length) * 100)))
      await new Promise((r) => setTimeout(r, 6))
    }
    await this.send('LOGO END')
    onProgress?.(100)
  }

  async uploadLogoJpg(
    w: number,
    h: number,
    bytes: Uint8Array,
    onProgress?: (pct: number) => void,
  ): Promise<void> {
    await this.send(`LOGO JPG ${bytes.length} ${w} ${h}`)
    const chunkSize = 90 /* 90 bytes -> 120 base64 chars + 'LOGO B64 ' (9) = 129 < 160 */
    for (let i = 0; i < bytes.length; i += chunkSize) {
      const slice = bytes.subarray(i, Math.min(bytes.length, i + chunkSize))
      let bin = ''
      for (let j = 0; j < slice.length; j++) {
        bin += String.fromCharCode(slice[j])
      }
      await this.send(`LOGO B64 ${btoa(bin)}`)
      onProgress?.(Math.min(99, Math.round(((i + slice.length) / bytes.length) * 100)))
      await new Promise((r) => setTimeout(r, 4))
    }
    await this.send('LOGO END')
    onProgress?.(100)
  }

  async pushAll(c: ClusterConfig, p: PreviewState, sendSet: boolean): Promise<void> {
    for (const line of buildUiLines(c)) {
      await this.send(line)
    }
    for (const id of [1, 2, 3, 4, 5, 6, 7] as CustomThemeId[]) {
      const enabled = Boolean(c.themeCustom?.[id]?.enabled)
      if (!enabled && this.boardCustomThemes.has(id)) {
        await this.send(buildThemeResetLine(id))
        this.boardCustomThemes.delete(id)
      } else if (enabled) {
        this.boardCustomThemes.add(id)
      }
    }
    for (const line of buildThemeLines(c)) {
      await this.send(line)
    }
    if (sendSet) {
      await this.send(buildSetLine(p))
    }
  }

  async saveEeprom(c: ClusterConfig, p: PreviewState, sendSet: boolean): Promise<void> {
    await this.pushAll(c, p, sendSet)
    await this.send('UI SAVE')
  }
}
