param(
    [Parameter(Mandatory=$true)][string]$QtRoot,
    [Parameter(Mandatory=$true)][string]$VcpkgRoot,
    [string]$BuildDir = "build"
)
$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$qtPath = (Resolve-Path $QtRoot).Path
$vcpkgPath = (Resolve-Path $VcpkgRoot).Path
if (-not (Test-Path "$qtPath/lib/cmake/Qt6/Qt6Config.cmake")) {
    throw "QtRoot must point to the Qt 6 MSVC desktop kit, for example C:/Qt/6.8.3/msvc2022_64."
}
if (-not (Test-Path "$vcpkgPath/scripts/buildsystems/vcpkg.cmake")) {
    throw "VcpkgRoot must point to an initialized vcpkg checkout."
}
Push-Location $projectRoot
try {
    & cmake -S . -B $BuildDir -G "Visual Studio 17 2022" -A x64 `
        "-DCMAKE_PREFIX_PATH=$qtPath" `
        "-DCMAKE_TOOLCHAIN_FILE=$vcpkgPath/scripts/buildsystems/vcpkg.cmake" `
        -DVCPKG_TARGET_TRIPLET=x64-windows
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed. Read the first error above." }
    & cmake --build $BuildDir --config Release --parallel 2
    if ($LASTEXITCODE -ne 0) { throw "C++ compilation failed." }
    & ctest --test-dir $BuildDir -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "C++ tests failed." }
    Write-Host "Build and tests completed. Executable: $BuildDir/Release/FlightReservationSystem.exe"
    Write-Host "Run package_windows.ps1 to prepare a folder to share with teammates."
} finally {
    Pop-Location
}
