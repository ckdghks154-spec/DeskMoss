param(
  [string]$Exe = "",
  [string]$Out = "",
  [switch]$Frames # 씨앗 연출 프레임도 (Out\frames\reveal-NN.png) — 움짤은 tools/creatures/reveal_gif.py
)
# Steam 상점 스크린샷 (1920×1080) — 게임을 숨김 창 스냅샷으로 찍어 바탕화면 모형 위 작업표시줄 바로 위에 놓는다.
# 화면에 아무것도 안 뜬다. 사용: powershell -File tools\store-shots.ps1   → docs\art\store-shots\*.png
# CI(build.yml)도 같은 스크립트로 찍어 아티팩트로 올린다.
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
if (-not $Exe) { $Exe = Join-Path $root "build\Release\DeskMoss.exe" }
if (-not (Test-Path $Exe)) { $Exe = Join-Path $root "build\DeskMoss.exe" }
if (-not (Test-Path $Exe)) { throw "DeskMoss.exe 없음 — 먼저 빌드 (build.bat)" }
if (-not $Out) { $Out = Join-Path $root "docs\art\store-shots" }
New-Item -ItemType Directory -Force $Out | Out-Null
$tmp = Join-Path $env:TEMP "deskmoss-store"
New-Item -ItemType Directory -Force $tmp | Out-Null

$Zoom = 6 # 320×48 → 1920×288 (화면 폭 가득)
$shots = @(
  @{ f = "1-day";      a = "--day --garden=320 --mosslings=6 --decor --grow=6 --ticks=120 --seed=4" },
  @{ f = "2-night";    a = "--night --garden=320 --mosslings=6 --decor --grow=24 --ticks=120 --seed=9" },
  @{ f = "3-rare";     a = "--day --garden=320 --mosslings=6 --species=21,24,30,32 --ticks=200 --seed=5" },
  @{ f = "4-shop";     a = "--day --garden=240 --mosslings=4 --shop --ticks=60 --seed=3" },
  @{ f = "5-theme";    a = "--day --garden=320 --mosslings=6 --decor --theme=2 --acc=6 --ticks=120 --seed=8" }
)

Add-Type -AssemblyName System.Drawing
$W = 1920; $H = 1080; $tb = 48
foreach ($s in $shots) {
  $png = Join-Path $tmp "$($s.f).png"
  if (Test-Path $png) { Remove-Item $png }
  $p = Start-Process $Exe -ArgumentList "--snapshot=$png --scale=$Zoom $($s.a)" -PassThru -Wait -NoNewWindow
  if ($p.ExitCode -ne 0 -or -not (Test-Path $png)) { throw "$($s.f) 스냅샷 실패 (exit $($p.ExitCode))" }
  $img = [System.Drawing.Image]::FromFile($png)
  "$($s.f): 스냅샷 원본 $($img.Width)x$($img.Height)"
  $bmp = New-Object System.Drawing.Bitmap $W, $H
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
  $night = $s.a -like "*--night*"
  $top = if ($night) { [System.Drawing.Color]::FromArgb(20, 24, 40) } else { [System.Drawing.Color]::FromArgb(150, 196, 226) }
  $bot = if ($night) { [System.Drawing.Color]::FromArgb(46, 54, 84) } else { [System.Drawing.Color]::FromArgb(222, 236, 244) }
  $r = New-Object System.Drawing.Rectangle 0, 0, $W, ($H - $tb)
  $g.FillRectangle((New-Object System.Drawing.Drawing2D.LinearGradientBrush $r, $top, $bot, 90), $r)
  # 작업 중인 창 모형 하나 (바탕화면 위에 사는 게임이라는 맥락)
  if ($night) { $win = [System.Drawing.Color]::FromArgb(38, 40, 48); $bar = [System.Drawing.Color]::FromArgb(52, 56, 66) }
  else { $win = [System.Drawing.Color]::FromArgb(248, 248, 250); $bar = [System.Drawing.Color]::FromArgb(230, 232, 236) }
  $g.FillRectangle((New-Object System.Drawing.SolidBrush $win), 360, 90, 1200, 560)
  $g.FillRectangle((New-Object System.Drawing.SolidBrush $bar), 360, 90, 1200, 36)
  $line = New-Object System.Drawing.SolidBrush ($(if ($night) { [System.Drawing.Color]::FromArgb(70, 74, 88) } else { [System.Drawing.Color]::FromArgb(214, 218, 226) }))
  for ($k = 0; $k -lt 11; $k++) { $g.FillRectangle($line, 410, (170 + $k * 40), (1100 - (($k * 137) % 420)), 14) } # 문서 글줄
  $g.FillRectangle((New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(32, 32, 36))), 0, ($H - $tb), $W, $tb)
  $g.DrawImage($img, 0, ($H - $tb - $img.Height), $img.Width, $img.Height)
  $dest = Join-Path $Out "$($s.f).png"
  $bmp.Save($dest, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose(); $img.Dispose()
  "저장: $dest"
}

if ($Frames) {
  $fd = Join-Path $Out "frames"
  New-Item -ItemType Directory -Force $fd | Out-Null
  for ($t = 0; $t -le 34; $t++) { # 등장 1.5초 + 전설 빛 2초 + 여유
    $png = Join-Path $fd ("reveal-{0:D2}.png" -f $t)
    $p = Start-Process $Exe -ArgumentList "--snapshot=$png --scale=4 --day --garden=128 --mosslings=2 --species=32 --ticks=$t --seed=5" -PassThru -Wait -NoNewWindow
    if ($p.ExitCode -ne 0) { throw "프레임 $t 실패 (exit $($p.ExitCode))" }
  }
  "프레임: $fd"
}
