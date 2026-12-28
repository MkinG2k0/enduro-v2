import { useEffect, useRef, useState } from 'react'
import { Camera, ChevronLeft, ChevronRight, Download, Radio, SunMedium } from 'lucide-react'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { CapturedFrame } from '@/lib/serial'
import {
  BoardStats,
  ClusterConfig,
  DiagTelemetry,
  PreviewScreen,
  PreviewState,
  SelectionId,
  StudioMode,
  UI_CX,
  UI_CY,
  UI_SIZE,
  clampNum,
  hexToRgb565,
} from '@/lib/types'
import { LayerBox, renderCluster } from '@/lib/renderCluster'
import { ThemeAnimState, getBaseThemeStyle, getThemeLayout } from '@/lib/renderThemes'
import { cn } from '@/lib/utils'

interface ClusterCanvasProps {
  config: ClusterConfig
  preview: PreviewState
  mode: StudioMode
  screen: PreviewScreen
  onScreenChange: (s: PreviewScreen) => void
  stats: BoardStats
  diag: DiagTelemetry | null
  zoom: number
  selected: SelectionId
  onSelect: (id: SelectionId) => void
  onChangeConfig: (patch: Partial<ClusterConfig>, commit?: boolean) => void
  onChangePreview: (patch: Partial<PreviewState>) => void
  onRotateNext: () => void
  onRotatePrev: () => void
  connected: boolean
  mirrorLive: boolean
  mirrorScale: 1 | 2
  mirrorFrame: CapturedFrame | null
  mirrorFps: number
  mirrorErr: string | null
  onMirrorLiveChange: (on: boolean) => void
  onMirrorScaleChange: (s: 1 | 2) => void
  onMirrorSnap: () => void
}

type DraggableLayerId = 'speed' | 'rpm' | 'gear' | 'widget' | 'hb'

type DragState =
  | {
      kind: 'move'
      id: DraggableLayerId
      startX: number
      startY: number
      origX: number
      origY: number
      zeroCx: number
      zeroCy: number
      moved: boolean
    }
  | {
      kind: 'resize'
      id: DraggableLayerId
      startX: number
      startY: number
      origSize: number
      boxH: number
      sx: -1 | 1
      sy: -1 | 1
      moved: boolean
    }

const SCREEN_LABELS: Record<0 | 1 | 2 | 3, string> = {
  0: '0° · шлейф снизу',
  1: '90° · шлейф справа',
  2: '180° · шлейф сверху',
  3: '270° · шлейф слева',
}

const MENU_TABS: { id: PreviewScreen; label: string }[] = [
  { id: 0, label: 'Главный' },
  { id: 1, label: 'Трип-комп' },
  { id: 2, label: 'Диагностика' },
]

export function ClusterCanvas({
  config,
  preview,
  mode,
  screen,
  onScreenChange,
  stats,
  diag,
  zoom,
  selected,
  onSelect,
  onChangeConfig,
  onChangePreview,
  onRotateNext,
  onRotatePrev,
  connected,
  mirrorLive,
  mirrorScale,
  mirrorFrame,
  mirrorFps,
  mirrorErr,
  onMirrorLiveChange,
  onMirrorScaleChange,
  onMirrorSnap,
}: ClusterCanvasProps) {
  const canvasRef = useRef<HTMLCanvasElement | null>(null)
  const mirrorCanvasRef = useRef<HTMLCanvasElement | null>(null)
  const boxesRef = useRef<Partial<Record<SelectionId, LayerBox>>>({})
  const [boxes, setBoxes] = useState<Partial<Record<SelectionId, LayerBox>>>({})
  const [cutBright, setCutBright] = useState(false)
  const [snapLineX, setSnapLineX] = useState<number | null>(null)
  const [snapLineY, setSnapLineY] = useState<number | null>(null)
  const dragRef = useRef<DragState | null>(null)
  const animRef = useRef<ThemeAnimState>({
    rpm: preview.prevRpm,
    spd: preview.prevSpd,
    gearAnim: 0,
    timeSec: 0,
  })
  const prevGearRef = useRef<number>(preview.prevGear)
  const lastBoxesKeyRef = useRef('')
  const latestRef = useRef({ config, preview, cutBright, screen, stats, diag })
  latestRef.current = { config, preview, cutBright, screen, stats, diag }

  /* Trigger gear shift pop animation when gear changes */
  useEffect(() => {
    if (prevGearRef.current !== preview.prevGear) {
      prevGearRef.current = preview.prevGear
      if (config.themeId !== 0 && config.smoothAnim) {
        animRef.current.gearAnim = 1
      }
    }
  }, [preview.prevGear, config.themeId, config.smoothAnim])

  /* Cutoff blink timer */
  useEffect(() => {
    const redThresh = config.cutOffEn && config.rpmCutOff > 0 ? config.rpmCutOff : config.rpmRed
    const cutOn =
      config.themeId !== 0
        ? redThresh > 0 && preview.prevRpm >= redThresh
        : config.showArc && config.cutOffEn && config.rpmCutOff > 0 && preview.prevRpm >= config.rpmCutOff
    if (!cutOn) {
      setCutBright(false)
      return
    }
    const id = window.setInterval(() => setCutBright((v) => !v), Math.max(80, config.cutOffMs || 120))
    return () => window.clearInterval(id)
  }, [
    config.themeId,
    config.showArc,
    config.cutOffEn,
    config.rpmCutOff,
    config.rpmRed,
    config.cutOffMs,
    preview.prevRpm,
  ])

  /* Paint 360x360 GC9B72 canvas (60 FPS smooth loop for themes 1..5 when smoothAnim is on) */
  useEffect(() => {
    const canvas = canvasRef.current
    if (!canvas) return
    const ctx = canvas.getContext('2d')
    if (!ctx) return

    if (config.themeId !== 0 && config.smoothAnim && screen === 0) {
      let rafId = 0
      let lastTs = performance.now()
      let boxesSet = false
      const step = (ts: number) => {
        const dt = Math.min(0.05, (ts - lastTs) / 1000)
        lastTs = ts
        const cur = latestRef.current
        const a = animRef.current
        a.timeSec += dt
        const alpha = 1 - Math.exp(-dt * 14)
        a.rpm = Math.abs(cur.preview.prevRpm - a.rpm) < 12 ? cur.preview.prevRpm : a.rpm + (cur.preview.prevRpm - a.rpm) * alpha
        a.spd = Math.abs(cur.preview.prevSpd - a.spd) < 0.3 ? cur.preview.prevSpd : a.spd + (cur.preview.prevSpd - a.spd) * alpha
        a.gearAnim = Math.max(0, a.gearAnim - dt * 5.2)
        const res = renderCluster(ctx, cur.config, cur.preview, cur.cutBright, cur.screen, cur.stats, cur.diag, a)
        const bKey = JSON.stringify(res.boxes)
        if (!boxesSet || bKey !== lastBoxesKeyRef.current) {
          lastBoxesKeyRef.current = bKey
          boxesRef.current = res.boxes
          setBoxes(res.boxes)
          boxesSet = true
        }
        rafId = window.requestAnimationFrame(step)
      }
      rafId = window.requestAnimationFrame(step)
      return () => window.cancelAnimationFrame(rafId)
    }

    animRef.current.rpm = preview.prevRpm
    animRef.current.spd = preview.prevSpd
    animRef.current.gearAnim = 0
    const res = renderCluster(ctx, config, preview, cutBright, screen, stats, diag, animRef.current)
    boxesRef.current = res.boxes
    setBoxes(res.boxes)
  }, [config, preview, cutBright, screen, stats, diag])

  /* Global pointer move/up for smooth dragging */
  useEffect(() => {
    const onMove = (e: PointerEvent) => {
      const d = dragRef.current
      if (!d) return
      if (!d.moved) {
        if (Math.hypot(e.clientX - d.startX, e.clientY - d.startY) < 2) return
        d.moved = true
      }
      const dx = (e.clientX - d.startX) / zoom
      const dy = (e.clientY - d.startY) / zoom

      if (d.kind === 'move') {
        const curCfg = latestRef.current.config
        if (curCfg.themeId !== 0) {
          const tid = curCfg.themeId
          const ov = curCfg.themeCustom?.[tid]
          const baseOv = ov && ov.enabled ? ov : undefined
          let nx = clampNum(Math.round(d.origX + dx), -120, 120)
          let ny = clampNum(Math.round(d.origY + dy), -120, 120)
          const nearX = Math.abs(nx) <= 4
          const nearY = Math.abs(ny) <= 4
          if (nearX) nx = 0
          if (nearY) ny = 0
          setSnapLineX(nearX ? d.zeroCx : null)
          setSnapLineY(nearY ? d.zeroCy : null)
          const bStyle = getBaseThemeStyle(tid)
          const patchOv = {
            ...(baseOv ?? {
              enabled: true,
              bg: hexToRgb565(bStyle.bg),
              surface: hexToRgb565(bStyle.surface),
              border: hexToRgb565(bStyle.border),
              ring: hexToRgb565(bStyle.ring),
              track: hexToRgb565(bStyle.track),
              text: hexToRgb565(bStyle.text),
              dim: hexToRgb565(bStyle.dim),
              accent: hexToRgb565(bStyle.accent),
              ok: hexToRgb565(bStyle.ok),
              warn: hexToRgb565(bStyle.warn),
              err: hexToRgb565(bStyle.err),
              hb: hexToRgb565(bStyle.hb),
              cardRadius: bStyle.cardRadius,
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
              spdPct: 100,
              rpmPct: 100,
              gearPct: 100,
              widPct: 100,
            }),
            enabled: true,
          }
          if (d.id === 'speed') {
            patchOv.spdDx = nx
            patchOv.spdDy = ny
          } else if (d.id === 'rpm') {
            patchOv.rpmDx = nx
            patchOv.rpmDy = ny
          } else if (d.id === 'gear') {
            patchOv.gearDx = nx
            patchOv.gearDy = ny
          } else if (d.id === 'widget') {
            patchOv.widDx = nx
            patchOv.widDy = ny
          } else if (d.id === 'hb') {
            patchOv.hbDx = nx
            patchOv.hbDy = ny
          }
          onChangeConfig({ themeCustom: { ...(curCfg.themeCustom ?? {}), [tid]: patchOv } }, false)
          return
        }

        let nx = clampNum(Math.round(d.origX + dx), 0, UI_SIZE)
        let ny = clampNum(Math.round(d.origY + dy), 0, UI_SIZE)
        const nearX = Math.abs(nx - UI_CX) <= 4
        const nearY = Math.abs(ny - UI_CY) <= 4
        if (nearX) nx = UI_CX
        if (nearY) ny = UI_CY
        setSnapLineX(nearX ? UI_CX : null)
        setSnapLineY(nearY ? UI_CY : null)

        if (d.id === 'speed') onChangeConfig({ spdX: nx, spdY: ny }, false)
        else if (d.id === 'rpm') onChangeConfig({ rpmX: nx, rpmY: ny }, false)
        else if (d.id === 'gear') onChangeConfig({ gearX: nx, gearY: ny }, false)
        else if (d.id === 'widget') onChangeConfig({ widgetX: nx, widgetY: ny }, false)
      } else {
        const curCfg = latestRef.current.config
        const delta = Math.max(-180, Math.min(180, dx * d.sx * 0.5 + dy * d.sy * 0.5))
        const scaleFactor = 1 + delta / Math.max(40, d.boxH * 1.1)
        if (curCfg.themeId !== 0) {
          const tid = curCfg.themeId
          const existing = curCfg.themeCustom?.[tid]
          const bStyle = getBaseThemeStyle(tid)
          const patchOv = {
            ...(existing?.enabled
              ? existing
              : {
                  enabled: true,
                  bg: hexToRgb565(bStyle.bg),
                  surface: hexToRgb565(bStyle.surface),
                  border: hexToRgb565(bStyle.border),
                  ring: hexToRgb565(bStyle.ring),
                  track: hexToRgb565(bStyle.track),
                  text: hexToRgb565(bStyle.text),
                  dim: hexToRgb565(bStyle.dim),
                  accent: hexToRgb565(bStyle.accent),
                  ok: hexToRgb565(bStyle.ok),
                  warn: hexToRgb565(bStyle.warn),
                  err: hexToRgb565(bStyle.err),
                  hb: hexToRgb565(bStyle.hb),
                  cardRadius: bStyle.cardRadius,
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
                  spdPct: 100,
                  rpmPct: 100,
                  gearPct: 100,
                  widPct: 100,
                }),
            enabled: true,
          }
          const nextPct = clampNum(Math.round(d.origSize * scaleFactor), 50, 160)
          if (d.id === 'speed') patchOv.spdPct = nextPct
          else if (d.id === 'rpm') patchOv.rpmPct = nextPct
          else if (d.id === 'gear') patchOv.gearPct = nextPct
          else if (d.id === 'widget') patchOv.widPct = nextPct
          onChangeConfig({ themeCustom: { ...(curCfg.themeCustom ?? {}), [tid]: patchOv } }, false)
          return
        }
        const maxS = d.id === 'widget' ? 3.0 : 6.0
        const nextSize = clampNum(Number((d.origSize * scaleFactor).toFixed(2)), 0.25, maxS)
        if (d.id === 'speed') onChangeConfig({ szSpeed: nextSize }, false)
        else if (d.id === 'rpm') onChangeConfig({ szRpm: nextSize }, false)
        else if (d.id === 'gear') onChangeConfig({ szGear: nextSize }, false)
        else if (d.id === 'widget') onChangeConfig({ szWidget: nextSize }, false)
      }
    }

    const onUp = () => {
      const d = dragRef.current
      if (!d) return
      dragRef.current = null
      setSnapLineX(null)
      setSnapLineY(null)
      if (d.moved) {
        onChangeConfig({}, true)
      }
    }

    window.addEventListener('pointermove', onMove)
    window.addEventListener('pointerup', onUp)
    window.addEventListener('pointercancel', onUp)
    return () => {
      window.removeEventListener('pointermove', onMove)
      window.removeEventListener('pointerup', onUp)
      window.removeEventListener('pointercancel', onUp)
    }
  }, [zoom, onChangeConfig])

  const beginMoveLayer = (id: DraggableLayerId, b: LayerBox, e: React.PointerEvent) => {
    let origX = 0
    let origY = 0
    if (config.themeId !== 0) {
      const tl = getThemeLayout(config.themeId, config)
      origX =
        id === 'speed'
          ? tl.spdDx
          : id === 'rpm'
            ? tl.rpmDx
            : id === 'gear'
              ? tl.gearDx
              : id === 'widget'
                ? tl.widDx
                : tl.hbDx
      origY =
        id === 'speed'
          ? tl.spdDy
          : id === 'rpm'
            ? tl.rpmDy
            : id === 'gear'
              ? tl.gearDy
              : id === 'widget'
                ? tl.widDy
                : tl.hbDy
    } else if (id !== 'hb') {
      origX =
        id === 'speed'
          ? config.spdX
          : id === 'rpm'
            ? config.rpmX
            : id === 'gear'
              ? config.gearX
              : config.widgetX
      origY =
        id === 'speed'
          ? config.spdY
          : id === 'rpm'
            ? config.rpmY
            : id === 'gear'
              ? config.gearY
              : config.widgetY
    } else {
      return
    }
    dragRef.current = {
      kind: 'move',
      id,
      startX: e.clientX,
      startY: e.clientY,
      origX,
      origY,
      zeroCx: config.themeId !== 0 ? b.cx - origX : UI_CX,
      zeroCy: config.themeId !== 0 ? b.cy - origY : UI_CY,
      moved: false,
    }
  }

  const handleCanvasPointerDown = (e: React.PointerEvent<SVGSVGElement>) => {
    if (mode !== 'edit' || screen !== 0) return
    e.preventDefault()
    const rect = e.currentTarget.getBoundingClientRect()
    const pt = {
      x: ((e.clientX - rect.left) / rect.width) * UI_SIZE,
      y: ((e.clientY - rect.top) / rect.height) * UI_SIZE,
    }

    /* Prefer dragging the currently selected draggable layer if clicking inside its box */
    const selBox = boxesRef.current[selected]
    if (
      selBox &&
      selBox.draggable &&
      (selected === 'speed' || selected === 'rpm' || selected === 'gear' || selected === 'widget' || selected === 'hb') &&
      pt.x >= selBox.x - 4 &&
      pt.x <= selBox.x + selBox.w + 4 &&
      pt.y >= selBox.y - 4 &&
      pt.y <= selBox.y + selBox.h + 4
    ) {
      beginMoveLayer(selected, selBox, e)
      return
    }

    const order: SelectionId[] = ['hb', 'widget', 'gear', 'speed', 'rpm', 'spdArc', 'rpmArc', 'outerRing']
    for (const id of order) {
      const b = boxesRef.current[id]
      if (!b) continue
      if (config.themeId === 0 && (id === 'rpmArc' || id === 'spdArc' || id === 'outerRing')) {
        const dist = Math.hypot(pt.x - UI_CX, pt.y - UI_CY)
        const rOut = id === 'rpmArc' ? config.rOut : id === 'spdArc' ? config.spdROut : 177
        const thick = id === 'rpmArc' ? config.thick : id === 'spdArc' ? config.spdThick : 8
        if (dist <= rOut + 6 && dist >= Math.max(0, rOut - thick - 6)) {
          onSelect(id)
          return
        }
        continue
      }
      if (config.themeId !== 0 && id === 'outerRing') {
        const dist = Math.hypot(pt.x - UI_CX, pt.y - UI_CY)
        if (dist >= 164 && dist <= 182) {
          onSelect(id)
          return
        }
        continue
      }
      if (pt.x >= b.x - 4 && pt.x <= b.x + b.w + 4 && pt.y >= b.y - 4 && pt.y <= b.y + b.h + 4) {
        onSelect(id)
        if (b.draggable && (id === 'speed' || id === 'rpm' || id === 'gear' || id === 'widget' || id === 'hb')) {
          beginMoveLayer(id, b, e)
        }
        return
      }
    }
  }

  const startResize = (id: DraggableLayerId, sx: -1 | 1, sy: -1 | 1, e: React.PointerEvent) => {
    e.stopPropagation()
    e.preventDefault()
    const b = boxesRef.current[id]
    if (!b) return
    let origSize = 100
    if (config.themeId !== 0) {
      const ov = config.themeCustom?.[config.themeId]
      origSize =
        id === 'speed'
          ? (ov?.spdPct || 100)
          : id === 'rpm'
            ? (ov?.rpmPct || 100)
            : id === 'gear'
              ? (ov?.gearPct || 100)
              : (ov?.widPct || 100)
    } else {
      origSize =
        id === 'speed'
          ? config.szSpeed
          : id === 'rpm'
            ? config.szRpm
            : id === 'gear'
              ? config.szGear
              : config.szWidget
    }
    dragRef.current = {
      kind: 'resize',
      id,
      startX: e.clientX,
      startY: e.clientY,
      origSize,
      boxH: b.h,
      sx,
      sy,
      moved: false,
    }
  }

  /* Paint captured real RP2040 frame into the mirror canvas below preview */
  useEffect(() => {
    const mc = mirrorCanvasRef.current
    if (!mc || !mirrorFrame) return
    const ctx = mc.getContext('2d')
    if (!ctx) return
    const off = document.createElement('canvas')
    off.width = mirrorFrame.width
    off.height = mirrorFrame.height
    const octx = off.getContext('2d')
    if (!octx) return
    const img = octx.createImageData(mirrorFrame.width, mirrorFrame.height)
    img.data.set(mirrorFrame.rgba)
    octx.putImageData(img, 0, 0)
    ctx.clearRect(0, 0, UI_SIZE, UI_SIZE)
    ctx.imageSmoothingEnabled = mirrorFrame.width !== UI_SIZE
    ctx.drawImage(off, 0, 0, UI_SIZE, UI_SIZE)
  }, [mirrorFrame])

  const handleDownloadMirrorPng = () => {
    const mc = mirrorCanvasRef.current
    if (!mc || !mirrorFrame) return
    const a = document.createElement('a')
    a.href = mc.toDataURL('image/png')
    a.download = `rp2040-screen-${mirrorFrame.width}x${mirrorFrame.height}.png`
    a.click()
  }

  const activeBox = mode === 'edit' && screen === 0 ? boxes[selected] : undefined
  const isTextSelected = selected === 'speed' || selected === 'rpm' || selected === 'gear' || selected === 'widget'
  const showMirrorPanel = connected && (mirrorLive || mirrorFrame !== null)

  return (
    <main
      className={cn(
        'studio-grid fixed inset-0 flex flex-col items-center overflow-y-auto overflow-x-hidden py-14 pb-24',
        showMirrorPanel ? 'justify-start' : 'justify-center',
      )}
    >
      {/* Screen switcher + Rotation indicator */}
      <div className="mb-3 flex flex-wrap items-center justify-center gap-3 text-xs text-zinc-400 select-none z-10 mt-10">
        <div className="flex items-center rounded-lg bg-zinc-900/90 border border-[var(--border)] p-0.5">
          {MENU_TABS.map((t) => (
            <button
              key={t.id}
              type="button"
              onClick={() => onScreenChange(t.id)}
              className={cn(
                'px-2 py-0.5 rounded text-[11px] font-medium transition-colors cursor-pointer',
                screen === t.id ? 'bg-blue-500/25 text-blue-200' : 'text-zinc-400 hover:text-white',
              )}
            >
              {t.label}
            </button>
          ))}
        </div>

        <div className="flex items-center gap-1.5">
          <button
            type="button"
            onClick={onRotatePrev}
            className="p-1 rounded hover:bg-zinc-800/80 hover:text-white cursor-pointer"
            aria-label="Повернуть против часовой"
          >
            <ChevronLeft className="h-3.5 w-3.5" />
          </button>
          <span className="font-medium text-zinc-300 tracking-tight text-[11px]">
            {SCREEN_LABELS[config.rotation]}
          </span>
          <button
            type="button"
            onClick={onRotateNext}
            className="p-1 rounded hover:bg-zinc-800/80 hover:text-white cursor-pointer"
            aria-label="Повернуть по часовой"
          >
            <ChevronRight className="h-3.5 w-3.5" />
          </button>
        </div>

        {connected && (
          <div className="flex items-center gap-1 rounded-lg bg-zinc-900/90 border border-[var(--border)] p-0.5">
            <button
              type="button"
              onClick={() => onMirrorLiveChange(!mirrorLive)}
              className={cn(
                'flex items-center gap-1 px-2 py-0.5 rounded text-[11px] font-medium transition-colors cursor-pointer',
                mirrorLive ? 'bg-emerald-500/25 text-emerald-300' : 'text-zinc-400 hover:text-white',
              )}
              title="Потоковое зеркало реального рендера RP2040 под превью"
            >
              <Radio className={cn('h-3 w-3', mirrorLive && 'animate-pulse')} />
              Плата Live
            </button>
            <button
              type="button"
              onClick={onMirrorSnap}
              className="flex items-center gap-1 px-1.5 py-0.5 rounded text-[11px] text-zinc-400 hover:text-white cursor-pointer"
              title="Снять 1 кадр 360×360 с платы"
            >
              <Camera className="h-3 w-3" />
            </button>
          </div>
        )}
      </div>

      {/* Round GC9B72 Cluster Bezel Frame */}
      <div
        className="relative transition-transform duration-150"
        style={{
          width: UI_SIZE + 28,
          height: UI_SIZE + 28,
          transform: `scale(${zoom})`,
        }}
      >
        <div
          className="relative w-full h-full rounded-full p-[14px]"
          style={{
            background: 'linear-gradient(145deg, #252830 0%, #101216 55%, #1c1f26 100%)',
            boxShadow:
              '0 32px 80px rgba(0,0,0,0.75), 0 0 0 1px rgba(255,255,255,0.08) inset, 0 0 0 2px #090a0d',
          }}
        >
          {/* Physical FPC ribbon indicator */}
          <div
            className="absolute inset-0 pointer-events-none transition-transform duration-200"
            style={{ transform: `rotate(${-config.rotation * 90}deg)` }}
          >
            <div className="absolute -bottom-2.5 left-1/2 -translate-x-1/2 w-16 h-2.5 rounded-b bg-zinc-700/80 border border-zinc-600/60" />
          </div>

          <div
            className="relative w-[360px] h-[360px] rounded-full overflow-hidden bg-black"
            style={{
              boxShadow: '0 0 0 1px rgba(255,255,255,0.06) inset',
            }}
          >
            <canvas
              ref={canvasRef}
              width={UI_SIZE}
              height={UI_SIZE}
              className="block w-[360px] h-[360px]"
            />

            {/* Interactive SVG Selection Overlay */}
            <svg
              viewBox={`0 0 ${UI_SIZE} ${UI_SIZE}`}
              className={cn(
                'absolute inset-0 w-full h-full select-none',
                mode === 'edit' && screen === 0
                  ? 'cursor-crosshair touch-none'
                  : 'pointer-events-none',
              )}
              onPointerDown={handleCanvasPointerDown}
            >
              {snapLineX !== null && (
                <line x1={snapLineX} y1={0} x2={snapLineX} y2={UI_SIZE} stroke="#3b82f6" strokeWidth={0.8} strokeDasharray="3 3" opacity={0.85} />
              )}
              {snapLineY !== null && (
                <line x1={0} y1={snapLineY} x2={UI_SIZE} y2={snapLineY} stroke="#3b82f6" strokeWidth={0.8} strokeDasharray="3 3" opacity={0.85} />
              )}

              {activeBox && (
                <g pointerEvents="none">
                  {config.themeId === 0 && (selected === 'rpmArc' || selected === 'spdArc' || selected === 'outerRing') ? (
                    <circle
                      cx={UI_CX}
                      cy={UI_CY}
                      r={
                        selected === 'rpmArc'
                          ? config.rOut
                          : selected === 'spdArc'
                            ? config.spdROut
                            : 177
                      }
                      fill="none"
                      stroke="#3b82f6"
                      strokeWidth={1.2}
                      strokeDasharray="4 3"
                    />
                  ) : (
                    <>
                      <rect
                        x={activeBox.x}
                        y={activeBox.y}
                        width={activeBox.w}
                        height={activeBox.h}
                        fill="rgba(59,130,246,0.06)"
                        stroke="#3b82f6"
                        strokeWidth={1.25}
                      />
                      <line x1={activeBox.cx - 4} y1={activeBox.cy} x2={activeBox.cx + 4} y2={activeBox.cy} stroke="#3b82f6" strokeWidth={1} />
                      <line x1={activeBox.cx} y1={activeBox.cy - 4} x2={activeBox.cx} y2={activeBox.cy + 4} stroke="#3b82f6" strokeWidth={1} />
                    </>
                  )}
                </g>
              )}

              {activeBox && isTextSelected && activeBox.resizable && (
                <>
                  {(
                    [
                      [activeBox.x, activeBox.y, -1, -1, 'cursor-nwse-resize'],
                      [activeBox.x + activeBox.w, activeBox.y, 1, -1, 'cursor-nesw-resize'],
                      [activeBox.x, activeBox.y + activeBox.h, -1, 1, 'cursor-nesw-resize'],
                      [activeBox.x + activeBox.w, activeBox.y + activeBox.h, 1, 1, 'cursor-nwse-resize'],
                    ] as const
                  ).map(([hx, hy, sx, sy, cursorCls], idx) => (
                    <g
                      key={idx}
                      className={cursorCls}
                      onPointerDown={(e) => startResize(selected, sx, sy, e)}
                    >
                      <rect
                        x={hx - 8}
                        y={hy - 8}
                        width={16}
                        height={16}
                        fill="transparent"
                      />
                      <rect
                        x={hx - 3.5}
                        y={hy - 3.5}
                        width={7}
                        height={7}
                        rx={1}
                        fill="#ffffff"
                        stroke="#3b82f6"
                        strokeWidth={1.5}
                      />
                    </g>
                  ))}
                </>
              )}
            </svg>
          </div>
        </div>
      </div>

      {/* Real-time RP2040 Display Mirror directly below Studio preview */}
      {showMirrorPanel && (
        <div className="mt-4 z-10 flex flex-col items-center gap-2 select-none">
          <div className="flex flex-wrap items-center justify-center gap-2 rounded-xl border border-[var(--border)] bg-zinc-950/90 px-3 py-1.5 text-[11px]">
            <span className="flex items-center gap-1.5 font-semibold text-zinc-200">
              <span
                className={cn(
                  'h-2 w-2 rounded-full',
                  mirrorLive ? 'bg-emerald-400 animate-pulse' : 'bg-zinc-500',
                )}
              />
              Реальный экран RP2040
            </span>
            {mirrorFrame && (
              <span className="font-mono text-[10px] text-zinc-400 tabular-nums">
                {mirrorFrame.width}×{mirrorFrame.height} ·{' '}
                {mirrorLive ? `${mirrorFps.toFixed(1)} FPS` : `${mirrorFrame.elapsedMs} мс`} ·{' '}
                {(mirrorFrame.bytesRx / 1024).toFixed(1)} КБ
              </span>
            )}
            <div className="flex items-center rounded bg-zinc-900 border border-[var(--border)] p-0.5">
              <button
                type="button"
                onClick={() => onMirrorScaleChange(2)}
                className={cn(
                  'px-1.5 py-0.5 rounded text-[10px] font-mono cursor-pointer',
                  mirrorScale === 2 ? 'bg-blue-500/25 text-blue-200' : 'text-zinc-400 hover:text-white',
                )}
              >
                180p · быстро
              </button>
              <button
                type="button"
                onClick={() => onMirrorScaleChange(1)}
                className={cn(
                  'px-1.5 py-0.5 rounded text-[10px] font-mono cursor-pointer',
                  mirrorScale === 1 ? 'bg-blue-500/25 text-blue-200' : 'text-zinc-400 hover:text-white',
                )}
              >
                360p · 1:1
              </button>
            </div>
            {mirrorFrame && (
              <button
                type="button"
                onClick={handleDownloadMirrorPng}
                className="flex items-center gap-1 rounded bg-zinc-800 hover:bg-zinc-700 px-1.5 py-0.5 text-[10px] text-zinc-200 cursor-pointer"
                title="Скачать PNG с платы"
              >
                <Download className="h-3 w-3" /> PNG
              </button>
            )}
          </div>

          {mirrorErr && (
            <div className="text-[10.5px] text-red-400 font-mono">{mirrorErr}</div>
          )}

          <div
            className="relative rounded-full p-[10px]"
            style={{
              width: 260,
              height: 260,
              background: 'linear-gradient(145deg, #1f2430 0%, #0d0f14 60%, #171b24 100%)',
              boxShadow:
                '0 18px 44px rgba(0,0,0,0.65), 0 0 0 1px rgba(16,185,129,0.22) inset, 0 0 0 1px #090a0d',
            }}
          >
            <div className="relative w-[240px] h-[240px] rounded-full overflow-hidden bg-black">
              <canvas
                ref={mirrorCanvasRef}
                width={UI_SIZE}
                height={UI_SIZE}
                className="block w-[240px] h-[240px]"
              />
              {!mirrorFrame && (
                <div className="absolute inset-0 flex items-center justify-center text-[11px] font-mono text-zinc-500">
                  Захват кадра...
                </div>
              )}
            </div>
          </div>
        </div>
      )}

      {/* Bottom Floating Simulation Dock */}
      <div className="studio-panel fixed bottom-3 left-1/2 -translate-x-1/2 z-20 rounded-xl px-3.5 py-2 flex flex-wrap items-center gap-4 max-w-[calc(100vw-2rem)]">
        <div className="flex items-center gap-2 min-w-[140px]">
          <span className="text-[10px] font-semibold uppercase text-zinc-500">ОБ/МИН</span>
          <Slider
            value={[preview.prevRpm]}
            min={0}
            max={config.rpmMax}
            step={100}
            onValueChange={([v]) => onChangePreview({ prevRpm: v })}
            className="w-24"
          />
          <span className="w-11 text-right text-[11px] font-mono tabular-nums text-zinc-200">
            {preview.prevRpm}
          </span>
        </div>

        <div className="flex items-center gap-2 min-w-[130px]">
          <span className="text-[10px] font-semibold uppercase text-zinc-500">КМ/Ч</span>
          <Slider
            value={[preview.prevSpd]}
            min={0}
            max={Math.max(100, config.spdMax)}
            step={1}
            onValueChange={([v]) => onChangePreview({ prevSpd: v })}
            className="w-20"
          />
          <span className="w-7 text-right text-[11px] font-mono tabular-nums text-zinc-200">
            {preview.prevSpd}
          </span>
        </div>

        <div className="flex items-center gap-1">
          {['N', '1', '2', '3', '4', '5', '6'].map((label, idx) => (
            <button
              key={label}
              type="button"
              onClick={() => onChangePreview({ prevGear: idx })}
              className={cn(
                'h-6 w-6 rounded text-[11px] font-mono font-semibold transition-colors cursor-pointer',
                preview.prevGear === idx
                  ? 'bg-blue-500 text-white'
                  : 'bg-zinc-800/80 text-zinc-400 hover:text-white',
              )}
            >
              {label}
            </button>
          ))}
        </div>

        <label title="Дальний свет" className="flex items-center gap-1.5 cursor-pointer text-[11px] text-zinc-300">
          <SunMedium className={cn('h-3.5 w-3.5', preview.prevHb ? 'text-sky-400' : 'text-zinc-500')} />
          <Switch
            checked={preview.prevHb}
            onCheckedChange={(v) => onChangePreview({ prevHb: v })}
          />
        </label>
      </div>
    </main>
  )
}
