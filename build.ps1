[CmdletBinding()]
param([string]$BuildDir = (Join-Path $PSScriptRoot "build"))
$ErrorActionPreference = "Stop"
$cmake = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
if (!$cmake) {
    $finder = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio/Installer/vswhere.exe"
    if (Test-Path $finder) {
        $cmake = & $finder -latest -products "*" -find "Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe" | Select-Object -First 1
    }
}
if (!$cmake) { throw "Install CMake and the Visual Studio Desktop development with C++ workload." }
& $cmake -S $PSScriptRoot -B $BuildDir -A x64
if ($LASTEXITCODE) { throw "Configure failed" }
& $cmake --build $BuildDir --config Release
if ($LASTEXITCODE) { throw "Build failed" }
& (Join-Path $BuildDir "Release/checks.exe")
if ($LASTEXITCODE) { throw "Checks failed" }
