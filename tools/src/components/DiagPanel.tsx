import { useState } from 'react'
import { Activity, Calculator, RefreshCw, Wrench, RotateCcw, MousePointerClick } from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Input } from '@/components/ui/input'
import { Label } from '@/components/ui/label'
import { Separator } from '@/components/ui/separator'
import { BoardStats, ClusterConfig, DiagTelemetry, clampNum } from '@/lib/types'
import { cn } from '@/lib/utils'

interface DiagPanelProps {
  config: ClusterConfig
  connected: boolean
  diag: DiagTelemetry | null
  stats: BoardStats
  onChangeConfig: (patch: Partial<ClusterConfig>) => void
  onSendRaw: (cmd: string) => void
}

const GEAR_LABELS = ['N', '1', '2', '3', '4', '5', '6']

export function DiagPanel({
  config,
  connected,
  diag,
  stats,
  onChangeConfig,
  onSendRaw,
}: DiagPanelProps) {
  const [realRpm, setRealRpm] = useState('3000')
  const [realGpsKmh, setRealGpsKmh] = useState('50')
  const [setHoursInput, setSetHoursInput] = useState('')
  const [setOdoInput, setSetOdoInput] = useState('')

  const calcRpmPpr = () => {
    const target = Number(realRpm)
    if (!diag || diag.rpmHz <= 0.1 || !Number.isFinite(target) || target < 200) return null
    const ppr = (diag.rpmHz * 60) / target
    return clampNum(Number(ppr.toFixed(3)), 0.25, 8.0)
  }

  const calcWheelRadius = () => {
    const gps = Number(realGpsKmh)
    if (!diag || diag.spdHz <= 0.05 || !Number.isFinite(gps) || gps < 5) return null
    /* km/h = Hz * (2 * pi * R_m) * 3.6 / spdPpr => R_mm = km/h * spdPpr * 1000 / (Hz * 3.6 * 2 * pi) */
    const rMm = (gps * config.spdPpr * 1000) / (diag.spdHz * 3.6 * 2 * Math.PI)
    return clampNum(Math.round(rMm), 100, 600)
  }

  const suggestedPpr = calcRpmPpr()
  const suggestedRadius = calcWheelRadius()

  const hoursVal = (stats.engSec / 3600).toFixed(1)
  const svcRemH = (stats.svcRemSec / 3600).toFixed(1)
  const svcDue = stats.svcRemSec <= 0

  return (
    <div className="space-y-4">
      <div className="flex items-center justify-between">
        <div className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          Живые датчики (GP0–GP11)
        </div>
        <div className="flex items-center gap-1">
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('DIAG 1')}>
            <Activity className="h-3 w-3" /> Старт
          </Button>
          <Button size="xs" variant="ghost" disabled={!connected} onClick={() => onSendRaw('STATS')}>
            <RefreshCw className="h-3 w-3" />
          </Button>
        </div>
      </div>

      {!connected && (
        <div className="rounded-lg border border-amber-500/30 bg-amber-500/10 px-2.5 py-2 text-[11px] text-amber-200">
          Подключи RP2040 по USB, чтобы видеть сырые импульсы датчиков и калибровать байк.
        </div>
      )}

      {/* RPM & Speed raw counters */}
      <div className="grid grid-cols-2 gap-2">
        <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] p-2.5">
          <div className="text-[10px] text-zinc-500 font-mono">GP0 · RPM</div>
          <div className="text-base font-mono font-bold text-white tabular-nums">
            {diag ? diag.rpm : '—'}
          </div>
          <div className="text-[10px] font-mono text-emerald-400">
            {diag ? `${diag.rpmHz.toFixed(1)} Гц · #${diag.rpmP}` : '0.0 Гц · #0'}
          </div>
        </div>
        <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] p-2.5">
          <div className="text-[10px] text-zinc-500 font-mono">GP1 · SPEED</div>
          <div className="text-base font-mono font-bold text-white tabular-nums">
            {diag ? `${diag.spd} км/ч` : '—'}
          </div>
          <div className="text-[10px] font-mono text-sky-400">
            {diag ? `${diag.spdHz.toFixed(1)} Гц · #${diag.spdP}` : '0.0 Гц · #0'}
          </div>
        </div>
      </div>

      {/* Gears bitmask GP2..GP8 */}
      <div className="space-y-1.5">
        <Label>Передачи (GP8=N, GP2–GP7=1..6)</Label>
        <div className="grid grid-cols-7 gap-1">
          {GEAR_LABELS.map((lbl, idx) => {
            const on = diag ? ((diag.gMask >> idx) & 1) !== 0 : false
            return (
              <div
                key={lbl}
                className={cn(
                  'h-7 rounded-md flex items-center justify-center text-xs font-mono font-bold border transition-colors',
                  on
                    ? idx === 0
                      ? 'bg-cyan-500/25 border-cyan-400 text-cyan-200'
                      : 'bg-emerald-500/25 border-emerald-400 text-emerald-200'
                    : 'bg-zinc-900/70 border-[var(--border)] text-zinc-500',
                )}
              >
                {lbl}
              </div>
            )
          })}
        </div>
      </div>

      {/* HB, Buttons, Source flags */}
      <div className="grid grid-cols-3 gap-1.5 text-[10px] font-mono">
        <StatusPill label="GP9 HB" active={Boolean(diag?.hb)} tone="sky" />
        <StatusPill label="GP10 B1" active={Boolean(diag && (diag.btn & 1))} tone="emerald" />
        <StatusPill label="GP11 B2" active={Boolean(diag && (diag.btn & 2))} tone="emerald" />
        <StatusPill label="BIKE" active={Boolean(diag?.bike)} tone="emerald" />
        <StatusPill label="USB" active={Boolean(diag?.usb)} tone="blue" />
        <StatusPill label={diag?.rec ? 'REC' : 'IDLE'} active={Boolean(diag?.rec)} tone="red" />
      </div>

      {/* Virtual Handlebar Buttons */}
      <div className="space-y-1.5">
        <Label className="flex items-center gap-1">
          <MousePointerClick className="h-3 w-3" /> Симуляция кнопок руля
        </Label>
        <div className="grid grid-cols-5 gap-1">
          {[
            ['B1', 'BTN 1'],
            ['B1*', 'BTN 1L'],
            ['B2', 'BTN 2'],
            ['B2*', 'BTN 2L'],
            ['1+2', 'BTN BOTH'],
          ].map(([label, cmd]) => (
            <Button
              key={cmd}
              size="xs"
              variant="secondary"
              disabled={!connected}
              onClick={() => onSendRaw(cmd)}
            >
              {label}
            </Button>
          ))}
        </div>
      </div>

      <Separator />

      {/* Calibration Wizard */}
      <div className="space-y-2.5">
        <div className="flex items-center gap-1.5 text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          <Calculator className="h-3 w-3 text-blue-400" /> Мастер калибровки
        </div>

        <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] p-2.5 space-y-2">
          <div className="text-[11px] font-medium text-zinc-200">1. Калибровка RPM (по штатной M178)</div>
          <div className="flex items-center gap-1.5">
            <Input
              type="number"
              value={realRpm}
              onChange={(e) => setRealRpm(e.target.value)}
              placeholder="Реальные RPM"
              className="h-7 font-mono text-xs"
            />
            <Button
              size="xs"
              disabled={suggestedPpr === null}
              onClick={() => suggestedPpr !== null && onChangeConfig({ rpmPpr: suggestedPpr })}
            >
              Применить
            </Button>
          </div>
          <div className="text-[10px] text-zinc-400">
            Текущий rpmPpr: <code className="text-zinc-200">{config.rpmPpr}</code>
            {suggestedPpr !== null && (
              <>
                {' '}→ расчёт: <strong className="text-emerald-400">{suggestedPpr}</strong>
              </>
            )}
          </div>
        </div>

        <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] p-2.5 space-y-2">
          <div className="text-[11px] font-medium text-zinc-200">2. Калибровка скорости (по GPS)</div>
          <div className="flex items-center gap-1.5">
            <Input
              type="number"
              value={realGpsKmh}
              onChange={(e) => setRealGpsKmh(e.target.value)}
              placeholder="GPS км/ч"
              className="h-7 font-mono text-xs"
            />
            <Button
              size="xs"
              disabled={suggestedRadius === null}
              onClick={() => suggestedRadius !== null && onChangeConfig({ wheelRadiusMm: suggestedRadius })}
            >
              Применить
            </Button>
          </div>
          <div className="text-[10px] text-zinc-400">
            Радиус R: <code className="text-zinc-200">{config.wheelRadiusMm} мм</code>
            {suggestedRadius !== null && (
              <>
                {' '}→ расчёт: <strong className="text-sky-400">{suggestedRadius} мм</strong>
              </>
            )}
          </div>
        </div>
      </div>

      <Separator />

      {/* Board Stats & Maintenance */}
      <div className="space-y-2.5">
        <div className="flex items-center gap-1.5 text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          <Wrench className="h-3 w-3 text-amber-400" /> Моточасы, ODO и Сервис
        </div>

        <div className="grid grid-cols-2 gap-1.5 text-[11px]">
          <StatTile label="Моточасы" value={`${hoursVal} ч`} />
          <StatTile
            label="До ТО"
            value={svcDue ? 'ПРОСРОЧЕНО!' : `${svcRemH} ч`}
            warn={svcDue}
          />
          <StatTile label="ODO" value={`${(stats.odoM / 1000).toFixed(1)} км`} />
          <StatTile label="Trip A / B" value={`${(stats.tripAM / 1000).toFixed(1)} / ${(stats.tripBM / 1000).toFixed(1)}`} />
          <StatTile label="Макс. скор." value={`${stats.maxSpd} км/ч`} />
          <StatTile label="Макс. об/мин" value={`${stats.maxRpm}`} />
        </div>

        <div className="grid grid-cols-3 gap-1">
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('TRIP RESET A')}>
            <RotateCcw className="h-3 w-3" /> Trip A
          </Button>
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('TRIP RESET B')}>
            <RotateCcw className="h-3 w-3" /> Trip B
          </Button>
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('SVC RESET')}>
            <Wrench className="h-3 w-3" /> ТО ок
          </Button>
        </div>

        {/* Manual ODO / Hours restore */}
        <div className="grid grid-cols-2 gap-1.5 pt-1">
          <div className="flex items-center gap-1">
            <Input
              type="number"
              step="0.1"
              placeholder="Часы (напр. 12.5)"
              value={setHoursInput}
              onChange={(e) => setSetHoursInput(e.target.value)}
              className="h-6 text-[11px] font-mono"
            />
            <Button
              size="xs"
              disabled={!connected || !setHoursInput}
              onClick={() => {
                const n = Number(setHoursInput)
                if (Number.isFinite(n) && n >= 0) {
                  onSendRaw(`HOURS SET ${Math.round(n * 10)}`)
                  setSetHoursInput('')
                }
              }}
            >
              ОК
            </Button>
          </div>
          <div className="flex items-center gap-1">
            <Input
              type="number"
              step="0.1"
              placeholder="ODO км"
              value={setOdoInput}
              onChange={(e) => setSetOdoInput(e.target.value)}
              className="h-6 text-[11px] font-mono"
            />
            <Button
              size="xs"
              disabled={!connected || !setOdoInput}
              onClick={() => {
                const n = Number(setOdoInput)
                if (Number.isFinite(n) && n >= 0) {
                  onSendRaw(`ODO SET ${Math.round(n * 10)}`)
                  setSetOdoInput('')
                }
              }}
            >
              ОК
            </Button>
          </div>
        </div>
      </div>
    </div>
  )
}

function StatusPill({
  label,
  active,
  tone,
}: {
  label: string
  active: boolean
  tone: 'emerald' | 'sky' | 'blue' | 'red'
}) {
  const tones = {
    emerald: 'bg-emerald-500/20 border-emerald-500/50 text-emerald-300',
    sky: 'bg-sky-500/20 border-sky-500/50 text-sky-300',
    blue: 'bg-blue-500/20 border-blue-500/50 text-blue-300',
    red: 'bg-red-500/20 border-red-500/50 text-red-300',
  }
  return (
    <div
      className={cn(
        'rounded-md border px-1.5 py-1 text-center transition-colors',
        active ? tones[tone] : 'bg-zinc-900/60 border-[var(--border)] text-zinc-500',
      )}
    >
      {label}
    </div>
  )
}

function StatTile({ label, value, warn }: { label: string; value: string; warn?: boolean }) {
  return (
    <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] px-2 py-1.5">
      <div className="text-[10px] text-zinc-500">{label}</div>
      <div className={cn('font-mono font-semibold tabular-nums', warn ? 'text-red-400' : 'text-zinc-100')}>
        {value}
      </div>
    </div>
  )
}
