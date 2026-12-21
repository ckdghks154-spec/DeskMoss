param([string]$Tag = "now")
# 품질 평가용 스냅샷 묶음: 숨김 창으로 찍고(화면에 안 뜸) 밝은·어두운·초록 배경화면 위에 합성한 판 하나로 만든다.
# 사용: powershell -File tools\snapshots.ps1 -Tag before   → docs\art\snapshots\before.png
$root = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $root "build\DeskMoss.exe"
$out = Join-Path $root "docs\art\snapshots"
New-Item -ItemType Directory -Force $out | Out-Null
$tmp = Join-Path $env:TEMP "deskmoss-snaps"
New-Item -ItemType Directory -Force $tmp | Out-Null
$shots = @(
  @{ n = "낮 · 정원 64px · 1마리"; a = "--seed=3 --day --garden=64 --mosslings=1 --ticks=40" },
  @{ n = "낮 · 정원 320px · 4마리"; a = "--seed=7 --day --garden=320 --mosslings=4 --ticks=60" },
  @{ n = "밤 · 정원 320px · 4마리"; a = "--seed=7 --night --garden=320 --mosslings=4 --ticks=60" },
  @{ n = "밤 · 잠"; a = "--seed=7 --night --sleep --garden=200 --mosslings=3 --ticks=20" }
)
Add-Type -AssemblyName System.Drawing
$bgs = @(
  @{ n = "밝은"; top = [System.Drawing.Color]::FromArgb(188, 211, 234); bot = [System.Drawing.Color]::FromArgb(231, 238, 246); tb = [System.Drawing.Color]::FromArgb(243, 243, 243) },
  @{ n = "어두운"; top = [System.Drawing.Color]::FromArgb(13, 16, 24); bot = [System.Drawing.Color]::FromArgb(35, 42, 58); tb = [System.Drawing.Color]::FromArgb(31, 31, 31) },
  @{ n = "초록"; top = [System.Drawing.Color]::FromArgb(109, 154, 88); bot = [System.Drawing.Color]::FromArgb(47, 90, 52); tb = [System.Drawing.Color]::FromArgb(31, 31, 31) }
)
$W = 960; $H = 144; $pad = 24; $tbH = 16; $lbl = 18
$sheet = New-Object System.Drawing.Bitmap ($W * 3 + 40), (($H + $pad + $tbH + $lbl) * $shots.Count + 10)
$g = [System.Drawing.Graphics]::FromImage($sheet)
$g.Clear([System.Drawing.Color]::FromArgb(30, 32, 36))
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$font = New-Object System.Drawing.Font("Malgun Gothic", 10)
$y = 5
$i = 0
foreach ($s in $shots) {
  $png = Join-Path $tmp "s$i.png"
  $p = Start-Process $exe -ArgumentList "--snapshot=$png $($s.a)" -PassThru -Wait
  $img = [System.Drawing.Image]::FromFile($png)
  $g.DrawString($s.n, $font, [System.Drawing.Brushes]::White, 6, $y)
  $x = 6
  foreach ($b in $bgs) {
    $r = New-Object System.Drawing.Rectangle $x, ($y + $lbl), $W, ($H + $pad)
    $br = New-Object System.Drawing.Drawing2D.LinearGradientBrush $r, $b.top, $b.bot, 90
    $g.FillRectangle($br, $r)
    $g.FillRectangle((New-Object System.Drawing.SolidBrush $b.tb), $x, ($y + $lbl + $H + $pad), $W, $tbH)
    $g.DrawImage($img, $x, ($y + $lbl + $pad), $W, $H)
    $x += $W + 14
  }
  $img.Dispose()
  $y += $H + $pad + $tbH + $lbl
  $i++
}
$dest = Join-Path $out "$Tag.png"
$sheet.Save($dest)
$g.Dispose(); $sheet.Dispose()
"저장: $dest"
