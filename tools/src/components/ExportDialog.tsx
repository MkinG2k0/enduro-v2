import { useRef, useState } from 'react'
import { Check, Copy, Download, FileUp, Upload } from 'lucide-react'
import {
  Dialog,
  DialogContent,
  DialogDescription,
  DialogHeader,
  DialogTitle,
} from '@/components/ui/dialog'
import { Tabs, TabsContent, TabsList, TabsTrigger } from '@/components/ui/tabs'
import { Button } from '@/components/ui/button'
import { ClusterConfig } from '@/lib/types'
import { downloadTextFile, exportCppDefaults, exportJsonConfig, parseJsonConfig } from '@/lib/exportCpp'

interface ExportDialogProps {
  open: boolean
  onOpenChange: (open: boolean) => void
  config: ClusterConfig
  onImport: (cfg: ClusterConfig) => void
}

export function ExportDialog({ open, onOpenChange, config, onImport }: ExportDialogProps) {
  const [copied, setCopied] = useState(false)
  const [jsonInput, setJsonInput] = useState('')
  const [importErr, setImportErr] = useState('')
  const fileRef = useRef<HTMLInputElement | null>(null)

  const cppCode = exportCppDefaults(config)
  const jsonCode = exportJsonConfig(config)

  const handleCopy = async (text: string) => {
    await navigator.clipboard.writeText(text)
    setCopied(true)
    setTimeout(() => setCopied(false), 1500)
  }

  const handleImportText = (text: string) => {
    const parsed = parseJsonConfig(text)
    if (!parsed) {
      setImportErr('Невалидный JSON конфиг.')
      return
    }
    setImportErr('')
    onImport(parsed)
    onOpenChange(false)
  }

  const handleFilePick = async (file: File | undefined) => {
    if (!file) return
    const text = await file.text()
    setJsonInput(text)
    handleImportText(text)
  }

  return (
    <Dialog open={open} onOpenChange={onOpenChange}>
      <DialogContent>
        <DialogHeader>
          <DialogTitle>Экспорт / Импорт конфига (v19)</DialogTitle>
          <DialogDescription>
            Вставь C++ структуру в <code>src/ui_config.cpp</code> (<code>kUiDefaults</code>) или сохрани/загрузи резервную копию файлом <code>.json</code>.
          </DialogDescription>
        </DialogHeader>

        <Tabs defaultValue="cpp">
          <TabsList className="w-full justify-start">
            <TabsTrigger value="cpp">C++ kUiDefaults</TabsTrigger>
            <TabsTrigger value="json">JSON Экспорт</TabsTrigger>
            <TabsTrigger value="import">JSON Импорт</TabsTrigger>
          </TabsList>

          <TabsContent value="cpp" className="space-y-2.5">
            <pre className="studio-scroll max-h-80 overflow-auto rounded-lg border border-[var(--border)] bg-[#0b0d11] p-3 text-[11px] font-mono text-zinc-200 leading-relaxed">
              {cppCode}
            </pre>
            <div className="flex justify-end gap-2">
              <Button size="sm" variant="secondary" onClick={() => downloadTextFile('ui_config_defaults.h', cppCode, 'text/plain')}>
                <Download className="h-3.5 w-3.5" /> Скачать .h
              </Button>
              <Button size="sm" onClick={() => handleCopy(cppCode)}>
                {copied ? <Check className="h-3.5 w-3.5" /> : <Copy className="h-3.5 w-3.5" />}
                {copied ? 'Скопировано' : 'Копировать C++'}
              </Button>
            </div>
          </TabsContent>

          <TabsContent value="json" className="space-y-2.5">
            <pre className="studio-scroll max-h-80 overflow-auto rounded-lg border border-[var(--border)] bg-[#0b0d11] p-3 text-[11px] font-mono text-zinc-200 leading-relaxed">
              {jsonCode}
            </pre>
            <div className="flex justify-end gap-2">
              <Button size="sm" variant="secondary" onClick={() => downloadTextFile('enduro-config-v19.json', jsonCode)}>
                <Download className="h-3.5 w-3.5" /> Скачать .json
              </Button>
              <Button size="sm" onClick={() => handleCopy(jsonCode)}>
                {copied ? <Check className="h-3.5 w-3.5" /> : <Copy className="h-3.5 w-3.5" />}
                {copied ? 'Скопировано' : 'Копировать JSON'}
              </Button>
            </div>
          </TabsContent>

          <TabsContent value="import" className="space-y-2.5">
            <input
              ref={fileRef}
              type="file"
              accept=".json,application/json"
              className="hidden"
              onChange={(e) => {
                handleFilePick(e.target.files?.[0])
                e.target.value = ''
              }}
            />
            <Button size="sm" variant="secondary" className="w-full" onClick={() => fileRef.current?.click()}>
              <FileUp className="h-3.5 w-3.5" /> Открыть .json файл с диска
            </Button>
            <textarea
              value={jsonInput}
              onChange={(e) => setJsonInput(e.target.value)}
              placeholder='Или вставь JSON конфиг сюда...'
              className="studio-scroll w-full h-52 rounded-lg border border-[var(--border)] bg-[#0b0d11] p-3 text-[11px] font-mono text-zinc-200 focus:outline-none focus:border-blue-500"
            />
            {importErr && <div className="text-xs text-red-400">{importErr}</div>}
            <div className="flex justify-end">
              <Button size="sm" onClick={() => handleImportText(jsonInput)}>
                <Upload className="h-3.5 w-3.5" />
                Загрузить конфиг
              </Button>
            </div>
          </TabsContent>
        </Tabs>
      </DialogContent>
    </Dialog>
  )
}
