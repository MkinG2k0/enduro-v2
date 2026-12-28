import { useCallback, useEffect, useMemo, useRef, useState } from 'react'
import { TooltipProvider } from '@/components/ui/tooltip'
import { TopToolbar } from '@/components/TopToolbar'
import { LeftSidebar } from '@/components/LeftSidebar'
import { RightInspector } from '@/components/RightInspector'
import { ClusterCanvas } from '@/components/ClusterCanvas'
import { ExportDialog } from '@/components/ExportDialog'
import { CapturedFrame, EnduroSerial, buildSetLine, buildThemeResetLine } from '@/lib/serial'
import {
  BUILTIN_PROFILES,
  BlackboxFile,
  BlackboxInfo,
  BlackboxRow,
  BoardStats,
  ClusterConfig,
  CustomThemeId,
  DEFAULTS,
  DEFAULT_PREVIEW,
  DEFAULT_STATS,
  DiagTelemetry,
  PreviewScreen,
  PreviewState,
  SelectionId,
  StudioMode,
  clampNum,
  diffConfigKeys,
  hexToRgb565,
} from '@/lib/types'
import { getBaseThemeStyle } from '@/lib/renderThemes'

const STORAGE_PROFILES_KEY = 'enduro-studio-profiles-v21'
const STORAGE_CURRENT_KEY = 'enduro-studio-current-v21'

const DEMO_KEYS = [
  { ms: 0, rpm: 1200, spd: 0, gear: 0, hb: false },
  { ms: 2000, rpm: 1200, spd: 0, gear: 0, hb: false },
  { ms: 2300, rpm: 7000, spd: 40, gear: 2, hb: false },
  { ms: 5000, rpm: 7000, spd: 58, gear: 2, hb: false },
  { ms: 5300, rpm: 9800, spd: 90, gear: 4, hb: true },
  { ms: 8000, rpm: 9800, spd: 105, gear: 5, hb: true },
  { ms: 8300, rpm: 1500, spd: 20, gear: 0, hb: false },
  { ms: 11000, rpm: 1200, spd: 0, gear: 0, hb: false },
]

function loadStoredConfig(): ClusterConfig {
  try {
    const raw =
      localStorage.getItem(STORAGE_CURRENT_KEY) ??
      localStorage.getItem('enduro-studio-current-v20') ??
      localStorage.getItem('enduro-studio-current-v19') ??
      localStorage.getItem('enduro-studio-current-v18')
    if (!raw) return { ...DEFAULTS }
    return { ...DEFAULTS, ...JSON.parse(raw) }
  } catch {
    return { ...DEFAULTS }
  }
}

function loadUserProfiles(): Record<string, ClusterConfig> {
  try {
    const raw =
      localStorage.getItem(STORAGE_PROFILES_KEY) ??
      localStorage.getItem('enduro-studio-profiles-v20') ??
      localStorage.getItem('enduro-studio-profiles-v19') ??
      localStorage.getItem('enduro-studio-profiles-v18')
    if (!raw) return {}
    const parsed = JSON.parse(raw)
    const out: Record<string, ClusterConfig> = {}
    for (const [k, v] of Object.entries(parsed)) {
      out[k] = { ...DEFAULTS, ...(v as Partial<ClusterConfig>) }
    }
    return out
  } catch {
    return {}
  }
}

interface HistoryState {
  entries: ClusterConfig[]
  index: number
  present: ClusterConfig
}

const MAX_HISTORY = 60
const COALESCE_MS = 400

function isTextEditable(el: EventTarget | null): boolean {
  if (!(el instanceof HTMLElement)) return false
  if (el.tagName === 'TEXTAREA' || el.isContentEditable) return true
  if (el.tagName === 'INPUT') {
    const t = (el as HTMLInputElement).type.toLowerCase()
    return t === 'text' || t === 'number' || t === 'search' || t === 'password' || t === 'url' || t === 'email'
  }
  return false
}

export default function App() {
  const [hist, setHist] = useState<HistoryState>(() => {
    const initial = loadStoredConfig()
    return { entries: [initial], index: 0, present: initial }
  })
  const config = hist.present
  const canUndo = hist.index > 0
  const canRedo = hist.index < hist.entries.length - 1

  const [preview, setPreview] = useState<PreviewState>(DEFAULT_PREVIEW)
  const [selected, setSelected] = useState<SelectionId>('speed')
  const [mode, setMode] = useState<StudioMode>('edit')
  const [screen, setScreen] = useState<PreviewScreen>(0)
  const [zoom, setZoom] = useState(1.0)
  const [exportOpen, setExportOpen] = useState(false)

  const [userProfiles, setUserProfiles] = useState<Record<string, ClusterConfig>>(loadUserProfiles)
  const [activeProfile, setActiveProfile] = useState<string | null>(null)

  /* Web Serial + Bidirectional Pull / Diff state */
  const [connected, setConnected] = useState(false)
  const [pulling, setPulling] = useState(false)
  const [boardConfig, setBoardConfig] = useState<ClusterConfig | null>(null)
  const [serStatus, setSerStatus] = useState('Отключено. Нужен Chrome / Edge.')
  const [serBad, setSerBad] = useState(false)
  const [serLog, setSerLog] = useState('')
  const [livePush, setLivePush] = useState(true)

  /* Diagnostics, Stats, Blackbox state */
  const [diag, setDiag] = useState<DiagTelemetry | null>(null)
  const [stats, setStats] = useState<BoardStats>(DEFAULT_STATS)
  const [bbInfo, setBbInfo] = useState<BlackboxInfo | null>(null)
  const [bbFiles, setBbFiles] = useState<BlackboxFile[]>([])
  const [bbSelectedFile, setBbSelectedFile] = useState<string | null>(null)
  const [bbRows, setBbRows] = useState<BlackboxRow[]>([])
  const [bbLoading, setBbLoading] = useState(false)

  /* Real-time RP2040 display mirror state */
  const [mirrorLive, setMirrorLive] = useState(false)
  const [mirrorScale, setMirrorScale] = useState<1 | 2>(2)
  const [mirrorFrame, setMirrorFrame] = useState<CapturedFrame | null>(null)
  const [mirrorFps, setMirrorFps] = useState(0)
  const [mirrorErr, setMirrorErr] = useState<string | null>(null)

  const diffKeys = useMemo(
    () => (boardConfig ? diffConfigKeys(config, boardConfig) : []),
    [config, boardConfig],
  )

  const serialRef = useRef<EnduroSerial | null>(null)
  const pushTimerRef = useRef<number>(0)
  const lastEditRef = useRef<{ sig: string; at: number }>({ sig: '', at: 0 })
  const configRef = useRef(config)
  const previewRef = useRef(preview)
  const modeRef = useRef(mode)
  configRef.current = config
  previewRef.current = preview
  modeRef.current = mode

  useEffect(() => {
    serialRef.current = new EnduroSerial({
      onLog: (chunk) => setSerLog((prev) => (prev + chunk).slice(-6000)),
      onStatus: (isConn, msg, bad) => {
        setConnected(isConn)
        setSerStatus(msg)
        setSerBad(Boolean(bad))
        if (!isConn) {
          setBoardConfig(null)
          setDiag(null)
          setMirrorLive(false)
          setMirrorFrame(null)
          setMirrorErr(null)
        }
      },
      onDiag: (d) => setDiag(d),
      onStats: (s) => setStats(s),
      onLogStatus: (info) => setBbInfo(info),
    })
    return () => {
      serialRef.current?.disconnect()
    }
  }, [])

  /* Persist current config */
  useEffect(() => {
    try {
      localStorage.setItem(STORAGE_CURRENT_KEY, JSON.stringify(config))
    } catch {
      /* ignore */
    }
  }, [config])

  /* Automatically enable/disable live DIAG stream when switching to/from diag panel */
  useEffect(() => {
    if (!connected || !serialRef.current?.isConnected) return
    if (selected === 'diag') {
      serialRef.current.send('DIAG 1').catch(() => {})
      serialRef.current.send('STATS').catch(() => {})
    } else {
      serialRef.current.send('DIAG 0').catch(() => {})
    }
  }, [selected, connected])

  /* Real-time pull-based RP2040 framebuffer mirror loop */
  useEffect(() => {
    if (!connected || !mirrorLive) return
    let cancelled = false
    let emaFps = 0
    const run = async () => {
      while (!cancelled && serialRef.current?.isConnected) {
        if (serialRef.current.isBusy) {
          await new Promise((r) => setTimeout(r, 30))
          continue
        }
        try {
          const t0 = performance.now()
          const frame = await serialRef.current.captureScreen(mirrorScale)
          if (cancelled) break
          const dt = Math.max(1, performance.now() - t0)
          const instFps = 1000 / dt
          emaFps = emaFps === 0 ? instFps : emaFps * 0.65 + instFps * 0.35
          setMirrorFrame(frame)
          setMirrorFps(emaFps)
          setMirrorErr(null)
        } catch (err) {
          if (cancelled) break
          setMirrorErr(err instanceof Error ? err.message : String(err))
          await new Promise((r) => setTimeout(r, 400))
        }
        /* Brief yield so live USB edits & sliders can interleave cleanly */
        await new Promise((r) => setTimeout(r, 12))
      }
    }
    run()
    return () => {
      cancelled = true
    }
  }, [connected, mirrorLive, mirrorScale])

  const handleMirrorSnap = useCallback(async () => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    setMirrorErr(null)
    try {
      const frame = await ser.captureScreen(1)
      setMirrorFrame(frame)
    } catch (err) {
      setMirrorErr(err instanceof Error ? err.message : String(err))
    }
  }, [])

  /* Schedule debounced Web Serial push */
  const schedulePush = useCallback(() => {
    if (!livePush || !serialRef.current?.isConnected) return
    window.clearTimeout(pushTimerRef.current)
    pushTimerRef.current = window.setTimeout(async () => {
      try {
        await serialRef.current?.pushAll(
          configRef.current,
          previewRef.current,
          modeRef.current !== 'demo',
        )
      } catch (err) {
        setSerBad(true)
        setSerStatus(`Ошибка записи: ${err instanceof Error ? err.message : String(err)}`)
      }
    }, 180)
  }, [livePush])

  const commitConfig = useCallback(
    (patch: Partial<ClusterConfig>, commit = true, skipPush = false) => {
      const keys = Object.keys(patch)
      const now = performance.now()
      const sig = keys.length > 0 ? [...keys].sort().join(',') : ''

      setHist((prev) => {
        const next = keys.length > 0 ? { ...prev.present, ...patch } : prev.present
        if (!commit) {
          return { ...prev, present: next }
        }
        const currentEntry = prev.entries[prev.index]
        if (currentEntry && JSON.stringify(currentEntry) === JSON.stringify(next)) {
          return { ...prev, present: next }
        }
        const shouldCoalesce =
          sig !== '' &&
          lastEditRef.current.sig === sig &&
          now - lastEditRef.current.at < COALESCE_MS &&
          prev.index > 0

        if (shouldCoalesce) {
          const entries = prev.entries.slice(0, prev.index + 1)
          entries[entries.length - 1] = next
          lastEditRef.current = { sig, at: now }
          return { entries, index: entries.length - 1, present: next }
        }

        const sliced = prev.entries.slice(0, prev.index + 1)
        const updated = [...sliced, next]
        const entries = updated.length > MAX_HISTORY ? updated.slice(updated.length - MAX_HISTORY) : updated
        lastEditRef.current = { sig, at: now }
        return { entries, index: entries.length - 1, present: next }
      })

      if (commit && keys.length > 0) {
        setActiveProfile(null)
      }
      if (!skipPush) {
        schedulePush()
      }
    },
    [schedulePush],
  )

  const handleUndo = useCallback(() => {
    lastEditRef.current = { sig: '', at: 0 }
    setHist((prev) => {
      if (prev.index <= 0) return prev
      const nextIdx = prev.index - 1
      return { ...prev, index: nextIdx, present: prev.entries[nextIdx] }
    })
    setActiveProfile(null)
    schedulePush()
  }, [schedulePush])

  const handleRedo = useCallback(() => {
    lastEditRef.current = { sig: '', at: 0 }
    setHist((prev) => {
      if (prev.index >= prev.entries.length - 1) return prev
      const nextIdx = prev.index + 1
      return { ...prev, index: nextIdx, present: prev.entries[nextIdx] }
    })
    setActiveProfile(null)
    schedulePush()
  }, [schedulePush])

  const handlePreviewChange = useCallback((patch: Partial<PreviewState>) => {
    setPreview((prev) => {
      const next = { ...prev, ...patch }
      if (serialRef.current?.isConnected && modeRef.current !== 'demo') {
        serialRef.current.send(buildSetLine(next)).catch(() => {})
      }
      return next
    })
  }, [])

  /* Synthetic Demo animation loop */
  useEffect(() => {
    if (mode !== 'demo') return
    const t0 = performance.now()
    const id = window.setInterval(() => {
      const t = (performance.now() - t0) % 11000
      let i = 0
      while (i + 1 < DEMO_KEYS.length && t >= DEMO_KEYS[i + 1].ms) i++
      const a = DEMO_KEYS[i]
      const b = DEMO_KEYS[Math.min(i + 1, DEMO_KEYS.length - 1)]
      const span = Math.max(1, b.ms - a.ms)
      const u = Math.max(0, Math.min(1, (t - a.ms) / span))
      setPreview({
        prevRpm: Math.round(a.rpm + (b.rpm - a.rpm) * u),
        prevSpd: Math.round(a.spd + (b.spd - a.spd) * u),
        prevGear: b.gear,
        prevHb: b.hb,
      })
    }, 60)
    return () => window.clearInterval(id)
  }, [mode])

  const handleModeChange = async (next: StudioMode) => {
    setMode(next)
    if (!serialRef.current?.isConnected) return
    if (next === 'demo') {
      await serialRef.current.send('DEMO 1')
    } else if (next === 'live') {
      await serialRef.current.send('LIVE 1')
      await serialRef.current.pushAll(configRef.current, previewRef.current, true)
    } else {
      await serialRef.current.send('LIVE 1')
    }
  }

  const handleScreenChange = (next: PreviewScreen) => {
    setScreen(next)
    if (serialRef.current?.isConnected) {
      serialRef.current.send(`SCREEN ${next}`).catch(() => {})
    }
  }

  /* Keyboard shortcuts */
  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      const mod = e.ctrlKey || e.metaKey
      if (mod && !e.altKey) {
        if (isTextEditable(e.target)) return
        if (e.code === 'KeyZ') {
          e.preventDefault()
          if (e.shiftKey) handleRedo()
          else handleUndo()
          return
        }
        if (e.code === 'KeyY' && !e.shiftKey) {
          e.preventDefault()
          handleRedo()
          return
        }
      }

      if (isTextEditable(e.target)) return
      if (e.target instanceof HTMLSelectElement) return
      if (mode !== 'edit' || screen !== 0) return
      const step = e.shiftKey ? 5 : 1
      let dx = 0
      let dy = 0
      if (e.key === 'ArrowLeft') dx = -step
      else if (e.key === 'ArrowRight') dx = step
      else if (e.key === 'ArrowUp') dy = -step
      else if (e.key === 'ArrowDown') dy = step
      else return

      if (config.themeId !== 0) {
        if (selected !== 'speed' && selected !== 'rpm' && selected !== 'gear' && selected !== 'widget' && selected !== 'hb') return
        e.preventDefault()
        const tid = config.themeId
        const existing = config.themeCustom?.[tid]
        const b = getBaseThemeStyle(tid)
        const ov = {
          ...(existing?.enabled
            ? existing
            : {
                enabled: true,
                bg: hexToRgb565(b.bg),
                surface: hexToRgb565(b.surface),
                border: hexToRgb565(b.border),
                ring: hexToRgb565(b.ring),
                track: hexToRgb565(b.track),
                text: hexToRgb565(b.text),
                dim: hexToRgb565(b.dim),
                accent: hexToRgb565(b.accent),
                ok: hexToRgb565(b.ok),
                warn: hexToRgb565(b.warn),
                err: hexToRgb565(b.err),
                hb: hexToRgb565(b.hb),
                cardRadius: b.cardRadius,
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
        if (selected === 'speed') {
          ov.spdDx = clampNum((ov.spdDx ?? 0) + dx, -120, 120)
          ov.spdDy = clampNum((ov.spdDy ?? 0) + dy, -120, 120)
        } else if (selected === 'rpm') {
          ov.rpmDx = clampNum((ov.rpmDx ?? 0) + dx, -120, 120)
          ov.rpmDy = clampNum((ov.rpmDy ?? 0) + dy, -120, 120)
        } else if (selected === 'gear') {
          ov.gearDx = clampNum((ov.gearDx ?? 0) + dx, -120, 120)
          ov.gearDy = clampNum((ov.gearDy ?? 0) + dy, -120, 120)
        } else if (selected === 'widget') {
          ov.widDx = clampNum((ov.widDx ?? 0) + dx, -120, 120)
          ov.widDy = clampNum((ov.widDy ?? 0) + dy, -120, 120)
        } else if (selected === 'hb') {
          ov.hbDx = clampNum((ov.hbDx ?? 0) + dx, -120, 120)
          ov.hbDy = clampNum((ov.hbDy ?? 0) + dy, -120, 120)
        }
        commitConfig({ themeCustom: { ...(config.themeCustom ?? {}), [tid]: ov } })
        return
      }

      if (selected === 'speed') {
        e.preventDefault()
        commitConfig({ spdX: clampNum(config.spdX + dx, 0, 360), spdY: clampNum(config.spdY + dy, 0, 360) })
      } else if (selected === 'rpm') {
        e.preventDefault()
        commitConfig({ rpmX: clampNum(config.rpmX + dx, 0, 360), rpmY: clampNum(config.rpmY + dy, 0, 360) })
      } else if (selected === 'gear') {
        e.preventDefault()
        commitConfig({ gearX: clampNum(config.gearX + dx, 0, 360), gearY: clampNum(config.gearY + dy, 0, 360) })
      } else if (selected === 'widget') {
        e.preventDefault()
        commitConfig({ widgetX: clampNum(config.widgetX + dx, 0, 360), widgetY: clampNum(config.widgetY + dy, 0, 360) })
      }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [mode, screen, selected, config, commitConfig, handleUndo, handleRedo])

  /* Pull config from RP2040 instead of blindly overwriting on connect! */
  const handlePullBoard = useCallback(async () => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    setPulling(true)
    try {
      const pulled = await ser.pullConfig()
      setBoardConfig(pulled)
      commitConfig(pulled, true, true)
      await ser.send('STATS')
      await ser.send('LOG STATUS')
      setSerBad(false)
      setSerStatus('Считано с платы (UI DUMP OK)')
    } catch (err) {
      setSerBad(true)
      setSerStatus(`Не удалось считать с платы: ${err instanceof Error ? err.message : String(err)}`)
    } finally {
      setPulling(false)
    }
  }, [commitConfig])

  const handleToggleConnect = async () => {
    const ser = serialRef.current
    if (!ser) return
    if (ser.isConnected) {
      await ser.disconnect()
      return
    }
    const ok = await ser.connect()
    if (ok) {
      /* Give CDC a brief moment, then Pull current board config safely and start live mirror! */
      await new Promise((r) => setTimeout(r, 150))
      await handlePullBoard()
      setMirrorLive(true)
    }
  }

  const handleSaveBoard = async () => {
    if (!serialRef.current?.isConnected) return
    try {
      await serialRef.current.saveEeprom(configRef.current, previewRef.current, mode !== 'demo')
      setBoardConfig({ ...configRef.current })
      setSerBad(false)
      setSerStatus('Сохранено в EEPROM платы!')
    } catch (err) {
      setSerBad(true)
      setSerStatus(`Ошибка сохранения: ${err instanceof Error ? err.message : String(err)}`)
    }
  }

  const handleResetTheme = useCallback(
    async (id: CustomThemeId) => {
      const nextCustom = { ...(configRef.current.themeCustom ?? {}) }
      delete nextCustom[id]
      commitConfig({ themeCustom: nextCustom }, true, false)
      if (serialRef.current?.isConnected) {
        try {
          await serialRef.current.send(buildThemeResetLine(id))
          setSerBad(false)
          setSerStatus(`Тема #${id} сброшена к стоку`)
        } catch {
          /* ignore */
        }
      }
    },
    [commitConfig],
  )

  const handleResetBoard = async () => {
    if (!serialRef.current?.isConnected) return
    if (!window.confirm('Сбросить конфиг на плате к стоку и очистить EEPROM?')) return
    await serialRef.current.send('UI RESET')
    commitConfig({ ...DEFAULTS }, true, true)
    setBoardConfig({ ...DEFAULTS })
    setSerStatus('Плата сброшена к стоку (EEPROM очищен).')
  }

  const handleBbRefresh = useCallback(async () => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    setBbLoading(true)
    try {
      await ser.send('LOG STATUS')
      const list = await ser.listLogs()
      setBbFiles(list)
    } catch {
      /* ignore */
    } finally {
      setBbLoading(false)
    }
  }, [])

  useEffect(() => {
    if (connected && selected === 'blackbox') {
      handleBbRefresh()
    }
  }, [connected, selected, handleBbRefresh])

  const handleBbToggleRec = async () => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    await ser.send(bbInfo?.rec ? 'LOG STOP' : 'LOG START')
    await new Promise((r) => setTimeout(r, 120))
    await handleBbRefresh()
  }

  const handleBbLoadFile = async (name: string) => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    setBbLoading(true)
    setBbSelectedFile(name)
    try {
      const rows = await ser.dumpLog(name)
      setBbRows(rows)
    } finally {
      setBbLoading(false)
    }
  }

  const handleBbClearAll = async () => {
    const ser = serialRef.current
    if (!ser?.isConnected) return
    setBbLoading(true)
    try {
      await ser.send('LOG CLEAR')
      setBbFiles([])
      setBbRows([])
      setBbSelectedFile(null)
      await ser.send('LOG STATUS')
    } finally {
      setBbLoading(false)
    }
  }

  const handleToggleLayer = (id: SelectionId) => {
    const map: Partial<Record<SelectionId, keyof ClusterConfig>> = {
      speed: 'showSpeed',
      rpm: 'showRpm',
      gear: 'showGear',
      widget: 'showWidget',
      hb: 'showHb',
      spdArc: 'showSpdArc',
      rpmArc: 'showArc',
      outerRing: 'showOuterRing',
    }
    const k = map[id]
    if (!k) return
    commitConfig({ [k]: !config[k] } as Partial<ClusterConfig>)
  }

  const handleLoadProfile = (name: string) => {
    const p = BUILTIN_PROFILES[name] ?? userProfiles[name]
    if (!p) return
    commitConfig({ ...DEFAULTS, ...p })
    setActiveProfile(name)
  }

  const handleSaveProfile = (name: string, cfgOverride?: ClusterConfig) => {
    const next = { ...userProfiles, [name]: { ...(cfgOverride ?? config) } }
    setUserProfiles(next)
    setActiveProfile(name)
    try {
      localStorage.setItem(STORAGE_PROFILES_KEY, JSON.stringify(next))
    } catch {
      /* ignore */
    }
  }

  const handleDeleteProfile = (name: string) => {
    const next = { ...userProfiles }
    delete next[name]
    setUserProfiles(next)
    if (activeProfile === name) setActiveProfile(null)
    try {
      localStorage.setItem(STORAGE_PROFILES_KEY, JSON.stringify(next))
    } catch {
      /* ignore */
    }
  }

  const handleFit = () => {
    const availH = window.innerHeight - 170
    const availW = window.innerWidth - (window.innerWidth >= 1024 ? 630 : window.innerWidth >= 768 ? 360 : 40)
    const s = Math.max(0.5, Math.min(1.6, Math.min(availW, availH) / 400))
    setZoom(Number(s.toFixed(2)))
  }

  return (
    <TooltipProvider delayDuration={250}>
      <div className="relative h-screen w-screen overflow-hidden bg-[#0c0d10] text-zinc-100">
        <ClusterCanvas
          config={config}
          preview={preview}
          mode={mode}
          screen={screen}
          onScreenChange={handleScreenChange}
          stats={stats}
          diag={diag}
          zoom={zoom}
          selected={selected}
          onSelect={setSelected}
          onChangeConfig={commitConfig}
          onChangePreview={handlePreviewChange}
          onRotateNext={() => commitConfig({ rotation: ((config.rotation + 1) % 4) as 0 | 1 | 2 | 3 })}
          onRotatePrev={() => commitConfig({ rotation: ((config.rotation + 3) % 4) as 0 | 1 | 2 | 3 })}
          connected={connected}
          mirrorLive={mirrorLive}
          mirrorScale={mirrorScale}
          mirrorFrame={mirrorFrame}
          mirrorFps={mirrorFps}
          mirrorErr={mirrorErr}
          onMirrorLiveChange={setMirrorLive}
          onMirrorScaleChange={setMirrorScale}
          onMirrorSnap={handleMirrorSnap}
        />

        <TopToolbar
          mode={mode}
          onModeChange={handleModeChange}
          zoom={zoom}
          onZoomChange={setZoom}
          onFit={handleFit}
          canUndo={canUndo}
          canRedo={canRedo}
          onUndo={handleUndo}
          onRedo={handleRedo}
          rotation={config.rotation}
          onRotateNext={() => commitConfig({ rotation: ((config.rotation + 1) % 4) as 0 | 1 | 2 | 3 })}
          nightMode={config.nightMode}
          onToggleNight={() => commitConfig({ nightMode: !config.nightMode })}
          connected={connected}
          diffCount={diffKeys.length}
          pulling={pulling}
          onToggleConnect={handleToggleConnect}
          onPullBoard={handlePullBoard}
          onSaveBoard={handleSaveBoard}
          onOpenExport={() => setExportOpen(true)}
        />

        <LeftSidebar
          config={config}
          selected={selected}
          onSelect={setSelected}
          onSelectTheme={(themeId) => commitConfig({ themeId })}
          onToggleLayer={handleToggleLayer}
          onResetLayout={() => commitConfig({ ...DEFAULTS })}
          builtinNames={Object.keys(BUILTIN_PROFILES)}
          userProfiles={userProfiles}
          activeProfile={activeProfile}
          onLoadProfile={handleLoadProfile}
          onSaveProfile={handleSaveProfile}
          onDeleteProfile={handleDeleteProfile}
          onImportProfileFile={(name, cfg) => {
            commitConfig(cfg)
            handleSaveProfile(name, cfg)
          }}
        />

        <RightInspector
          config={config}
          preview={preview}
          selected={selected}
          onChange={commitConfig}
          onSelect={setSelected}
          connected={connected}
          diffCount={diffKeys.length}
          serStatus={serStatus}
          serBad={serBad}
          serLog={serLog}
          livePush={livePush}
          onLivePushChange={setLivePush}
          onSendRaw={(cmd) => {
            serialRef.current?.send(cmd).catch(() => {})
          }}
          onPullBoard={handlePullBoard}
          onSaveBoard={handleSaveBoard}
          onResetBoard={handleResetBoard}
          onResetTheme={handleResetTheme}
          onClearLog={() => setSerLog('')}
          diag={diag}
          stats={stats}
          bbInfo={bbInfo}
          bbFiles={bbFiles}
          bbSelectedFile={bbSelectedFile}
          bbRows={bbRows}
          bbLoading={bbLoading}
          onBbRefresh={handleBbRefresh}
          onBbToggleRec={handleBbToggleRec}
          onBbLoadFile={handleBbLoadFile}
          onBbClearAll={handleBbClearAll}
          onUploadLogoMono={async (w, h, color565, bytes, onProgress) => {
            if (!serialRef.current?.isConnected) throw new Error('Плата не подключена')
            await serialRef.current.uploadLogo(w, h, color565, bytes, onProgress)
          }}
          onUploadLogoJpg={async (w, h, bytes, onProgress) => {
            if (!serialRef.current?.isConnected) throw new Error('Плата не подключена')
            await serialRef.current.uploadLogoJpg(w, h, bytes, onProgress)
          }}
        />

        <ExportDialog
          open={exportOpen}
          onOpenChange={setExportOpen}
          config={config}
          onImport={(cfg) => commitConfig(cfg)}
        />
      </div>
    </TooltipProvider>
  )
}
