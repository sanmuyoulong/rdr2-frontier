[CmdletBinding()]
param([string]$IconPath)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $env:SystemRoot 'System32\WindowsPowerShell\v1.0\powershell.exe'
$launch = Join-Path $PSScriptRoot 'launch.ps1'
$desktop = [Environment]::GetFolderPath('DesktopDirectory')
$path = Join-Path $desktop '荒野大镖客 2 · 漫游手记（先备份）.lnk'
$arguments = '-NoLogo -NoProfile -ExecutionPolicy Bypass -File "' + $launch + '" -PauseOnError'
foreach ($file in @($exe,$launch,(Join-Path $PSScriptRoot 'backup.ps1'))) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "缺少启动所需文件。$file" }
}
if (!(Test-Path -LiteralPath 'Registry::HKEY_CLASSES_ROOT\steam\shell\open\command')) {
    throw '未找到 Steam 启动协议，请先安装 Steam。'
}
$shell = New-Object -ComObject WScript.Shell
if (!(Test-Path -LiteralPath $path)) {
    $link = $shell.CreateShortcut($path)
    $link.TargetPath = $exe
    $link.WorkingDirectory = $root
    $link.Arguments = $arguments
    $link.Description = '先备份并核验本机故事存档，再经 Steam 启动游戏。装有模组时仅限故事模式。'
    if ($IconPath) {
        $icon = Get-Item -LiteralPath $IconPath
        if ($icon.PSIsContainer -or $icon.Extension -notin '.ico','.exe') { throw '无效的图标文件。' }
        $link.IconLocation = $icon.FullName + ',0'
    }
    $link.Save()
}
$check = $shell.CreateShortcut($path)
if ($check.TargetPath -ne $exe -or $check.WorkingDirectory -ne $root -or $check.Arguments -cne $arguments) {
    throw '同名快捷方式与当前项目不符，请检查。不会覆盖已有快捷方式。'
}
Write-Host "桌面快捷方式已核对。$path" -ForegroundColor Green
