[CmdletBinding()]
param([switch]$InventoryOnly)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name RDR2,PlayRDR2 -ErrorAction SilentlyContinue) { throw '请完全退出游戏后再备份。' }
$docs = [Environment]::GetFolderPath('MyDocuments')
$profiles = Join-Path $docs 'Rockstar Games\Red Dead Redemption 2\Profiles'
$root = Join-Path (Split-Path -Parent $PSScriptRoot) 'Backups'
$dest = Join-Path $root (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
$copies = @()
function Get-SlotFiles {
    if ((Get-Item -LiteralPath $profiles -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw '存档目录为链接，已停止。' }
    foreach ($p in (Get-ChildItem -LiteralPath $profiles -Directory -Force)) {
        if ($p.Name -notmatch '^[a-fA-F0-9]+$') { continue }
        if ($p.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw '账号目录为链接，已停止。' }
        foreach ($f in (Get-ChildItem -LiteralPath $p.FullName -Force)) {
            if ($f.Name -notmatch '^SRDR[0-9]+(\.bak)?$') { continue }
            if ($f.PSIsContainer -or $f.Length -eq 0 -or ($f.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw '发现非普通存档、空文件或链接，已停止。' }
            $f
        }
    }
}
$all = @(Get-SlotFiles)
if (!($all | Where-Object { $_.Name -match '^SRDR\d+$' })) { throw '没有找到故事模式存档，已停止。' }
if ($InventoryOnly) {
    # The launcher hashes the same allowlisted files before and after archiving.
    foreach ($f in ($all | Sort-Object FullName)) {
        [pscustomobject]@{Source=$f.FullName; File=($f.Directory.Name + '/' + $f.Name); Bytes=$f.Length; SHA256=(Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash}
    }
    return
}
if (Test-Path -LiteralPath $dest) { throw '备份目录重名，请稍后重试。' }
New-Item -ItemType Directory -Path $dest | Out-Null
foreach ($f in $all) {
    $dir = Join-Path $dest $f.Directory.Name
    if (!(Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
    $target = Join-Path $dir $f.Name
    $before = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash
    [IO.File]::Copy($f.FullName,$target,$false)
    if ($before -ne (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash) { throw '复制校验失败。' }
    $copies += [pscustomobject]@{File=(Join-Path $f.Directory.Name $f.Name); Bytes=$f.Length; SHA256=$before}
}
if (@(Get-SlotFiles).Count -ne $copies.Count) { throw '备份期间存档列表发生变化，请重试。' }
foreach ($item in $copies) {
    if ((Get-FileHash -LiteralPath (Join-Path $profiles $item.File) -Algorithm SHA256).Hash -ne $item.SHA256) { throw '备份期间存档发生变化，请重试。' }
}
if (Get-Process -Name RDR2,PlayRDR2 -ErrorAction SilentlyContinue) { throw '游戏已启动，请退出后重试。' }
$copies | Export-Csv -Path (Join-Path $dest 'verified.csv') -NoTypeInformation -Encoding UTF8
Write-Host "已核验 $($copies.Count) 个存档文件。备份位置 $dest" -ForegroundColor Green
