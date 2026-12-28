import {
  BoardStats,
  ClusterConfig,
  DiagTelemetry,
  FONT_OPTIONS,
  PreviewState,
  ThemeId,
  UI_CX,
  UI_CY,
  UI_RING_R,
  UI_SIZE,
} from './types'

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

export function getThemeStyle(themeId: ThemeId): ThemeVisualStyle {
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
        hb: '#4894ff',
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
        hb: '#60a5fa',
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
        hb: '#60a5fa',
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
        hb: '#38bdf8',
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
        hb: '#60a5fa',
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
        hb: '#2563eb',
        cardRadius: 0,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
    case 7: /* Nothing Glyph */
    default:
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
        hb: '#3b82f6',
        cardRadius: 12,
        bezelTicks: false,
        splitBars: false,
        headerPill: true,
        solidHeaderBar: false,
      }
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
  ctx.translate(x, y)
  ctx.scale(scale, scale)
  ctx.fillStyle = color
  ctx.strokeStyle = color
  ctx.lineWidth = 2
  ctx.lineCap = 'round'
  ctx.beginPath()
  ctx.arc(2, 0, 6.5, -Math.PI * 0.5, Math.PI * 0.5, false)
  ctx.lineTo(-1, 6.5)
  ctx.quadraticCurveTo(-3, 0, -1, -6.5)
  ctx.closePath()
  ctx.fill()
  for (const dy of [-4.5, 0, 4.5]) {
    ctx.beginPath()
    ctx.moveTo(-5.5, dy)
    ctx.lineTo(-11.5, dy)
    ctx.stroke()
  }
  ctx.restore()
}

function drawBezelDecor(ctx: CanvasRenderingContext2D, themeId: ThemeId) {
  if (themeId === 2) {
    ctx.save()
    for (let i = 0; i < 60; i++) {
      const deg = 90 - i * 6
      const maj = i % 5 === 0
      const [x0, y0] = polar(176, deg)
      const [x1, y1] = polar(maj ? 168 : 171, deg)
      const left = deg < -90 || deg > 90
      ctx.strokeStyle = left ? (maj ? '#8b5cf6' : '#3b2d63') : maj ? '#38bdf8' : '#1f3f54'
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
      ctx.strokeStyle = '#e2e8f0'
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
    ctx.fillStyle = '#16502c'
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
      ctx.fillStyle = maj ? '#606060' : '#2a2a2a'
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
  const th = getThemeStyle(1)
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
  drawRoundedArc(ctx, rArc, 16, 220, 260, th.track)

  ctx.save()
  for (let i = 0; i <= 12; i++) {
    const deg = 220 - (i / 12) * 260
    const maj = i % 2 === 0
    const [x0, y0] = polar(138, deg)
    const [x1, y1] = polar(maj ? 131 : 134, deg)
    const lit = i / 12 <= rpmFrac + 0.01
    ctx.strokeStyle = lit ? (i >= 10 ? '#ff4d4f' : i >= 8 ? '#fbbf24' : '#34d399') : '#2a303d'
    ctx.lineWidth = maj ? 2.2 : 1.4
    ctx.lineCap = 'round'
    ctx.beginPath()
    ctx.moveTo(x0, y0)
    ctx.lineTo(x1, y1)
    ctx.stroke()
  }
  ctx.restore()

  const stops: [number, string][] = cut
    ? [
        [0, '#ff6b35'],
        [0.6, '#ff2d55'],
        [1, cutBright ? '#ffffff' : '#ff2d55'],
      ]
    : [
        [0, '#00e5a0'],
        [0.5, '#38bdf8'],
        [0.78, '#fbbf24'],
        [1, '#ff3b5c'],
      ]
  drawGradientRoundedArc(ctx, rArc, 16, 220, 260, rpmFrac, stops, false, cut ? '#ff3b5c' : '#00e5a0')

  if (rpmFrac > 0.01) {
    const [tx, ty] = polar(rArc, 220 - rpmFrac * 260)
    ctx.save()
    ctx.shadowColor = '#ffffff'
    ctx.shadowBlur = 12
    ctx.fillStyle = '#ffffff'
    ctx.beginPath()
    ctx.arc(tx, ty, 5.5, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }

  /* Top RPM + REC dot */
  ctx.save()
  ctx.font = `600 18px ${ff}`
  ctx.fillStyle = cut ? th.err : th.dim
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.rpm / 50) * 50), UI_CX, 87)
  ctx.font = `600 10px ${ff}`
  ctx.fillStyle = '#505a6e'
  ctx.fillText('RPM', UI_CX, 105)
  ctx.fillStyle = `rgba(255,59,92,${0.45 + 0.55 * (0.5 + 0.5 * Math.sin(anim.timeSec * 3.5))})`
  ctx.beginPath()
  ctx.arc(UI_CX + 56, 87, 3.8, 0, Math.PI * 2)
  ctx.fill()
  ctx.restore()

  /* Center Speed + Speed micro-bar */
  ctx.save()
  ctx.font = `800 92px ${ff}`
  ctx.fillStyle = th.text
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.spd)), UI_CX, 172)

  ctx.fillStyle = '#1b202a'
  ctx.beginPath()
  ctx.roundRect(UI_CX - 46, 224, 92, 4, 2)
  ctx.fill()
  if (spdFrac > 0.02) {
    ctx.fillStyle = th.accent
    ctx.beginPath()
    ctx.roundRect(UI_CX - 46, 224, Math.max(4, 92 * spdFrac), 4, 2)
    ctx.fill()
  }
  ctx.restore()

  /* Gear circle pod */
  const gScale = 1 + anim.gearAnim * 0.14
  const isN = p.prevGear === 0
  const ringCol = isN ? th.accent : cut ? th.err : '#10b981'
  ctx.save()
  ctx.translate(UI_CX, 274)
  ctx.scale(gScale, gScale)
  ctx.fillStyle = isN ? 'rgba(56,189,248,0.16)' : 'rgba(16,185,129,0.14)'
  ctx.beginPath()
  ctx.arc(0, 0, 27, 0, Math.PI * 2)
  ctx.fill()
  ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(ringCol, '#ffffff', anim.gearAnim * 0.7) : ringCol
  ctx.lineWidth = 2.2 + anim.gearAnim * 2
  ctx.stroke()
  ctx.font = `800 30px ${ff}`
  ctx.fillStyle = isN ? '#7dd3fc' : '#ffffff'
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(gearText(p.prevGear), 0, 1)
  ctx.restore()

  /* Bottom HB arc + icon */
  drawRoundedArc(ctx, 167, 5, -72, 36, p.prevHb ? th.hb : '#181e2a')
  if (p.prevHb) drawHeadlightIcon(ctx, UI_CX + 66, 274, 0.9, th.hb)

  /* Widget */
  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.save()
    ctx.font = `600 14px ${ff}`
    ctx.fillStyle = w.color
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(w.text, UI_CX, 322)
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
  const th = getThemeStyle(2)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const nightActive = c.nightMode || (c.nightAutoHb && p.prevHb)

  drawBezelDecor(ctx, 2)

  /* Left RPM arc */
  drawRoundedArc(ctx, 152, 12, 228, 96, th.track)
  const rpmStops: [number, string][] = cut
    ? [
        [0, '#c084fc'],
        [0.6, '#ff3b5c'],
        [1, cutBright ? '#ffffff' : '#ff3b5c'],
      ]
    : [
        [0, '#a855f7'],
        [0.6, '#c084fc'],
        [0.82, '#f59e0b'],
        [1, '#ef4444'],
      ]
  drawGradientRoundedArc(ctx, 152, 12, 228, 96, rpmFrac, rpmStops, false, cut ? '#ff3b5c' : '#a855f7')

  /* Right Speed arc (bottom-up CCW) */
  drawRoundedArc(ctx, 152, 12, 48, 96, '#13202c')
  drawGradientRoundedArc(
    ctx,
    152,
    12,
    -48,
    96,
    spdFrac,
    [
      [0, '#6366f1'],
      [0.65, '#38bdf8'],
      [1, '#7dd3fc'],
    ],
    true,
    '#38bdf8',
  )

  /* Top Gear Capsule */
  const gScale = 1 + anim.gearAnim * 0.1
  ctx.save()
  ctx.fillStyle = th.surface
  ctx.strokeStyle = th.border
  ctx.lineWidth = 1.2
  ctx.beginPath()
  ctx.roundRect(104, 62, 152, 42, 14)
  ctx.fill()
  ctx.stroke()

  ctx.fillStyle = p.prevGear === 0 ? '#162838' : '#1d2230'
  ctx.beginPath()
  ctx.roundRect(152, 54, 56, 54, 14)
  ctx.fill()
  ctx.strokeStyle =
    anim.gearAnim > 0.2
      ? '#ffffff'
      : p.prevGear === 0
        ? th.accent
        : cut
          ? th.err
          : '#3a4256'
  ctx.stroke()

  ctx.translate(UI_CX, 82)
  ctx.scale(gScale, gScale)
  ctx.font = `800 32px ${ff}`
  ctx.fillStyle = p.prevGear === 0 ? '#7dd3fc' : th.text
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(gearText(p.prevGear), 0, 1)
  ctx.restore()

  ctx.save()
  ctx.font = `700 10px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText('GEAR', 128, 83)
  drawHeadlightIcon(ctx, 232, 83, 0.85, p.prevHb ? th.hb : '#3b4459')
  ctx.restore()

  /* Center Dark Speed Capsule */
  ctx.save()
  ctx.fillStyle = th.surface
  ctx.strokeStyle = cut ? (cutBright ? '#ffffff' : th.err) : th.border
  ctx.lineWidth = cut ? 2.2 : 1.3
  ctx.beginPath()
  ctx.roundRect(62, 128, 236, 102, 18)
  ctx.fill()
  ctx.stroke()

  const badges = [
    { txt: 'KMH', on: true, bg: '#ffffff', fg: '#0a0c10' },
    { txt: 'REC', on: c.logAuto, bg: th.err, fg: '#ffffff' },
    { txt: 'NITE', on: nightActive, bg: '#6366f1', fg: '#ffffff' },
  ]
  badges.forEach((b, idx) => {
    const by = 144 + idx * 24
    ctx.fillStyle = b.on ? b.bg : '#1d222e'
    ctx.beginPath()
    ctx.roundRect(74, by, 34, 18, 5)
    ctx.fill()
    ctx.font = `800 9px ${ff}`
    ctx.fillStyle = b.on ? b.fg : '#4f586b'
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(b.txt, 91, by + 9.5)
  })

  ctx.font = `800 76px ${ff}`
  ctx.fillStyle = th.text
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.spd)), 198, 181)
  ctx.restore()

  /* Bottom 2-column strip */
  ctx.save()
  ctx.font = `700 19px ${ff}`
  ctx.fillStyle = '#c084fc'
  ctx.textAlign = 'right'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.rpm / 50) * 50), 166, 258)
  ctx.font = `600 10px ${ff}`
  ctx.fillStyle = '#6c7589'
  ctx.fillText('RPM', 166, 277)

  ctx.strokeStyle = th.border
  ctx.lineWidth = 1.5
  ctx.beginPath()
  ctx.moveTo(UI_CX, 248)
  ctx.lineTo(UI_CX, 282)
  ctx.stroke()

  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.font = `700 18px ${ff}`
    ctx.fillStyle = w.color
    ctx.textAlign = 'left'
    ctx.fillText(w.text, 192, 258)
    ctx.font = `600 10px ${ff}`
    ctx.fillStyle = '#6c7589'
    ctx.fillText(w.label, 192, 277)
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
  const th = getThemeStyle(3)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh
  const accent = cut ? th.err : rpmFrac > 0.72 ? th.warn : th.ok
  const tintBg = cut ? '#261114' : th.surface
  const trackCol = cut ? '#3a1a1f' : th.track

  /* Top RPM arc + bead */
  drawRoundedArc(ctx, 160, 8, 162, 144, trackCol)
  drawRoundedArc(ctx, 160, 8, 162, 144 * rpmFrac, accent)
  if (rpmFrac > 0.01) {
    const [tx, ty] = polar(160, 162 - 144 * rpmFrac)
    ctx.fillStyle = '#ffffff'
    ctx.beginPath()
    ctx.arc(tx, ty, 4.5, 0, Math.PI * 2)
    ctx.fill()
  }

  /* Bottom Speed arc + bead */
  drawRoundedArc(ctx, 160, 6, -45, 90, '#183024')
  if (spdFrac > 0.01) {
    const sw = 90 * spdFrac
    ctx.save()
    ctx.strokeStyle = '#6ee7b7'
    ctx.lineWidth = 6
    ctx.lineCap = 'round'
    ctx.beginPath()
    ctx.arc(UI_CX, UI_CY, 160, toCanvasRad(-135 + sw), toCanvasRad(-135), false)
    ctx.stroke()
    const [bx, by] = polar(160, -135 + sw)
    ctx.fillStyle = '#ffffff'
    ctx.beginPath()
    ctx.arc(bx, by, 3.6, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
  }

  /* Top RPM */
  ctx.save()
  ctx.font = `700 17px ${ff}`
  ctx.fillStyle = accent
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(`${Math.round(anim.rpm / 50) * 50} RPM`, UI_CX, 70)
  ctx.restore()

  /* Main Speed Pill Pod */
  ctx.save()
  ctx.fillStyle = tintBg
  ctx.beginPath()
  ctx.roundRect(36, 128, 174, 96, 46)
  ctx.fill()
  if (cut) {
    ctx.strokeStyle = cutBright ? '#ffffff' : th.err
    ctx.lineWidth = 2.2
    ctx.stroke()
  }
  ctx.font = `800 66px ${ff}`
  ctx.fillStyle = cut ? '#fecaca' : th.text
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.spd)), 123, 174)
  ctx.font = `700 11px ${ff}`
  ctx.fillStyle = cut ? '#f87171' : '#6ee7b7'
  ctx.fillText('KM/H', 123, 210)
  ctx.restore()

  /* Right Circular Gear Pod */
  const gx = 266
  const gy = 176
  const gr = 45
  const isN = p.prevGear === 0
  const gScale = 1 + anim.gearAnim * 0.1
  ctx.save()
  ctx.translate(gx, gy)
  ctx.scale(gScale, gScale)
  ctx.fillStyle = isN ? '#0d222e' : tintBg
  ctx.beginPath()
  ctx.arc(0, 0, gr, 0, Math.PI * 2)
  ctx.fill()

  ctx.strokeStyle = isN ? '#16384a' : trackCol
  ctx.lineWidth = 7
  ctx.lineCap = 'round'
  ctx.beginPath()
  ctx.arc(0, 0, gr - 4, toCanvasRad(220), toCanvasRad(-40), false)
  ctx.stroke()

  const gFrac = isN ? 1 : clamp(p.prevGear / 6, 0, 1)
  const gCol = isN ? '#38bdf8' : accent
  ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(gCol, '#ffffff', anim.gearAnim * 0.6) : gCol
  ctx.beginPath()
  ctx.arc(0, 0, gr - 4, toCanvasRad(220), toCanvasRad(220 - 260 * gFrac), false)
  ctx.stroke()

  const beadRad = (220 - 260 * gFrac) * D2R
  ctx.fillStyle = '#ffffff'
  ctx.beginPath()
  ctx.arc(Math.cos(beadRad) * (gr - 4), -Math.sin(beadRad) * (gr - 4), 3.6, 0, Math.PI * 2)
  ctx.fill()

  ctx.font = `800 34px ${ff}`
  ctx.fillStyle = isN ? '#7dd3fc' : '#ecfccb'
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(gearText(p.prevGear), 0, -3)
  ctx.font = `700 9px ${ff}`
  ctx.fillStyle = th.dim
  ctx.fillText('GEAR', 0, 23)
  ctx.restore()

  /* Bottom Widget Pill + HB Circle Pod */
  ctx.save()
  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.fillStyle = th.surface
    ctx.beginPath()
    ctx.roundRect(96, 256, 116, 38, 19)
    ctx.fill()
    ctx.font = `700 15px ${ff}`
    ctx.fillStyle = w.color
    ctx.textAlign = 'center'
    ctx.textBaseline = 'middle'
    ctx.fillText(w.text, 154, 275)
  }

  ctx.fillStyle = p.prevHb ? '#172d4d' : '#111a15'
  ctx.beginPath()
  ctx.arc(238, 275, 19, 0, Math.PI * 2)
  ctx.fill()
  drawHeadlightIcon(ctx, 239, 275, 0.85, p.prevHb ? th.hb : '#32483b')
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
  const th = getThemeStyle(4)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  /* Top 180° segmented rally tach */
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
      if (cut) col = cutBright ? '#ffffff' : th.err
      else if (t > 0.83) col = th.err
      else if (t > 0.65) col = '#ff7b00'
      else col = lerpColor('#f59e0b', '#ff6b00', t / 0.65)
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
    ctx.fillStyle = k >= 10 ? th.err : '#7a8496'
    ctx.fillText(String(k), tx, ty)
  }
  ctx.restore()

  /* Top shift-light halo */
  if (rpmFrac > 0.82 || cut) {
    drawRoundedArc(ctx, 172, 4, 120, 60, cut ? (cutBright ? '#ffffff' : th.err) : th.accent)
  }

  /* Left giant Speed + Right vertical KTM Gear Badge */
  ctx.save()
  ctx.font = `900 90px ${ff}`
  ctx.fillStyle = th.text
  ctx.textAlign = 'right'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.spd)), 212, 184)
  ctx.font = `700 11px ${ff}`
  ctx.fillStyle = '#787e8c'
  ctx.fillText('KM/H', 208, 232)

  const gScale = 1 + anim.gearAnim * 0.1
  const isN = p.prevGear === 0
  const baseBadge = isN ? '#0ea5e9' : cut ? th.err : th.accent
  const gCol = anim.gearAnim > 0.2 ? lerpColor(baseBadge, '#ffffff', anim.gearAnim * 0.45) : baseBadge
  ctx.translate(262, 184)
  ctx.scale(gScale, gScale)
  ctx.fillStyle = gCol
  ctx.beginPath()
  ctx.roundRect(-30, -44, 60, 88, 14)
  ctx.fill()
  ctx.font = `900 48px ${ff}`
  ctx.fillStyle = '#09090b'
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(gearText(p.prevGear), 0, -4)
  ctx.font = `800 9px ${ff}`
  ctx.fillStyle = 'rgba(0,0,0,0.68)'
  ctx.fillText(isN ? 'NEUT' : 'GEAR', 0, 31)
  ctx.restore()

  /* Horizon line */
  ctx.save()
  ctx.strokeStyle = '#3f3f46'
  ctx.lineWidth = 1.5
  ctx.beginPath()
  ctx.moveTo(54, 254)
  ctx.lineTo(306, 254)
  ctx.stroke()

  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.font = `700 17px ${ff}`
    ctx.fillStyle = w.color
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(w.text, 82, 282)
    ctx.font = `600 10px ${ff}`
    ctx.fillStyle = th.dim
    ctx.fillText(w.label, 82, 302)
  }

  ctx.font = `700 17px ${ff}`
  ctx.fillStyle = cut ? th.err : '#ff8c38'
  ctx.textAlign = 'right'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.rpm / 50) * 50), 274, 282)
  ctx.font = `600 10px ${ff}`
  ctx.fillStyle = th.dim
  ctx.fillText('RPM', 274, 302)

  ctx.fillStyle = p.prevHb ? 'rgba(56,189,248,0.18)' : '#14161b'
  ctx.beginPath()
  ctx.roundRect(UI_CX - 22, 306, 44, 24, 12)
  ctx.fill()
  drawHeadlightIcon(ctx, UI_CX + 2, 318, 0.85, p.prevHb ? th.hb : '#3f4554')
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
  const th = getThemeStyle(5)
  const ff = themeFontFamily(c)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const spdFrac = clamp(anim.spd / Math.max(20, c.spdMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  drawBezelDecor(ctx, 5)

  /* Top 196° RPM gradient arc */
  drawRoundedArc(ctx, 152, 18, 188, 196, th.track)
  const rpmStops: [number, string][] = cut
    ? [
        [0, '#38bdf8'],
        [0.5, '#e879f9'],
        [1, cutBright ? '#ffffff' : '#ff2a5f'],
      ]
    : [
        [0, '#22d3ee'],
        [0.45, '#6366f1'],
        [0.8, '#d946ef'],
        [1, '#f43f5e'],
      ]
  drawGradientRoundedArc(ctx, 152, 18, 188, 196, rpmFrac, rpmStops, false, cut ? '#f43f5e' : '#818cf8')

  /* Bottom 76° Speed gradient arc */
  drawRoundedArc(ctx, 152, 16, -52, 76, '#121d2b')
  drawGradientRoundedArc(
    ctx,
    152,
    16,
    -128,
    76,
    spdFrac,
    [
      [0, '#2563eb'],
      [0.6, '#38bdf8'],
      [1, '#67e8f9'],
    ],
    true,
    '#22d3ee',
  )

  /* Top RPM */
  ctx.save()
  ctx.font = `700 19px ${ff}`
  ctx.fillStyle = cut ? th.err : '#c4b5fd'
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.rpm / 50) * 50), UI_CX, 90)
  ctx.font = `600 10px ${ff}`
  ctx.fillStyle = '#64748b'
  ctx.fillText('RPM', UI_CX, 108)
  ctx.restore()

  /* Center Speed */
  ctx.save()
  ctx.font = `800 86px ${ff}`
  ctx.fillStyle = th.text
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(String(Math.round(anim.spd)), UI_CX - 4, 174)
  ctx.font = `700 11px ${ff}`
  ctx.fillStyle = th.accent
  ctx.textAlign = 'left'
  ctx.fillText('KM/H', 262, 194)
  ctx.restore()

  /* Bottom Gear Neon Ring */
  const gScale = 1 + anim.gearAnim * 0.14
  const isN = p.prevGear === 0
  const ringCol = isN ? th.accent : cut ? th.err : th.ok
  ctx.save()
  ctx.translate(132, 256)
  ctx.scale(gScale, gScale)
  ctx.strokeStyle = anim.gearAnim > 0.2 ? lerpColor(ringCol, '#ffffff', anim.gearAnim * 0.7) : ringCol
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
  ctx.fillText(gearText(p.prevGear), 0, 1)
  ctx.restore()

  /* Bottom right Widget + HB status */
  ctx.save()
  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.font = `700 17px ${ff}`
    ctx.fillStyle = w.color
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(w.text, 172, 248)
  }
  ctx.font = `600 10px ${ff}`
  ctx.fillStyle = p.prevHb ? th.hb : c.logAuto ? th.err : '#475569'
  ctx.textAlign = 'left'
  ctx.fillText(p.prevHb ? 'HIGH BEAM ON' : c.logAuto ? 'REC TELEMETRY' : 'ENDURO READY', 172, 268)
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
  K: [0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11],
  L: [0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f],
  M: [0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11],
  N: [0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11],
  O: [0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
  P: [0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10],
  R: [0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11],
  S: [0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e],
  T: [0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04],
  U: [0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e],
  V: [0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04],
  W: [0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11],
  X: [0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11],
  Y: [0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04],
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
    w += ch === ' ' ? pitch * 3 : pitch * 6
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
    cx += pitch * 6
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
  const th = getThemeStyle(6)
  const rpmFrac = clamp(anim.rpm / Math.max(100, c.rpmMax), 0, 1)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  /* Top numeric RPM + stepped-pixel REC dot */
  const rpmStr = String(Math.round(anim.rpm / 50) * 50)
  const numW = measurePixelBmpW(rpmStr, 4)
  const lblW = measurePixelBmpW('RPM', 3)
  const totalW = numW + 10 + lblW + 10 + 12
  const topX0 = Math.round(70 + (220 - totalW) / 2)
  drawPixelBmpStr(ctx, topX0, 42, rpmStr, 4, cut ? th.err : th.text)
  drawPixelBmpStr(ctx, topX0 + numW + 10, 49, 'RPM', 3, '#dcf0e4')

  const recBlink = Math.sin(anim.timeSec * 4) >= 0
  const recCol = c.logAuto ? (recBlink ? '#ff2a3b' : '#821822') : '#261618'
  fillSteppedBox(ctx, topX0 + numW + 10 + lblW + 10, 52, 12, 12, 3, recCol)

  /* Top 14-segment horizontal square-pixel RPM bar (NO ARCS) */
  const segs = 14
  const rpmMax = Math.max(100, c.rpmMax)
  const warnIdx = Math.round(clamp(c.rpmWarn / rpmMax, 0.48, 0.72) * segs)
  const redIdx = Math.max(warnIdx + 2, Math.round(clamp(c.rpmRed / rpmMax, 0.65, 0.86) * segs))
  const litCnt = Math.round(rpmFrac * segs)
  for (let i = 0; i < segs; i++) {
    let col = '#13261a'
    if (i < litCnt) {
      if (i >= redIdx) col = cut && c.cutOffEn && cutBright ? '#ffffff' : '#ff2a3b'
      else if (i >= warnIdx) col = '#ffe600'
      else col = '#22ff66'
    }
    ctx.fillStyle = col
    ctx.fillRect(49 + i * 19, 82, 15, 30)
  }

  /* Center-left giant 8-bit Speed + KM/H */
  const spdInt = Math.round(clamp(anim.spd, 0, 999))
  const spdStr = String(spdInt)
  const spdScale = spdInt >= 100 ? 9 : 12
  const sw = measurePixelBmpW(spdStr, spdScale)
  const sh = 7 * spdScale
  const sx = Math.max(40, 200 - sw)
  const sy = Math.round(126 + (92 - sh) / 2)
  drawPixelBmpStr(ctx, sx, sy, spdStr, spdScale, '#ffffff', '#0e3b20')
  drawPixelBmpStr(ctx, 132, 222, 'KM/H', 3, '#22ff66')

  /* Center-right giant stepped-corner Gear block */
  const isN = p.prevGear === 0
  let gearBg = isN ? '#00e5ff' : cut ? '#ff2a3b' : '#22ff66'
  if (cut && cutBright) gearBg = '#ffffff'
  else if (anim.gearAnim > 0.15) gearBg = lerpColor(gearBg, '#ffffff', anim.gearAnim * 0.55)
  fillSteppedBox(ctx, 216, 126, 96, 116, 6, gearBg)

  const gStr = gearText(p.prevGear)
  const gw = measurePixelBmpW(gStr, 10)
  drawPixelBmpStr(ctx, Math.round(216 + (96 - gw) / 2), 140, gStr, 10, '#000000')
  const gLbl = isN ? 'NEUT' : 'GEAR'
  const glw = measurePixelBmpW(gLbl, 2)
  drawPixelBmpStr(ctx, Math.round(216 + (96 - glw) / 2), 220, gLbl, 2, '#000000')

  /* Horizontal square-pixel divider */
  ctx.fillStyle = '#22ff66'
  for (let x = 58; x <= 298; x += 8) {
    ctx.fillRect(x, 254, 4, 4)
  }

  /* Bottom-left 8-bit Widget */
  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    const wScale = w.text.length <= 7 ? 3 : 2
    const ww = measurePixelBmpW(w.text, wScale)
    const wh = 7 * wScale
    const wx = Math.max(66, 204 - ww)
    drawPixelBmpStr(ctx, wx, Math.round(274 + (34 - wh) / 2), w.text, wScale, w.color)
  }

  /* Bottom-right sharp pixel High-Beam badge */
  const hbBg = p.prevHb ? '#2563eb' : '#111e16'
  const hbFg = p.prevHb ? '#ffffff' : '#345642'
  fillSteppedBox(ctx, 216, 270, 62, 42, 4, hbBg)
  const ox = 227
  const oy = 279
  ctx.fillStyle = hbFg
  ctx.fillRect(ox, oy + 2, 10, 3)
  ctx.fillRect(ox, oy + 8, 10, 3)
  ctx.fillRect(ox, oy + 14, 10, 3)
  ctx.fillRect(ox, oy + 20, 10, 3)
  ctx.fillRect(ox + 14, oy + 2, 3, 21)
  ctx.fillRect(ox + 17, oy, 11, 3)
  ctx.fillRect(ox + 17, oy + 22, 11, 3)
  ctx.fillRect(ox + 28, oy + 3, 3, 4)
  ctx.fillRect(ox + 28, oy + 18, 3, 4)
  ctx.fillRect(ox + 31, oy + 7, 3, 11)
}

function drawNothingCurvedCardCanvas(
  ctx: CanvasRenderingContext2D,
  x0: number,
  y0: number,
  x1: number,
  y1: number,
  r: number,
  clipR: number,
  fill: string,
  stroke: string,
) {
  ctx.save()
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, clipR, 0, Math.PI * 2)
  ctx.clip()

  ctx.fillStyle = fill
  ctx.beginPath()
  ctx.roundRect(x0, y0, x1 - x0, y1 - y0, r)
  ctx.fill()

  ctx.strokeStyle = stroke
  ctx.lineWidth = 1.6
  ctx.beginPath()
  ctx.roundRect(x0 + 0.8, y0 + 0.8, x1 - x0 - 1.6, y1 - y0 - 1.6, r)
  ctx.stroke()

  /* Crisp outer circular border along the clipped arc inside card X span */
  ctx.beginPath()
  ctx.roundRect(x0, y0, x1 - x0, y1 - y0, r)
  ctx.clip()
  ctx.strokeStyle = stroke
  ctx.lineWidth = 1.6
  ctx.beginPath()
  ctx.arc(UI_CX, UI_CY, clipR - 0.8, 0, Math.PI * 2)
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
  const th = getThemeStyle(7)
  const ff = themeFontFamily(c)
  const rpmMax = Math.max(100, c.rpmMax)
  const rpmFrac = clamp(anim.rpm / rpmMax, 0, 1)
  const redFrac = clamp(c.rpmRed / rpmMax, 0.65, 0.88)
  const redThresh = c.cutOffEn && c.rpmCutOff > 0 ? c.rpmCutOff : c.rpmRed
  const cut = redThresh > 0 && anim.rpm >= redThresh

  /* Top 3-row Glyph LED dot-matrix RPM arch */
  const cols = 36
  const redCol = Math.round(redFrac * cols)
  const litCnt = Math.round(rpmFrac * cols)
  const rows = [145, 156, 167]
  for (let i = 0; i < cols; i++) {
    const deg = 190 - (i / (cols - 1)) * 200
    let col = '#222222'
    if (i < litCnt) {
      if (i >= redCol) col = cut && c.cutOffEn && cutBright ? '#ffffff' : '#d71921'
      else col = '#ffffff'
    }
    ctx.fillStyle = col
    for (const r of rows) {
      const [px, py] = polar(r, deg)
      ctx.beginPath()
      ctx.arc(px, py, 4.1, 0, Math.PI * 2)
      ctx.fill()
    }
  }

  /* Upper RPM numeric + Nothing Red dot */
  ctx.save()
  ctx.font = `600 19px ${ff}`
  ctx.fillStyle = cut ? '#d71921' : '#cccccc'
  ctx.textAlign = 'center'
  ctx.textBaseline = 'middle'
  ctx.fillText(`${Math.round(anim.rpm / 50) * 50} RPM`, 170, 105)
  ctx.fillStyle = '#d71921'
  ctx.beginPath()
  ctx.arc(238, 105, 5, 0, Math.PI * 2)
  ctx.fill()
  ctx.restore()

  /* Center MASSIVE Ndot circular-dot-matrix Speed + KM/H */
  const spdInt = Math.round(clamp(anim.spd, 0, 999))
  const spdStr = String(spdInt)
  const pitch = spdInt >= 100 ? 10 : 13
  const dotR = spdInt >= 100 ? 4 : 5
  const sw = measureNdotBmpW(spdStr, pitch, dotR)
  const sh = 6 * pitch + dotR * 2
  const sx = Math.max(68, 236 - sw)
  const sy = 120 + (94 - sh) / 2
  drawNdotBmpStr(ctx, sx, sy, spdStr, pitch, dotR, '#ffffff')

  ctx.save()
  ctx.font = `500 16px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'left'
  ctx.textBaseline = 'middle'
  ctx.fillText('KM/H', 244, 200)
  ctx.restore()

  /* Full-width dotted hairline separator */
  ctx.fillStyle = '#404040'
  for (let x = 36; x <= 324; x += 8) {
    ctx.beginPath()
    ctx.arc(x, 224, 1.4, 0, Math.PI * 2)
    ctx.fill()
  }

  /* Two circle-conforming Nothing OS bottom cards */
  drawNothingCurvedCardCanvas(ctx, 32, 236, 174, 348, 14, 168, th.surface, th.border)
  drawNothingCurvedCardCanvas(ctx, 186, 236, 328, 348, 14, 168, th.surface, th.border)

  /* Left Card: GEAR + accent dot + huge Ndot gear digit */
  const isN = p.prevGear === 0
  ctx.save()
  ctx.font = `600 13px ${ff}`
  ctx.fillStyle = th.dim
  ctx.textAlign = 'left'
  ctx.textBaseline = 'middle'
  ctx.fillText('GEAR', 70, 254)
  ctx.fillStyle = isN ? '#ffffff' : cut && cutBright ? '#ffffff' : '#d71921'
  ctx.beginPath()
  ctx.arc(156, 254, 5, 0, Math.PI * 2)
  ctx.fill()
  ctx.restore()

  let gearCol = '#ffffff'
  if (cut && !cutBright) gearCol = '#d71921'
  else if (anim.gearAnim > 0.15) gearCol = lerpColor('#ffffff', '#d71921', anim.gearAnim * 0.65)
  const gStr = gearText(p.prevGear)
  const gw = measureNdotBmpW(gStr, 8, 3)
  drawNdotBmpStr(ctx, 108 + (48 - gw) / 2, 271, gStr, 8, 3, gearCol)

  /* Right Card: Widget label + REC + Widget value + HB icon */
  ctx.save()
  if (c.showWidget) {
    const w = formatThemeWidget(c.widgetMode, stats, th)
    ctx.font = `600 13px ${ff}`
    ctx.fillStyle = th.dim
    ctx.textAlign = 'left'
    ctx.textBaseline = 'middle'
    ctx.fillText(w.label === 'MOTO HRS' ? 'HOURS' : w.label, 198, 254)

    ctx.font = `700 22px ${ff}`
    ctx.fillStyle = w.color === th.err ? th.err : '#ffffff'
    ctx.fillText(w.text, 198, 286)
  }

  const recBlink = Math.sin(anim.timeSec * 4) >= 0
  ctx.fillStyle = c.logAuto ? (recBlink ? '#d71921' : '#781014') : '#303030'
  ctx.beginPath()
  ctx.arc(268, 254, 4.5, 0, Math.PI * 2)
  ctx.fill()
  ctx.font = `700 11px ${ff}`
  ctx.fillStyle = c.logAuto ? '#ffffff' : '#484848'
  ctx.textAlign = 'left'
  ctx.textBaseline = 'middle'
  ctx.fillText('REC', 277, 254.5)

  drawHeadlightIcon(ctx, 216, 316, 1.05, p.prevHb ? '#3b82f6' : '#30343c')
  ctx.restore()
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
  drawBezelDecor(ctx, c.themeId)
  if (!th.bezelTicks && !th.splitBars && c.themeId !== 6 && c.themeId !== 7) {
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
  if (c.themeId === 2 || c.themeId === 5 || c.themeId === 6 || c.themeId === 7) {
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
  const th = getThemeStyle(c.themeId)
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
  const th = getThemeStyle(c.themeId)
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
