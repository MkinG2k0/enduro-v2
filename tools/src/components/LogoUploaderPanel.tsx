import { useEffect, useRef, useState } from 'react'
import { Eye, Image as ImageIcon, Trash2, Upload, Download } from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Label } from '@/components/ui/label'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { Separator } from '@/components/ui/separator'
import { ClusterConfig, hexToRgb565, rgb565ToHex } from '@/lib/types'
import {
  LOGO_JPG_MAX_BYTES,
  LogoBitmapResult,
  LogoJpgResult,
  convertImageTo1Bit,
  convertImageToJpg,
  exportLogoCpp,
} from '@/lib/logoBitmap'
import { downloadTextFile } from '@/lib/exportCpp'
import { cn } from '@/lib/utils'

interface LogoUploaderPanelProps {
  config: ClusterConfig
  connected: boolean
  onChangeConfig: (patch: Partial<ClusterConfig>) => void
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
  onSendRaw: (cmd: string) => void
}

type LogoMode = 'color' | 'mono'

export function LogoUploaderPanel({
  config,
  connected,
  onChangeConfig,
  onUploadLogoMono,
  onUploadLogoJpg,
  onSendRaw,
}: LogoUploaderPanelProps) {
  const fileRef = useRef<HTMLInputElement | null>(null)
  const [imgEl, setImgEl] = useState<HTMLImageElement | null>(null)
  const [logoMode, setLogoMode] = useState<LogoMode>('color')

  /* Color JPEG options */
  const [jpgDim, setJpgDim] = useState(260)
  const [jpgQuality, setJpgQuality] = useState(84)
  const [circleCrop, setCircleCrop] = useState(true)
  const [jpgResult, setJpgResult] = useState<LogoJpgResult | null>(null)

  /* Optional 1-bit monochrome / vector stencil options */
  const [monoDim, setMonoDim] = useState(128)
  const [threshold, setThreshold] = useState(128)
  const [invert, setInvert] = useState(false)
  const [dither, setDither] = useState(false)
  const [tintHex, setTintHex] = useState(rgb565ToHex(config.colText))
  const [monoResult, setMonoResult] = useState<LogoBitmapResult | null>(null)

  const [uploading, setUploading] = useState(false)
  const [progress, setProgress] = useState(0)
  const [msg, setMsg] = useState('')

  useEffect(() => {
    if (!imgEl || logoMode !== 'color') {
      setJpgResult(null)
      return
    }
    let alive = true
    convertImageToJpg(imgEl, jpgDim, jpgQuality, circleCrop, rgb565ToHex(config.colBg))
      .then((res) => {
        if (alive) setJpgResult(res)
      })
      .catch(() => {
        if (alive) setJpgResult(null)
      })
    return () => {
      alive = false
    }
  }, [imgEl, logoMode, jpgDim, jpgQuality, circleCrop, config.colBg])

  useEffect(() => {
    if (!imgEl || logoMode !== 'mono') {
      setMonoResult(null)
      return
    }
    setMonoResult(convertImageTo1Bit(imgEl, monoDim, threshold, invert, dither, tintHex))
  }, [imgEl, logoMode, monoDim, threshold, invert, dither, tintHex])

  const handleFile = (file: File | undefined) => {
    if (!file) return
    const url = URL.createObjectURL(file)
    const img = new Image()
    img.onload = () => {
      setImgEl(img)
      setMsg('')
      URL.revokeObjectURL(url)
    }
    img.onerror = () => {
      setMsg('Не удалось прочитать изображение')
      URL.revokeObjectURL(url)
    }
    img.src = url
  }

  const activeResult = logoMode === 'color' ? jpgResult : monoResult

  const handleUpload = async () => {
    if (!connected || !activeResult) return
    setUploading(true)
    setProgress(0)
    setMsg('')
    try {
      if (logoMode === 'color' && jpgResult) {
        await onUploadLogoJpg(jpgResult.w, jpgResult.h, jpgResult.bytes, setProgress)
        setMsg(`Цветное фото (${(jpgResult.bytes.length / 1024).toFixed(1)} КБ) загружено во flash!`)
      } else if (logoMode === 'mono' && monoResult) {
        await onUploadLogoMono(monoResult.w, monoResult.h, hexToRgb565(tintHex), monoResult.bytes, setProgress)
        setMsg(`Монохром-лого (${monoResult.bytes.length} Б) загружено во flash!`)
      }
    } catch (err) {
      setMsg(`Ошибка: ${err instanceof Error ? err.message : String(err)}`)
    } finally {
      setUploading(false)
    }
  }

  return (
    <div className="space-y-4">
      <label className="flex items-center justify-between text-xs text-zinc-300 cursor-pointer">
        <span>Показывать логотип при старте</span>
        <Switch checked={config.bootLogo} onCheckedChange={(v) => onChangeConfig({ bootLogo: v })} />
      </label>

      {/* Mode toggle: Full-Color Photo (JPEG) vs Optional 1-bit Vector Stencil */}
      <div className="grid grid-cols-2 rounded-lg bg-zinc-900/90 border border-[var(--border)] p-0.5">
        <button
          type="button"
          onClick={() => setLogoMode('color')}
          className={cn(
            'py-1.5 rounded-md text-[11px] font-medium transition-colors cursor-pointer',
            logoMode === 'color' ? 'bg-blue-500/25 text-blue-200' : 'text-zinc-400 hover:text-zinc-200',
          )}
        >
          Цветное (JPEG)
        </button>
        <button
          type="button"
          onClick={() => setLogoMode('mono')}
          className={cn(
            'py-1.5 rounded-md text-[11px] font-medium transition-colors cursor-pointer',
            logoMode === 'mono' ? 'bg-blue-500/25 text-blue-200' : 'text-zinc-400 hover:text-zinc-200',
          )}
        >
          Монохром / SVG
        </button>
      </div>

      <Separator />

      <div className="space-y-2">
        <div className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          Свой логотип или фото (PNG / JPG / SVG)
        </div>
        <input
          ref={fileRef}
          type="file"
          accept="image/*"
          className="hidden"
          onChange={(e) => handleFile(e.target.files?.[0])}
        />
        <Button size="sm" variant="secondary" className="w-full" onClick={() => fileRef.current?.click()}>
          <ImageIcon className="h-3.5 w-3.5" /> Выбрать картинку с диска
        </Button>

        {/* Circular round-display preview */}
        <div className="rounded-xl border border-[var(--border)] bg-black h-48 flex items-center justify-center overflow-hidden p-2">
          {activeResult ? (
            <div className="h-44 w-44 rounded-full bg-black border border-zinc-800 flex items-center justify-center overflow-hidden">
              <img
                src={activeResult.previewDataUrl}
                alt="Boot logo preview"
                style={{
                  imageRendering: logoMode === 'mono' ? 'pixelated' : 'auto',
                  maxWidth: '100%',
                  maxHeight: '100%',
                }}
              />
            </div>
          ) : (
            <div className="text-center px-4 space-y-1">
              <div className="text-xs text-zinc-400">Встроенная эмблема Enduro</div>
              <div className="text-[10px] text-zinc-600">
                Полноцветное фото / лого до 360×360 (JPEG до 48 КБ) или ч/б вектор
              </div>
            </div>
          )}
        </div>

        {logoMode === 'color' && jpgResult && (
          <div className="flex justify-between text-[10px] font-mono text-zinc-400">
            <span>{jpgResult.w}×{jpgResult.h} пкс · Q{jpgResult.quality}%</span>
            <span className={jpgResult.bytes.length > LOGO_JPG_MAX_BYTES ? 'text-red-400' : 'text-emerald-400'}>
              {(jpgResult.bytes.length / 1024).toFixed(1)} / 48 КБ
            </span>
          </div>
        )}
        {logoMode === 'mono' && monoResult && (
          <div className="flex justify-between text-[10px] font-mono text-zinc-400">
            <span>{monoResult.w}×{monoResult.h} пкс</span>
            <span>{monoResult.bytes.length} байт (1-bit)</span>
          </div>
        )}
      </div>

      {/* Mode-specific controls */}
      {logoMode === 'color' ? (
        <div className="space-y-2.5">
          <div className="space-y-1">
            <div className="flex justify-between text-[11px]">
              <Label>Размер (до 360 = весь экран)</Label>
              <span className="font-mono text-zinc-300">{jpgDim} пкс</span>
            </div>
            <Slider value={[jpgDim]} min={80} max={360} step={8} onValueChange={([v]) => setJpgDim(v)} />
          </div>

          <div className="space-y-1">
            <div className="flex justify-between text-[11px]">
              <Label>Сжатие JPEG (качество)</Label>
              <span className="font-mono text-zinc-300">{jpgQuality}%</span>
            </div>
            <Slider value={[jpgQuality]} min={40} max={95} step={1} onValueChange={([v]) => setJpgQuality(v)} />
          </div>

          <label className="flex items-center justify-between text-xs text-zinc-300 cursor-pointer">
            <span>Обрезать в круг (под экран)</span>
            <Switch checked={circleCrop} onCheckedChange={setCircleCrop} />
          </label>
        </div>
      ) : (
        <div className="space-y-2.5">
          <div className="space-y-1">
            <div className="flex justify-between text-[11px]">
              <Label>Размер (макс. сторона)</Label>
              <span className="font-mono text-zinc-300">{monoDim} пкс</span>
            </div>
            <Slider value={[monoDim]} min={48} max={160} step={4} onValueChange={([v]) => setMonoDim(v)} />
          </div>

          <div className="space-y-1">
            <div className="flex justify-between text-[11px]">
              <Label>Порог ч/б</Label>
              <span className="font-mono text-zinc-300">{threshold}</span>
            </div>
            <Slider value={[threshold]} min={16} max={240} step={4} onValueChange={([v]) => setThreshold(v)} />
          </div>

          <label className="flex items-center justify-between text-xs text-zinc-300 cursor-pointer">
            <span>Инвертировать</span>
            <Switch checked={invert} onCheckedChange={setInvert} />
          </label>
          <label className="flex items-center justify-between text-xs text-zinc-300 cursor-pointer">
            <span>Дизеринг (полутона)</span>
            <Switch checked={dither} onCheckedChange={setDither} />
          </label>

          <div className="flex items-center justify-between">
            <Label>Цвет логотипа</Label>
            <input
              type="color"
              value={tintHex}
              onChange={(e) => setTintHex(e.target.value)}
              className="h-6 w-10 rounded bg-transparent border border-zinc-600 cursor-pointer"
            />
          </div>
        </div>
      )}

      {uploading && (
        <div className="space-y-1">
          <div className="h-1.5 w-full rounded-full bg-zinc-800 overflow-hidden">
            <div className="h-full bg-blue-500 transition-all" style={{ width: `${progress}%` }} />
          </div>
          <div className="text-[10px] text-center font-mono text-zinc-400">{progress}%</div>
        </div>
      )}

      {msg && <div className="text-[11px] text-emerald-300">{msg}</div>}

      <div className="space-y-1.5">
        <Button size="sm" className="w-full" disabled={!connected || !activeResult || uploading} onClick={handleUpload}>
          <Upload className="h-3.5 w-3.5" /> Загрузить на плату (Flash)
        </Button>
        <div className="grid grid-cols-2 gap-1.5">
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('LOGO PREVIEW')}>
            <Eye className="h-3 w-3" /> Показать
          </Button>
          <Button size="xs" variant="secondary" disabled={!connected} onClick={() => onSendRaw('LOGO CLEAR')}>
            <Trash2 className="h-3 w-3" /> На сток
          </Button>
        </div>
        {activeResult && (
          <Button
            size="xs"
            variant="ghost"
            className="w-full text-zinc-400"
            onClick={() =>
              downloadTextFile(
                'boot_logo_custom.h',
                exportLogoCpp(activeResult.w, activeResult.h, activeResult.bytes, logoMode === 'color'),
                'text/plain',
              )
            }
          >
            <Download className="h-3 w-3" /> Скачать C++ массив (.h)
          </Button>
        )}
      </div>
    </div>
  )
}
