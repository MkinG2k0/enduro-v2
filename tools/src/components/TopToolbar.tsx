import {
  Undo2,
  Redo2,
  Minus,
  Plus,
  RotateCw,
  Usb,
  Save,
  Code2,
  Unplug,
  Download,
  Moon,
  Sun,
} from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Separator } from '@/components/ui/separator'
import { Tooltip, TooltipContent, TooltipTrigger } from '@/components/ui/tooltip'
import { StudioMode } from '@/lib/types'
import { cn } from '@/lib/utils'

interface TopToolbarProps {
  mode: StudioMode
  onModeChange: (m: StudioMode) => void
  zoom: number
  onZoomChange: (z: number) => void
  onFit: () => void
  canUndo: boolean
  canRedo: boolean
  onUndo: () => void
  onRedo: () => void
  rotation: 0 | 1 | 2 | 3
  onRotateNext: () => void
  nightMode: boolean
  onToggleNight: () => void
  connected: boolean
  diffCount: number
  pulling: boolean
  onToggleConnect: () => void
  onPullBoard: () => void
  onSaveBoard: () => void
  onOpenExport: () => void
}

export function TopToolbar({
  mode,
  onModeChange,
  zoom,
  onZoomChange,
  onFit,
  canUndo,
  canRedo,
  onUndo,
  onRedo,
  rotation,
  onRotateNext,
  nightMode,
  onToggleNight,
  connected,
  diffCount,
  pulling,
  onToggleConnect,
  onPullBoard,
  onSaveBoard,
  onOpenExport,
}: TopToolbarProps) {
  return (
    <header className="studio-panel fixed top-3 left-1/2 -translate-x-1/2 z-30 flex items-center gap-1 rounded-xl px-2 py-1.5 max-w-[calc(100vw-1.5rem)] overflow-x-auto">
      {/* Undo / Redo */}
      <div className="flex items-center gap-0.5 shrink-0">
        <Tooltip>
          <TooltipTrigger asChild>
            <Button variant="ghost" size="icon-sm" disabled={!canUndo} onClick={onUndo} aria-label="Отменить">
              <Undo2 className="h-3.5 w-3.5" />
            </Button>
          </TooltipTrigger>
          <TooltipContent>Отменить (Ctrl+Z)</TooltipContent>
        </Tooltip>
        <Tooltip>
          <TooltipTrigger asChild>
            <Button variant="ghost" size="icon-sm" disabled={!canRedo} onClick={onRedo} aria-label="Повторить">
              <Redo2 className="h-3.5 w-3.5" />
            </Button>
          </TooltipTrigger>
          <TooltipContent>Повторить (Ctrl+Y / Ctrl+Shift+Z)</TooltipContent>
        </Tooltip>
      </div>

      <Separator orientation="vertical" className="h-4 mx-1 shrink-0" />

      {/* Edit | Live | Demo segmented toggle */}
      <div className="flex items-center rounded-lg bg-zinc-900/90 border border-[var(--border)] p-0.5 shrink-0" role="tablist">
        {(['edit', 'live', 'demo'] as StudioMode[]).map((m) => (
          <button
            key={m}
            type="button"
            role="tab"
            aria-selected={mode === m}
            onClick={() => onModeChange(m)}
            className={cn(
              'px-2.5 py-1 rounded-md text-[11px] font-medium transition-all cursor-pointer',
              mode === m
                ? 'bg-zinc-700/90 text-white shadow-sm'
                : 'text-zinc-400 hover:text-zinc-200',
            )}
          >
            {m === 'edit' ? 'Редактор' : m === 'live' ? 'Живой' : 'Демо'}
          </button>
        ))}
      </div>

      <Separator orientation="vertical" className="h-4 mx-1 shrink-0" />

      {/* Zoom controls */}
      <div className="flex items-center gap-0.5 shrink-0">
        <Button variant="ghost" size="icon-sm" onClick={() => onZoomChange(Math.max(0.5, Number((zoom - 0.15).toFixed(2))))} aria-label="Уменьшить">
          <Minus className="h-3 w-3" />
        </Button>
        <span className="w-10 text-center text-[11px] font-mono tabular-nums text-zinc-300">
          {Math.round(zoom * 100)}%
        </span>
        <Button variant="ghost" size="icon-sm" onClick={() => onZoomChange(Math.min(2.2, Number((zoom + 0.15).toFixed(2))))} aria-label="Увеличить">
          <Plus className="h-3 w-3" />
        </Button>
        <Button variant="ghost" size="xs" onClick={onFit} className="text-zinc-300 px-1.5">
          Вписать
        </Button>
      </div>

      <Separator orientation="vertical" className="h-4 mx-1 shrink-0" />

      {/* Quick rotate & Night toggle */}
      <Tooltip>
        <TooltipTrigger asChild>
          <Button variant="ghost" size="xs" onClick={onRotateNext} className="font-mono text-zinc-300 shrink-0">
            <RotateCw className="h-3 w-3" />
            {rotation * 90}°
          </Button>
        </TooltipTrigger>
        <TooltipContent>Повернуть экран GC9B72 на 90°</TooltipContent>
      </Tooltip>

      <Tooltip>
        <TooltipTrigger asChild>
          <Button
            variant={nightMode ? 'secondary' : 'ghost'}
            size="icon-sm"
            onClick={onToggleNight}
            aria-label="Режим День / Ночь"
            className="shrink-0"
          >
            {nightMode ? <Moon className="h-3.5 w-3.5 text-cyan-300" /> : <Sun className="h-3.5 w-3.5 text-amber-300" />}
          </Button>
        </TooltipTrigger>
        <TooltipContent>{nightMode ? 'Ночной режим (PWM)' : 'Дневной режим (PWM)'}</TooltipContent>
      </Tooltip>

      <Separator orientation="vertical" className="h-4 mx-1 shrink-0" />

      {/* USB Web Serial + Pull + Unsaved Diff + Save EEPROM + Export */}
      <div className="flex items-center gap-1 shrink-0">
        <Button
          size="xs"
          variant={connected ? 'secondary' : 'default'}
          onClick={onToggleConnect}
          className={cn(connected && 'border-emerald-500/40 text-emerald-300')}
        >
          {connected ? <Unplug className="h-3 w-3" /> : <Usb className="h-3 w-3" />}
          {connected ? 'Отключить' : 'USB'}
        </Button>

        {connected && (
          <Tooltip>
            <TooltipTrigger asChild>
              <Button size="xs" variant="secondary" disabled={pulling} onClick={onPullBoard}>
                <Download className="h-3 w-3" />
                {pulling ? '...' : 'Считать'}
              </Button>
            </TooltipTrigger>
            <TooltipContent>Считать текущий конфиг с платы (UI DUMP)</TooltipContent>
          </Tooltip>
        )}

        <Tooltip>
          <TooltipTrigger asChild>
            <Button
              size="xs"
              variant={connected && diffCount > 0 ? 'default' : 'secondary'}
              disabled={!connected}
              onClick={onSaveBoard}
              className="relative"
            >
              <Save className="h-3 w-3" />
              EEPROM
              {connected && diffCount > 0 && (
                <span className="ml-0.5 rounded-full bg-amber-400 px-1 text-[9px] font-bold text-black">
                  {diffCount}
                </span>
              )}
            </Button>
          </TooltipTrigger>
          <TooltipContent>
            {diffCount > 0
              ? `Несохранённых отличий от платы: ${diffCount}. Нажми, чтобы записать в EEPROM.`
              : 'Сохранить текущий конфиг в EEPROM платы'}
          </TooltipContent>
        </Tooltip>

        <Tooltip>
          <TooltipTrigger asChild>
            <Button size="icon-sm" variant="ghost" onClick={onOpenExport} aria-label="Экспорт / Импорт">
              <Code2 className="h-3.5 w-3.5" />
            </Button>
          </TooltipTrigger>
          <TooltipContent>Экспорт C++ / JSON-файл</TooltipContent>
        </Tooltip>
      </div>
    </header>
  )
}
