$ErrorActionPreference = 'Stop'

$scriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$gameDir    = Split-Path -Parent $scriptDir
$moddedPath = Join-Path $gameDir "Modded"
$modsPath   = Join-Path $gameDir "mods"
$vanillaPath = Join-Path $gameDir "Vanilla"

$excludeTop = @("User Data")
$excludeFiles = @("acklog.txt", "acklog_cl.txt", "acklog_sv.txt", "ftz.k22", "rmo.k22")

$syncedCount = 0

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
        $destFile = Join-Path $modsPath $rel
        $destDir = Split-Path -Parent $destFile
        if (-not (Test-Path -LiteralPath $destDir)) {
            New-Item -ItemType Directory -Force -Path $destDir | Out-Null
        }
        $needCopy = $true
        if (Test-Path -LiteralPath $destFile) {
            if ((Get-Item -LiteralPath $destFile).Length -eq $_.Length) {
                $hMod = (Get-FileHash -LiteralPath $destFile).Hash
                $hSrc = (Get-FileHash -LiteralPath $_.FullName).Hash
                if ($hMod -eq $hSrc) { $needCopy = $false }
            }
        }
        if ($needCopy) {
            Copy-Item -LiteralPath $_.FullName -Destination $destFile -Force
            Write-Host "Synced: $rel"
            $syncedCount++
        }
    }
}

New-Item -ItemType Directory -Force -Path (Join-Path $modsPath "_data\saves") | Out-Null
Write-Host "Sync complete: $syncedCount file(s) synced to mods/." -ForegroundColor Green
