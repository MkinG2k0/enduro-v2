import { ClusterConfig, PreviewState, formatHex565 } from './types'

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
    `UI colHb=${formatHex565(c.colHb)}`,
  ]
}

export function buildSetLine(p: PreviewState): string {
  return `SET S=${Math.round(p.prevSpd)} R=${Math.round(p.prevRpm)} G=${p.prevGear} HB=${p.prevHb ? 1 : 0}`
}

type SerialPortLike = {
  open(opts: { baudRate: number }): Promise<void>
  close(): Promise<void>
  readable: ReadableStream<Uint8Array> | null
  writable: WritableStream<Uint8Array> | null
}

export class EnduroSerial {
  private port: SerialPortLike | null = null
  private reader: ReadableStreamDefaultReader<Uint8Array> | null = null
  private writer: WritableStreamDefaultWriter<Uint8Array> | null = null
  private enc = new TextEncoder()
  private dec = new TextDecoder()
  private onLog: (s: string) => void
  private onStatus: (connected: boolean, msg: string, bad?: boolean) => void

  constructor(
    onLog: (s: string) => void,
    onStatus: (connected: boolean, msg: string, bad?: boolean) => void,
  ) {
    this.onLog = onLog
    this.onStatus = onStatus
  }

  get isConnected(): boolean {
    return this.writer !== null
  }

  async connect(): Promise<boolean> {
    const nav = navigator as unknown as { serial?: { requestPort(): Promise<SerialPortLike> } }
    if (!nav.serial) {
      this.onStatus(false, 'Нужен Chrome или Edge с поддержкой Web Serial.', true)
      return false
    }
    try {
      this.port = await nav.serial.requestPort()
      await this.port.open({ baudRate: 115200 })
      this.writer = this.port.writable?.getWriter() ?? null
      this.reader = this.port.readable?.getReader() ?? null
      this.onStatus(true, 'Подключено · 115200 baud')
      this.readLoop()
      return true
    } catch (err) {
      const msg = err instanceof Error ? err.message : String(err)
      this.onStatus(false, `Ошибка подключения: ${msg}`, true)
      return false
    }
  }

  async disconnect(): Promise<void> {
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
    this.onStatus(false, 'Отключено')
  }

  private async readLoop(): Promise<void> {
    try {
      while (this.port && this.reader) {
        const { value, done } = await this.reader.read()
        if (done) break
        if (value) this.onLog(this.dec.decode(value))
      }
    } catch (err) {
      const e = err as { name?: string; message?: string }
      if (e?.name !== 'AbortError') {
        this.onStatus(false, `Связь прервана: ${e?.message ?? String(err)}`, true)
      }
    }
  }

  async send(text: string): Promise<void> {
    if (!this.writer) return
    const payload = text.endsWith('\n') ? text : text + '\n'
    await this.writer.write(this.enc.encode(payload))
    this.onLog(`> ${text.trim()}\n`)
  }

  async pushAll(c: ClusterConfig, p: PreviewState, sendSet: boolean): Promise<void> {
    for (const line of buildUiLines(c)) {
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
