import {
  ClusterConfig,
  FONT_OPTIONS,
  PreviewState,
  SelectionId,
  UI_CX,
  UI_CY,
  UI_RING_R,
  UI_SIZE,
  rgb565ToHex,
} from './types'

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

  /* Ticks matching src/ui_arc.cpp */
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

export function renderCluster(
  ctx: CanvasRenderingContext2D,
  c: ClusterConfig,
  p: PreviewState,
  cutBright: boolean,
): RenderResult {
  const boxes: Partial<Record<SelectionId, LayerBox>> = {}
  const colBg = rgb565ToHex(c.colBg)

  ctx.clearRect(0, 0, UI_SIZE, UI_SIZE)
  ctx.save()
  /* Round GC9B72 clip mask */
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, UI_SIZE / 2, 0, Math.PI * 2)
  ctx.clip()

  ctx.fillStyle = colBg
  ctx.fillRect(0, 0, UI_SIZE, UI_SIZE)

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

  /* RPM digits */
  if (c.showRpm) {
    const rpmShown = Math.floor(Math.max(0, p.prevRpm) / 50) * 50
    const box = drawTextAnchored(
      ctx,
      String(rpmShown),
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
    const spd = Math.max(0, Math.min(999, Math.round(p.prevSpd)))
    const box = drawTextAnchored(
      ctx,
      String(spd),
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
    const gTxt =
      p.prevGear < 0 || p.prevGear > 6
        ? '-'
        : p.prevGear === 0
          ? 'N'
          : String(p.prevGear)
    const gCol =
      p.prevGear < 0 || p.prevGear > 6
        ? rgb565ToHex(c.colErr)
        : p.prevGear === 0
          ? rgb565ToHex(c.colAccent)
          : rgb565ToHex(c.colOk)
    const box = drawTextAnchored(ctx, gTxt, c.gearX, c.gearY, c.fontId, c.szGear, gCol, false)
    boxes.gear = { ...box, id: 'gear' }
  }

  ctx.restore()
  return { boxes }
}

/* Rotate canvas pointer delta into logical unrotated 360x360 coordinates */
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

/* Map visual screen point (0..360) into logical unrotated point */
export function unrotatePoint(x: number, y: number, rotation: 0 | 1 | 2 | 3): { x: number; y: number } {
  const rx = x - UI_CX
  const ry = y - UI_CY
  const d = rotateDelta(rx, ry, rotation)
  return { x: UI_CX + d.dx, y: UI_CY + d.dy }
}
