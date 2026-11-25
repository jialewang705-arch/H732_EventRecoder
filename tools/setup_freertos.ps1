param(
    [switch]$Force
)

# setup_freertos.ps1 - copy FreeRTOS Middlewares from the STM32CubeH7 package into the
# Keil project so the build does not depend on an absolute path outside the repo.
#
# Source package: D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1 (ADR-0001/0009)
# Target        : firmware\h723_event_recorder\Middlewares\Third_Party\FreeRTOS
# The copied vendor tree is git-ignored (like Drivers/) and can be re-created with this script.
# ASCII-only on purpose (Windows PowerShell 5.1 reads scripts as ANSI).

$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
$Src = 'D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1\Middlewares\Third_Party\FreeRTOS'
$Dst = Join-Path $Root 'firmware\h723_event_recorder\Middlewares\Third_Party\FreeRTOS'

$marker = Join-Path $Dst 'Source\portable\GCC\ARM_CM4F\port.c'
if ((Test-Path $marker) -and (-not $Force)) {
    Write-Output "FreeRTOS Middlewares already present: $Dst"
    exit 0
}

if (-not (Test-Path $Src)) {
    Write-Error "FreeRTOS source not found: $Src (see ADR-0009 / ISSUE-0003)"
    exit 1
}

if (Test-Path $Dst) {
    Remove-Item $Dst -Recurse -Force
}
New-Item -ItemType Directory -Force -Path (Split-Path $Dst -Parent) | Out-Null
Copy-Item $Src $Dst -Recurse -Force

$files = Get-ChildItem $Dst -Recurse -File
$bytes = ($files | Measure-Object Length -Sum).Sum
Write-Output ("Copied FreeRTOS Middlewares: {0} files / {1} bytes -> {2}" -f $files.Count, $bytes, $Dst)
if ($files.Count -ne 167 -or $bytes -ne 3009492) {
    Write-Warning ("FreeRTOS file count/size differs from manifest (expected 167 / 3009492). " +
                   "Check ADR-0009 and records/environment/2026-11-25_freeRTOS_manifest.txt")
}
