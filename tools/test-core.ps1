$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Force -Path 'build' | Out-Null
    foreach ($suite in 'world','ui','scenery') {
        & g++ -std=c++17 -O2 -static -Isrc -finput-charset=UTF-8 -fexec-charset=UTF-8 "tests/$suite.cpp" -o "build/$suite-test.exe"
        if($LASTEXITCODE) {throw "Failed building $suite tests"}
        & ".\build\$suite-test.exe"
        if($LASTEXITCODE) {throw "$suite tests failed"}
    }
    & .\tests\layout.ps1
    & .\tests\launch.ps1
} finally {
    Pop-Location
}
