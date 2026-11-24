<#
sync_keil_sources.ps1 - idempotently inject custom source groups into a Keil uvprojx

Why: CubeMX regenerates MDK-ARM/*.uvprojx and drops manually added groups and
include paths. This script re-applies a manifest (tools/keil_sources.json):
  * groups whose name starts with "M1/" are removed and rebuilt from the manifest;
  * custom include paths ("../../...") are removed and re-appended from the manifest;
  * file is written back as UTF-8 without BOM (BOM makes uVision fail with exit code 15);
  * generated XML is validated before writing.

Usage:
  powershell -NoProfile -ExecutionPolicy Bypass -File tools\sync_keil_sources.ps1 `
      -Project firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx

Normally not run by hand: tools\build_firmware.cmd calls it before building.
#>
param(
    [Parameter(Mandatory = $true)]
    [string]$Project,

    [string]$Manifest = ''
)

$ErrorActionPreference = 'Stop'

function Get-ManagedGroupXml {
    param([string]$Name, [object[]]$Files)

    $sb = New-Object System.Text.StringBuilder
    [void]$sb.AppendLine('        <Group>')
    [void]$sb.AppendLine('          <GroupName>' + $Name + '</GroupName>')
    [void]$sb.AppendLine('          <Files>')
    foreach ($f in $Files) {
        $leaf = [System.IO.Path]::GetFileName($f)
        [void]$sb.AppendLine('            <File>')
        [void]$sb.AppendLine('              <FileName>' + $leaf + '</FileName>')
        [void]$sb.AppendLine('              <FileType>1</FileType>')
        [void]$sb.AppendLine('              <FilePath>' + $f + '</FilePath>')
        [void]$sb.AppendLine('            </File>')
    }
    [void]$sb.AppendLine('          </Files>')
    [void]$sb.AppendLine('        </Group>')
    return $sb.ToString()
}

if (-not (Test-Path -LiteralPath $Project)) { throw "Project file not found: $Project" }

$scriptDir = Split-Path -Parent $PSCommandPath
if ([string]::IsNullOrWhiteSpace($Manifest)) {
    $Manifest = Join-Path $scriptDir 'keil_sources.json'
}
if (-not (Test-Path -LiteralPath $Manifest)) { throw "Manifest not found: $Manifest" }

$projPath = (Resolve-Path -LiteralPath $Project).Path
$manifestData = Get-Content -LiteralPath $Manifest -Raw -Encoding UTF8 | ConvertFrom-Json
$managedIncludePaths = @()
if ($null -ne $manifestData.include_paths) { $managedIncludePaths = @($manifestData.include_paths) }

$text = [System.IO.File]::ReadAllText($projPath)
$original = $text

# ---------------------------------------------------------------- include paths
$ipPattern = '<IncludePath>([^<]*)</IncludePath>'
$ipMatch = [regex]::Match($text, $ipPattern)
if (-not $ipMatch.Success) { throw 'IncludePath element not found in project file' }

$currentPaths = @()
$rawList = $ipMatch.Groups[1].Value.Trim()
if ($rawList.Length -gt 0) {
    $currentPaths = @($rawList -split ';' | Where-Object { $_.Length -gt 0 })
}
$kept = @($currentPaths | Where-Object { $_ -notmatch '^\.\./\.\./' })
$merged = @($kept + $managedIncludePaths | Select-Object -Unique)
$newList = ($merged -join ';')
$text = $text.Remove($ipMatch.Groups[1].Index, $ipMatch.Groups[1].Length).Insert($ipMatch.Groups[1].Index, $newList)

# ---------------------------------------------------------------- groups
# remove all managed groups (name prefix "M1/") together with the line break and
# indentation in front of them, so repeated runs are byte-identical (idempotent)
$text = [regex]::Replace(
    $text,
    '(?s)(?:\r?\n[ \t]*)?<Group>\s*<GroupName>M1/[^<]*</GroupName>.*?</Group\s*>',
    ''
)

$groupBlocks = ''
if ($null -ne $manifestData.groups) {
    $projDir = Split-Path -Parent $projPath
    foreach ($g in $manifestData.groups) {
        $files = @($g.files)
        foreach ($f in $files) {
            $resolved = [System.IO.Path]::GetFullPath((Join-Path $projDir ($f -replace '/', '\')))
            if (-not (Test-Path -LiteralPath $resolved)) {
                Write-Warning "source file listed in manifest but not found: $f"
            }
        }
        $groupBlocks += Get-ManagedGroupXml -Name $g.name -Files $files
    }
}

if ($groupBlocks.Length -gt 0) {
    $closing = '</Groups>'
    $idx = $text.LastIndexOf($closing)
    if ($idx -lt 0) { throw 'Groups closing tag not found in project file' }

    $prefix = $text.Substring(0, $idx)
    $suffix = $text.Substring($idx)
    # normalise the "line break + indent" right before </Groups>
    $prefix = [regex]::Replace($prefix, '[ \t]+$', '')
    if (-not ($prefix.EndsWith("`n"))) { $prefix = $prefix + "`r`n" }
    $text = $prefix + $groupBlocks + '      ' + $suffix
}

# ---------------------------------------------------------------- validate + write
try {
    $null = [xml]$text
} catch {
    throw "Generated project XML is invalid: $($_.Exception.Message)"
}

if ($text -eq $original) {
    Write-Output "No changes needed: $projPath"
    exit 0
}

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($projPath, $text, $utf8NoBom)

$managedNames = @()
if ($null -ne $manifestData.groups) { $managedNames = @($manifestData.groups | ForEach-Object { $_.name }) }
Write-Output ("Updated Keil project: {0}" -f $projPath)
Write-Output ("  managed groups : {0}" -f ($managedNames -join ', '))
Write-Output ("  include paths  : {0}" -f $newList)
