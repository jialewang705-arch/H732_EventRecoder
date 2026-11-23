<#
set_ac6.ps1 - 把 CubeMX 生成的 MDK-ARM 工程切换到 Arm Compiler 6 (AC6/armclang)

背景
----
CubeMX 6.16.1 的 MDK-ARM 生成器只会写 AC5 配置（uvprojx 中没有 <uAC6> 或为 0）。
本机 Keil MDK 5.42 的 AC5 没有可用许可，但 AC6.23 (armclang) 可用。
因此每次用 CubeMX 重新生成工程后，需要运行本脚本把 <uAC6>1</uAC6> 写进每个 Target。

用法（Windows PowerShell 5.1）
----
powershell -NoProfile -ExecutionPolicy Bypass -File tools\set_ac6.ps1 -Project firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx

特性
----
* 幂等：已经带 <uAC6>1</uAC6> 的文件不会重复插入。
* 以 UTF-8 无 BOM 写回；带 BOM 会让 uVision 读工程失败（退出码 15）。
* 只改 uvprojx，不碰 .c/.h 和 .ioc。
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$Project
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path -LiteralPath $Project)) {
    throw "Project file not found: $Project"
}

$path = (Resolve-Path -LiteralPath $Project).Path
$text = [System.IO.File]::ReadAllText($path)

# 每个 <Target> 里 <ToolsetName>ARM-ADS</ToolsetName> 之后紧跟编译器选择
$before = ([regex]::Matches($text, '<ToolsetName>ARM-ADS</ToolsetName>\s*<uAC6>1</uAC6>')).Count
if ($before -gt 0) {
    Write-Output "AC6 already selected in: $path"
    exit 0
}

$text = [regex]::Replace(
    $text,
    '(<ToolsetName>ARM-ADS</ToolsetName>)',
    "`$1`r`n      <uAC6>1</uAC6>"
)

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($path, $text, $utf8NoBom)

$after = ([regex]::Matches($text, '<uAC6>1</uAC6>')).Count
Write-Output "Patched AC6 in $after target(s): $path"
Write-Output "Now rebuild the project in uVision (or run tools\build_firmware.cmd)."
