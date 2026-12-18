$ErrorActionPreference = 'Stop'

$scriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$gameDir    = Split-Path -Parent $scriptDir
$vanillaDir = Join-Path $gameDir "Vanilla"
$moddedDir  = Join-Path $gameDir "Modded"
$modsDir    = Join-Path $gameDir "mods"
$backupsDir = Join-Path $gameDir "backups"
$patchSrc   = Join-Path $backupsDir "installers\Kabus_22_Multi_Version_Patch_1.8.5"
$pythonExe  = "<path/to/AI> Coding\Decomp Engine\utilities\python_env\Scripts\python.exe"

Write-Host "======================================================================" -ForegroundColor Cyan
Write-Host " Kabus 22 - Deterministic Build & Patch Pipeline (v1.8.5 + Portable)" -ForegroundColor Cyan
Write-Host "======================================================================" -ForegroundColor Cyan

# 1. Verify Vanilla immutability
$vanillaExe = Join-Path $vanillaDir "K22.exe"
if (-not (Test-Path -LiteralPath $vanillaExe)) {
    throw "Vanilla\K22.exe is missing! Expected at: $vanillaExe"
}
$vanHash = (Get-FileHash -LiteralPath $vanillaExe -Algorithm SHA256).Hash
$expectedVanHash = "CC193C6B60419118E97F614D310FDF4D2EBB847819CEDB6E4B4F93F2FFCC4EBD"
if ($vanHash -ne $expectedVanHash) {
    throw "Vanilla\K22.exe SHA-256 mismatch! Expected $expectedVanHash, got $vanHash"
}
Write-Host "[1/6] Verified untouched Vanilla\K22.exe baseline (SHA-256: $($vanHash.Substring(0,16))...)" -ForegroundColor Green

# 2. Ensure Modded\ has full Vanilla\ baseline & User Data\ hierarchy
$userDataDir = Join-Path $moddedDir "User Data"
foreach ($sub in @("Save", "Configs", "Logs", "Screenshots")) {
    New-Item -ItemType Directory -Path (Join-Path $userDataDir $sub) -Force | Out-Null
}

& robocopy $vanillaDir $moddedDir /E /XC /XN /XO /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
Write-Host "[2/6] Ensured Vanilla\ baseline files and User Data\ structure in Modded\" -ForegroundColor Green

# 3. Stage Multi-Version Patch 1.8.5 into mods\ and Modded\
if (-not (Test-Path -LiteralPath $patchSrc)) {
    throw "Hotfix source folder missing at: $patchSrc"
}

# Remove existing junction at Modded\_data\saves temporarily before robocopy if needed, or exclude _data\saves
$moddedSavesPath = Join-Path $moddedDir "_data\saves"
if (Test-Path -LiteralPath $moddedSavesPath) {
    $item = Get-Item -LiteralPath $moddedSavesPath -Force
    if ($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) {
        cmd /c rmdir "$moddedSavesPath" | Out-Null
    }
}

# Copy Patch 1.8.5 runtime files into mods\ (excluding readme.txt clutter)
& robocopy $patchSrc $modsDir /E /XF "readme.txt" /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
New-Item -ItemType Directory -Path (Join-Path $modsDir "_data\saves") -Force | Out-Null

# Copy Patch 1.8.5 runtime files into Modded\ (excluding readme.txt, K22.ini if already customized in User Data)
& robocopy $patchSrc $moddedDir /E /XF "readme.txt" "K22.ini" /XD "saves" /NFL /NDL /NJH /NJS /R:1 /W:1 | Out-Null
Write-Host "[3/6] Applied Kabus 22 Multi-Version Patch v1.8.5 (Widescreen + 4GB LAA + WMV Cutscenes + 6 Languages)" -ForegroundColor Green

# 4. Patch #1: Neutralize Registry writes in kabus_rpc.dll (Discord_Register / Discord_RegisterSteamGame)
#    Preserves 100% Discord Rich Presence IPC over named pipe while guaranteeing zero HKCU\Software\Classes pollution.
$rpcSrc = Join-Path $patchSrc "kabus_rpc.dll"
$rpcMod = Join-Path $modsDir "kabus_rpc.dll"
$rpcModded = Join-Path $moddedDir "kabus_rpc.dll"

& $pythonExe -c "
import pefile

src = r'$rpcSrc'
raw = bytearray(open(src, 'rb').read())

# Verify exact baseline bytes in Discord_Initialize (RVA 0x2D83 -> FileOff 0x2183: 74 20 = je 0x10002da5)
assert raw[0x2183:0x2185] == b'\x74\x20', f'Unexpected bytes at 0x2183: {raw[0x2183:0x2185].hex()}'
# Verify Discord_Register (FileOff 0x69B0) and Discord_RegisterSteamGame (FileOff 0x6A30) prologues (55 8B EC)
assert raw[0x69B0:0x69B3] == b'\x55\x8b\xec', 'Unexpected prologue at Discord_Register'
assert raw[0x6A30:0x6A33] == b'\x55\x8b\xec', 'Unexpected prologue at Discord_RegisterSteamGame'

# Patch je -> jmp in Discord_Initialize and ret at both __cdecl registration entrypoints
raw[0x2183] = 0xEB
raw[0x69B0] = 0xC3
raw[0x6A30] = 0xC3

pe = pefile.PE(data=bytes(raw), fast_load=True)
pe.OPTIONAL_HEADER.CheckSum = pe.generate_checksum()
patched = pe.write()

for dst in [r'$rpcMod', r'$rpcModded']:
    with open(dst, 'wb') as f:
        f.write(patched)
"
Write-Host "[4/6] Patched kabus_rpc.dll for 100% Zero-Registry Portability (Discord IPC intact)" -ForegroundColor Green

# 5. Patch #2 & #3: Modernized K22.ini (Borderless Fullscreen + Native Res) & 32-byte Patch-1.8.5 options.k22
#    Replaces Vanilla's incompatible 31-byte options.k22 with a valid 32-byte Patch 1.8.5 options.k22
#    (GA_Cozunurluk=0 dynamic scaling, 32-bit color, max quality flags, English UI/subtitles).
$k22IniContent = @"
[Screen]
Mode = 2 ;Display Mode: 0 for Windowed, 1 for Fullscreen, 2 for Borderless Fullscreen
X = 0 ;Screen Width (0 for native resolution)
Y = 0 ;Screen Height (0 for native resolution)

; Note:
; Patch 1.8.5 unlocks up to 3840x2160 widescreen & borderless fullscreen.
; Mode = 2 runs in a crisp DPI-aware borderless fullscreen window at native resolution.
"@

$modsIni = Join-Path $modsDir "K22.ini"
[System.IO.File]::WriteAllText($modsIni, $k22IniContent, [System.Text.Encoding]::ASCII)

$modsOptions = Join-Path $modsDir "options.k22"
[byte[]]$optionsBytes = @(
    0,    # [0]  GA_Cozunurluk   = 0 (MUST be 0 for Patch 1.8.5 dynamic widescreen scaling)
    1,    # [1]  GA_RenkKalitesi = 1 (32-bit color: 16 + 1*16 = 32)
    1,    # [2]  GA_IsikKalitesi = 1 (High dynamic light resolution)
    1,    # [3]  GA_Tamponlama   = 1 (Triple buffering enabled)
    1,    # [4]  GA_Mipmapping   = 1 (Trilinear mipmapping: d3d_mipmapping = 3)
    1,    # [5]  GA_Anisotropy   = 1 (Anisotropic filtering enabled)
    1,    # [6]  GA_Yansima      = 1 (Reflections enabled)
    0,    # [7]  GA_KanRengi     = 0 (Red blood)
    50,   # [8]  GA_KanMiktari   = 50 (Default blood amount 0..100)
    100,  # [9]  GA_Parlaklik    = 0 + 100
    80,   # [10] GA_Karsitlik    = 0 + 80
    130,  # [11] GA_Gamma        = 30 + 100
    65,   # [12] GA_Efekt        = 65
    90,   # [13] GA_Muzik        = 90
    100,  # [14] GA_Dialog       = 100
    72, 80, 77, 75, 31, 32, 30, 50, 35, 16, # [15..24] Default keyboard scancodes
    1, 2, 3, 4, 5, 6,                       # [25..30] Default gamepad buttons
    1     # [31] DD_Dil          = 1 (English: 0=TR, 1=EN, 2=DE, 3=ES, 4=RU, 5=PL)
)
[System.IO.File]::WriteAllBytes($modsOptions, $optionsBytes)

# Seed User Data\Configs if not yet created, or if Modded still had Vanilla's 31-byte options.k22
$udIni = Join-Path $userDataDir "Configs\K22.ini"
$udOpt = Join-Path $userDataDir "Configs\options.k22"
if (-not (Test-Path -LiteralPath $udIni)) {
    Copy-Item -LiteralPath $modsIni -Destination $udIni -Force
}
if ((-not (Test-Path -LiteralPath $udOpt)) -or ((Get-Item -LiteralPath $udOpt).Length -ne 32)) {
    Copy-Item -LiteralPath $modsOptions -Destination $udOpt -Force
}

# Remove standalone Modded\K22.ini and Modded\options.k22 so we can link cleanly to User Data\Configs
foreach ($pair in @(
    @{ Modded = (Join-Path $moddedDir "K22.ini");     UD = $udIni; Mods = $modsIni },
    @{ Modded = (Join-Path $moddedDir "options.k22"); UD = $udOpt; Mods = $modsOptions }
)) {
    if (Test-Path -LiteralPath $pair.Modded) {
        Remove-Item -LiteralPath $pair.Modded -Force
    }
    cmd /c mklink /H "$($pair.Modded)" "$($pair.UD)" | Out-Null
    # Keep mods\ config synchronized with live User Data config so parity verification stays 1:1
    Copy-Item -LiteralPath $pair.UD -Destination $pair.Mods -Force
}
Write-Host "[5/6] Configured Borderless Fullscreen K22.ini & 32-byte 32-bit English options.k22" -ForegroundColor Green

# 6. Wire Modded\_data\saves junction -> Modded\User Data\Save & acklog.txt -> Modded\User Data\Logs
if (Test-Path -LiteralPath $moddedSavesPath) {
    Get-ChildItem -LiteralPath $moddedSavesPath -File -Force -ErrorAction SilentlyContinue | ForEach-Object {
        Move-Item -LiteralPath $_.FullName -Destination (Join-Path $userDataDir "Save\$($_.Name)") -Force
    }
    Remove-Item -LiteralPath $moddedSavesPath -Force -Recurse
}
cmd /c mklink /J "$moddedSavesPath" "$(Join-Path $userDataDir 'Save')" | Out-Null

$udLog = Join-Path $userDataDir "Logs\acklog.txt"
$moddedLog = Join-Path $moddedDir "acklog.txt"
if (-not (Test-Path -LiteralPath $udLog)) {
    [System.IO.File]::WriteAllBytes($udLog, @())
}
if (Test-Path -LiteralPath $moddedLog) {
    Remove-Item -LiteralPath $moddedLog -Force
}
cmd /c mklink /H "$moddedLog" "$udLog" | Out-Null

Write-Host "[6/6] Bridged Modded\_data\saves & acklog.txt into Modded\User Data\" -ForegroundColor Green
Write-Host "======================================================================" -ForegroundColor Cyan
Write-Host " Build & Patch Pipeline Complete!" -ForegroundColor Green
Write-Host "======================================================================" -ForegroundColor Cyan
