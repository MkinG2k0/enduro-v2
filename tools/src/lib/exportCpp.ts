import { ClusterConfig, CustomThemeId, DEFAULTS, formatHex565 } from './types'

function fLit(n: number): string {
  const s = Number.isInteger(n) ? `${n}.0` : String(Number(n.toFixed(3)))
  return s.includes('.') ? `${s}f` : `${s}.0f`
}

function cStrLit(s: string | undefined, maxLen = 19): string {
  const clean = (s ?? '').replace(/[^\x20-\x7e]/g, '').slice(0, maxLen).replace(/\\/g, '\\\\').replace(/"/g, '\\"')
  return `"${clean}"`
}

export function exportCppDefaults(c: ClusterConfig): string {
  const now = new Date().toISOString()
  const b = (v: boolean) => (v ? 'true' : 'false')
  return `/* Paste into src/ui_config.cpp kUiDefaults (v22) — ${now} */
static const UiCfg kUiDefaults = {
    ${c.rpmMax}, ${c.rpmWarn}, ${c.rpmRed}, ${c.rpmDiv}, ${c.rOut}, ${c.thick},
    ${fLit(c.start)}, ${fLit(c.sweep)}, ${fLit(c.gap)}, ${fLit(c.step)},
    ${b(c.rev)} /* rev */, ${b(c.sym)} /* sym */, ${b(c.showOuterRing)}, ${b(c.ticks)} /* ticks */,
    ${b(c.showArc)}, ${b(c.showRpm)}, ${b(c.showSpeed)}, ${b(c.showGear)}, ${b(c.showHb)}, ${c.fontId},
    ${fLit(c.szSpeed)}, ${fLit(c.szRpm)}, ${fLit(c.szGear)}, ${fLit(c.szBoot)},
    ${c.rpmY}, ${c.gearY}, ${fLit(c.hbCenter)}, ${fLit(c.hbSweep)}, ${c.hbROut}, ${c.hbThick},
    ${b(c.bootAnim)}, ${b(c.bootShowVer)}, ${c.bootHoldMs}, ${c.bootStepMs},
    ${b(c.cutOffEn)}, ${c.rpmCutOff}, ${c.cutOffMs},
    /* speed arc */
    ${b(c.showSpdArc)}, ${c.spdMax}, ${c.spdWarn}, ${c.spdRed}, ${c.spdDiv},
    ${c.spdROut}, ${c.spdThick}, ${fLit(c.spdStart)}, ${fLit(c.spdSweep)},
    ${fLit(c.spdGap)}, ${fLit(c.spdStep)}, ${b(c.spdRev)} /* spdRev */,
    ${b(c.spdSym)} /* spdSym */, ${b(c.spdTicks)},
    ${b(c.spdMono)} /* spdMono */, ${formatHex565(c.spdColor)},
    /* v18: rotation, wheel radius/PPR, XY positions, RGB565 palette */
    ${c.rotation} /* rotation */, ${c.wheelRadiusMm} /* wheelRadiusMm */, ${c.spdPpr} /* spdPpr */, ${fLit(c.rpmPpr)} /* rpmPpr */,
    ${c.spdX} /* spdX */, ${c.spdY} /* spdY */, ${c.rpmX} /* rpmX */, ${c.gearX} /* gearX */,
    ${formatHex565(c.colBg)} /* colBg */, ${formatHex565(c.colRing)} /* colRing */, ${formatHex565(c.colTrack)} /* colTrack */,
    ${formatHex565(c.colOk)} /* colOk */, ${formatHex565(c.colWarn)} /* colWarn */, ${formatHex565(c.colErr)} /* colErr */,
    ${formatHex565(c.colText)} /* colText */, ${formatHex565(c.colDim)} /* colDim */, ${formatHex565(c.colAccent)} /* colAccent */,
    ${formatHex565(c.colHb)} /* colHb */,
    /* v19: backlight PWM, widget slot, service interval, boot logo, blackbox */
    ${c.brightDay} /* brightDay */, ${c.brightNight} /* brightNight */, ${b(c.nightMode)} /* nightMode */,
    ${b(c.nightAutoHb)} /* nightAutoHb */, ${b(c.showWidget)} /* showWidget */, ${c.widgetMode} /* widgetMode */,
    ${c.widgetX} /* widgetX */, ${c.widgetY} /* widgetY */, ${fLit(c.szWidget)} /* szWidget */,
    ${c.serviceIntHr} /* serviceIntHr */, ${b(c.bootLogo)} /* bootLogo */, ${b(c.logAuto)} /* logAuto */,
    ${c.logHz} /* logHz */,
    /* v20: visual theme & smooth animations */
    ${c.themeId} /* themeId */, ${b(c.smoothAnim)} /* smoothAnim */,
    /* v21: per-theme custom overrides (themes 1..7) */
    {
${([1, 2, 3, 4, 5, 6, 7] as CustomThemeId[])
  .map((id) => {
    const ov = c.themeCustom?.[id]
    if (!ov || !ov.enabled) return `      {}, /* theme #${id} default */`
    const clO = (v?: number) => Math.max(-120, Math.min(120, Math.round(v ?? 0)))
    const clP = (v?: number) => Math.max(50, Math.min(160, Math.round(v || 100)))
    return `      { ${formatHex565(ov.bg)}, ${formatHex565(ov.surface)}, ${formatHex565(ov.border)}, ${formatHex565(ov.ring)}, ${formatHex565(ov.track)}, ${formatHex565(ov.text)}, ${formatHex565(ov.dim)}, ${formatHex565(ov.accent)}, ${formatHex565(ov.ok)}, ${formatHex565(ov.warn)}, ${formatHex565(ov.err)}, ${formatHex565(ov.hb)}, ${Math.max(0, Math.min(24, Math.round(ov.cardRadius)))}, 1, ${clO(ov.spdDx)}, ${clO(ov.spdDy)}, ${clO(ov.rpmDx)}, ${clO(ov.rpmDy)}, ${clO(ov.gearDx)}, ${clO(ov.gearDy)}, ${clO(ov.widDx)}, ${clO(ov.widDy)}, ${clO(ov.hbDx)}, ${clO(ov.hbDy)}, ${clP(ov.spdPct)}, ${clP(ov.rpmPct)}, ${clP(ov.gearPct)}, ${clP(ov.widPct)} }, /* theme #${id} custom */`
  })
  .join('\n')}
    },
    /* v22: custom text templates */
    ${cStrLit(c.fmtRpm, 19)}, ${cStrLit(c.fmtSpd, 19)}, ${cStrLit(c.fmtGear, 15)}, ${cStrLit(c.fmtWid, 19)},
    ${b(c.showGearLbl)}, ${b(c.showWidLbl)},
};
`
}

export function exportJsonConfig(c: ClusterConfig): string {
  return JSON.stringify(c, null, 2)
}

export function parseJsonConfig(raw: string): ClusterConfig | null {
  try {
    const obj = JSON.parse(raw)
    if (!obj || typeof obj !== 'object') return null
    const merged: Record<string, unknown> = { ...DEFAULTS, themeCustom: {} }
    for (const k of Object.keys(DEFAULTS)) {
      if (k === 'themeCustom') {
        if (obj.themeCustom && typeof obj.themeCustom === 'object') {
          merged.themeCustom = obj.themeCustom
        }
        continue
      }
      if (k in obj && typeof obj[k] === typeof (DEFAULTS as unknown as Record<string, unknown>)[k]) {
        merged[k] = obj[k]
      }
    }
    return merged as unknown as ClusterConfig
  } catch {
    return null
  }
}

export function downloadTextFile(filename: string, content: string, mime = 'application/json') {
  const blob = new Blob([content], { type: mime })
  const url = URL.createObjectURL(blob)
  const a = document.createElement('a')
  a.href = url
  a.download = filename
  document.body.appendChild(a)
  a.click()
  document.body.removeChild(a)
  URL.revokeObjectURL(url)
}
