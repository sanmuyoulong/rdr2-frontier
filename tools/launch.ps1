[CmdletBinding()]
param([switch]$BackupOnly, [switch]$PauseOnError)
$ErrorActionPreference = 'Stop'
$inventory = Join-Path $PSScriptRoot 'backup.ps1'
$base = Split-Path -Parent $PSScriptRoot
$backups = Join-Path $base 'Backups'
$auto = Join-Path $backups 'Auto'

function Assert-BackupLocation([switch]$Initialize) {
    foreach ($path in $base,$backups,$auto) {
        if ($Initialize -and $path -ne $base -and !(Test-Path -LiteralPath $path)) {
            [void][IO.Directory]::CreateDirectory($path)
        }
        $item = Get-Item -Force -LiteralPath $path
        if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $item.FullName -ne $path) {
            throw "自动备份路径异常，已停止。$path"
        }
    }
}
function Get-Manifest($files) {
    # Never put full source paths into the archive.
    ($files | Select-Object File,Bytes,SHA256 | ConvertTo-Csv -NoTypeInformation -WarningAction SilentlyContinue) -join "`r`n"
}
function New-VerifiedArchive {
    $files = @(& $inventory -InventoryOnly)
    if (!$files.Count) { throw '无法读取故事模式存档，已停止。' }
    $manifest = Get-Manifest $files
    $stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss-fff')
    $temp = Join-Path $auto ('.pending-' + [guid]::NewGuid().ToString('N'))
    $flag = "Frontier-Auto-v1-$stamp"
    $zip = [IO.Compression.ZipFile]::Open($temp, 'Create')
    try {
        try {
            [void]$zip.CreateEntry($flag)
            foreach ($row in $files) {
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $row.Source, $row.File, 'Fastest')
            }
            $writer = [IO.StreamWriter]::new($zip.CreateEntry('verified.csv').Open(), [Text.Encoding]::UTF8)
            try { $writer.Write($manifest) } finally { $writer.Dispose() }
        } finally { $zip.Dispose() }

        $zip = [IO.Compression.ZipFile]::OpenRead($temp)
        try {
            if ($zip.Entries.Count -ne ($files.Count + 2) -or !$zip.GetEntry($flag)) { throw '自动备份结构异常。' }
            $reader = [IO.StreamReader]::new($zip.GetEntry('verified.csv').Open())
            try { if ($reader.ReadToEnd() -cne $manifest) { throw '备份清单校验失败。' } } finally { $reader.Dispose() }
            foreach ($row in $files) {
                $entry = $zip.GetEntry($row.File)
                if (!$entry -or $entry.Length -ne $row.Bytes) { throw '存档副本大小不符。' }
                $stream = $entry.Open()
                try {
                    if ((Get-FileHash -InputStream $stream -Algorithm SHA256).Hash -ne $row.SHA256) { throw '存档副本校验失败。' }
                } finally { $stream.Dispose() }
            }
        } finally { $zip.Dispose() }

        if ((Get-Manifest @(& $inventory -InventoryOnly)) -cne $manifest) { throw '备份期间存档发生变化，请等待云同步结束后再试。' }
        Assert-BackupLocation
        $hash = (Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash
        $dest = Join-Path $auto "Frontier-$stamp-$hash.zip"
        [IO.File]::Move($temp, $dest)
        $temp = $null
        Write-Host "已备份并核验 $($files.Count) 个存档文件。$dest" -ForegroundColor Green
        return [pscustomobject]@{Path=$dest; Manifest=$manifest}
    } finally {
        if ($temp) {
            Assert-BackupLocation
            $file = Get-Item -Force -LiteralPath $temp
            if ($file.DirectoryName -eq $auto -and $file.Name -cmatch '^\.pending-[a-f0-9]{32}$' -and
                !($file.Attributes -band [IO.FileAttributes]::ReparsePoint)) { Remove-Item -LiteralPath $file.FullName }
        }
    }
}
function Test-OwnedArchive($file) {
    if ($file.DirectoryName -ne $auto -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
        $file.Name -cnotmatch '^Frontier-([0-9]{8}-[0-9]{6}-[0-9]{3})-([A-F0-9]{64})\.zip$') { return $false }
    $stamp = $Matches[1]
    $digest = $Matches[2]
    if ((Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash -ne $digest) { return $false }
    $zip = [IO.Compression.ZipFile]::OpenRead($file.FullName)
    try {
        $flag = $zip.GetEntry("Frontier-Auto-v1-$stamp")
        $csv = $zip.GetEntry('verified.csv')
        if (!$flag -or $flag.Length -or !$csv -or $csv.Length -gt 1MB) { return $false }
        $reader = [IO.StreamReader]::new($csv.Open())
        try { $rows = @(ConvertFrom-Csv -InputObject $reader.ReadToEnd()) } finally { $reader.Dispose() }
        if ($zip.Entries.Count -ne ($rows.Count + 2)) { return $false }
        $seen = @{}
        foreach ($row in $rows) {
            if ($row.File -notmatch '^[0-9a-f]+/SRDR[0-9]+(\.bak)?$' -or $seen.ContainsKey($row.File) -or
                $row.SHA256 -cnotmatch '^[A-F0-9]{64}$' -or $row.Bytes -notmatch '^[1-9][0-9]*$') { return $false }
            $entry = $zip.GetEntry($row.File)
            if (!$entry -or $entry.Length -ne [long]$row.Bytes) { return $false }
            $seen[$row.File] = $true
        }
        return [bool]($seen.Keys -match '/SRDR[0-9]+$')
    } finally { $zip.Dispose() }
}
function Limit-Archives($latest) {
    Assert-BackupLocation
    if (!(Test-OwnedArchive (Get-Item -LiteralPath $latest))) { throw '新备份文件校验失败。' }
    # Exclude the new archive even if the PC clock went backwards. Never remove directories.
    $older = @(Get-ChildItem -LiteralPath $auto -File -Filter 'Frontier-*.zip' | Where-Object FullName -ne $latest | Sort-Object Name -Descending)
    if ($older.Count -lt 10) { return }
    $keep = 9
    foreach ($file in $older) {
        try {
            Assert-BackupLocation
            if (!(Test-OwnedArchive (Get-Item -LiteralPath $file.FullName -Force))) { continue }
            if ($keep -gt 0) { $keep--; continue }
            Remove-Item -LiteralPath $file.FullName
        } catch { Write-Warning "旧自动备份无法核验或清理，已保留。$($file.Name)" }
    }
}

$mutex = [Threading.Mutex]::new($false,'Local\Frontier.RDR2.Backup.1174180')
$held = $false
try {
    try { $held = $mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $held = $true }
    if (!$held) { throw '已有备份或启动操作正在进行，请勿重复打开。' }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    Assert-BackupLocation -Initialize
    $latest = New-VerifiedArchive
    Limit-Archives $latest.Path
    if (!$BackupOnly) {
        if ((Get-Manifest @(& $inventory -InventoryOnly)) -cne $latest.Manifest) { throw '启动前存档发生变化，请等待云同步结束后再试。' }
        if (Get-Process -Name RDR2,PlayRDR2 -ErrorAction SilentlyContinue) { throw '游戏已启动，请勿重复打开。' }
        Write-Host '即将通过 Steam 启动。装有模组时仅限故事模式。' -ForegroundColor Yellow
        Start-Process -FilePath 'steam://rungameid/1174180'
        # Steam can take a few seconds to hand off to the Rockstar launcher.
        for ($i = 0; $i -lt 15; $i++) {
            if (Get-Process -Name RDR2,PlayRDR2 -ErrorAction SilentlyContinue) { break }
            Start-Sleep -Seconds 1
        }
    }
} catch {
    if ($PauseOnError) {
        Write-Host "备份或启动未完成。$($_.Exception.Message)" -ForegroundColor Red
        [void](Read-Host '按回车关闭')
    }
    throw
} finally {
    if ($held) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
