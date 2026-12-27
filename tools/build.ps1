$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Force -Path 'build','dist' | Out-Null
    if ((& g++ -dumpmachine) -ne 'x86_64-w64-mingw32') { throw 'Use an x86_64 MinGW-w64 compiler.' }
    $imports=@()
    $mapping=@(foreach ($line in Get-Content -LiteralPath src/imports.def) {
        if ($line -match '^\s*"(\?([a-zA-Z0-9]+)@@[^"]+)"') {
            $imports+=$Matches[1]
            "$($Matches[1]) $($Matches[2])"
        }
    })
    if ($mapping.Count -ne 6) {throw 'Expected six ScriptHook imports'}
    Set-Content build/symbols.txt -Value $mapping -Encoding Ascii
    # Rename the local import thunks only. The PE imports retain the decorated names.
    & dlltool --machine i386:x86-64 -d src/imports.def -l build/raw.a
    if($LASTEXITCODE) {throw 'dlltool failed'}
    & objcopy --redefine-syms=build/symbols.txt build/raw.a build/hook.a
    if($LASTEXITCODE) {throw 'objcopy failed'}
    $opt=@('-std=c++17','-O2','-Wall','-Wextra','-Werror','-finput-charset=UTF-8','-fexec-charset=UTF-8','-static','-Isrc')
    & g++ @opt -fno-exceptions -fno-rtti -shared -s '-Wl,--no-insert-timestamp' src/main.cpp build/hook.a -lversion -luser32 -o build/Frontier.asi
    if($LASTEXITCODE) {throw 'ASI build failed'}
    $pe=(& objdump -p build/Frontier.asi) -join [Environment]::NewLine
    if ($LASTEXITCODE -or $pe -notmatch 'pei-x86-64' -or !$pe.Contains('DLL Name: ScriptHookRDR2.dll') -or $pe -match 'DLL Name: (libgcc|libstdc|libwinpthread)') { throw 'PE dependencies invalid' }
    foreach($i in $imports){if (!$pe.Contains($i)) {throw "Missing import $i"}}
    Copy-Item -LiteralPath build/Frontier.asi -Destination dist/Frontier.asi -Force
    $sha=(Get-FileHash -LiteralPath dist/Frontier.asi -Algorithm SHA256).Hash
    Set-Content -LiteralPath dist/Frontier.asi.sha256 -Value $sha -Encoding ASCII -NoNewline
    Write-Host "Frontier.asi  SHA256 $sha"
}finally {Pop-Location}
