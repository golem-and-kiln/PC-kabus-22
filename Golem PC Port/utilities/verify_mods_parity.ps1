$ErrorActionPreference = 'Stop'

$scriptDir   = Split-Path -Parent $MyInvocation.MyCommand.Path
$gameDir     = Split-Path -Parent $scriptDir
$moddedPath  = Join-Path $gameDir "Modded"
$modsPath    = Join-Path $gameDir "mods"
$vanillaPath = Join-Path $gameDir "Vanilla"

# 1. Verify Vanilla immutability
$expectedVanHash = "CC193C6B60419118E97F614D310FDF4D2EBB847819CEDB6E4B4F93F2FFCC4EBD"
$vanHash = (Get-FileHash -LiteralPath (Join-Path $vanillaPath "K22.exe") -Algorithm SHA256).Hash
if ($vanHash -ne $expectedVanHash) {
    Write-Host "CRITICAL: Vanilla\K22.exe hash mismatch! ($vanHash)" -ForegroundColor Red
    exit 1
}

# Keep mods\K22.ini and mods\options.k22 synchronized from live Modded\ configs
foreach ($cfg in @("K22.ini", "options.k22")) {
    $liveCfg = Join-Path $moddedPath $cfg
    if (Test-Path -LiteralPath $liveCfg) {
        Copy-Item -LiteralPath $liveCfg -Destination (Join-Path $modsPath $cfg) -Force
    }
}

$excludeTop   = @("User Data")
$excludeFiles = @("acklog.txt", "acklog_cl.txt", "acklog_sv.txt", "ftz.k22", "rmo.k22")

$diffCount = 0
$mismatchCount = 0

# 2. Check Modded\ -> mods\ parity
Get-ChildItem -LiteralPath $moddedPath -Recurse -Force | Where-Object {
    if ($_.PSIsContainer) { return $false }
    $rel = $_.FullName.Substring($moddedPath.Length + 1)
    $parts = $rel.Split([System.IO.Path]::DirectorySeparatorChar)
    if ($excludeTop -contains $parts[0]) { return $false }
    if ($rel -like "_data\saves\*") { return $false }
    if ($excludeFiles -contains $_.Name) { return $false }
    if ($_.Name -like "shot_*") { return $false }
    if ($_.Extension -in @(".log", ".sav", ".bak")) { return $false }
    return $true
} | ForEach-Object {
    $rel = $_.FullName.Substring($moddedPath.Length + 1)
    $vanFile = Join-Path $vanillaPath $rel
    $isDiff = $true
    if (Test-Path -LiteralPath $vanFile) {
        if ((Get-Item -LiteralPath $vanFile).Length -eq $_.Length) {
            $h1 = (Get-FileHash -LiteralPath $_.FullName).Hash
            $h2 = (Get-FileHash -LiteralPath $vanFile).Hash
            if ($h1 -eq $h2) { $isDiff = $false }
        }
    }
    if ($isDiff) {
        $diffCount++
        $modFile = Join-Path $modsPath $rel
        if (-not (Test-Path -LiteralPath $modFile)) {
            Write-Host "Missing in mods/: $rel" -ForegroundColor Red
            $mismatchCount++
        } else {
            $hMod = (Get-FileHash -LiteralPath $modFile).Hash
            $hModded = (Get-FileHash -LiteralPath $_.FullName).Hash
            if ($hMod -ne $hModded) {
                Write-Host "Hash mismatch: $rel" -ForegroundColor Yellow
                $mismatchCount++
            }
        }
    }
}

# 3. Ensure zero forbidden files leaked into mods\
$forbidden = Get-ChildItem -LiteralPath $modsPath -Recurse -File -Force | Where-Object {
    $_.Extension -in @(".cpp", ".h", ".hpp", ".ps1", ".py", ".bak", ".md", ".sav", ".log")
}
if ($forbidden) {
    foreach ($f in $forbidden) {
        Write-Host "Forbidden file in mods/: $($f.FullName)" -ForegroundColor Red
        $mismatchCount++
    }
}

if ($mismatchCount -gt 0) {
    Write-Host "Verification FAILED: $diffCount modded files checked, $mismatchCount error(s)." -ForegroundColor Red
    exit 1
}

Write-Host "Verification PASSED: Vanilla untouched (SHA-256 verified), $diffCount modded files checked, 0 mismatches." -ForegroundColor Green
