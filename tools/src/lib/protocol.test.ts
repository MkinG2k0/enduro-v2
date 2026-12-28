import { describe, expect, it } from 'vitest'
import {
  buildSetLine,
  buildThemeLines,
  buildUiLines,
  decodeScrLines,
  parseDiagLine,
  parseLogDumpRow,
  parseLogStatusLine,
  parseStatsLine,
  parseUiDumpLines,
} from './serial'
import { DEFAULTS, DEFAULT_STATS, THEME_OPTIONS, diffConfigKeys, formatUiTemplate } from './types'
import { exportCppDefaults, exportJsonConfig, parseJsonConfig } from './exportCpp'
import { formatWidgetPreview } from './renderCluster'
import { getThemeBoxes, getThemeStyle } from './renderThemes'

describe('Enduro v20 Serial Protocol, Themes & Sync', () => {
  it('keeps every buildUiLines command strictly under firmware kLineMax (160 chars)', () => {
    const lines = buildUiLines(DEFAULTS)
    expect(lines.length).toBeGreaterThan(15)
    for (const line of lines) {
      expect(line.length).toBeLessThan(150)
      expect(line.startsWith('UI ')).toBe(true)
    }
  })

  it('roundtrips all v20 config fields including themeId and smoothAnim through UI DUMP parser', () => {
    const custom = {
      ...DEFAULTS,
      rpmMax: 14000,
      fontId: 9,
      brightDay: 85,
      brightNight: 25,
      nightMode: true,
      nightAutoHb: true,
      showWidget: true,
      widgetMode: 6,
      widgetX: 175,
      widgetY: 305,
      szWidget: 0.9,
      serviceIntHr: 20,
      bootLogo: false,
      logAuto: false,
      logHz: 5,
      colAccent: 0x07e0,
      themeId: 4 as const,
      smoothAnim: false,
    }
    const simulatedDump = buildUiLines(custom).map((l) => l.replace(/^UI /, 'UIK '))
    const parsed = parseUiDumpLines(simulatedDump)
    expect(diffConfigKeys(custom, parsed)).toEqual([])
  })

  it('defines all 15 themes (including Nothing OS 3.0 pack #8..#14) with valid palette styles and hitboxes', () => {
    expect(THEME_OPTIONS.map((t) => t.id)).toEqual([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14])
    for (const id of [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14] as const) {
      const st = getThemeStyle(id)
      expect(st.bg).toBe(id === 11 ? '#f2f2f0' : '#000000')
      expect(st.accent.startsWith('#')).toBe(true)
      expect(st.surface.startsWith('#')).toBe(true)
      const boxes = getThemeBoxes(id, { ...DEFAULTS, themeId: id })
      expect(boxes.speed?.draggable).toBe(true)
      expect(boxes.speed?.resizable).toBe(true)
      expect(boxes.gear?.draggable).toBe(true)
      if (id !== 13 && id !== 14) expect(boxes.widget?.draggable).toBe(true)
      expect(boxes.hb?.draggable).toBe(true)
    }
    expect(getThemeStyle(6).cardRadius).toBe(0)
    expect(getThemeStyle(7).accent).toBe('#d71921')
    expect(getThemeStyle(7).hb).toBe('#d71921')
    expect(getThemeStyle(11).text).toBe('#111111')
    expect(getThemeStyle(4).hb).toBe('#ff6b00')
    expect(getThemeStyle(6).hb).toBe('#22ff66')
  })

  it('roundtrips v24 custom theme overrides for themes #7 and #12 through TH / THK lines under kLineMax', () => {
    const custom = {
      ...DEFAULTS,
      themeId: 12 as const,
      themeCustom: {
        7: {
          enabled: true,
          bg: 0x0000,
          surface: 0x10a2,
          border: 0x4208,
          ring: 0x2104,
          track: 0x18c3,
          text: 0xffff,
          dim: 0x9cd3,
          accent: 0xf800,
          ok: 0x07e0,
          warn: 0xffe0,
          err: 0xf800,
          hb: 0x07ff,
          cardRadius: 16,
          spdDx: -12,
          spdDy: 8,
          rpmDx: 0,
          rpmDy: -6,
          gearDx: 10,
          gearDy: 4,
          widDx: 0,
          widDy: 0,
          hbDx: 5,
          hbDy: -5,
          spdPct: 115,
          rpmPct: 90,
          gearPct: 110,
          widPct: 100,
        },
        12: {
          enabled: true,
          bg: 0x0000,
          surface: 0x18c3,
          border: 0x3186,
          ring: 0x2104,
          track: 0x2945,
          text: 0xf7be,
          dim: 0x9cd3,
          accent: 0xd0c4,
          ok: 0x07e0,
          warn: 0xffe0,
          err: 0xf800,
          hb: 0xd0c4,
          cardRadius: 20,
          spdDx: 6,
          spdDy: -4,
          rpmDx: 0,
          rpmDy: 2,
          gearDx: -5,
          gearDy: 3,
          widDx: 4,
          widDy: -2,
          hbDx: -4,
          hbDy: 0,
          spdPct: 105,
          rpmPct: 100,
          gearPct: 110,
          widPct: 95,
        },
      },
    }
    const thLines = buildThemeLines(custom)
    expect(thLines.length).toBe(6)
    for (const l of thLines) {
      expect(l.length).toBeLessThan(150)
      expect(l.startsWith('TH 7 ') || l.startsWith('TH 12 ')).toBe(true)
    }
    const dump = [
      ...buildUiLines(custom).map((l) => l.replace(/^UI /, 'UIK ')),
      ...thLines.map((l) => l.replace(/^TH /, 'THK ')),
    ]
    const parsed = parseUiDumpLines(dump)
    expect(diffConfigKeys(custom, parsed)).toEqual([])
    const style = getThemeStyle(7, parsed)
    expect(style.cardRadius).toBe(16)
    expect(style.hb).toBe('#00ffff')
    expect(parsed.themeCustom[7]?.spdDx).toBe(-12)
    expect(parsed.themeCustom[7]?.spdPct).toBe(115)
    expect(parsed.themeCustom[12]?.spdDx).toBe(6)
    expect(parsed.themeCustom[12]?.cardRadius).toBe(20)
  })

  it('detects exact diff count between local and board config', () => {
    const edited = { ...DEFAULTS, brightDay: 70, nightMode: true, widgetMode: 3 }
    const diff = diffConfigKeys(edited, DEFAULTS)
    expect(diff.sort()).toEqual(['brightDay', 'nightMode', 'widgetMode'])
  })

  it('builds SET preview command cleanly', () => {
    expect(buildSetLine({ prevRpm: 7200, prevSpd: 84, prevGear: 3, prevHb: true })).toBe(
      'SET S=84 R=7200 G=3 HB=1',
    )
  })

  it('parses DIAG live telemetry line', () => {
    const d = parseDiagLine(
      'DIAG rpm=3450 rpmHz=57.50 rpmP=1234 spd=48 spdHz=6.12 spdP=89 gMask=4 gear=2 hb=1 btn=3 bike=1 usb=1 scr=2 rec=1 bl=35',
    )
    expect(d).not.toBeNull()
    expect(d?.rpm).toBe(3450)
    expect(d?.rpmHz).toBeCloseTo(57.5, 2)
    expect(d?.gMask).toBe(4)
    expect(d?.hb).toBe(true)
    expect(d?.btn).toBe(3)
    expect(d?.rec).toBe(true)
    expect(d?.bl).toBe(35)
  })

  it('parses STATS line accurately', () => {
    const s = parseStatsLine(
      'STATS engSec=54000 svcInt=15 svcLast=36000 svcRemSec=36000 odoM=1234500 tripAM=42100 tripBM=88000 rideSec=1800 maxSpd=115 maxRpm=9400 avgSpd=42',
    )
    expect(s).not.toBeNull()
    expect(s?.engSec).toBe(54000)
    expect(s?.odoM).toBe(1234500)
    expect(s?.maxSpd).toBe(115)
  })

  it('parses Blackbox status and CSV dump rows', () => {
    const st = parseLogStatusLine('LOG rec=1 file=r0004.bb recs=240 files=4 usedKB=120 freeKB=7800')
    expect(st).toEqual({
      rec: true,
      file: 'r0004.bb',
      recs: 240,
      files: 4,
      usedKB: 120,
      freeKB: 7800,
    })

    expect(parseLogDumpRow('LOGD ms,rpm,spd,gear,hb,tripM,engSec')).toBeNull()
    const row = parseLogDumpRow('LOGD 1500,6200,54.5,3,1,420,54001')
    expect(row).toEqual({
      ms: 1500,
      rpm: 6200,
      spd: 54.5,
      gear: 3,
      hb: 1,
      tripM: 420,
      engSec: 54001,
    })
  })

  it('exports valid C++ v20 defaults and parses JSON roundtrip', () => {
    const cpp = exportCppDefaults({ ...DEFAULTS, themeId: 3, smoothAnim: true })
    expect(cpp).toContain('kUiDefaults')
    expect(cpp).toContain('brightDay')
    expect(cpp).toContain('logHz')
    expect(cpp).toContain('themeId')
    expect(cpp).toContain('smoothAnim')

    const json = exportJsonConfig({ ...DEFAULTS, serviceIntHr: 25, themeId: 2 })
    const back = parseJsonConfig(json)
    expect(back?.serviceIntHr).toBe(25)
    expect(back?.themeId).toBe(2)
  })

  it('formats all 7 widget modes cleanly', () => {
    for (let m = 0; m < 7; m++) {
      const out = formatWidgetPreview(m, DEFAULT_STATS, DEFAULTS)
      expect(out.text.length).toBeGreaterThan(2)
      expect(out.color.startsWith('#')).toBe(true)
    }
  })

  it('scales theme hitboxes with pct and omits hidden layers', () => {
    const base = getThemeBoxes(7, { ...DEFAULTS, themeId: 7 })
    expect(base.speed?.draggable).toBe(true)
    expect(base.speed?.resizable).toBe(true)

    const scaled = getThemeBoxes(7, {
      ...DEFAULTS,
      themeId: 7,
      showRpm: false,
      themeCustom: {
        7: {
          enabled: true,
          bg: 0,
          surface: 0x10a2,
          border: 0x3186,
          ring: 0x2104,
          track: 0x18c3,
          text: 0xffff,
          dim: 0x9cd3,
          accent: 0xd0c4,
          ok: 0xffff,
          warn: 0xffff,
          err: 0xd0c4,
          hb: 0xd0c4,
          cardRadius: 12,
          spdDx: -20,
          spdDy: 15,
          spdPct: 140,
        },
      },
    })
    expect(scaled.rpm).toBeUndefined()
    expect(scaled.speed?.cx).toBeCloseTo((base.speed?.cx ?? 0) - 20, 2)
    expect(scaled.speed?.cy).toBeCloseTo((base.speed?.cy ?? 0) + 15, 2)
    expect(scaled.speed?.w).toBeCloseTo((base.speed?.w ?? 0) * 1.4, 2)
    expect(scaled.speed?.h).toBeCloseTo((base.speed?.h ?? 0) * 1.4, 2)
  })

  it('expands v22 text templates and roundtrips fmtRpm/fmtSpd/fmtGear/fmtWid with spaces', () => {
    expect(formatUiTemplate('${value_1} RPM', '3900', 3900, 72, 3, DEFAULT_STATS, '12.4 H')).toBe('3900 RPM')
    expect(formatUiTemplate('${rpm_k}k / ${spd}', '3900', 3900, 72, 3, DEFAULT_STATS, '12.4 H')).toBe('3.9k / 72')
    expect(formatUiTemplate('ODO ${odo} A ${tripA}', '12.4 H', 3900, 72, 0, DEFAULT_STATS, '12.4 H')).toBe('ODO 1420 A 45.2')

    const custom = {
      ...DEFAULTS,
      fmtRpm: '${value_1} RPM',
      fmtSpd: '${value_1} KM/H',
      fmtGear: 'G${value_1}',
      fmtWid: '${hrs}H ${tripA}',
    }
    const uiLines = buildUiLines(custom)
    for (const l of uiLines) {
      expect(l.length).toBeLessThan(150)
    }
    const parsed = parseUiDumpLines(uiLines.map((l) => l.replace(/^UI /, 'UIK ')))
    expect(diffConfigKeys(custom, parsed)).toEqual([])
    expect(parsed.fmtRpm).toBe('${value_1} RPM')
    expect(parsed.fmtSpd).toBe('${value_1} KM/H')
    expect(parsed.fmtGear).toBe('G${value_1}')
    expect(parsed.fmtWid).toBe('${hrs}H ${tripA}')
  })

  it('decodes RP2040 SCRSHOT PackBits RGB565 RLE bands cleanly', () => {
    /* 4x2 image, bandH=2: 3 repeat white (0xFFFF) + 2 literal (red 0xF800, green 0x07E0) + 3 repeat black (0x0000) */
    const raw = new Uint8Array([
      0x80 | 2, 0xff, 0xff, /* 3x white */
      0x01, 0x00, 0xf8, 0xe0, 0x07, /* 2 literal: red, green */
      0x80 | 2, 0x00, 0x00, /* 3x black */
    ])
    const b64 = btoa(String.fromCharCode(...raw))
    const frame = decodeScrLines(['SCR BEGIN 4 2 2', 'SCRB 0', `SCRD ${b64}`], 42)
    expect(frame).not.toBeNull()
    expect(frame?.width).toBe(4)
    expect(frame?.height).toBe(2)
    expect(frame?.elapsedMs).toBe(42)
    /* Pixel 0: white */
    expect(Array.from(frame!.rgba.slice(0, 4))).toEqual([255, 255, 255, 255])
    /* Pixel 3: red (0xF800) */
    expect(Array.from(frame!.rgba.slice(12, 16))).toEqual([255, 0, 0, 255])
    /* Pixel 4: green (0x07E0) */
    expect(Array.from(frame!.rgba.slice(16, 20))).toEqual([0, 255, 0, 255])
    /* Pixel 7: black */
    expect(Array.from(frame!.rgba.slice(28, 32))).toEqual([0, 0, 0, 255])
  })
})
