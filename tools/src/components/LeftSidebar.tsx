import { useRef, useState } from 'react'
import {
  Cpu,
  Palette,
  Terminal,
  ChevronDown,
  ChevronRight,
  Plus,
  Trash2,
  Eye,
  EyeOff,
  Gauge,
  Activity,
  Hash,
  Circle,
  SunMedium,
  Bookmark,
  RotateCcw,
  Wrench,
  HardDrive,
  Image as ImageIcon,
  Timer,
  Upload,
  Download,
} from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Input } from '@/components/ui/input'
import { Separator } from '@/components/ui/separator'
import { ScrollArea } from '@/components/ui/scroll-area'
import { ClusterConfig, SelectionId, THEME_OPTIONS, ThemeId } from '@/lib/types'
import { downloadTextFile, exportJsonConfig, parseJsonConfig } from '@/lib/exportCpp'
import { cn } from '@/lib/utils'

interface LeftSidebarProps {
  config: ClusterConfig
  selected: SelectionId
  onSelect: (id: SelectionId) => void
  onSelectTheme: (themeId: ThemeId) => void
  onToggleLayer: (id: SelectionId) => void
  onResetLayout: () => void
  builtinNames: string[]
  userProfiles: Record<string, ClusterConfig>
  activeProfile: string | null
  onLoadProfile: (name: string) => void
  onSaveProfile: (name: string) => void
  onDeleteProfile: (name: string) => void
  onImportProfileFile: (name: string, cfg: ClusterConfig) => void
}

const LAYER_META: {
  id: SelectionId
  label: string
  visKey: keyof ClusterConfig
  icon: typeof Gauge
}[] = [
  { id: 'speed', label: 'Скорость', visKey: 'showSpeed', icon: Hash },
  { id: 'rpm', label: 'Обороты (цифры)', visKey: 'showRpm', icon: Hash },
  { id: 'gear', label: 'Передача', visKey: 'showGear', icon: Activity },
  { id: 'widget', label: 'Виджет (ч / Trip / ODO)', visKey: 'showWidget', icon: Timer },
  { id: 'hb', label: 'Дальний свет', visKey: 'showHb', icon: SunMedium },
  { id: 'spdArc', label: 'Дуга скорости', visKey: 'showSpdArc', icon: Gauge },
  { id: 'rpmArc', label: 'Дуга оборотов', visKey: 'showArc', icon: Gauge },
  { id: 'outerRing', label: 'Внешнее кольцо', visKey: 'showOuterRing', icon: Circle },
]

export function LeftSidebar({
  config,
  selected,
  onSelect,
  onSelectTheme,
  onToggleLayer,
  onResetLayout,
  builtinNames,
  userProfiles,
  activeProfile,
  onLoadProfile,
  onSaveProfile,
  onDeleteProfile,
  onImportProfileFile,
}: LeftSidebarProps) {
  const [presetsOpen, setPresetsOpen] = useState(true)
  const [adding, setAdding] = useState(false)
  const [newName, setNewName] = useState('')
  const importFileRef = useRef<HTMLInputElement | null>(null)

  const handleSaveNew = () => {
    const trimmed = newName.trim()
    if (!trimmed) return
    onSaveProfile(trimmed)
    setNewName('')
    setAdding(false)
  }

  const handleImportJsonFile = async (file: File | undefined) => {
    if (!file) return
    const text = await file.text()
    const parsed = parseJsonConfig(text)
    if (!parsed) return
    const baseName = file.name.replace(/\.json$/i, '') || 'Импорт'
    onImportProfileFile(baseName, parsed)
  }

  return (
    <aside className="studio-panel fixed left-3 top-3 bottom-3 w-[244px] z-20 rounded-2xl flex flex-col overflow-hidden max-lg:hidden">
      {/* Studio Brand Header */}
      <div className="px-3.5 pt-3.5 pb-2.5 flex items-center justify-between">
        <div>
          <div className="text-xs font-semibold text-white tracking-tight">Enduro Studio</div>
          <div className="text-[10px] text-zinc-500 font-mono">GC9B72 · 360×360 · v24</div>
        </div>
        <div className="h-6 w-6 rounded-lg bg-blue-500/15 border border-blue-500/30 flex items-center justify-center">
          <Gauge className="h-3.5 w-3.5 text-blue-400" />
        </div>
      </div>

      <Separator />

      <ScrollArea className="flex-1">
        <div className="p-2.5 space-y-3">
          {/* Quick Visual Theme Picker */}
          <div className="space-y-1.5">
            <div className="flex items-center justify-between px-2">
              <span className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
                Тема приборки
              </span>
              <span className="text-[10px] font-mono text-zinc-500">#{config.themeId}</span>
            </div>
            <div className="grid grid-cols-2 gap-1">
              {THEME_OPTIONS.map((t) => {
                const active = config.themeId === t.id
                return (
                  <button
                    key={t.id}
                    type="button"
                    onClick={() => onSelectTheme(t.id)}
                    className={cn(
                      'flex flex-col items-start gap-1 rounded-lg px-2 py-1.5 text-left transition-all border cursor-pointer',
                      active
                        ? 'bg-blue-500/15 border-blue-500/50 text-white'
                        : 'border-transparent bg-zinc-900/50 text-zinc-400 hover:bg-zinc-800/70 hover:text-zinc-200',
                    )}
                  >
                    <div className="flex items-center justify-between w-full gap-1">
                      <span className="text-[10.5px] font-semibold truncate">{t.name}</span>
                      {t.id !== 0 && config.themeCustom?.[t.id]?.enabled && (
                        <span
                          className="h-1.5 w-1.5 rounded-full bg-amber-400 shrink-0"
                          title="Тема изменена"
                        />
                      )}
                    </div>
                    <div className="flex items-center justify-between w-full gap-1">
                      <span className="text-[9.5px] text-zinc-500 truncate">{t.short}</span>
                      <span className="flex items-center gap-0.5 shrink-0">
                        {t.swatches.map((hex, i) => (
                          <span
                            key={i}
                            className="h-1.5 w-1.5 rounded-full"
                            style={{ backgroundColor: hex }}
                          />
                        ))}
                      </span>
                    </div>
                  </button>
                )
              })}
            </div>
          </div>

          <Separator />

          {/* System / Settings navigation */}
          <div className="space-y-0.5">
            <div className="px-2 pb-1 text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
              Система
            </div>
            <NavRow
              active={selected === 'device'}
              icon={Cpu}
              label="Устройство и подсветка"
              onClick={() => onSelect('device')}
            />
            <NavRow
              active={selected === 'diag'}
              icon={Wrench}
              label="Диагностика и калибровка"
              onClick={() => onSelect('diag')}
            />
            <NavRow
              active={selected === 'blackbox'}
              icon={HardDrive}
              label="Чёрный ящик (логи)"
              onClick={() => onSelect('blackbox')}
            />
            <NavRow
              active={selected === 'logo'}
              icon={ImageIcon}
              label="Логотип запуска"
              onClick={() => onSelect('logo')}
            />
            <NavRow
              active={selected === 'colors'}
              icon={Palette}
              label="Цвета и тема"
              onClick={() => onSelect('colors')}
            />
            <NavRow
              active={selected === 'console'}
              icon={Terminal}
              label="Консоль Serial"
              onClick={() => onSelect('console')}
            />
          </div>

          <Separator />

          {/* Presets Tree */}
          <div className="space-y-1">
            <div className="flex items-center justify-between px-2">
              <button
                type="button"
                onClick={() => setPresetsOpen((v) => !v)}
                className="flex items-center gap-1 text-[10px] font-semibold uppercase tracking-wider text-zinc-500 hover:text-zinc-300 cursor-pointer"
              >
                {presetsOpen ? <ChevronDown className="h-3 w-3" /> : <ChevronRight className="h-3 w-3" />}
                Пресеты
              </button>
              <div className="flex items-center gap-1.5">
                <input
                  ref={importFileRef}
                  type="file"
                  accept=".json,application/json"
                  className="hidden"
                  onChange={(e) => {
                    handleImportJsonFile(e.target.files?.[0])
                    e.target.value = ''
                  }}
                />
                <button
                  type="button"
                  title="Импорт пресета из .json файла"
                  onClick={() => importFileRef.current?.click()}
                  className="text-zinc-400 hover:text-white cursor-pointer"
                >
                  <Upload className="h-3 w-3" />
                </button>
                <button
                  type="button"
                  title="Скачать текущий конфиг как .json"
                  onClick={() => downloadTextFile(`enduro-${activeProfile ?? 'config'}.json`, exportJsonConfig(config))}
                  className="text-zinc-400 hover:text-white cursor-pointer"
                >
                  <Download className="h-3 w-3" />
                </button>
                <button
                  type="button"
                  onClick={() => {
                    setPresetsOpen(true)
                    setAdding((v) => !v)
                  }}
                  className="flex items-center gap-0.5 text-[10px] font-medium text-blue-400 hover:text-blue-300 cursor-pointer"
                >
                  <Plus className="h-3 w-3" /> Новый
                </button>
              </div>
            </div>

            {adding && (
              <div className="flex items-center gap-1 px-1 pt-1">
                <Input
                  value={newName}
                  onChange={(e) => setNewName(e.target.value)}
                  onKeyDown={(e) => e.key === 'Enter' && handleSaveNew()}
                  placeholder="Имя пресета..."
                  className="h-6 text-[11px]"
                  autoFocus
                />
                <Button size="xs" onClick={handleSaveNew}>
                  ОК
                </Button>
              </div>
            )}

            {presetsOpen && (
              <div className="space-y-0.5 pt-0.5">
                {builtinNames.map((name) => (
                  <button
                    key={name}
                    type="button"
                    onClick={() => onLoadProfile(name)}
                    className={cn(
                      'w-full flex items-center gap-2 rounded-lg px-2 py-1.5 text-left text-[11px] transition-colors cursor-pointer',
                      activeProfile === name
                        ? 'bg-zinc-800/90 text-white'
                        : 'text-zinc-400 hover:bg-zinc-800/50 hover:text-zinc-200',
                    )}
                  >
                    <Bookmark className="h-3 w-3 shrink-0 opacity-60" />
                    <span className="truncate">{name}</span>
                  </button>
                ))}
                {Object.keys(userProfiles).map((name) => (
                  <div
                    key={name}
                    className={cn(
                      'group flex items-center gap-1 rounded-lg px-2 py-1.5 text-[11px] transition-colors',
                      activeProfile === name
                        ? 'bg-blue-500/15 text-blue-200 border border-blue-500/30'
                        : 'text-zinc-300 hover:bg-zinc-800/50',
                    )}
                  >
                    <button
                      type="button"
                      onClick={() => onLoadProfile(name)}
                      className="flex-1 flex items-center gap-2 text-left min-w-0 cursor-pointer"
                    >
                      <Bookmark className="h-3 w-3 shrink-0 text-blue-400" />
                      <span className="truncate">{name}</span>
                    </button>
                    <button
                      type="button"
                      onClick={() => onDeleteProfile(name)}
                      className="opacity-0 group-hover:opacity-100 text-zinc-500 hover:text-red-400 p-0.5 cursor-pointer"
                      aria-label="Удалить пресет"
                    >
                      <Trash2 className="h-3 w-3" />
                    </button>
                  </div>
                ))}
              </div>
            )}
          </div>
        </div>
      </ScrollArea>

      <Separator />

      {/* LAYERS section */}
      <div className="p-2.5 space-y-1.5 bg-[#111317]/80">
        <div className="flex items-center justify-between px-2">
          <span className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
            Слои · Экран
          </span>
          <button
            type="button"
            onClick={onResetLayout}
            className="flex items-center gap-1 text-[10px] text-zinc-400 hover:text-white cursor-pointer"
          >
            <RotateCcw className="h-2.5 w-2.5" /> Сброс
          </button>
        </div>

        <div className="space-y-0.5">
          {LAYER_META.map((layer) => {
            const Icon = layer.icon
            const visible = Boolean(config[layer.visKey])
            const isSel = selected === layer.id
            return (
              <div
                key={layer.id}
                className={cn(
                  'group flex items-center justify-between rounded-lg px-2 py-1 text-[11px] transition-all border',
                  isSel
                    ? 'bg-blue-500/15 border-blue-500/50 text-white shadow-[0_0_0_1px_rgba(59,130,246,0.18)]'
                    : 'border-transparent text-zinc-300 hover:bg-zinc-800/60 hover:text-white',
                )}
              >
                <button
                  type="button"
                  onClick={() => onSelect(layer.id)}
                  className={cn(
                    'flex-1 flex items-center gap-2 text-left min-w-0 cursor-pointer',
                    !visible && 'opacity-45',
                  )}
                >
                  <Icon className={cn('h-3.5 w-3.5 shrink-0', isSel ? 'text-blue-400' : 'text-zinc-500')} />
                  <span className="truncate font-medium">{layer.label}</span>
                </button>
                <button
                  type="button"
                  onClick={(e) => {
                    e.stopPropagation()
                    onToggleLayer(layer.id)
                  }}
                  className={cn(
                    'p-0.5 rounded hover:bg-zinc-700/70 cursor-pointer',
                    visible ? 'text-zinc-500 opacity-0 group-hover:opacity-100' : 'text-zinc-500 opacity-100',
                  )}
                  aria-label={visible ? 'Скрыть слой' : 'Показать слой'}
                >
                  {visible ? <Eye className="h-3 w-3" /> : <EyeOff className="h-3 w-3" />}
                </button>
              </div>
            )
          })}
        </div>
      </div>
    </aside>
  )
}

function NavRow({
  active,
  icon: Icon,
  label,
  onClick,
}: {
  active: boolean
  icon: typeof Cpu
  label: string
  onClick: () => void
}) {
  return (
    <button
      type="button"
      onClick={onClick}
      className={cn(
        'w-full flex items-center gap-2 rounded-lg px-2 py-1.5 text-left text-[11px] font-medium transition-all border cursor-pointer',
        active
          ? 'bg-blue-500/15 border-blue-500/45 text-white'
          : 'border-transparent text-zinc-400 hover:bg-zinc-800/60 hover:text-zinc-200',
      )}
    >
      <Icon className={cn('h-3.5 w-3.5 shrink-0', active ? 'text-blue-400' : 'text-zinc-500')} />
      <span className="truncate">{label}</span>
    </button>
  )
}
