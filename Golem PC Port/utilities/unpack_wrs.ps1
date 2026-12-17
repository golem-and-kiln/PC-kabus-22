param(
    [Parameter(Mandatory = $true)]
    [string]$ArchivePath,

    [Parameter(Mandatory = $true)]
    [string]$OutputDir
)

$ErrorActionPreference = 'Stop'
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$qbmsExe   = "<path/to/AI> Coding\Decomp Engine\utilities\bin\quickbms\quickbms_4gb_files.exe"
$bmsScript = Join-Path $scriptDir "reference_src\iseeeva_kabus22\kabus_tools\src\external\gamestudio.bms"

if (-not (Test-Path -LiteralPath $ArchivePath)) {
    throw "Archive not found: $ArchivePath"
}
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null

& $qbmsExe -Y $bmsScript $ArchivePath $OutputDir
Write-Host "Extracted $ArchivePath -> $OutputDir" -ForegroundColor Green
