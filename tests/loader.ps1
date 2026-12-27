# Load only the locally built, hash-checked ASI in an isolated directory.
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $expected=(Get-Content -LiteralPath 'dist\Frontier.asi.sha256' -Raw).Trim()
    if($expected -notmatch '^[a-f0-9]{64}$' -or (Get-FileHash -LiteralPath 'dist\Frontier.asi').Hash -ne $expected) {throw 'Build the ASI first.'}
    $test=Join-Path (Resolve-Path -LiteralPath 'tests').Path ('loader-'+[guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($test)
    $def=Join-Path $test 'mock.def'
    $names=@{scriptRegister='mockRegister';scriptUnregister='mockUnregister';scriptWait='mockWait';nativeInit='mockInit';nativePush64='mockPush';nativeCall='mockCall'}
    $exports=@('LIBRARY ScriptHookRDR2.dll','EXPORTS')
    foreach($line in Get-Content -LiteralPath 'src\imports.def'){
        if($line -match '^\s*"(\?([a-zA-Z0-9]+)@@[^"]+)"'){
            $exports+=('"'+$Matches[1]+'"='+$names[$Matches[2]])
        }
    }
    if($exports.Count -ne 8){throw 'Unexpected import set'}
    Set-Content -LiteralPath $def -Value $exports -Encoding ASCII
    & g++ -std=c++17 -O2 -static -shared -DTEST_HOOK tests/loader.cpp $def -o "$test\ScriptHookRDR2.dll"
    if($LASTEXITCODE){throw 'Building the test double failed'}
    & g++ -std=c++17 -O2 -static tests/loader.cpp -o "$test\loader-test.exe"
    if($LASTEXITCODE){throw 'Building the test host failed'}
    [IO.File]::Copy((Resolve-Path -LiteralPath 'dist\Frontier.asi').Path,"$test\Frontier.asi",$false)
    if((Get-FileHash -LiteralPath "$test\Frontier.asi").Hash -ne $expected){throw 'Test copy mismatch'}
    & "$test\loader-test.exe"
    if($LASTEXITCODE){throw "Module integration check failed ($LASTEXITCODE)"}
} finally {
    if($test -and (Test-Path -LiteralPath $test)){
        $path=(Resolve-Path -LiteralPath $test).Path
        if((Split-Path -Parent $path) -eq $PSScriptRoot -and (Split-Path -Leaf $path) -match '^loader-[0-9a-f]{32}$'){
            Remove-Item -LiteralPath $path -Force -Recurse
        }
    }
    Pop-Location
}
