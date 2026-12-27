import { useState } from 'react'
import { Download, HardDrive, Play, RefreshCw, Square, Trash2 } from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Separator } from '@/components/ui/separator'
import { Switch } from '@/components/ui/switch'
import { Slider } from '@/components/ui/slider'
import { Label } from '@/components/ui/label'
import { BlackboxFile, BlackboxInfo, BlackboxRow, ClusterConfig } from '@/lib/types'
import { downloadTextFile } from '@/lib/exportCpp'
import { cn } from '@/lib/utils'

interface BlackboxPanelProps {
  config: ClusterConfig
  connected: boolean
  info: BlackboxInfo | null
  files: BlackboxFile[]
  selectedFile: string | null
  rows: BlackboxRow[]
  loading: boolean
  onChangeConfig: (patch: Partial<ClusterConfig>) => void
  onRefresh: () => void
  onToggleRec: () => void
  onLoadFile: (name: string) => void
  onClearAll: () => void
}

export function BlackboxPanel({
  config,
  connected,
  info,
  files,
  selectedFile,
  rows,
  loading,
  onChangeConfig,
  onRefresh,
  onToggleRec,
  onLoadFile,
  onClearAll,
}: BlackboxPanelProps) {
  const [confirmClear, setConfirmClear] = useState(false)

  const totalKB = info ? Math.max(1, info.usedKB + info.freeKB) : 8192
  const usedPct = info ? Math.min(100, Math.round((info.usedKB / totalKB) * 100)) : 0

  const handleDownloadCsv = () => {
    if (!rows.length) return
    const header = 'ms,rpm,speed_kmh,gear,high_beam,trip_m,engine_sec'
    const body = rows.map((r) => `${r.ms},${r.rpm},${r.spd},${r.gear},${r.hb},${r.tripM},${r.engSec}`)
    downloadTextFile(`${selectedFile ?? 'ride'}.csv`, [header, ...body].join('\n'), 'text/csv')
  }

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <div className="flex items-center gap-1.5 text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          <HardDrive className="h-3 w-3 text-blue-400" /> LittleFS · 8 MB из 16 MB
        </div>
        <Button size="xs" variant="ghost" disabled={!connected || loading} onClick={onRefresh}>
          <RefreshCw className={cn('h-3 w-3', loading && 'animate-spin')} />
        </Button>
      </div>

      {/* Storage bar */}
      <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] p-2.5 space-y-2">
        <div className="flex items-center justify-between text-[11px]">
          <span className="text-zinc-400">Память логов</span>
          <span className="font-mono text-zinc-200">
            {info ? `${info.usedKB} / ${totalKB} КБ` : '—'}
          </span>
        </div>
        <div className="h-1.5 w-full rounded-full bg-zinc-800 overflow-hidden">
          <div className="h-full bg-blue-500 transition-all" style={{ width: `${usedPct}%` }} />
        </div>
        <div className="flex items-center justify-between text-[10px] text-zinc-500">
          <span>Файлов: {info?.files ?? files.length}</span>
          <span className={info?.rec ? 'text-red-400 font-semibold' : ''}>
            {info?.rec ? `● REC (${info.recs} зап.)` : 'Ожидание'}
          </span>
        </div>
      </div>

      {/* Controls */}
      <div className="grid grid-cols-2 gap-1.5">
        <Button
          size="sm"
          variant={info?.rec ? 'destructive' : 'default'}
          disabled={!connected}
          onClick={onToggleRec}
        >
          {info?.rec ? <Square className="h-3 w-3" /> : <Play className="h-3 w-3" />}
          {info?.rec ? 'Стоп запись' : 'Начать запись'}
        </Button>
        {!confirmClear ? (
          <Button
            size="sm"
            variant="secondary"
            disabled={!connected || files.length === 0}
            onClick={() => setConfirmClear(true)}
          >
            <Trash2 className="h-3 w-3" /> Очистить всё
          </Button>
        ) : (
          <Button
            size="sm"
            variant="destructive"
            onClick={() => {
              setConfirmClear(false)
              onClearAll()
            }}
          >
            Точно удалить?
          </Button>
        )}
      </div>

      {/* Auto-record settings */}
      <div className="space-y-2">
        <label className="flex items-center justify-between text-xs text-zinc-300 cursor-pointer">
          <span>Автозапись при движении</span>
          <Switch checked={config.logAuto} onCheckedChange={(v) => onChangeConfig({ logAuto: v })} />
        </label>
        <div className="space-y-1">
          <div className="flex justify-between text-[11px]">
            <Label>Частота записи</Label>
            <span className="font-mono text-zinc-300">{config.logHz} Гц</span>
          </div>
          <Slider
            value={[config.logHz]}
            min={1}
            max={5}
            step={1}
            onValueChange={([v]) => onChangeConfig({ logHz: v })}
          />
        </div>
      </div>

      <Separator />

      {/* Ride file list */}
      <div className="space-y-1.5">
        <div className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          Записанные поездки ({files.length})
        </div>
        {files.length === 0 ? (
          <div className="rounded-lg border border-dashed border-[var(--border)] p-3 text-center text-[11px] text-zinc-500">
            {connected ? 'Нет файлов логов. Нажми «Начать запись» или прокатись.' : 'Подключи плату по USB.'}
          </div>
        ) : (
          <div className="max-h-36 overflow-y-auto space-y-1 pr-1">
            {files.map((f) => (
              <button
                key={f.name}
                type="button"
                onClick={() => onLoadFile(f.name)}
                className={cn(
                  'w-full flex items-center justify-between rounded-md border px-2 py-1.5 text-[11px] font-mono transition-colors cursor-pointer',
                  selectedFile === f.name
                    ? 'bg-blue-500/15 border-blue-500/50 text-white'
                    : 'bg-zinc-900/50 border-[var(--border)] text-zinc-300 hover:bg-zinc-800/70',
                )}
              >
                <span>{f.name}</span>
                <span className="text-[10px] text-zinc-500">
                  {Math.round(f.bytes / 16)} тчк · {(f.bytes / 1024).toFixed(1)} КБ
                </span>
              </button>
            ))}
          </div>
        )}
      </div>

      {/* Mini SVG Telemetry Chart */}
      {rows.length > 0 && (
        <>
          <Separator />
          <div className="space-y-2">
            <div className="flex items-center justify-between">
              <span className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
                График · {selectedFile}
              </span>
              <Button size="xs" variant="secondary" onClick={handleDownloadCsv}>
                <Download className="h-3 w-3" /> CSV
              </Button>
            </div>
            <TelemetryChart rows={rows} />
          </div>
        </>
      )}
    </div>
  )
}

function TelemetryChart({ rows }: { rows: BlackboxRow[] }) {
  const maxRpm = Math.max(1000, ...rows.map((r) => r.rpm))
  const maxSpd = Math.max(20, ...rows.map((r) => r.spd))
  const durSec = Math.round(((rows[rows.length - 1]?.ms ?? 0) - (rows[0]?.ms ?? 0)) / 1000)

  const W = 260
  const H = 104
  const step = Math.max(1, Math.floor(rows.length / 180))
  const sampled = rows.filter((_, i) => i % step === 0)

  const rpmPts = sampled
    .map((r, i) => {
      const x = (i / Math.max(1, sampled.length - 1)) * W
      const y = H - (r.rpm / maxRpm) * (H - 12) - 6
      return `${x.toFixed(1)},${y.toFixed(1)}`
    })
    .join(' ')

  const spdPts = sampled
    .map((r, i) => {
      const x = (i / Math.max(1, sampled.length - 1)) * W
      const y = H - (r.spd / maxSpd) * (H - 12) - 6
      return `${x.toFixed(1)},${y.toFixed(1)}`
    })
    .join(' ')

  return (
    <div className="rounded-lg border border-[var(--border)] bg-[#0b0d11] p-2 space-y-1.5">
      <svg viewBox={`0 0 ${W} ${H}`} className="w-full h-24">
        <line x1={0} y1={H / 2} x2={W} y2={H / 2} stroke="#232732" strokeDasharray="3 3" />
        <polyline fill="none" stroke="#22c55e" strokeWidth="1.5" points={rpmPts} opacity="0.9" />
        <polyline fill="none" stroke="#38bdf8" strokeWidth="1.5" points={spdPts} opacity="0.9" />
      </svg>
      <div className="flex items-center justify-between text-[10px] font-mono text-zinc-400">
        <span className="text-emerald-400">MAX {maxRpm} RPM</span>
        <span className="text-sky-400">MAX {maxSpd.toFixed(0)} км/ч</span>
        <span>{durSec}с</span>
      </div>
    </div>
  )
}
