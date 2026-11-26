param(
    [switch]$Force
)

# setup_m3_deps.ps1 - copy lwIP and BSP sources from the STM32CubeH7 package into the
# Keil project (project-local vendor copies are git-ignored, like Drivers/ and FreeRTOS).
#
# Source package: D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1 (ADR-0011)
# Targets:
#   firmware\h723_event_recorder\Middlewares\Third_Party\LwIP
#   firmware\h723_event_recorder\Drivers\BSP\STM32H7xx_Nucleo
#   firmware\h723_event_recorder\Drivers\BSP\Components\lan8742
#   firmware\h723_event_recorder\Drivers\BSP\Components\Common
# ASCII-only on purpose.

$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
$Pkg  = 'D:\STM32Cube\Repository\STM32Cube_FW_H7_V1.12.1'
$Proj = Join-Path $Root 'firmware\h723_event_recorder'

$Copies = @(
    @{ src = Join-Path $Pkg 'Middlewares\Third_Party\LwIP';                 dst = Join-Path $Proj 'Middlewares\Third_Party\LwIP';                 marker = 'src\core\init.c'; files = 370; bytes = 4869632 },
    @{ src = Join-Path $Pkg 'Drivers\BSP\STM32H7xx_Nucleo';                 dst = Join-Path $Proj 'Drivers\BSP\STM32H7xx_Nucleo';                 marker = 'stm32h7xx_nucleo.c'; files = 15; bytes = 118922 },
    @{ src = Join-Path $Pkg 'Drivers\BSP\Components\lan8742';               dst = Join-Path $Proj 'Drivers\BSP\Components\lan8742';               marker = 'lan8742.c'; files = 15; bytes = 119984 },
    @{ src = Join-Path $Pkg 'Drivers\BSP\Components\Common';                dst = Join-Path $Proj 'Drivers\BSP\Components\Common';                marker = 'lcd.h'; files = 16; bytes = 126456 }
)

foreach ($c in $Copies) {
    $marker = Join-Path $c.dst $c.marker
    if ((Test-Path $marker) -and (-not $Force)) {
        Write-Output ("M3 dependency already present: {0}" -f $c.dst)
        continue
    }
    if (-not (Test-Path $c.src)) {
        Write-Error ("M3 dependency source not found: {0} (see ADR-0011 / ISSUE-0003)" -f $c.src)
        exit 1
    }
    if (Test-Path $c.dst) { Remove-Item $c.dst -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Split-Path $c.dst -Parent) | Out-Null
    Copy-Item $c.src $c.dst -Recurse -Force
    $f = Get-ChildItem $c.dst -Recurse -File
    Write-Output ("Copied {0}: {1} files / {2} bytes" -f $c.dst, $f.Count, (($f | Measure-Object Length -Sum).Sum))
    if (($f.Count -ne $c.files) -or ((($f | Measure-Object Length -Sum).Sum) -ne $c.bytes)) {
        Write-Warning ("{0}: file count/size differs from manifest (expected {1}/{2}); check ADR-0011" -f $c.dst, $c.files, $c.bytes)
    }
}

# Small project-local vendor patch: LAN8742_ClearIT() has an unused 'Interrupt' parameter,
# which fails our "0 warning" build policy. Keep the patch reproducible via this script.
$lan = Join-Path $Proj 'Drivers\BSP\Components\lan8742\lan8742.c'
if (Test-Path $lan) {
    $t = [System.IO.File]::ReadAllText($lan)
    if ($t -notmatch '\(void\)Interrupt;') {
        $pattern = '(int32_t\s+LAN8742_ClearIT\(lan8742_Object_t \*pObj, uint32_t Interrupt\)\s*\{)'
        if ($t -match $pattern) {
            $t = [regex]::Replace($t, $pattern, "`$1`r`n  (void)Interrupt;", 1)
            [System.IO.File]::WriteAllText($lan, $t, (New-Object System.Text.UTF8Encoding($false)))
            Write-Output "Patched lan8742.c: (void)Interrupt; (unused parameter warning)"
        } else {
            Write-Warning "lan8742.c patch point not found; check vendor version"
        }
    }
}

# lwIP cc.h uses printf() in LWIP_PLATFORM_ASSERT, which pulls stdio/semihosting into the
# image and hangs before main() on this retarget-less project. Replace it with a trap loop
# (no printf) so assertions stay enabled but no stdio is linked.
$cc = Join-Path $Proj 'Middlewares\Third_Party\LwIP\system\arch\cc.h'
if (Test-Path $cc) {
    $t = [System.IO.File]::ReadAllText($cc)
    if ($t -match 'printf\("Assertion') {
        $t = [regex]::Replace(
            $t,
            '(?s)#define LWIP_PLATFORM_ASSERT\(x\) do \{.*?\} while\(0\)',
            '#define LWIP_PLATFORM_ASSERT(x) do { (void)(x); for(;;) { } } while(0)',
            1)
        [System.IO.File]::WriteAllText($cc, $t, (New-Object System.Text.UTF8Encoding($false)))
        Write-Output "Patched lwIP cc.h: LWIP_PLATFORM_ASSERT without printf/semihosting"
    }
}
