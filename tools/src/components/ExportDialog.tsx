import { useState } from 'react'
import { Check, Copy, Upload } from 'lucide-react'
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
import { exportCppDefaults, exportJsonConfig, parseJsonConfig } from '@/lib/exportCpp'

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

  const cppCode = exportCppDefaults(config)
  const jsonCode = exportJsonConfig(config)

  const handleCopy = async (text: string) => {
    await navigator.clipboard.writeText(text)
    setCopied(true)
    setTimeout(() => setCopied(false), 1500)
  }

  const handleImport = () => {
    const parsed = parseJsonConfig(jsonInput)
    if (!parsed) {
      setImportErr('Невалидный JSON конфиг.')
      return
    }
    setImportErr('')
    onImport(parsed)
    onOpenChange(false)
  }

  return (
    <Dialog open={open} onOpenChange={onOpenChange}>
      <DialogContent>
        <DialogHeader>
          <DialogTitle>Экспорт / Импорт конфига</DialogTitle>
          <DialogDescription>
            Вставь C++ структуру в <code>src/ui_config.cpp</code> (<code>kUiDefaults</code>) или сохрани резервную копию в JSON.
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
            <div className="flex justify-end">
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
            <div className="flex justify-end">
              <Button size="sm" onClick={() => handleCopy(jsonCode)}>
                {copied ? <Check className="h-3.5 w-3.5" /> : <Copy className="h-3.5 w-3.5" />}
                {copied ? 'Скопировано' : 'Копировать JSON'}
              </Button>
            </div>
          </TabsContent>

          <TabsContent value="import" className="space-y-2.5">
            <textarea
              value={jsonInput}
              onChange={(e) => setJsonInput(e.target.value)}
              placeholder='Вставь JSON конфиг сюда...'
              className="studio-scroll w-full h-60 rounded-lg border border-[var(--border)] bg-[#0b0d11] p-3 text-[11px] font-mono text-zinc-200 focus:outline-none focus:border-blue-500"
            />
            {importErr && <div className="text-xs text-red-400">{importErr}</div>}
            <div className="flex justify-end">
              <Button size="sm" onClick={handleImport}>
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
