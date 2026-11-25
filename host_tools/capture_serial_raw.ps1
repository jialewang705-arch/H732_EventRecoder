param(
    [string]$Port = 'COM5',
    [int]$Baud = 115200,
    [Parameter(Mandatory = $true)][string]$Out,
    [string]$Trigger = 'T',
    [int]$Seconds = 8
)

# capture_serial_raw.ps1 - capture raw bytes from the board VCP and optionally
# send one trigger byte ('T') so the firmware exports one M1 frame.
# ASCII-only on purpose (Windows PowerShell 5.1 reads scripts as ANSI).

$ErrorActionPreference = 'Stop'

$sp = New-Object System.IO.Ports.SerialPort $Port, $Baud, ([System.IO.Ports.Parity]::None), 8, ([System.IO.Ports.StopBits]::One)
$sp.Handshake = [System.IO.Ports.Handshake]::None
$sp.ReadTimeout = 500

$ms = New-Object System.IO.MemoryStream
$sw = [System.Diagnostics.Stopwatch]::StartNew()
$sent = $false

try {
    $sp.Open()
    Start-Sleep -Milliseconds 300
    $sp.ReadExisting() | Out-Null   # drop stale text

    while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
        if ((-not $sent) -and ($sw.Elapsed.TotalSeconds -ge 0.5) -and ($Trigger.Length -gt 0)) {
            $sp.Write($Trigger)
            $sent = $true
        }
        $n = $sp.BytesToRead
        if ($n -gt 0) {
            $buf = New-Object byte[] $n
            $read = $sp.Read($buf, 0, $n)
            $ms.Write($buf, 0, $read)
        } else {
            Start-Sleep -Milliseconds 10
        }
    }
    $sp.Close()
} catch {
    if ($sp.IsOpen) { $sp.Close() }
    throw
}

$bytes = $ms.ToArray()
[System.IO.File]::WriteAllBytes((Resolve-Path -LiteralPath (Split-Path -Parent $Out)).Path + '\' + (Split-Path -Leaf $Out), $bytes)
Write-Output ("captured {0} bytes -> {1}" -f $bytes.Length, $Out)
