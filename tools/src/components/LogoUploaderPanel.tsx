import { useEffect, useRef, useState } from 'react'
import { Eye, Image as ImageIcon, Trash2, Upload, Download } from 'lucide-react'
import { Button } from '@/components/ui/button'
import { Label } from '@/components/ui/label'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { Separator } from '@/components/ui/separator'
import { ClusterConfig, hexToRgb565, rgb565ToHex } from '@/lib/types'
import { LogoBitmapResult, convertImageTo1Bit, exportLogoCpp } from '@/lib/logoBitmap'
import { downloadTextFile } from '@/lib/exportCpp'

interface LogoUploaderPanelProps {
  config: ClusterConfig
  connected: boolean
  onChangeConfig: (patch: Partial<ClusterConfig>) => void
  onUploadLogo: (w: number, h: number, color565: number, bytes: Uint8Array, onProgress: (pct: number) => void) => Promise<void>
  onSendRaw: (cmd: string) => void
}

export function LogoUploaderPanel({
  config,
  connected,
  onChangeConfig,
  onUploadLogo,
  onSendRaw,
}: LogoUploaderPanelProps) {
  const fileRef = useRef<HTMLInputElement | null>(null)
  const [imgEl, setImgEl] = useState<HTMLImageElement | null>(null)
  const [maxDim, setMaxDim] = useState(128)
  const [threshold, setThreshold] = useState(128)
  const [invert, setInvert] = useState(false)
  const [dither, setDither] = useState(false)
  const [tintHex, setTintHex] = useState(rgb565ToHex(config.colText))
  const [result, setResult] = useState<LogoBitmapResult | null>(null)
  const [uploading, setUploading] = useState(false)
  const [progress, setProgress] = useState(0)
  const [msg, setMsg] = useState('')

  useEffect(() => {
    if (!imgEl) {
      setResult(null)
      return
    }
    setResult(convertImageTo1Bit(imgEl, maxDim, threshold, invert, dither, tintHex))
  }, [imgEl, maxDim, threshold, invert, dither, tintHex])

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

  const handleUpload = async () => {
    if (!result || !connected) return
    setUploading(true)
    setProgress(0)
    setMsg('')
    try {
      await onUploadLogo(result.w, result.h, hexToRgb565(tintHex), result.bytes, setProgress)
      setMsg('Логотип сохранён во flash платы!')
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

      <Separator />

      <div className="space-y-2">
        <div className="text-[10px] font-semibold uppercase tracking-wider text-zinc-500">
          Свой логотип (PNG / SVG / JPG)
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

        {/* Preview box */}
        <div className="rounded-xl border border-[var(--border)] bg-black h-44 flex items-center justify-center overflow-hidden">
          {result ? (
            <img
              src={result.previewDataUrl}
              alt="Boot logo preview"
              style={{ imageRendering: 'pixelated', maxWidth: 160, maxHeight: 160 }}
            />
          ) : (
            <div className="text-center px-4 space-y-1">
              <div className="text-xs text-zinc-400">Встроенная эмблема Enduro</div>
              <div className="text-[10px] text-zinc-600">
                Загрузи лого KTM / Husqvarna / Honda / свой до 160×160 пкс
              </div>
            </div>
          )}
        </div>
        {result && (
          <div className="flex justify-between text-[10px] font-mono text-zinc-400">
            <span>{result.w}×{result.h} пкс</span>
            <span>{result.bytes.length} байт (1-bit)</span>
          </div>
        )}
      </div>

      {/* Conversion controls */}
      <div className="space-y-2.5">
        <div className="space-y-1">
          <div className="flex justify-between text-[11px]">
            <Label>Размер (макс. сторона)</Label>
            <span className="font-mono text-zinc-300">{maxDim} пкс</span>
          </div>
          <Slider value={[maxDim]} min={48} max={160} step={4} onValueChange={([v]) => setMaxDim(v)} />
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
        <Button size="sm" className="w-full" disabled={!connected || !result || uploading} onClick={handleUpload}>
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
        {result && (
          <Button
            size="xs"
            variant="ghost"
            className="w-full text-zinc-400"
            onClick={() => downloadTextFile('boot_logo_custom.h', exportLogoCpp(result.w, result.h, result.bytes), 'text/plain')}
          >
            <Download className="h-3 w-3" /> Скачать C++ массив (.h)
          </Button>
        )}
      </div>
    </div>
  )
}
