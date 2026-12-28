import { useState } from 'react'
import {
  RotateCw,
  Trash2,
  Send,
  Save,
  RotateCcw,
  Cpu,
  Palette,
  Terminal,
  Gauge,
  Activity,
  Hash,
  Circle,
  SunMedium,
  AlignCenterHorizontal,
  Wrench,
  HardDrive,
  Image as ImageIcon,
  Timer,
  Download,
} from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Input } from '@/components/ui/input'
import { Label } from '@/components/ui/label'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { Separator } from '@/components/ui/separator'
import { ScrollArea } from '@/components/ui/scroll-area'
import { Badge } from '@/components/ui/badge'
import {
  Select,
  SelectContent,
  SelectItem,
  SelectTrigger,
  SelectValue,
} from '@/components/ui/select'
import { DiagPanel } from '@/components/DiagPanel'
import { BlackboxPanel } from '@/components/BlackboxPanel'
import { LogoUploaderPanel } from '@/components/LogoUploaderPanel'
import {
  BlackboxFile,
  BlackboxInfo,
  BlackboxRow,
  BoardStats,
  ClusterConfig,
  CustomThemeId,
  DiagTelemetry,
  FONT_OPTIONS,
  PALETTE_FIELDS,
  PreviewState,
  SelectionId,
  THEME_COLOR_FIELDS,
  THEME_HARMONY_PRESETS,
  THEME_OPTIONS,
  TIRE_PRESETS,
  ThemeColorKey,
  ThemeHarmonyPreset,
  ThemeOverride,
  WIDGET_OPTIONS,
  formatHex565,
  formatUiTemplate,
  hexToRgb565,
  rgb565ToHex,
  wheelCircumferenceM,
} from '@/lib/types'
import { formatWidgetPreview } from '@/lib/renderCluster'
import { getBaseThemeStyle } from '@/lib/renderThemes'
import { cn } from '@/lib/utils'

interface RightInspectorProps {
  config: ClusterConfig
  preview: PreviewState
  selected: SelectionId
  onChange: (patch: Partial<ClusterConfig>, commit?: boolean) => void
  onSelect: (id: SelectionId) => void
  connected: boolean
  diffCount: number
  serStatus: string
  serBad: boolean
  serLog: string
  livePush: boolean
  onLivePushChange: (v: boolean) => void
  onSendRaw: (cmd: string) => void
  onPullBoard: () => void
  onSaveBoard: () => void
  onResetBoard: () => void
  onResetTheme: (id: CustomThemeId) => void
  onClearLog: () => void
  diag: DiagTelemetry | null
  stats: BoardStats
  bbInfo: BlackboxInfo | null
  bbFiles: BlackboxFile[]
  bbSelectedFile: string | null
  bbRows: BlackboxRow[]
  bbLoading: boolean
  onBbRefresh: () => void
  onBbToggleRec: () => void
  onBbLoadFile: (name: string) => void
  onBbClearAll: () => void
  onUploadLogoMono: (
    w: number,
    h: number,
    color565: number,
    bytes: Uint8Array,
    onProgress: (pct: number) => void,
  ) => Promise<void>
  onUploadLogoJpg: (
    w: number,
    h: number,
    bytes: Uint8Array,
    onProgress: (pct: number) => void,
  ) => Promise<void>
}

const META: Record<SelectionId, { title: string; subtitle: string; icon: typeof Gauge }> = {
  speed: { title: 'Скорость', subtitle: 'Элемент экрана · Цифры', icon: Hash },
  rpm: { title: 'Обороты (цифры)', subtitle: 'Элемент экрана · Цифры', icon: Hash },
  gear: { title: 'Передача', subtitle: 'Элемент экрана · Индикатор', icon: Activity },
  widget: { title: 'Виджет телеметрии', subtitle: 'Моточасы · Trip · ODO · ТО', icon: Timer },
  hb: { title: 'Дальний свет', subtitle: 'Элемент экрана · Дуга', icon: SunMedium },
  rpmArc: { title: 'Дуга оборотов', subtitle: 'Элемент экрана · Шкала', icon: Gauge },
  spdArc: { title: 'Дуга скорости', subtitle: 'Элемент экрана · Шкала', icon: Gauge },
  outerRing: { title: 'Внешнее кольцо', subtitle: 'Элемент экрана · Рамка', icon: Circle },
  device: { title: 'Устройство и подсветка', subtitle: 'RP2040 Dual-Core · PWM', icon: Cpu },
  diag: { title: 'Диагностика и калибровка', subtitle: 'Живые пины GP0–GP11', icon: Wrench },
  blackbox: { title: 'Чёрный ящик', subtitle: '16 MB Flash · LittleFS логи', icon: HardDrive },
  logo: { title: 'Логотип запуска', subtitle: 'Boot Splash · /logo.bin', icon: ImageIcon },
  colors: { title: 'Цвета и тема', subtitle: 'Палитра · RGB565', icon: Palette },
  console: { title: 'Консоль Serial', subtitle: 'Web Serial · 115200', icon: Terminal },
}

export function RightInspector({
  config,
  preview,
  selected,
  onChange,
  onSelect,
  connected,
  diffCount,
  serStatus,
  serBad,
  serLog,
  livePush,
  onLivePushChange,
  onSendRaw,
  onPullBoard,
  onSaveBoard,
  onResetBoard,
  onResetTheme,
  onClearLog,
  diag,
  stats,
  bbInfo,
  bbFiles,
  bbSelectedFile,
  bbRows,
  bbLoading,
  onBbRefresh,
  onBbToggleRec,
  onBbLoadFile,
  onBbClearAll,
  onUploadLogoMono,
  onUploadLogoJpg,
}: RightInspectorProps) {
  const [rawCmd, setRawCmd] = useState('')
  const meta = META[selected]
  const Icon = meta.icon
  const activeCustomId = config.themeId !== 0 ? (config.themeId as CustomThemeId) : null
  const activeThemeMeta = THEME_OPTIONS.find((t) => t.id === config.themeId)

  const seedThemeOverride = (id: CustomThemeId): ThemeOverride => {
    const existing = config.themeCustom?.[id]
    if (existing && existing.enabled) return existing
    const b = getBaseThemeStyle(id)
    return {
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
    }
  }

  const activeOverride = activeCustomId ? seedThemeOverride(activeCustomId) : null
  const isThemeCustomized = activeCustomId ? Boolean(config.themeCustom?.[activeCustomId]?.enabled) : false

  const patchThemeOv = (patch: Partial<ThemeOverride>) => {
    if (!activeCustomId) return
    const nextOv: ThemeOverride = { ...seedThemeOverride(activeCustomId), ...patch, enabled: true }
    onChange({ themeCustom: { ...(config.themeCustom ?? {}), [activeCustomId]: nextOv } })
  }

  const resetThemeLayout = () => {
    patchThemeOv({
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
    })
  }

  const setThemeColor = (key: ThemeColorKey, val: number) => {
    if (!activeCustomId) return
    const nextOv: ThemeOverride = { ...seedThemeOverride(activeCustomId), [key]: val, enabled: true }
    onChange({ themeCustom: { ...(config.themeCustom ?? {}), [activeCustomId]: nextOv } })
  }

  const setThemeRadius = (r: number) => {
    if (!activeCustomId) return
    const nextOv: ThemeOverride = {
      ...seedThemeOverride(activeCustomId),
      cardRadius: Math.max(0, Math.min(24, Math.round(r))),
      enabled: true,
    }
    onChange({ themeCustom: { ...(config.themeCustom ?? {}), [activeCustomId]: nextOv } })
  }

  const applyHarmonyPreset = (preset: ThemeHarmonyPreset) => {
    if (!activeCustomId) return
    const nextOv: ThemeOverride = { ...seedThemeOverride(activeCustomId), enabled: true }
    for (const [k, hex] of Object.entries(preset.colors)) {
      if (hex) nextOv[k as ThemeColorKey] = hexToRgb565(hex)
    }
    onChange({ themeCustom: { ...(config.themeCustom ?? {}), [activeCustomId]: nextOv } })
  }

  const themeBanner = activeCustomId && (
    <div className="rounded-lg border border-blue-500/30 bg-blue-500/10 px-2.5 py-1.5 flex items-center justify-between gap-2">
      <div className="text-[10.5px] text-blue-200 truncate">
        Тема <strong>#{activeCustomId} {activeThemeMeta?.name}</strong>
        {isThemeCustomized && <span className="ml-1 text-amber-300">• изм.</span>}
      </div>
      <button
        type="button"
        onClick={() => onSelect('colors')}
        className="text-[10px] font-medium text-blue-300 hover:text-white shrink-0 cursor-pointer"
      >
        Все цвета →
      </button>
    </div>
  )

  const handleSendRaw = () => {
    const cmd = rawCmd.trim()
    if (!cmd) return
    onSendRaw(cmd)
    setRawCmd('')
  }

  return (
    <aside className="studio-panel fixed right-3 top-3 bottom-3 w-[320px] z-20 rounded-2xl flex flex-col overflow-hidden max-md:hidden">
      {/* Header */}
      <div className="px-3.5 pt-3.5 pb-2.5 flex items-center justify-between gap-2">
        <div className="flex items-center gap-2.5 min-w-0">
          <div className="h-8 w-8 rounded-lg bg-zinc-800/90 border border-[var(--border)] flex items-center justify-center shrink-0">
            <Icon className="h-4 w-4 text-blue-400" />
          </div>
          <div className="min-w-0">
            <div className="text-xs font-semibold text-white truncate">{meta.title}</div>
            <div className="text-[10px] text-zinc-500 truncate">{meta.subtitle}</div>
          </div>
        </div>
        {connected && (
          <Badge variant={diffCount > 0 ? 'default' : 'success'}>
            {diffCount > 0 ? `Δ ${diffCount}` : 'USB'}
          </Badge>
        )}
      </div>

      <Separator />

      <ScrollArea className="flex-1">
        <div className="p-3.5 space-y-4">
          {selected === 'speed' && (
            <>
              <SwitchRow
                label="Показывать скорость"
                checked={config.showSpeed}
                onChange={(v) => onChange({ showSpeed: v })}
              />
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <PositionSection
                    title="Смещение (Δ пкс)"
                    min={-120}
                    max={120}
                    x={activeOverride.spdDx ?? 0}
                    y={activeOverride.spdDy ?? 0}
                    onChangeX={(v) => patchThemeOv({ spdDx: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onChangeY={(v) => patchThemeOv({ spdDy: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onCenter={() => patchThemeOv({ spdDx: 0, spdDy: 0 })}
                  />
                  <SliderRow
                    label="Масштаб"
                    value={activeOverride.spdPct || 100}
                    min={50}
                    max={160}
                    step={5}
                    unit="%"
                    onChange={(v) => patchThemeOv({ spdPct: Math.round(v) })}
                  />
                  <Separator />
                  <SectionTitle>Типографика и цвета</SectionTitle>
                  <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />
                  <ColorRow label="Основной текст" value={activeOverride.text} onChange={(v) => setThemeColor('text', v)} />
                  <ColorRow label="Подпись KM/H" value={activeOverride.dim} onChange={(v) => setThemeColor('dim', v)} />
                  <ColorRow label="Акцент / шкала" value={activeOverride.accent} onChange={(v) => setThemeColor('accent', v)} />
                </>
              ) : (
                <>
                  <PositionSection
                    x={config.spdX}
                    y={config.spdY}
                    onChangeX={(v) => onChange({ spdX: v })}
                    onChangeY={(v) => onChange({ spdY: v })}
                    onCenter={() => onChange({ spdX: 180, spdY: 176 })}
                  />
                  <Separator />
                  <SectionTitle>Типографика</SectionTitle>
                  <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />
                  <SliderRow
                    label="Размер"
                    value={config.szSpeed}
                    min={0.25}
                    max={6.0}
                    step={0.05}
                    unit="×"
                    onChange={(v) => onChange({ szSpeed: v })}
                  />
                  <ColorRow label="Цвет текста" value={config.colText} onChange={(v) => onChange({ colText: v })} />
                </>
              )}
              <Separator />
              <TextTemplateEditor
                value={config.fmtSpd}
                maxLen={19}
                placeholder="По умолчанию: ${value_1}"
                previewText={formatUiTemplate(
                  config.fmtSpd || '${value_1}',
                  String(Math.round(preview.prevSpd)),
                  preview.prevRpm,
                  preview.prevSpd,
                  preview.prevGear,
                  stats,
                  formatWidgetPreview(config.widgetMode, stats, config).text,
                )}
                presets={[
                  { label: 'Только цифры', tmpl: '' },
                  { label: '72 KM/H', tmpl: '${value_1} KM/H' },
                  { label: '72 km/h', tmpl: '${value_1} km/h' },
                ]}
                tokens={['${value_1}', '${spd}', '${rpm}', '${gear}', '${hrs}']}
                onChange={(v) => onChange({ fmtSpd: v })}
              />
            </>
          )}

          {selected === 'rpm' && (
            <>
              <SwitchRow
                label="Показывать цифры оборотов"
                checked={config.showRpm}
                onChange={(v) => onChange({ showRpm: v })}
              />
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <PositionSection
                    title="Смещение (Δ пкс)"
                    min={-120}
                    max={120}
                    x={activeOverride.rpmDx ?? 0}
                    y={activeOverride.rpmDy ?? 0}
                    onChangeX={(v) => patchThemeOv({ rpmDx: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onChangeY={(v) => patchThemeOv({ rpmDy: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onCenter={() => patchThemeOv({ rpmDx: 0, rpmDy: 0 })}
                  />
                  <SliderRow
                    label="Масштаб"
                    value={activeOverride.rpmPct || 100}
                    min={50}
                    max={160}
                    step={5}
                    unit="%"
                    onChange={(v) => patchThemeOv({ rpmPct: Math.round(v) })}
                  />
                  <Separator />
                  <SectionTitle>Шкала и цвета</SectionTitle>
                  <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />
                  <SliderRow label="Макс. обороты" value={config.rpmMax} min={1000} max={20000} step={500} onChange={(v) => onChange({ rpmMax: v })} />
                  <ColorRow label="Подписи / цифры" value={activeOverride.dim} onChange={(v) => setThemeColor('dim', v)} />
                  <ColorRow label="Красная зона / REC" value={activeOverride.err} onChange={(v) => setThemeColor('err', v)} />
                </>
              ) : (
                <>
                  <PositionSection
                    x={config.rpmX}
                    y={config.rpmY}
                    onChangeX={(v) => onChange({ rpmX: v })}
                    onChangeY={(v) => onChange({ rpmY: v })}
                    onCenter={() => onChange({ rpmX: 180, rpmY: 72 })}
                  />
                  <Separator />
                  <SectionTitle>Типографика</SectionTitle>
                  <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />
                  <SliderRow
                    label="Размер"
                    value={config.szRpm}
                    min={0.25}
                    max={6.0}
                    step={0.05}
                    unit="×"
                    onChange={(v) => onChange({ szRpm: v })}
                  />
                  <ColorRow label="Вторичный цвет" value={config.colDim} onChange={(v) => onChange({ colDim: v })} />
                </>
              )}
              <Separator />
              <TextTemplateEditor
                value={config.fmtRpm}
                maxLen={19}
                placeholder="Напр.: ${value_1} RPM"
                previewText={formatUiTemplate(
                  config.fmtRpm ||
                  (config.themeId === 3 ||
                  config.themeId === 7 ||
                  config.themeId === 8 ||
                  config.themeId === 9 ||
                  config.themeId === 10 ||
                  config.themeId === 11 ||
                  config.themeId === 13 ||
                  config.themeId === 14
                    ? '${value_1} RPM'
                    : '${value_1}'),
                  String(Math.floor(Math.max(0, preview.prevRpm) / 50) * 50),
                  preview.prevRpm,
                  preview.prevSpd,
                  preview.prevGear,
                  stats,
                  formatWidgetPreview(config.widgetMode, stats, config).text,
                )}
                presets={[
                  { label: 'Авто (тема)', tmpl: '' },
                  { label: '6500 RPM', tmpl: '${value_1} RPM' },
                  { label: '6500', tmpl: '${value_1}' },
                  { label: '6.5k RPM', tmpl: '${rpm_k}k RPM' },
                  { label: 'RPM 6500', tmpl: 'RPM ${value_1}' },
                ]}
                tokens={['${value_1}', '${rpm}', '${rpm_k}', '${spd}', '${gear}']}
                onChange={(v) => onChange({ fmtRpm: v })}
              />
            </>
          )}

          {selected === 'gear' && (
            <>
              <SwitchRow
                label="Показывать передачу"
                checked={config.showGear}
                onChange={(v) => onChange({ showGear: v })}
              />
              {config.themeId !== 0 && (
                <SwitchRow
                  label="Подпись «GEAR»"
                  checked={config.showGearLbl}
                  onChange={(v) => onChange({ showGearLbl: v })}
                />
              )}
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <PositionSection
                    title="Смещение (Δ пкс)"
                    min={-120}
                    max={120}
                    x={activeOverride.gearDx ?? 0}
                    y={activeOverride.gearDy ?? 0}
                    onChangeX={(v) => patchThemeOv({ gearDx: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onChangeY={(v) => patchThemeOv({ gearDy: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onCenter={() => patchThemeOv({ gearDx: 0, gearDy: 0 })}
                  />
                  <SliderRow
                    label="Масштаб"
                    value={activeOverride.gearPct || 100}
                    min={50}
                    max={160}
                    step={5}
                    unit="%"
                    onChange={(v) => patchThemeOv({ gearPct: Math.round(v) })}
                  />
                  <Separator />
                  <SectionTitle>Цвета и форма</SectionTitle>
                  {activeCustomId === 13 || activeCustomId === 14 ? (
                    <>
                      <ColorRow
                        label="Активные круги (1–6)"
                        value={activeOverride.accent}
                        onChange={(v) => setThemeColor('accent', v)}
                      />
                      <ColorRow
                        label="Базовый цвет кругов (неакт.)"
                        value={activeOverride.ring}
                        onChange={(v) => setThemeColor('ring', v)}
                      />
                      <ColorRow
                        label="Нейтраль (N) / кольцо"
                        value={activeOverride.text}
                        onChange={(v) => setThemeColor('text', v)}
                      />
                      <ColorRow
                        label="Отсечка / красная зона"
                        value={activeOverride.err}
                        onChange={(v) => setThemeColor('err', v)}
                      />
                    </>
                  ) : (
                    <>
                      <SliderRow
                        label="Скругление карточек"
                        value={activeOverride.cardRadius}
                        min={0}
                        max={24}
                        step={1}
                        unit="пкс"
                        onChange={setThemeRadius}
                      />
                      <ColorRow label="Передачи 1–6 (норма)" value={activeOverride.ok} onChange={(v) => setThemeColor('ok', v)} />
                      <ColorRow label="Нейтраль (N / акцент)" value={activeOverride.accent} onChange={(v) => setThemeColor('accent', v)} />
                      <ColorRow label="Отсечка / ошибка" value={activeOverride.err} onChange={(v) => setThemeColor('err', v)} />
                      <ColorRow label="Фон карточки / пода" value={activeOverride.surface} onChange={(v) => setThemeColor('surface', v)} />
                    </>
                  )}
                </>
              ) : (
                <>
                  <PositionSection
                    x={config.gearX}
                    y={config.gearY}
                    onChangeX={(v) => onChange({ gearX: v })}
                    onChangeY={(v) => onChange({ gearY: v })}
                    onCenter={() => onChange({ gearX: 180, gearY: 248 })}
                  />
                  <Separator />
                  <SectionTitle>Типографика</SectionTitle>
                  <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />
                  <SliderRow
                    label="Размер"
                    value={config.szGear}
                    min={0.25}
                    max={6.0}
                    step={0.05}
                    unit="×"
                    onChange={(v) => onChange({ szGear: v })}
                  />
                  <ColorRow label="Передачи 1–6" value={config.colOk} onChange={(v) => onChange({ colOk: v })} />
                  <ColorRow label="Нейтраль (N)" value={config.colAccent} onChange={(v) => onChange({ colAccent: v })} />
                  <ColorRow label="Ошибка (-)" value={config.colErr} onChange={(v) => onChange({ colErr: v })} />
                </>
              )}
              <Separator />
              <TextTemplateEditor
                value={config.fmtGear}
                maxLen={15}
                placeholder="По умолчанию: ${value_1}"
                previewText={formatUiTemplate(
                  config.fmtGear || '${value_1}',
                  preview.prevGear === 0 ? 'N' : String(preview.prevGear),
                  preview.prevRpm,
                  preview.prevSpd,
                  preview.prevGear,
                  stats,
                  formatWidgetPreview(config.widgetMode, stats, config).text,
                )}
                presets={[
                  { label: 'Авто (N/1..6)', tmpl: '' },
                  { label: 'G3', tmpl: 'G${value_1}' },
                  { label: '[3]', tmpl: '[${value_1}]' },
                ]}
                tokens={['${value_1}', '${gear}', '${rpm_k}']}
                onChange={(v) => onChange({ fmtGear: v })}
              />
            </>
          )}

          {selected === 'widget' && (
            <>
              <SwitchRow
                label="Показывать виджет на главном экране"
                checked={config.showWidget}
                onChange={(v) => onChange({ showWidget: v })}
              />
              {config.themeId !== 0 && (
                <SwitchRow
                  label="Подпись «HOURS / TRIP»"
                  checked={config.showWidLbl}
                  onChange={(v) => onChange({ showWidLbl: v })}
                />
              )}
              <div className="space-y-1">
                <Label>Активный показатель (переключается кнопкой GP11)</Label>
                <Select
                  value={String(config.widgetMode)}
                  onValueChange={(v) => onChange({ widgetMode: Number(v) })}
                >
                  <SelectTrigger>
                    <SelectValue />
                  </SelectTrigger>
                  <SelectContent>
                    {WIDGET_OPTIONS.map((w) => (
                      <SelectItem key={w.id} value={String(w.id)}>
                        {w.label} ({w.sample})
                      </SelectItem>
                    ))}
                  </SelectContent>
                </Select>
              </div>
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <PositionSection
                    title="Смещение (Δ пкс)"
                    min={-120}
                    max={120}
                    x={activeOverride.widDx ?? 0}
                    y={activeOverride.widDy ?? 0}
                    onChangeX={(v) => patchThemeOv({ widDx: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onChangeY={(v) => patchThemeOv({ widDy: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onCenter={() => patchThemeOv({ widDx: 0, widDy: 0 })}
                  />
                  <SliderRow
                    label="Масштаб"
                    value={activeOverride.widPct || 100}
                    min={50}
                    max={160}
                    step={5}
                    unit="%"
                    onChange={(v) => patchThemeOv({ widPct: Math.round(v) })}
                  />
                  <ColorRow label="Цвет значений" value={activeOverride.text} onChange={(v) => setThemeColor('text', v)} />
                  <ColorRow label="Цвет подписи" value={activeOverride.dim} onChange={(v) => setThemeColor('dim', v)} />
                  <ColorRow label="Фон карточки / пода" value={activeOverride.surface} onChange={(v) => setThemeColor('surface', v)} />
                </>
              ) : (
                <>
                  <PositionSection
                    x={config.widgetX}
                    y={config.widgetY}
                    onChangeX={(v) => onChange({ widgetX: v })}
                    onChangeY={(v) => onChange({ widgetY: v })}
                    onCenter={() => onChange({ widgetX: 180, widgetY: 312 })}
                  />
                  <SliderRow
                    label="Размер виджета"
                    value={config.szWidget}
                    min={0.25}
                    max={2.5}
                    step={0.05}
                    unit="×"
                    onChange={(v) => onChange({ szWidget: v })}
                  />
                </>
              )}
              <Separator />
              <TextTemplateEditor
                value={config.fmtWid}
                maxLen={19}
                placeholder="Авто по режиму виджета"
                previewText={formatUiTemplate(
                  config.fmtWid || '${value_1}',
                  formatWidgetPreview(config.widgetMode, stats, config).text,
                  preview.prevRpm,
                  preview.prevSpd,
                  preview.prevGear,
                  stats,
                  formatWidgetPreview(config.widgetMode, stats, config).text,
                )}
                presets={[
                  { label: 'Авто (режим)', tmpl: '' },
                  { label: '12.4 H', tmpl: '${hrs} H' },
                  { label: 'A 45.2 km', tmpl: 'A ${tripA} km' },
                  { label: 'ODO 1420', tmpl: 'ODO ${odo}' },
                  { label: 'MAX 112', tmpl: 'MAX ${maxSpd}' },
                ]}
                tokens={['${value_1}', '${hrs}', '${odo}', '${tripA}', '${tripB}', '${maxSpd}', '${svc}', '${rpm}']}
                onChange={(v) => onChange({ fmtWid: v })}
              />
              <Separator />
              <SectionTitle>Сервисные напоминания</SectionTitle>
              <SliderRow
                label="Интервал ТО (моточасы)"
                value={config.serviceIntHr}
                min={1}
                max={100}
                step={1}
                unit="ч"
                onChange={(v) => onChange({ serviceIntHr: Math.round(v) })}
              />
              <p className="text-[11px] text-zinc-500">
                По истечении интервала на экране и заставке появится иконка гаечного ключа.
              </p>
            </>
          )}

          {selected === 'hb' && (
            <>
              <SwitchRow
                label="Показывать дальний свет"
                checked={config.showHb}
                onChange={(v) => onChange({ showHb: v })}
              />
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <PositionSection
                    title="Смещение (Δ пкс)"
                    min={-120}
                    max={120}
                    x={activeOverride.hbDx ?? 0}
                    y={activeOverride.hbDy ?? 0}
                    onChangeX={(v) => patchThemeOv({ hbDx: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onChangeY={(v) => patchThemeOv({ hbDy: Math.max(-120, Math.min(120, Math.round(v))) })}
                    onCenter={() => patchThemeOv({ hbDx: 0, hbDy: 0 })}
                  />
                  <Separator />
                  <SectionTitle>Внешний вид кружка HB</SectionTitle>
                  <ColorRow label="Цвет кружка (ВКЛ)" value={activeOverride.hb} onChange={(v) => setThemeColor('hb', v)} />
                  <ColorRow label="Фон карточки / пода" value={activeOverride.surface} onChange={(v) => setThemeColor('surface', v)} />
                  <ColorRow label="Цвет выкл. состояния" value={activeOverride.dim} onChange={(v) => setThemeColor('dim', v)} />
                </>
              ) : (
                <>
                  <Separator />
                  <SectionTitle>Геометрия</SectionTitle>
                  <SliderRow label="Центральный угол" value={config.hbCenter} min={-180} max={180} step={1} unit="°" onChange={(v) => onChange({ hbCenter: v })} />
                  <SliderRow label="Охват дуги" value={config.hbSweep} min={5} max={180} step={1} unit="°" onChange={(v) => onChange({ hbSweep: v })} />
                  <SliderRow label="Внешний радиус" value={config.hbROut} min={20} max={180} step={1} unit="пкс" onChange={(v) => onChange({ hbROut: v })} />
                  <SliderRow label="Толщина" value={config.hbThick} min={2} max={40} step={1} unit="пкс" onChange={(v) => onChange({ hbThick: v })} />
                  <Separator />
                  <SectionTitle>Внешний вид</SectionTitle>
                  <ColorRow label="Цвет индикатора" value={config.colHb} onChange={(v) => onChange({ colHb: v })} />
                  <ColorRow label="Фон шкалы" value={config.colTrack} onChange={(v) => onChange({ colTrack: v })} />
                </>
              )}
            </>
          )}

          {selected === 'outerRing' && (
            <>
              <SwitchRow
                label="Показывать внешнее кольцо / декор"
                checked={config.showOuterRing}
                onChange={(v) => onChange({ showOuterRing: v })}
              />
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <Separator />
                  <ColorRow label="Цвет кольца / безеля" value={activeOverride.ring} onChange={(v) => setThemeColor('ring', v)} />
                  <ColorRow label="Рамка карточек" value={activeOverride.border} onChange={(v) => setThemeColor('border', v)} />
                  <ColorRow label="Цвет фона" value={activeOverride.bg} onChange={(v) => setThemeColor('bg', v)} />
                </>
              ) : (
                <>
                  <Separator />
                  <ColorRow label="Цвет кольца" value={config.colRing} onChange={(v) => onChange({ colRing: v })} />
                  <ColorRow label="Цвет фона" value={config.colBg} onChange={(v) => onChange({ colBg: v })} />
                </>
              )}
            </>
          )}

          {selected === 'rpmArc' && (
            <>
              <SwitchRow label="Показывать шкалу оборотов" checked={config.showArc} onChange={(v) => onChange({ showArc: v })} />
              {activeCustomId && activeOverride && (
                <>
                  {themeBanner}
                  <Separator />
                  <SectionTitle>Цвета зон шкалы</SectionTitle>
                  <ColorRow label="Норма (низкие)" value={activeOverride.ok} onChange={(v) => setThemeColor('ok', v)} />
                  <ColorRow label="Внимание (средние)" value={activeOverride.warn} onChange={(v) => setThemeColor('warn', v)} />
                  <ColorRow label="Красная зона / отсечка" value={activeOverride.err} onChange={(v) => setThemeColor('err', v)} />
                  <ColorRow label="Пустой трек" value={activeOverride.track} onChange={(v) => setThemeColor('track', v)} />
                </>
              )}
              <Separator />
              <SectionTitle>Шкала</SectionTitle>
              <SliderRow label="Макс. обороты" value={config.rpmMax} min={1000} max={20000} step={500} onChange={(v) => onChange({ rpmMax: v })} />
              <SliderRow label="Жёлтая зона" value={config.rpmWarn} min={500} max={config.rpmMax} step={250} onChange={(v) => onChange({ rpmWarn: v })} />
              <SliderRow label="Красная зона" value={config.rpmRed} min={500} max={config.rpmMax} step={250} onChange={(v) => onChange({ rpmRed: v })} />
              {!activeCustomId && (
                <>
                  <SliderRow label="Цена деления" value={config.rpmDiv} min={250} max={4000} step={250} onChange={(v) => onChange({ rpmDiv: v })} />
                  <Separator />
                  <SectionTitle>Геометрия</SectionTitle>
                  <SliderRow label="Внешний радиус" value={config.rOut} min={20} max={180} step={1} unit="пкс" onChange={(v) => onChange({ rOut: v })} />
                  <SliderRow label="Толщина" value={config.thick} min={2} max={50} step={1} unit="пкс" onChange={(v) => onChange({ thick: v })} />
                  <SliderRow label="Начальный угол" value={config.start} min={-180} max={360} step={1} unit="°" onChange={(v) => onChange({ start: v })} />
                  <SliderRow label="Охват дуги" value={config.sweep} min={20} max={360} step={1} unit="°" onChange={(v) => onChange({ sweep: v })} />
                  <SliderRow label="Зазор" value={config.gap} min={0} max={15} step={0.5} unit="°" onChange={(v) => onChange({ gap: v })} />
                  <SliderRow label="Шаг" value={config.step} min={0.5} max={10} step={0.5} unit="°" onChange={(v) => onChange({ step: v })} />
                  <Separator />
                  <SectionTitle>Стиль</SectionTitle>
                  <SwitchRow label="Деления секций" checked={config.ticks} onChange={(v) => onChange({ ticks: v })} />
                  <SwitchRow label="Реверс заполнения" checked={config.rev} onChange={(v) => onChange({ rev: v })} />
                  <SwitchRow label="От центра в обе стороны" checked={config.sym} onChange={(v) => onChange({ sym: v })} />
                </>
              )}
              <Separator />
              <SectionTitle>Отсечка (вспышка)</SectionTitle>
              <SwitchRow label="Мигать при отсечке" checked={config.cutOffEn} onChange={(v) => onChange({ cutOffEn: v })} />
              <SliderRow label="Порог оборотов" value={config.rpmCutOff} min={1000} max={config.rpmMax} step={250} onChange={(v) => onChange({ rpmCutOff: v })} />
              <SliderRow label="Период мигания" value={config.cutOffMs} min={40} max={250} step={10} unit="мс" onChange={(v) => onChange({ cutOffMs: v })} />
            </>
          )}

          {selected === 'spdArc' && (
            <>
              <SwitchRow label="Показывать дугу скорости" checked={config.showSpdArc} onChange={(v) => onChange({ showSpdArc: v })} />
              {activeCustomId && activeOverride ? (
                <>
                  {themeBanner}
                  <Separator />
                  <SectionTitle>Шкала и цвета</SectionTitle>
                  <SliderRow label="Макс. км/ч" value={config.spdMax} min={40} max={320} step={10} onChange={(v) => onChange({ spdMax: v })} />
                  {activeCustomId === 14 ? (
                    <>
                      <ColorRow label="Активные точки скорости" value={activeOverride.warn} onChange={(v) => setThemeColor('warn', v)} />
                      <ColorRow label="Неактивные точки скорости" value={activeOverride.border} onChange={(v) => setThemeColor('border', v)} />
                    </>
                  ) : (
                    <>
                      <ColorRow label="Акцент дуги скорости" value={activeOverride.accent} onChange={(v) => setThemeColor('accent', v)} />
                      <ColorRow label="Пустой трек" value={activeOverride.track} onChange={(v) => setThemeColor('track', v)} />
                    </>
                  )}
                </>
              ) : (
                <>
                  <Separator />
                  <SectionTitle>Шкала</SectionTitle>
                  <SliderRow label="Макс. км/ч" value={config.spdMax} min={40} max={320} step={10} onChange={(v) => onChange({ spdMax: v })} />
                  <SliderRow label="Жёлтая зона" value={config.spdWarn} min={10} max={config.spdMax} step={5} onChange={(v) => onChange({ spdWarn: v })} />
                  <SliderRow label="Красная зона" value={config.spdRed} min={10} max={config.spdMax} step={5} onChange={(v) => onChange({ spdRed: v })} />
                  <SliderRow label="Цена деления" value={config.spdDiv} min={5} max={50} step={5} onChange={(v) => onChange({ spdDiv: v })} />
                  <Separator />
                  <SectionTitle>Геометрия</SectionTitle>
                  <SliderRow label="Внешний радиус" value={config.spdROut} min={20} max={180} step={1} unit="пкс" onChange={(v) => onChange({ spdROut: v })} />
                  <SliderRow label="Толщина" value={config.spdThick} min={2} max={40} step={1} unit="пкс" onChange={(v) => onChange({ spdThick: v })} />
                  <SliderRow label="Начальный угол" value={config.spdStart} min={-180} max={360} step={1} unit="°" onChange={(v) => onChange({ spdStart: v })} />
                  <SliderRow label="Охват дуги" value={config.spdSweep} min={20} max={360} step={1} unit="°" onChange={(v) => onChange({ spdSweep: v })} />
                  <SliderRow label="Зазор" value={config.spdGap} min={0} max={15} step={0.5} unit="°" onChange={(v) => onChange({ spdGap: v })} />
                  <SliderRow label="Шаг" value={config.spdStep} min={0.5} max={10} step={0.5} unit="°" onChange={(v) => onChange({ spdStep: v })} />
                  <Separator />
                  <SectionTitle>Стиль</SectionTitle>
                  <SwitchRow label="Один цвет (моно)" checked={config.spdMono} onChange={(v) => onChange({ spdMono: v })} />
                  {config.spdMono && (
                    <ColorRow label="Цвет шкалы" value={config.spdColor} onChange={(v) => onChange({ spdColor: v })} />
                  )}
                  <SwitchRow label="Деления секций" checked={config.spdTicks} onChange={(v) => onChange({ spdTicks: v })} />
                  <SwitchRow label="Реверс заполнения" checked={config.spdRev} onChange={(v) => onChange({ spdRev: v })} />
                  <SwitchRow label="От центра в обе стороны" checked={config.spdSym} onChange={(v) => onChange({ spdSym: v })} />
                </>
              )}
            </>
          )}

          {selected === 'device' && (
            <>
              <SectionTitle>Подсветка PWM (GP18) · День / Ночь</SectionTitle>
              <SliderRow
                label="Яркость днём"
                value={config.brightDay}
                min={10}
                max={100}
                step={5}
                unit="%"
                onChange={(v) => onChange({ brightDay: Math.round(v) })}
              />
              <SliderRow
                label="Яркость ночью"
                value={config.brightNight}
                min={5}
                max={100}
                step={5}
                unit="%"
                onChange={(v) => onChange({ brightNight: Math.round(v) })}
              />
              <SwitchRow
                label="Ночной режим (или удержание B1)"
                checked={config.nightMode}
                onChange={(v) => onChange({ nightMode: v })}
              />
              <SwitchRow
                label="Авто-ночь при дальнем свете (HB)"
                checked={config.nightAutoHb}
                onChange={(v) => onChange({ nightAutoHb: v })}
              />

              <Separator />

              <SectionTitle>Поворот экрана (GC9B72)</SectionTitle>
              <div className="grid grid-cols-4 gap-1.5">
                {([0, 1, 2, 3] as const).map((rot) => (
                  <button
                    key={rot}
                    type="button"
                    onClick={() => onChange({ rotation: rot })}
                    className={cn(
                      'flex flex-col items-center justify-center gap-0.5 rounded-lg border py-2 text-[11px] font-mono transition-all cursor-pointer',
                      config.rotation === rot
                        ? 'bg-blue-500/20 border-blue-500/60 text-white'
                        : 'bg-zinc-900/70 border-[var(--border)] text-zinc-400 hover:text-white hover:border-zinc-600',
                    )}
                  >
                    <RotateCw className="h-3 w-3 opacity-70" />
                    <span>{rot * 90}°</span>
                  </button>
                ))}
              </div>

              <Separator />

              <SectionTitle>Колесо и датчик скорости</SectionTitle>
              <SliderRow
                label="Радиус колеса"
                value={config.wheelRadiusMm}
                min={100}
                max={600}
                step={1}
                unit="мм"
                onChange={(v) => onChange({ wheelRadiusMm: Math.round(v) })}
              />
              <div className="rounded-lg border border-[var(--border)] bg-[#0f1116] px-2.5 py-2 flex items-center justify-between text-[11px]">
                <span className="text-zinc-400">
                  Ø <strong className="text-zinc-200 font-mono">{config.wheelRadiusMm * 2} мм</strong>
                </span>
                <span className="text-zinc-400">
                  L = 2πR:{' '}
                  <strong className="text-blue-300 font-mono">
                    {wheelCircumferenceM(config.wheelRadiusMm).toFixed(3)} м
                  </strong>
                </span>
              </div>

              <div className="space-y-1">
                <Label>Пресеты шин</Label>
                <div className="grid grid-cols-1 gap-1">
                  {TIRE_PRESETS.map((tp) => (
                    <button
                      key={tp.label}
                      type="button"
                      onClick={() => onChange({ wheelRadiusMm: tp.radiusMm })}
                      className={cn(
                        'flex items-center justify-between rounded-md border px-2 py-1 text-[11px] transition-colors cursor-pointer',
                        config.wheelRadiusMm === tp.radiusMm
                          ? 'bg-blue-500/15 border-blue-500/50 text-blue-200'
                          : 'bg-zinc-900/50 border-[var(--border)] text-zinc-400 hover:text-zinc-200',
                      )}
                    >
                      <span>{tp.label}</span>
                      <span className="font-mono text-[10px] opacity-80">
                        {tp.radiusMm} мм · {tp.note}
                      </span>
                    </button>
                  ))}
                </div>
              </div>

              <SliderRow
                label="Импульсов / оборот колеса"
                value={config.spdPpr}
                min={1}
                max={64}
                step={1}
                onChange={(v) => onChange({ spdPpr: Math.round(v) })}
              />

              <Separator />

              <SectionTitle>Калибровка оборотов</SectionTitle>
              <SliderRow
                label="Импульсов / оборот"
                value={config.rpmPpr}
                min={0.25}
                max={4.0}
                step={0.25}
                onChange={(v) => onChange({ rpmPpr: v })}
              />

              <Separator />

              <SectionTitle>Заставка при запуске</SectionTitle>
              <SwitchRow label="Показывать логотип" checked={config.bootLogo} onChange={(v) => onChange({ bootLogo: v })} />
              <SwitchRow label="Анимация шкалы" checked={config.bootAnim} onChange={(v) => onChange({ bootAnim: v })} />
              <SwitchRow label="Показывать версию" checked={config.bootShowVer} onChange={(v) => onChange({ bootShowVer: v })} />
              <SliderRow label="Размер текста" value={config.szBoot} min={0.25} max={4.0} step={0.05} unit="×" onChange={(v) => onChange({ szBoot: v })} />
              <SliderRow label="Пауза" value={config.bootHoldMs} min={0} max={3000} step={100} unit="мс" onChange={(v) => onChange({ bootHoldMs: Math.round(v) })} />
              <SliderRow label="Шаг анимации" value={config.bootStepMs} min={2} max={80} step={1} unit="мс" onChange={(v) => onChange({ bootStepMs: Math.round(v) })} />

              <Separator />

              <SectionTitle>Плата (Web Serial · двусторонний)</SectionTitle>
              <div className={cn('text-[11px] rounded-md border px-2.5 py-1.5', serBad ? 'border-red-500/40 bg-red-500/10 text-red-300' : 'border-[var(--border)] bg-zinc-900/60 text-zinc-300')}>
                {serStatus}
              </div>
              <SwitchRow label="Живая отправка изменений" checked={livePush} onChange={onLivePushChange} />
              <div className="grid grid-cols-3 gap-1.5">
                <Button size="xs" variant="secondary" disabled={!connected} onClick={onPullBoard}>
                  <Download className="h-3 w-3" /> Считать
                </Button>
                <Button size="xs" disabled={!connected} onClick={onSaveBoard}>
                  <Save className="h-3 w-3" /> EEPROM
                </Button>
                <Button size="xs" variant="destructive" disabled={!connected} onClick={onResetBoard}>
                  <RotateCcw className="h-3 w-3" /> Сброс
                </Button>
              </div>
            </>
          )}

          {selected === 'diag' && (
            <DiagPanel
              config={config}
              connected={connected}
              diag={diag}
              stats={stats}
              onChangeConfig={(p) => onChange(p)}
              onSendRaw={onSendRaw}
            />
          )}

          {selected === 'blackbox' && (
            <BlackboxPanel
              config={config}
              connected={connected}
              info={bbInfo}
              files={bbFiles}
              selectedFile={bbSelectedFile}
              rows={bbRows}
              loading={bbLoading}
              onChangeConfig={(p) => onChange(p)}
              onRefresh={onBbRefresh}
              onToggleRec={onBbToggleRec}
              onLoadFile={onBbLoadFile}
              onClearAll={onBbClearAll}
            />
          )}

          {selected === 'logo' && (
            <LogoUploaderPanel
              config={config}
              connected={connected}
              onChangeConfig={(p) => onChange(p)}
              onUploadLogoMono={onUploadLogoMono}
              onUploadLogoJpg={onUploadLogoJpg}
              onSendRaw={onSendRaw}
            />
          )}

          {selected === 'colors' && (
            <>
              <SectionTitle>Тема оформления (Main · Trip · Diag)</SectionTitle>
              <div className="space-y-1.5">
                {THEME_OPTIONS.map((t) => {
                  const active = config.themeId === t.id
                  return (
                    <button
                      key={t.id}
                      type="button"
                      onClick={() => onChange({ themeId: t.id })}
                      className={cn(
                        'w-full flex items-start justify-between gap-2 rounded-xl border px-2.5 py-2 text-left transition-all cursor-pointer',
                        active
                          ? 'bg-blue-500/15 border-blue-500/50 text-white'
                          : 'bg-zinc-900/50 border-[var(--border)] text-zinc-300 hover:bg-zinc-800/70',
                      )}
                    >
                      <div className="min-w-0">
                        <div className="flex items-center gap-1.5">
                          <span className="text-[11px] font-mono text-zinc-500">#{t.id}</span>
                          <span className="text-xs font-semibold">{t.name}</span>
                          {t.id !== 0 && config.themeCustom?.[t.id]?.enabled && (
                            <span className="text-[9px] font-medium px-1.5 py-0.2 rounded-full bg-amber-500/20 text-amber-300 border border-amber-500/30">
                              изм.
                            </span>
                          )}
                        </div>
                        <div className="text-[10px] text-zinc-400 leading-snug mt-0.5">{t.desc}</div>
                      </div>
                      <div className="flex items-center gap-1 pt-0.5 shrink-0">
                        {t.swatches.map((hex, i) => (
                          <span
                            key={i}
                            className="h-3 w-3 rounded-full border border-white/15"
                            style={{ backgroundColor: hex }}
                          />
                        ))}
                      </div>
                    </button>
                  )
                })}
              </div>

              <SwitchRow
                label="Плавные анимации (EMA + передача)"
                checked={config.smoothAnim}
                onChange={(v) => onChange({ smoothAnim: v })}
              />

              <FontSelect value={config.fontId} onChange={(v) => onChange({ fontId: v })} />

              <Separator />

              {activeCustomId && activeOverride ? (
                <div className="space-y-3.5">
                  <div className="flex items-center justify-between gap-2">
                    <SectionTitle>
                      Редактор темы #{activeCustomId} · {activeThemeMeta?.name}
                    </SectionTitle>
                    <Button
                      size="xs"
                      variant="secondary"
                      disabled={!isThemeCustomized}
                      onClick={() => onResetTheme(activeCustomId)}
                    >
                      <RotateCcw className="h-3 w-3" /> Сброс
                    </Button>
                  </div>

                  <div className="space-y-1.5">
                    <div className="text-[10px] text-zinc-500 font-medium">Быстрые цветовые схемы</div>
                    <div className="grid grid-cols-2 gap-1.5">
                      {THEME_HARMONY_PRESETS.map((hp) => (
                        <button
                          key={hp.name}
                          type="button"
                          onClick={() => applyHarmonyPreset(hp)}
                          className="flex items-center justify-between gap-1 rounded-lg border border-[var(--border)] bg-zinc-900/60 hover:bg-zinc-800/80 px-2 py-1.5 text-[10.5px] text-zinc-200 transition-colors cursor-pointer"
                        >
                          <span className="truncate">{hp.name}</span>
                          <span className="flex items-center gap-0.5 shrink-0">
                            {hp.swatches.map((hex, i) => (
                              <span
                                key={i}
                                className="h-2 w-2 rounded-full border border-white/10"
                                style={{ backgroundColor: hex }}
                              />
                            ))}
                          </span>
                        </button>
                      ))}
                    </div>
                  </div>

                  <SliderRow
                    label="Скругление карточек (Trip / Diag / поды)"
                    value={activeOverride.cardRadius}
                    min={0}
                    max={24}
                    step={1}
                    unit="пкс"
                    onChange={setThemeRadius}
                  />

                  <Separator />

                  {(['surfaces', 'text', 'zones'] as const).map((group) => {
                    const groupLabel =
                      group === 'surfaces'
                        ? 'Фон и карточки'
                        : group === 'text'
                          ? 'Текст и акценты'
                          : 'Зоны и индикаторы'
                    return (
                      <div key={group} className="space-y-2.5">
                        <SectionTitle>{groupLabel}</SectionTitle>
                        {THEME_COLOR_FIELDS.filter((f) => f.group === group).map((f) => (
                          <ColorRow
                            key={f.key}
                            label={f.label}
                            desc={f.desc}
                            value={activeOverride[f.key]}
                            onChange={(v) => setThemeColor(f.key, v)}
                          />
                        ))}
                      </div>
                    )
                  })}

                  <div className="pt-1 flex flex-wrap gap-1.5">
                    <Button
                      size="xs"
                      className="flex-1"
                      disabled={!connected}
                      onClick={onSaveBoard}
                    >
                      <Save className="h-3 w-3" /> Сохранить в EEPROM
                    </Button>
                    <Button
                      size="xs"
                      variant="secondary"
                      disabled={!isThemeCustomized}
                      onClick={resetThemeLayout}
                    >
                      Сброс X/Y
                    </Button>
                    <Button
                      size="xs"
                      variant="secondary"
                      disabled={!isThemeCustomized}
                      onClick={() => onResetTheme(activeCustomId)}
                    >
                      <RotateCcw className="h-3 w-3" /> Сток
                    </Button>
                  </div>
                </div>
              ) : (
                <>
                  <SectionTitle>Палитра RGB565 (Classic #0)</SectionTitle>
                  <div className="space-y-2.5">
                    {PALETTE_FIELDS.map((f) => (
                      <ColorRow
                        key={f.key}
                        label={f.label}
                        desc={f.desc}
                        value={config[f.key] as number}
                        onChange={(v) => onChange({ [f.key]: v } as Partial<ClusterConfig>)}
                      />
                    ))}
                  </div>
                </>
              )}
            </>
          )}

          {selected === 'console' && (
            <>
              <div className="flex items-center justify-between">
                <SectionTitle>Терминал</SectionTitle>
                <Button variant="ghost" size="xs" onClick={onClearLog}>
                  <Trash2 className="h-3 w-3" /> Очистить
                </Button>
              </div>
              <div className="flex flex-wrap gap-1">
                {['PING', 'VER', 'ST', 'UI DUMP', 'THEME 1', 'THEME 2', 'THEME 3', 'THEME 4', 'THEME 5', 'THEME 6', 'THEME 7', 'STATS', 'UI SAVE'].map((c) => (
                  <Button key={c} size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw(c)}>
                    {c}
                  </Button>
                ))}
              </div>
              <pre className="studio-scroll h-72 overflow-auto rounded-lg border border-[var(--border)] bg-[#0b0d11] p-2.5 text-[11px] font-mono text-emerald-300/90 whitespace-pre-wrap break-all">
                {serLog || '// Лог Serial появится после подключения...'}
              </pre>
              <div className="flex items-center gap-1.5">
                <Input
                  value={rawCmd}
                  onChange={(e) => setRawCmd(e.target.value)}
                  onKeyDown={(e) => e.key === 'Enter' && handleSendRaw()}
                  placeholder="Команда (напр. STATS)..."
                  disabled={!connected}
                  className="font-mono"
                />
                <Button size="icon" disabled={!connected} onClick={handleSendRaw} aria-label="Отправить">
                  <Send className="h-3.5 w-3.5" />
                </Button>
              </div>
            </>
          )}
        </div>
      </ScrollArea>
    </aside>
  )
}

function SectionTitle({ children }: { children: React.ReactNode }) {
  return (
    <div className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
      {children}
    </div>
  )
}

function TextTemplateEditor({
  value,
  maxLen,
  placeholder,
  previewText,
  presets,
  tokens,
  onChange,
}: {
  value: string
  maxLen: number
  placeholder: string
  previewText: string
  presets: { label: string; tmpl: string }[]
  tokens: string[]
  onChange: (v: string) => void
}) {
  const clean = (raw: string) => raw.replace(/[^\x20-\x7e]/g, '').slice(0, maxLen)
  const insertToken = (tok: string) => {
    const next = clean(value ? `${value}${value.endsWith(' ') ? '' : ' '}${tok}` : tok)
    onChange(next)
  }
  return (
    <div className="space-y-2">
      <div className="flex items-center justify-between gap-2">
        <SectionTitle>Конструктор текста</SectionTitle>
        {value && (
          <button
            type="button"
            onClick={() => onChange('')}
            className="text-[10px] text-zinc-400 hover:text-blue-400 cursor-pointer"
          >
            Сбросить
          </button>
        )}
      </div>
      <div className="space-y-1.5">
        <Input
          value={value}
          maxLength={maxLen}
          placeholder={placeholder}
          onChange={(e) => onChange(clean(e.target.value))}
          className="font-mono text-[11px]"
        />
        <div className="flex items-center justify-between rounded-md border border-[var(--border)] bg-[#0f1116] px-2.5 py-1 text-[10.5px]">
          <span className="text-zinc-500">Предпросмотр:</span>
          <span className="font-mono font-semibold text-zinc-100 truncate max-w-[170px]">{previewText || '—'}</span>
        </div>
      </div>
      <div className="space-y-1">
        <div className="text-[9.5px] text-zinc-500">Переменные (клик вставит):</div>
        <div className="flex flex-wrap gap-1">
          {tokens.map((tok) => (
            <button
              key={tok}
              type="button"
              onClick={() => insertToken(tok)}
              className="rounded border border-[var(--border)] bg-zinc-900/70 hover:bg-blue-500/20 hover:border-blue-500/50 px-1.5 py-0.5 text-[10px] font-mono text-blue-300 transition-colors cursor-pointer"
            >
              {tok}
            </button>
          ))}
        </div>
      </div>
      <div className="space-y-1">
        <div className="text-[9.5px] text-zinc-500">Быстрые шаблоны:</div>
        <div className="flex flex-wrap gap-1">
          {presets.map((p) => (
            <button
              key={p.label}
              type="button"
              onClick={() => onChange(p.tmpl)}
              className={cn(
                'rounded-md border px-2 py-0.5 text-[10px] transition-colors cursor-pointer',
                value === p.tmpl
                  ? 'bg-blue-500/20 border-blue-500/50 text-blue-200'
                  : 'bg-zinc-900/60 border-[var(--border)] text-zinc-400 hover:text-white',
              )}
            >
              {p.label}
            </button>
          ))}
        </div>
      </div>
    </div>
  )
}

function PositionSection({
  x,
  y,
  min = 0,
  max = 360,
  title = 'Позиция',
  onChangeX,
  onChangeY,
  onCenter,
}: {
  x: number
  y: number
  min?: number
  max?: number
  title?: string
  onChangeX: (v: number) => void
  onChangeY: (v: number) => void
  onCenter: () => void
}) {
  return (
    <div className="space-y-2">
      <div className="flex items-center justify-between">
        <SectionTitle>{title}</SectionTitle>
        <button
          type="button"
          onClick={onCenter}
          className="flex items-center gap-1 text-[10px] text-zinc-400 hover:text-blue-400 cursor-pointer"
        >
          <AlignCenterHorizontal className="h-3 w-3" /> По умолчанию
        </button>
      </div>
      <div className="grid grid-cols-2 gap-2">
        <div className="relative">
          <span className="absolute left-2.5 top-1/2 -translate-y-1/2 text-[10px] font-mono text-zinc-500">X</span>
          <Input
            type="number"
            min={min}
            max={max}
            value={x}
            onChange={(e) => {
              const n = parseInt(e.target.value, 10)
              if (Number.isFinite(n)) onChangeX(Math.max(min, Math.min(max, n)))
            }}
            className="pl-6 font-mono tabular-nums"
          />
        </div>
        <div className="relative">
          <span className="absolute left-2.5 top-1/2 -translate-y-1/2 text-[10px] font-mono text-zinc-500">Y</span>
          <Input
            type="number"
            min={min}
            max={max}
            value={y}
            onChange={(e) => {
              const n = parseInt(e.target.value, 10)
              if (Number.isFinite(n)) onChangeY(Math.max(min, Math.min(max, n)))
            }}
            className="pl-6 font-mono tabular-nums"
          />
        </div>
      </div>
    </div>
  )
}

function SliderRow({
  label,
  value,
  min,
  max,
  step,
  unit,
  onChange,
}: {
  label: string
  value: number
  min: number
  max: number
  step: number
  unit?: string
  onChange: (v: number) => void
}) {
  return (
    <div className="space-y-1.5">
      <div className="flex items-center justify-between gap-2">
        <Label>{label}</Label>
        <div className="flex items-center gap-1">
          <Input
            type="number"
            value={value}
            step={step}
            min={min}
            max={max}
            onChange={(e) => {
              const n = parseFloat(e.target.value)
              if (Number.isFinite(n)) onChange(n)
            }}
            className="h-6 w-16 px-1.5 text-right font-mono text-[11px] tabular-nums"
          />
          {unit && <span className="text-[10px] text-zinc-500 w-6 shrink-0">{unit}</span>}
        </div>
      </div>
      <Slider
        value={[Math.max(min, Math.min(max, value))]}
        min={min}
        max={max}
        step={step}
        onValueChange={([v]) => onChange(v)}
      />
    </div>
  )
}

function SwitchRow({
  label,
  checked,
  onChange,
}: {
  label: string
  checked: boolean
  onChange: (v: boolean) => void
}) {
  return (
    <label className="flex items-center justify-between gap-2 cursor-pointer py-0.5">
      <span className="text-xs text-zinc-300">{label}</span>
      <Switch checked={checked} onCheckedChange={onChange} />
    </label>
  )
}

function FontSelect({ value, onChange }: { value: number; onChange: (v: number) => void }) {
  return (
    <div className="space-y-1">
      <Label>Шрифт (0–7 растр · 8–15 гладкие VLW)</Label>
      <Select value={String(value)} onValueChange={(v) => onChange(Number(v))}>
        <SelectTrigger>
          <SelectValue />
        </SelectTrigger>
        <SelectContent>
          {FONT_OPTIONS.map((f) => (
            <SelectItem key={f.id} value={String(f.id)}>
              {f.id}. {f.name}
            </SelectItem>
          ))}
        </SelectContent>
      </Select>
    </div>
  )
}

function ColorRow({
  label,
  desc,
  value,
  onChange,
}: {
  label: string
  desc?: string
  value: number
  onChange: (v: number) => void
}) {
  const hex = rgb565ToHex(value)
  return (
    <div className="flex items-center justify-between gap-2">
      <div className="min-w-0">
        <div className="text-[11px] font-medium text-zinc-200 truncate">{label}</div>
        {desc && <div className="text-[10px] text-zinc-500 truncate">{desc}</div>}
      </div>
      <div className="flex items-center gap-1.5 shrink-0">
        <label className="relative h-6 w-6 rounded-md border border-zinc-600/80 overflow-hidden cursor-pointer shrink-0">
          <input
            type="color"
            value={hex}
            onChange={(e) => onChange(hexToRgb565(e.target.value))}
            className="absolute inset-0 opacity-0 cursor-pointer"
          />
          <span className="block w-full h-full" style={{ backgroundColor: hex }} />
        </label>
        <span className="text-[10px] font-mono text-zinc-400 w-14 text-right">
          {formatHex565(value)}
        </span>
      </div>
    </div>
  )
}
