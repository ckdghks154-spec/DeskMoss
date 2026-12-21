<#
.SYNOPSIS
  Desk Moss 정식 버전 업 & 릴리스 PR 준비 도우미.
.EXAMPLE
  .\tools\release.ps1 0.5.0
  .\tools\release.ps1 0.5.0 -DryRun
#>
param(
  [Parameter(Mandatory = $true)]
  [ValidatePattern('^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$')]
  [string]$Version,
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
  $branch = (git symbolic-ref --short -q HEAD).Trim()
  if ($branch -ne 'main') {
    throw "main 브랜치에서 실행해 주세요 (현재: $branch)."
  }
  $dirty = git status --porcelain
  if ($dirty) {
    throw "커밋하지 않은 변경 사항이 있습니다. 먼저 정리해 주세요."
  }

  git fetch -q origin main
  $behind = [int](git rev-list --count HEAD..origin/main)
  if ($behind -gt 0) {
    throw "로컬 main 이 origin/main 보다 $behind 커밋 뒤처져 있습니다. 먼저 git pull 하세요."
  }

  $lastTag = (git describe --tags --abbrev=0 --match 'v*' 2>$null)
  $range = if ($lastTag) { "$lastTag..HEAD" } else { "HEAD" }
  $commits = git log $range --no-merges --pretty=format:"- %s (%h)" | Where-Object { $_ -notmatch 'chore\(activity\)' }
  $today = Get-Date -Format 'yyyy-MM-dd'
  $section = "## [$Version] - $today`n`n" + (($commits -join "`n") + "`n")

  if ($DryRun) {
    Write-Host "=== DryRun: v$Version ==="
    Write-Host "이전 태그: $(if ($lastTag) { $lastTag } else { '(없음)' })"
    Write-Host $section
    return
  }

  $relBranch = "release/v$Version"
  git checkout -b $relBranch
  [System.IO.File]::WriteAllText((Join-Path $root 'VERSION'), "$Version`n", [System.Text.UTF8Encoding]::new($false))

  $clPath = Join-Path $root 'CHANGELOG.md'
  $cl = [System.IO.File]::ReadAllText($clPath, [System.Text.UTF8Encoding]::new($false))
  $marker = "## [Unreleased]"
  $idx = $cl.IndexOf($marker)
  if ($idx -ge 0) {
    $insertAt = $idx + $marker.Length
    $cl = $cl.Substring(0, $insertAt) + "`n`n" + $section.TrimEnd() + $cl.Substring($insertAt)
  } else {
    $cl = "$section`n$cl"
  }
  [System.IO.File]::WriteAllText($clPath, $cl, [System.Text.UTF8Encoding]::new($false))

  git add VERSION CHANGELOG.md
  git commit -m "release: v$Version 버전 준비"
  Write-Host ""
  Write-Host "[desk-moss] $relBranch 브랜치에 v$Version 준비 커밋을 만들었습니다."
  Write-Host "다음 순서:"
  Write-Host "  1) CHANGELOG.md 내용을 다듬은 뒤 푸시하고 PR 병합:"
  Write-Host "     git push -u origin $relBranch && gh pr create --title `"release: v$Version`" --fill"
  Write-Host "  2) PR 병합 후 main 에서 태그를 올리면 정식 릴리스가 자동 발행됩니다:"
  Write-Host "     git switch main && git pull --ff-only && git tag -a v$Version -m `"v$Version`" && git push origin v$Version"
} finally {
  Pop-Location
}
