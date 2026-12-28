import {
  BoardStats,
  ClusterConfig,
  DEFAULT_STATS,
  DiagTelemetry,
  FONT_OPTIONS,
  PreviewScreen,
  PreviewState,
  SelectionId,
  UI_CX,
  UI_CY,
  UI_RING_R,
  UI_SIZE,
  formatUiTemplate,
  rgb565ToHex,
} from './types'
import {
  ThemeAnimState,
  getThemeBoxes,
  getThemeStyle,
  renderThemedDiagScreen,
  renderThemedMain,
  renderThemedTripScreen,
} from './renderThemes'

export interface LayerBox {
  id: SelectionId
  x: number
  y: number
  w: number
  h: number
  cx: number
  cy: number
  draggable: boolean
  resizable: boolean
}

export interface RenderResult {
  boxes: Partial<Record<SelectionId, LayerBox>>
}

interface ArcSpec {
  valueMax: number
  valueWarn: number
  valueRed: number
  valueDiv: number
  rOut: number
  thick: number
  startDeg: number
  sweepDeg: number
  gapDeg: number
  stepDeg: number
  showTicks: boolean
  reverse: boolean
  symmetric: boolean
  mono: boolean
  monoColor: string
}

function getFont(id: number) {
  return FONT_OPTIONS[id] ?? FONT_OPTIONS[4]
}

function measureScaledText(
  ctx: CanvasRenderingContext2D,
  text: string,
  fontId: number,
  size: number,
): { w: number; h: number; px: number; fontCss: string } {
  const f = getFont(fontId)
  const s = Math.max(0.25, size)
  if (f.pixel) {
    const px = f.base * s
    const fontCss = `${f.weight} ${f.base}px ${f.family}`
    ctx.font = fontCss
    const tw = Math.max(1, ctx.measureText(text).width + 2)
    const th = f.base + 3
    return { w: tw * s, h: th * s, px, fontCss }
  }
  const px = Math.max(10, f.base * s * 1.15)
  const fontCss = `${f.weight} ${px}px ${f.family}`
  ctx.font = fontCss
  const m = ctx.measureText(text)
  const w = Math.max(10, m.width)
  const h = Math.max(12, px * 0.92)
  return { w, h, px, fontCss }
}

function drawTextAnchored(
  ctx: CanvasRenderingContext2D,
  text: string,
  anchorX: number,
  anchorY: number,
  fontId: number,
  size: number,
  color: string,
  vCenter: boolean,
): LayerBox {
  const f = getFont(fontId)
  const s = Math.max(0.25, size)
  ctx.save()

  if (f.pixel) {
    const cell = f.base
    const off = document.createElement('canvas')
    const octx = off.getContext('2d')!
    octx.font = `${f.weight} ${cell}px ${f.family}`
    const tw = Math.max(1, Math.ceil(octx.measureText(text).width) + 2)
    const th = cell + 4
    off.width = tw
    off.height = th
    octx.font = `${f.weight} ${cell}px ${f.family}`
    octx.fillStyle = color
    octx.textBaseline = 'top'
    octx.textAlign = 'center'
    octx.fillText(text, tw / 2, 1)

    const dw = tw * s
    const dh = th * s
    const x = anchorX - dw / 2
    const y = vCenter ? anchorY - dh / 2 : anchorY
    ctx.imageSmoothingEnabled = false
    ctx.drawImage(off, x, y, dw, dh)
    ctx.restore()
    return {
      id: 'speed',
      x,
      y,
      w: dw,
      h: dh,
      cx: anchorX,
      cy: vCenter ? anchorY : anchorY + dh / 2,
      draggable: true,
      resizable: true,
    }
  }

  const { w, h, fontCss } = measureScaledText(ctx, text, fontId, s)
  ctx.font = fontCss
  ctx.fillStyle = color
  ctx.textAlign = 'center'
  ctx.textBaseline = vCenter ? 'middle' : 'top'
  ctx.fillText(text, anchorX, anchorY)
  ctx.restore()

  const x = anchorX - w / 2
  const y = vCenter ? anchorY - h / 2 : anchorY
  return {
    id: 'speed',
    x,
    y,
    w,
    h,
    cx: anchorX,
    cy: vCenter ? anchorY : anchorY + h / 2,
    draggable: true,
    resizable: true,
  }
}

function drawArcSpan(
  ctx: CanvasRenderingContext2D,
  rOut: number,
  rIn: number,
  degStart: number,
  degEnd: number,
  color: string,
) {
  if (rOut <= rIn || degEnd >= degStart) return
  const a0 = (degStart * Math.PI) / 180
  const a1 = (degEnd * Math.PI) / 180
  const steps = Math.max(4, Math.ceil(Math.abs(degStart - degEnd) / 2))
  ctx.beginPath()
  for (let i = 0; i <= steps; i++) {
    const t = i / steps
    const a = a0 + (a1 - a0) * t
    const x = UI_CX + Math.cos(a) * rOut
    const y = UI_CY - Math.sin(a) * rOut
    if (i === 0) ctx.moveTo(x, y)
    else ctx.lineTo(x, y)
  }
  for (let i = steps; i >= 0; i--) {
    const t = i / steps
    const a = a0 + (a1 - a0) * t
    ctx.lineTo(UI_CX + Math.cos(a) * rIn, UI_CY - Math.sin(a) * rIn)
  }
  ctx.closePath()
  ctx.fillStyle = color
  ctx.fill()
}

function drawGaugeArc(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  s: ArcSpec,
  value: number,
  cutBright?: boolean,
) {
  const div = Math.max(1, s.valueDiv)
  const kc = Math.max(1, Math.min(255, Math.floor(s.valueMax / div)))
  const gap = s.showTicks && s.gapDeg > 0 ? s.gapDeg : 0
  const secSweep = Math.max(0.5, (s.sweepDeg - (kc - 1) * gap) / kc)
  const step = Math.max(0.25, s.stepDeg)
  const secSteps = Math.max(1, Math.round(secSweep / step))
  const totalW = kc * secSteps
  const filled =
    value <= 0
      ? 0
      : value >= s.valueMax
        ? totalW
        : Math.floor((value * totalW) / s.valueMax)

  let lit0 = 0
  let lit1 = filled
  if (filled >= totalW) {
    lit0 = 0
    lit1 = totalW
  } else if (s.symmetric) {
    lit0 = Math.floor((totalW - filled) / 2)
    lit1 = lit0 + filled
  } else if (s.reverse) {
    lit0 = totalW - filled
    lit1 = totalW
  }

  const colOk = rgb565ToHex(c.colOk)
  const colWarn = rgb565ToHex(c.colWarn)
  const colErr = rgb565ToHex(c.colErr)
  const colTrack = rgb565ToHex(c.colTrack)
  const colBg = rgb565ToHex(c.colBg)
  const colText = rgb565ToHex(c.colText)

  const colorForSec = (k: number) => {
    if (s.mono) return s.monoColor
    let mark: number
    if (s.symmetric) {
      if (kc <= 1) mark = s.valueMax
      else {
        const center = 0.5 * (kc - 1)
        const dist = Math.abs(k - center)
        mark = Math.round((dist / (center || 1)) * s.valueMax)
      }
    } else {
      mark = (k + 1) * div
    }
    if (mark >= s.valueRed) return colErr
    if (mark >= s.valueWarn) return colWarn
    return colOk
  }

  const rIn = Math.max(1, s.rOut - s.thick)

  for (let k = 0; k < kc; k++) {
    const w0 = k * secSteps
    const w1 = w0 + secSteps
    const deg0 = s.startDeg - k * (secSweep + gap)
    const secCol = cutBright !== undefined ? (cutBright ? colText : colErr) : colorForSec(k)

    if (lit1 <= w0 || lit0 >= w1) {
      drawArcSpan(ctx, s.rOut, rIn, deg0, deg0 - secSweep, colTrack)
      continue
    }
    if (lit0 <= w0 && lit1 >= w1) {
      drawArcSpan(ctx, s.rOut, rIn, deg0, deg0 - secSweep, secCol)
      continue
    }
    const o0 = Math.max(lit0, w0)
    const o1 = Math.min(lit1, w1)
    const d0 = deg0 - ((o0 - w0) / secSteps) * secSweep
    const d1 = deg0 - ((o1 - w0) / secSteps) * secSweep
    if (o0 > w0) drawArcSpan(ctx, s.rOut, rIn, deg0, d0, colTrack)
    if (o1 > o0) drawArcSpan(ctx, s.rOut, rIn, d0, d1, secCol)
    if (w1 > o1) drawArcSpan(ctx, s.rOut, rIn, d1, deg0 - secSweep, colTrack)
  }

  if (s.showTicks) {
    ctx.save()
    ctx.strokeStyle = colBg
    ctx.lineWidth = 2
    for (let k = 0; k <= kc; k++) {
      const deg = s.startDeg - k * (secSweep + gap)
      const rad = (deg * Math.PI) / 180
      ctx.beginPath()
      ctx.moveTo(UI_CX + Math.cos(rad) * rIn, UI_CY - Math.sin(rad) * rIn)
      ctx.lineTo(UI_CX + Math.cos(rad) * (s.rOut + 5), UI_CY - Math.sin(rad) * (s.rOut + 5))
      ctx.stroke()
    }
    ctx.restore()
  }
}

function arcBox(rOut: number, id: SelectionId): LayerBox {
  const r = Math.max(20, Math.min(180, rOut))
  return {
    id,
    x: UI_CX - r,
    y: UI_CY - r,
    w: r * 2,
    h: r * 2,
    cx: UI_CX,
    cy: UI_CY,
    draggable: false,
    resizable: false,
  }
}

export function formatWidgetPreview(mode: number, st: BoardStats, c: ClusterConfig): { text: string; color: string } {
  const svcDue = st.svcRemSec <= 0
  switch (mode) {
    case 0: {
      const t = Math.floor(st.engSec / 360)
      return { text: `${Math.floor(t / 10)}.${t % 10} H`, color: rgb565ToHex(svcDue ? c.colWarn : c.colDim) }
    }
    case 1: {
      const hm = Math.floor(st.tripAM / 100)
      return { text: `A ${Math.floor(hm / 10)}.${hm % 10}`, color: rgb565ToHex(c.colAccent) }
    }
    case 2: {
      const hm = Math.floor(st.tripBM / 100)
      return { text: `B ${Math.floor(hm / 10)}.${hm % 10}`, color: rgb565ToHex(c.colAccent) }
    }
    case 3:
      return { text: `ODO ${Math.floor(st.odoM / 1000)}`, color: rgb565ToHex(c.colDim) }
    case 4:
      return { text: `MAX ${st.maxSpd}`, color: rgb565ToHex(c.colWarn) }
    case 5: {
      const mins = Math.floor(st.rideSec / 60)
      const hh = String(Math.floor(mins / 60)).padStart(2, '0')
      const mm = String(mins % 60).padStart(2, '0')
      return { text: `${hh}:${mm}`, color: rgb565ToHex(c.colDim) }
    }
    case 6:
    default: {
      if (svcDue) return { text: 'SVC DUE!', color: rgb565ToHex(c.colErr) }
      const remT = Math.floor(st.svcRemSec / 360)
      return {
        text: `SVC ${Math.floor(remT / 10)}.${remT % 10}h`,
        color: rgb565ToHex(remT <= 20 ? c.colWarn : c.colOk),
      }
    }
  }
}

function renderTripScreen(ctx: CanvasRenderingContext2D, c: ClusterConfig, st: BoardStats) {
  ctx.strokeStyle = rgb565ToHex(c.colRing)
  ctx.lineWidth = 2
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
  ctx.stroke()

  ctx.font = '600 20px system-ui, sans-serif'
  ctx.fillStyle = rgb565ToHex(c.colAccent)
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText('TRIP', UI_CX, 44)

  ctx.strokeStyle = rgb565ToHex(c.colTrack)
  ctx.beginPath()
  ctx.moveTo(72, 64)
  ctx.lineTo(288, 64)
  ctx.stroke()

  const hT = Math.floor(st.engSec / 360)
  const svcT = Math.max(0, Math.floor(st.svcRemSec / 360))
  const ta = Math.floor(st.tripAM / 100)
  const tb = Math.floor(st.tripBM / 100)
  const mins = Math.floor(st.rideSec / 60)

  const rows: [string, string, string][] = [
    ['HOURS', `${Math.floor(hT / 10)}.${hT % 10} h`, rgb565ToHex(c.colText)],
    ['SERVICE', st.svcRemSec <= 0 ? 'DUE!' : `${Math.floor(svcT / 10)}.${svcT % 10} h`, rgb565ToHex(st.svcRemSec <= 0 ? c.colErr : c.colOk)],
    ['ODO', `${Math.floor(st.odoM / 1000)} km`, rgb565ToHex(c.colText)],
    ['TRIP A', `${Math.floor(ta / 10)}.${ta % 10} km`, rgb565ToHex(c.colAccent)],
    ['TRIP B', `${Math.floor(tb / 10)}.${tb % 10} km`, rgb565ToHex(c.colAccent)],
    ['MAX S/R', `${st.maxSpd} / ${st.maxRpm}`, rgb565ToHex(c.colWarn)],
    ['TIME/AVG', `${String(Math.floor(mins / 60)).padStart(2, '0')}:${String(mins % 60).padStart(2, '0')}  ${st.avgSpd}`, rgb565ToHex(c.colDim)],
  ]

  rows.forEach(([lbl, val, col], idx) => {
    const y = 88 + idx * 30
    ctx.font = '500 13px system-ui, sans-serif'
    ctx.fillStyle = rgb565ToHex(c.colDim)
    ctx.textAlign = 'left'
    ctx.fillText(lbl, 60, y)
    ctx.font = '600 16px system-ui, sans-serif'
    ctx.fillStyle = col
    ctx.textAlign = 'right'
    ctx.fillText(val, 300, y)
  })

  ctx.font = '10px ui-monospace, monospace'
  ctx.fillStyle = rgb565ToHex(c.colDim)
  ctx.textAlign = 'center'
  ctx.fillText('B1:SCREEN   B2 HOLD:RESET', UI_CX, 326)
}

function renderDiagScreen(ctx: CanvasRenderingContext2D, c: ClusterConfig, p: PreviewState, diag: DiagTelemetry | null) {
  ctx.strokeStyle = rgb565ToHex(c.colRing)
  ctx.lineWidth = 2
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, UI_RING_R, 0, Math.PI * 2)
  ctx.stroke()

  ctx.font = '600 20px system-ui, sans-serif'
  ctx.fillStyle = rgb565ToHex(c.colWarn)
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText('DIAG', UI_CX, 44)

  const rpm = diag ? diag.rpm : p.prevRpm
  const rpmHz = diag ? diag.rpmHz : (p.prevRpm * c.rpmPpr) / 60
  const spd = diag ? diag.spd : p.prevSpd
  const spdHz = diag ? diag.spdHz : (p.prevSpd * c.spdPpr) / (3.6 * 2 * Math.PI * (c.wheelRadiusMm / 1000))
  const gMask = diag ? diag.gMask : (p.prevGear >= 0 ? 1 << p.prevGear : 0)

  const rows: [number, string, string, string][] = [
    [88, 'RPM GP0', `${rpm}  ${rpmHz.toFixed(1)}Hz`, rgb565ToHex(c.colOk)],
    [118, 'SPD GP1', `${spd}  ${spdHz.toFixed(1)}Hz`, rgb565ToHex(c.colOk)],
    [148, 'PULSES', `R:${diag?.rpmP ?? 0} S:${diag?.spdP ?? 0}`, rgb565ToHex(c.colText)],
    [224, 'IN GP9-11', `HB:${(diag ? diag.hb : p.prevHb) ? 1 : 0} B1:${diag ? diag.btn & 1 : 0} B2:${diag ? (diag.btn >> 1) & 1 : 0}`, rgb565ToHex(c.colHb)],
    [254, 'SOURCE', `${diag?.bike ? 'BIKE' : '-'} ${diag?.usb ? 'USB' : 'SIM'}`, rgb565ToHex(c.colAccent)],
    [284, 'FLASH', `${diag?.rec ? 'REC' : 'IDLE'} 8MB FS`, rgb565ToHex(diag?.rec ? c.colErr : c.colDim)],
  ]

  for (const [y, lbl, val, col] of rows) {
    ctx.font = '500 13px system-ui, sans-serif'
    ctx.fillStyle = rgb565ToHex(c.colDim)
    ctx.textAlign = 'left'
    ctx.fillText(lbl, 60, y)
    ctx.font = '600 15px ui-monospace, monospace'
    ctx.fillStyle = col
    ctx.textAlign = 'right'
    ctx.fillText(val, 300, y)
  }

  /* Gear pills N 1..6 */
  const labels = ['N', '1', '2', '3', '4', '5', '6']
  const pillW = 32
  const gap = 4
  const startX = UI_CX - (7 * pillW + 6 * gap) / 2
  labels.forEach((lbl, i) => {
    const active = ((gMask >> i) & 1) !== 0
    const px = startX + i * (pillW + gap)
    ctx.fillStyle = active ? rgb565ToHex(i === 0 ? c.colAccent : c.colOk) : rgb565ToHex(c.colTrack)
    ctx.beginPath()
    ctx.roundRect(px, 172, pillW, 28, 5)
    ctx.fill()
    ctx.font = '700 14px system-ui, sans-serif'
    ctx.fillStyle = active ? rgb565ToHex(c.colBg) : rgb565ToHex(c.colDim)
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(lbl, px + pillW / 2, 186)
  })

  ctx.font = '10px ui-monospace, monospace'
  ctx.fillStyle = rgb565ToHex(c.colDim)
  ctx.textAlign = 'center'
  ctx.fillText('B1:SCREEN   B2:REC TOGGLE', UI_CX, 326)
}

export function renderCluster(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  cutBright: boolean,
  screen: PreviewScreen = 0,
  stats: BoardStats = DEFAULT_STATS,
  diag: DiagTelemetry | null = null,
  anim?: ThemeAnimState,
): RenderResult {
  const boxes: Partial<Record<SelectionId, LayerBox>> = {}
  const colBg = c.themeId === 0 ? rgb565ToHex(c.colBg) : getThemeStyle(c.themeId, c).bg
  const nightActive = c.nightMode || (c.nightAutoHb && p.prevHb)

  ctx.clearRect(0, 0, UI_SIZE, UI_SIZE)
  ctx.save()
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, UI_SIZE / 2, 0, Math.PI * 2)
  ctx.clip()

  ctx.fillStyle = colBg
  ctx.fillRect(0, 0, UI_SIZE, UI_SIZE)

  if (c.themeId !== 0) {
    const a: ThemeAnimState = anim ?? {
      rpm: p.prevRpm,
      spd: p.prevSpd,
      gearAnim: 0,
      timeSec: 0,
    }
    if (screen === 1) {
      renderThemedTripScreen(ctx, c, stats, nightActive)
    } else if (screen === 2) {
      renderThemedDiagScreen(ctx, c, p, diag)
    } else {
      renderThemedMain(ctx, c, p, stats, a, cutBright)
      Object.assign(boxes, getThemeBoxes(c.themeId, c))
    }
  } else if (screen === 1) {
    renderTripScreen(ctx, c, stats)
  } else if (screen === 2) {
    renderDiagScreen(ctx, c, p, diag)
  } else {
    /* Outer ring */
    if (c.showOuterRing) {
      ctx.save()
      ctx.strokeStyle = rgb565ToHex(c.colRing)
      ctx.lineWidth = 2
      ctx.beginPath()
      ctx.arc(UI_CX, UI_CY, UI_RING_R - 0.5, 0, Math.PI * 2)
      ctx.stroke()
      ctx.restore()
      boxes.outerRing = arcBox(UI_RING_R, 'outerRing')
    }

    /* RPM arc */
    if (c.showArc) {
      const cutOn = c.cutOffEn && c.rpmCutOff > 0 && p.prevRpm >= c.rpmCutOff
      const rpmQ = Math.floor(p.prevRpm / 100) * 100
      drawGaugeArc(
        ctx,
        c,
        {
          valueMax: c.rpmMax,
          valueWarn: c.rpmWarn,
          valueRed: c.rpmRed,
          valueDiv: c.rpmDiv,
          rOut: c.rOut,
          thick: c.thick,
          startDeg: c.start,
          sweepDeg: c.sweep,
          gapDeg: c.gap,
          stepDeg: c.step,
          showTicks: c.ticks,
          reverse: c.rev,
          symmetric: c.sym,
          mono: false,
          monoColor: rgb565ToHex(c.colOk),
        },
        rpmQ,
        cutOn ? cutBright : undefined,
      )
      boxes.rpmArc = arcBox(c.rOut, 'rpmArc')
    }

    /* Speed arc */
    if (c.showSpdArc) {
      drawGaugeArc(
        ctx,
        c,
        {
          valueMax: c.spdMax,
          valueWarn: c.spdWarn,
          valueRed: c.spdRed,
          valueDiv: c.spdDiv,
          rOut: c.spdROut,
          thick: c.spdThick,
          startDeg: c.spdStart,
          sweepDeg: c.spdSweep,
          gapDeg: c.spdGap,
          stepDeg: c.spdStep,
          showTicks: c.spdTicks,
          reverse: c.spdRev,
          symmetric: c.spdSym,
          mono: c.spdMono,
          monoColor: rgb565ToHex(c.spdColor),
        },
        p.prevSpd,
      )
      boxes.spdArc = arcBox(c.spdROut, 'spdArc')
    }

    /* High beam concentric arc */
    if (c.showHb) {
      const half = c.hbSweep * 0.5
      const rOut = Math.max(c.hbThick + 1, c.hbROut)
      const rIn = Math.max(1, rOut - c.hbThick)
      drawArcSpan(
        ctx,
        rOut,
        rIn,
        c.hbCenter + half,
        c.hbCenter - half,
        p.prevHb ? rgb565ToHex(c.colHb) : rgb565ToHex(c.colTrack),
      )
      const rad0 = ((c.hbCenter + half) * Math.PI) / 180
      const rad1 = ((c.hbCenter - half) * Math.PI) / 180
      const radMid = (c.hbCenter * Math.PI) / 180
      const pts = [
        [UI_CX + Math.cos(rad0) * rOut, UI_CY - Math.sin(rad0) * rOut],
        [UI_CX + Math.cos(rad1) * rOut, UI_CY - Math.sin(rad1) * rOut],
        [UI_CX + Math.cos(rad0) * rIn, UI_CY - Math.sin(rad0) * rIn],
        [UI_CX + Math.cos(rad1) * rIn, UI_CY - Math.sin(rad1) * rIn],
        [UI_CX + Math.cos(radMid) * rOut, UI_CY - Math.sin(radMid) * rOut],
        [UI_CX + Math.cos(radMid) * rIn, UI_CY - Math.sin(radMid) * rIn],
      ]
      const minX = Math.min(...pts.map((pt) => pt[0])) - 4
      const maxX = Math.max(...pts.map((pt) => pt[0])) + 4
      const minY = Math.min(...pts.map((pt) => pt[1])) - 4
      const maxY = Math.max(...pts.map((pt) => pt[1])) + 4
      boxes.hb = {
        id: 'hb',
        x: minX,
        y: minY,
        w: Math.max(16, maxX - minX),
        h: Math.max(14, maxY - minY),
        cx: (minX + maxX) / 2,
        cy: (minY + maxY) / 2,
        draggable: false,
        resizable: false,
      }
    }

    const wInfoBase = formatWidgetPreview(c.widgetMode, stats, c)
    const rpmShown = Math.floor(Math.max(0, p.prevRpm) / 50) * 50
    const spd = Math.max(0, Math.min(999, Math.round(p.prevSpd)))

    /* RPM digits */
    if (c.showRpm) {
      const rpmTxt = c.fmtRpm
        ? formatUiTemplate(c.fmtRpm, String(rpmShown), rpmShown, spd, p.prevGear, stats, wInfoBase.text)
        : String(rpmShown)
      const box = drawTextAnchored(
        ctx,
        rpmTxt,
        c.rpmX,
        c.rpmY,
        c.fontId,
        c.szRpm,
        rgb565ToHex(c.colDim),
        false,
      )
      boxes.rpm = { ...box, id: 'rpm' }
    }

    /* Speed digits */
    if (c.showSpeed) {
      const spdTxt = c.fmtSpd
        ? formatUiTemplate(c.fmtSpd, String(spd), rpmShown, spd, p.prevGear, stats, wInfoBase.text)
        : String(spd)
      const box = drawTextAnchored(
        ctx,
        spdTxt,
        c.spdX,
        c.spdY,
        c.fontId,
        c.szSpeed,
        rgb565ToHex(c.colText),
        true,
      )
      boxes.speed = { ...box, id: 'speed' }
    }

    /* Gear label */
    if (c.showGear) {
      const gRaw =
        p.prevGear < 0 || p.prevGear > 6
          ? '-'
          : p.prevGear === 0
            ? 'N'
            : String(p.prevGear)
      const gTxt = c.fmtGear
        ? formatUiTemplate(c.fmtGear, gRaw, rpmShown, spd, p.prevGear, stats, wInfoBase.text)
        : gRaw
      const gCol =
        p.prevGear < 0 || p.prevGear > 6
          ? rgb565ToHex(c.colErr)
          : p.prevGear === 0
            ? rgb565ToHex(c.colAccent)
            : rgb565ToHex(c.colOk)
      const box = drawTextAnchored(ctx, gTxt, c.gearX, c.gearY, c.fontId, c.szGear, gCol, false)
      boxes.gear = { ...box, id: 'gear' }
    }

    /* v19 Telemetry Widget slot */
    if (c.showWidget) {
      const wTxt = c.fmtWid
        ? formatUiTemplate(c.fmtWid, wInfoBase.text, rpmShown, spd, p.prevGear, stats, wInfoBase.text)
        : wInfoBase.text
      const wFontId = c.fontId >= 8 ? c.fontId : 8
      const box = drawTextAnchored(
        ctx,
        wTxt,
        c.widgetX,
        c.widgetY,
        wFontId,
        c.szWidget * 0.9,
        wInfoBase.color,
        true,
      )
      boxes.widget = { ...box, id: 'widget' }
    }

    /* Night moon mini icon preview (inner pocket right of Gear, clear of arcs) */
    const nightActive = c.nightMode || (c.nightAutoHb && p.prevHb)
    if (nightActive) {
      ctx.fillStyle = rgb565ToHex(c.colAccent)
      ctx.beginPath()
      ctx.arc(238, 272, 6, 0, Math.PI * 2)
      ctx.fill()
      ctx.fillStyle = colBg
      ctx.beginPath()
      ctx.arc(241, 270, 5, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* PWM Backlight dimming simulation overlay */
  const pct = nightActive ? c.brightNight : c.brightDay
  if (pct < 100) {
    const dimAlpha = Math.max(0, Math.min(0.78, (100 - pct) * 0.0082))
    ctx.fillStyle = `rgba(0, 0, 0, ${dimAlpha.toFixed(3)})`
    ctx.fillRect(0, 0, UI_SIZE, UI_SIZE)
  }

  ctx.restore()
  return { boxes }
}

export function rotateDelta(dx: number, dy: number, rotation: 0 | 1 | 2 | 3): { dx: number; dy: number } {
  switch (rotation) {
    case 1:
      return { dx: dy, dy: -dx }
    case 2:
      return { dx: -dx, dy: -dy }
    case 3:
      return { dx: -dy, dy: dx }
    default:
      return { dx, dy }
  }
}

export function unrotatePoint(x: number, y: number, rotation: 0 | 1 | 2 | 3): { x: number; y: number } {
  const rx = x - UI_CX
  const ry = y - UI_CY
  const d = rotateDelta(rx, ry, rotation)
  return { x: UI_CX + d.dx, y: UI_CY + d.dy }
}
