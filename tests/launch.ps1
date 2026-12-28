[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot
$scratch = Join-Path $PSScriptRoot ('launch-' + [guid]::NewGuid().ToString('N'))
$tools = Join-Path $scratch 'tools'
$profiles = Join-Path $scratch 'Rockstar Games\Red Dead Redemption 2\Profiles'
$slot = Join-Path $profiles 'BA10\SRDR30000'
$second = Join-Path $profiles 'cd20\SRDR30004'
$launcher = Join-Path $tools 'launch.ps1'
$store = Join-Path $scratch 'Backups\Auto'
$state = @{ Running=$false; Lock=$false; Started=0; Change=$false; FailHash=$false }
function Confirm-Test($ok, $why) { if (!$ok) { throw $why } }
function Get-SimulatedGame { if ($state.Running) { return $true } }
function Start-SimulatedSteam {
    $state.Started++
    $state.Running = $true
    Confirm-Test (@(Get-ChildItem -LiteralPath $store -File -Filter '*.zip').Count -eq 1) 'Started before backup.'
}
function Set-SimulatedFile($name, $data) { [IO.File]::WriteAllText($name, $data, [Text.Encoding]::ASCII) }
function Assert-LaunchBlocked($reason) {
    $message = ''
    $starts = $state.Started
    $count = @(Get-ChildItem -LiteralPath $store -Force).Count
    try { & $launcher } catch { $message = $_.Exception.Message }
    Confirm-Test ($message -match $reason) "Expected $reason, got '$message'"
    Confirm-Test ($starts -eq $state.Started) 'A rejected launch reached Steam.'
    Confirm-Test ($count -eq @(Get-ChildItem -LiteralPath $store -Force).Count) 'Failed backup changed retained files.'
}
[void][IO.Directory]::CreateDirectory($scratch)
try {
    foreach ($folder in $tools,$store,(Split-Path -Parent $slot),(Split-Path -Parent $second)) {
        [void][IO.Directory]::CreateDirectory($folder)
    }
    # Only instrument isolated copies. Never reach real profiles, game processes or Steam.
    $quoted = "'" + $scratch.Replace("'","''") + "'"
    foreach ($name in 'launch.ps1','backup.ps1') {
        $code = [IO.File]::ReadAllText((Join-Path $project "tools\$name"))
        $code = $code.Replace("[Environment]::GetFolderPath('MyDocuments')",$quoted)
        $code = $code.Replace('Get-Process -Name RDR2,PlayRDR2 -ErrorAction SilentlyContinue','Get-SimulatedGame')
        $code = $code.Replace("Start-Process -FilePath 'steam://rungameid/1174180'",'Start-SimulatedSteam')
        $code = $code.Replace('Local\Frontier.RDR2.Backup.1174180','Local\Frontier.Test.' + [guid]::NewGuid().ToString('N'))
        $code = $code.Replace('$held = $mutex.WaitOne(0)','$held = !$state.Lock -and $mutex.WaitOne(0)')
        $code = $code.Replace('if ($p.Attributes -band','if ($state.Link) { $p = [pscustomobject]@{Attributes=[IO.FileAttributes]::ReparsePoint} }; if ($p.Attributes -band')
        $code = $code.Replace('if ((Get-Manifest @(', 'if ($state.Change) { Set-SimulatedFile $slot "new" }; if ((Get-Manifest @(')
        $code = $code.Replace('$zip = [IO.Compression.ZipFile]::OpenRead($temp)','if ($state.FailHash) { $files[0].SHA256 = "bad" }; $zip = [IO.Compression.ZipFile]::OpenRead($temp)')
        if ($name -eq 'backup.ps1') { Confirm-Test ($code.Contains($quoted)) 'Profile substitution failed.' }
        Confirm-Test ($code -notmatch 'GetFolderPath|Get-Process|Start-Process|steam://') 'Unsafe test copy.'
        [IO.File]::WriteAllText((Join-Path $tools $name),$code,[Text.UTF8Encoding]::new($true))
    }
    Assert-LaunchBlocked '没有找到'
    Set-SimulatedFile $slot ''
    Assert-LaunchBlocked '空文件'
    Set-SimulatedFile $slot 'first'
    Set-SimulatedFile "$slot.bak" 'old'
    Set-SimulatedFile $second 'other'
    Set-SimulatedFile (Join-Path (Split-Path $second) 'unrelated') 'skip'
    $state.Link = $true
    Assert-LaunchBlocked '账号目录为链接'
    $state.Link = $false
    $state.Running = $true
    Assert-LaunchBlocked '完全退出'
    $state.Running = $false
    $state.Lock = $true
    Assert-LaunchBlocked '请勿重复'
    $state.Lock = $false
    $state.Change = $true
    Assert-LaunchBlocked '发生变化'
    $state.Change = $false
    $state.FailHash = $true
    Assert-LaunchBlocked '副本校验失败'
    $state.FailHash = $false
    & $launcher 6>$null
    Confirm-Test ($state.Started -eq 1) 'Launch count mismatch.'
    $state.Running = $false
    $first = Get-ChildItem -LiteralPath $store -File -Filter '*.zip'
    $zip = [IO.Compression.ZipFile]::OpenRead($first.FullName)
    try {
        Confirm-Test ($zip.Entries.Count -eq 5 -and $zip.GetEntry('BA10/SRDR30000.bak') -and $zip.GetEntry('cd20/SRDR30004')) 'Unexpected archive layout.'
        $reader = [IO.StreamReader]::new($zip.GetEntry('verified.csv').Open())
        try { $csv = $reader.ReadToEnd() } finally { $reader.Dispose() }
        Confirm-Test (!$csv.Contains($scratch) -and @(ConvertFrom-Csv $csv).Count -eq 3) 'Unexpected manifest.'
    } finally { $zip.Dispose() }
    $manual = Join-Path (Split-Path -Parent $store) 'manual'
    [void][IO.Directory]::CreateDirectory($manual)
    $outside = Join-Path $manual $first.Name
    [IO.File]::Copy($first.FullName, $outside)
    $foreign = Join-Path $store 'my-backup.zip'
    Set-SimulatedFile $foreign 'mine'
    $tampered = Join-Path $store ('Frontier-19980101-010101-001-' + ('F' * 64) + '.zip')
    Set-SimulatedFile $tampered 'changed'
    $wrongFlag = Join-Path $store $first.Name.Replace($first.Name.Substring(9,19),'19990101-010101-001')
    [IO.File]::Copy($first.FullName, $wrongFlag)
    # A repacked archive with a new matching digest but an extra file is no longer ours.
    $modified = Join-Path $store 'edited.zip'
    [IO.File]::Copy($first.FullName, $modified)
    $zip = [IO.Compression.ZipFile]::Open($modified,'Update')
    try { [void]$zip.CreateEntry('user-note.txt') } finally { $zip.Dispose() }
    $repacked = Join-Path $store ($first.Name.Substring(0,29) + (Get-FileHash -LiteralPath $modified).Hash + '.zip')
    [IO.File]::Move($modified,$repacked)
    for ($i=1; $i -le 11; $i++) {
        Set-SimulatedFile $slot "value-$i"
        & $launcher -BackupOnly 6>$null
    }
    Confirm-Test ($state.Started -eq 1) 'BackupOnly started Steam.'
    Confirm-Test (!(Test-Path -LiteralPath $first.FullName)) 'Oldest auto backup was not retired.'
    Confirm-Test (@(Get-ChildItem -LiteralPath $store -Force).Count -eq 14) 'Expected ten backups plus four unowned files.'
    foreach ($file in $outside,$foreign,$tampered,$wrongFlag,$repacked) { Confirm-Test ([IO.File]::Exists($file)) 'Unowned file was removed.' }
    Confirm-Test ([IO.File]::ReadAllText($slot) -eq 'value-11' -and [IO.File]::ReadAllText("$slot.bak") -eq 'old' -and [IO.File]::ReadAllText($second) -eq 'other') 'Source changed.'
    Write-Host 'PASS: guarded launch, verified multi-profile ZIP, changed saves, failed verification, lock, retention and foreign files'
} finally {
    $resolved = (Resolve-Path -LiteralPath $scratch).Path
    if ((Split-Path -Parent $resolved) -eq $PSScriptRoot -and (Split-Path -Leaf $resolved) -cmatch '^launch-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
