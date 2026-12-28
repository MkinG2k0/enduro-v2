<#
.SYNOPSIS
  Capture a real pixel-for-pixel PNG screenshot directly from the RP2040 over USB Serial (SCRSHOT).
.EXAMPLE
  powershell -ExecutionPolicy Bypass -File tools\capture_board.ps1 -Port COM6 -Out out.png
  powershell -ExecutionPolicy Bypass -File tools\capture_board.ps1 -Port COM6 -Out out.png -SetCmd "SET S=112 R=6500 G=3 HB=1"
#>
param(
  [string]$Port = "COM6",
  [string]$Out = "board_capture.png",
  [int]$Scale = 1,
  [string]$SetCmd = "",
  [int]$Screen = -1,
  [int]$Theme = -1
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$sp = New-Object System.IO.Ports.SerialPort $Port, 115200
$sp.DtrEnable = $true
$sp.RtsEnable = $true
$sp.ReadTimeout = 500
$sp.NewLine = "`n"

try {
  $sp.Open()
  Start-Sleep -Milliseconds 120
  $sp.DiscardInBuffer()

  if ($Theme -ge 0) {
    $sp.WriteLine("THEME $Theme")
    Start-Sleep -Milliseconds 80
  }
  if ($Screen -ge 0) {
    $sp.WriteLine("SCREEN $Screen")
    Start-Sleep -Milliseconds 80
  }
  if ($SetCmd -ne "") {
    $sp.WriteLine("LIVE 1")
    Start-Sleep -Milliseconds 50
    $sp.WriteLine($SetCmd)
    Start-Sleep -Milliseconds 180
  }
  $sp.DiscardInBuffer()

  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  $cmd = if ($Scale -eq 2) { "SCRSHOT 2" } else { "SCRSHOT" }
  $sp.WriteLine($cmd)

  $lines = New-Object System.Collections.Generic.List[string]
  $done = $false
  $deadline = [DateTime]::UtcNow.AddSeconds(6)
  while (-not $done -and [DateTime]::UtcNow -lt $deadline) {
    try {
      $line = $sp.ReadLine().Trim()
      if ($line -eq "SCR END") {
        $done = $true
      } elseif ($line.StartsWith("SCR ERR") -or $line -eq "ERR") {
        throw "Board returned $line"
      } elseif ($line.StartsWith("SCR BEGIN ") -or $line.StartsWith("SCRB ") -or $line.StartsWith("SCRD ")) {
        $lines.Add($line)
      }
    } catch [TimeoutException] {
      # keep waiting until deadline
    }
  }
  $sw.Stop()
  if (-not $done) {
    throw "Timeout waiting for SCR END (got $($lines.Count) lines)"
  }
} finally {
  if ($sp.IsOpen) { $sp.Close() }
}

$w = 0; $h = 0; $bandH = 40
$curBand = -1
$b64Builder = New-Object System.Text.StringBuilder
$bands = @{}
$bytesRx = 0

foreach ($l in $lines) {
  if ($l.StartsWith("SCR BEGIN ")) {
    $p = $l.Substring(10).Trim().Split(" ", [System.StringSplitOptions]::RemoveEmptyEntries)
    $w = [int]$p[0]; $h = [int]$p[1]; $bandH = [int]$p[2]
  } elseif ($l.StartsWith("SCRB ")) {
    if ($curBand -ge 0 -and $b64Builder.Length -gt 0) {
      $raw = [Convert]::FromBase64String($b64Builder.ToString())
      $bands[$curBand] = $raw
      $bytesRx += $raw.Length
      [void]$b64Builder.Clear()
    }
    $curBand = [int]$l.Substring(5).Trim()
  } elseif ($l.StartsWith("SCRD ")) {
    [void]$b64Builder.Append($l.Substring(5).Trim())
  }
}
if ($curBand -ge 0 -and $b64Builder.Length -gt 0) {
  $raw = [Convert]::FromBase64String($b64Builder.ToString())
  $bands[$curBand] = $raw
  $bytesRx += $raw.Length
}

if ($w -le 0 -or $h -le 0) {
  throw "Invalid SCR BEGIN dimensions ($w x $h)"
}

$bmp = New-Object System.Drawing.Bitmap($w, $h, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rect = New-Object System.Drawing.Rectangle(0, 0, $w, $h)
$bmpData = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::WriteOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$argb = New-Object byte[] ($w * $h * 4)

foreach ($bKey in $bands.Keys) {
  $bytes = $bands[$bKey]
  $y0 = $bKey * $bandH
  $rows = [Math]::Min($bandH, $h - $y0)
  $maxPx = $rows * $w
  $pxBase = $y0 * $w
  $pos = 0
  $px = 0
  while ($pos -lt $bytes.Length -and $px -lt $maxPx) {
    $hdr = $bytes[$pos++]
    if (($hdr -band 0x80) -ne 0) {
      $cnt = ($hdr -band 0x7F) + 1
      if ($pos + 1 -ge $bytes.Length) { break }
      $rgb565 = [int]$bytes[$pos] -bor ([int]$bytes[$pos + 1] -shl 8)
      $pos += 2
      $r5 = ($rgb565 -shr 11) -band 31
      $g6 = ($rgb565 -shr 5) -band 63
      $b5 = $rgb565 -band 31
      $r8 = [byte](($r5 -shl 3) -bor ($r5 -shr 2))
      $g8 = [byte](($g6 -shl 2) -bor ($g6 -shr 4))
      $b8 = [byte](($b5 -shl 3) -bor ($b5 -shr 2))
      for ($k = 0; $k -lt $cnt -and $px -lt $maxPx; $k++) {
        $o = ($pxBase + $px) * 4
        $argb[$o] = $b8; $argb[$o + 1] = $g8; $argb[$o + 2] = $r8; $argb[$o + 3] = 255
        $px++
      }
    } else {
      $cnt = ($hdr -band 0x7F) + 1
      for ($k = 0; $k -lt $cnt -and $pos + 1 -lt $bytes.Length -and $px -lt $maxPx; $k++) {
        $rgb565 = [int]$bytes[$pos] -bor ([int]$bytes[$pos + 1] -shl 8)
        $pos += 2
        $r5 = ($rgb565 -shr 11) -band 31
        $g6 = ($rgb565 -shr 5) -band 63
        $b5 = $rgb565 -band 31
        $o = ($pxBase + $px) * 4
        $argb[$o] = [byte](($b5 -shl 3) -bor ($b5 -shr 2))
        $argb[$o + 1] = [byte](($g6 -shl 2) -bor ($g6 -shr 4))
        $argb[$o + 2] = [byte](($r5 -shl 3) -bor ($r5 -shr 2))
        $argb[$o + 3] = 255
        $px++
      }
    }
  }
}

[System.Runtime.InteropServices.Marshal]::Copy($argb, 0, $bmpData.Scan0, $argb.Length)
$bmp.UnlockBits($bmpData)

$outFull = [System.IO.Path]::GetFullPath($Out)
$outDir = [System.IO.Path]::GetDirectoryName($outFull)
if ($outDir -and -not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }
$bmp.Save($outFull, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()

$fps = if ($sw.ElapsedMilliseconds -gt 0) { [Math]::Round(1000.0 / $sw.ElapsedMilliseconds, 1) } else { 0 }
Write-Output "CAPTURED $outFull (${w}x${h}, $([Math]::Round($bytesRx / 1024.0, 1)) KB RLE, $($sw.ElapsedMilliseconds) ms, ~${fps} FPS)"
