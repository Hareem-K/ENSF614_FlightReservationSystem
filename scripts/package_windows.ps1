param(
    [Parameter(Mandatory=$true)][string]$QtRoot,
    [string]$BuildDir = "build",
    [string]$OutputDir = "dist/FlightReservationSystem"
)
$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$qtPath = (Resolve-Path $QtRoot).Path
$deployTool = Join-Path $qtPath "bin/windeployqt.exe"
if (-not (Test-Path $deployTool)) { throw "QtRoot does not contain bin/windeployqt.exe." }
Push-Location $projectRoot
try {
    $releasePath = Join-Path $BuildDir "Release"
    if (-not (Test-Path "$releasePath/FlightReservationSystem.exe")) {
        throw "Build the Release application first using build_windows.ps1."
    }
    if (Test-Path $OutputDir) {
        throw "Output directory already exists. Choose a new -OutputDir to preserve the previous package."
    }
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
    Copy-Item "$releasePath/FlightReservationSystem.exe","$releasePath/frs_db_tool.exe" $OutputDir
    Get-ChildItem "$releasePath/*.dll" -ErrorAction SilentlyContinue | Copy-Item -Destination $OutputDir
    & $deployTool --release --no-translations --no-compiler-runtime "$OutputDir/FlightReservationSystem.exe"
    if ($LASTEXITCODE -ne 0) { throw "Qt deployment failed. Do not share this incomplete folder." }
    Copy-Item README.md $OutputDir
    Copy-Item docs -Destination $OutputDir -Recurse
    Write-Host "Prepared: $OutputDir"
    Write-Host "Test this folder on Windows, then ZIP the WHOLE folder to share."
    Write-Host "Recipient PCs need the Microsoft Visual C++ 2015-2022 x64 Redistributable."
} finally {
    Pop-Location
}
