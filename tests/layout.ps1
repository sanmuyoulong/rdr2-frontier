$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $bmp=[Drawing.Bitmap]::new(1572,1360)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.Clear([Drawing.Color]::FromArgb(62,69,62))
    $g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
    $cache=@{}
    $total=0
    foreach ($entry in (Get-Content -LiteralPath build/frames.tsv -Encoding UTF8)) {
        $id,$kind,$x,$y,$w,$h,$r,$green,$b,$a,$s=$entry.Split([char]9)
        $i=[int]$id-1
        $brush=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb([int]$a,[int]$r,[int]$green,[int]$b))
        $dx=($i%3)*524+29
        $dy=[math]::Floor($i/3)*452+21
        $px=([double]$x-.592)*1280
        $py=([double]$y-.117)*720
        if ($kind -eq 'box') {
            if ($i -lt 9) { $g.FillRectangle($brush,[float]($dx+$px),[float]($dy+$py),[float]([double]$w*1280),[float]([double]$h*720)) }
        } else {
            if (!$cache.ContainsKey($w)) {
                $cache[$w]=[Drawing.Font]::new('Microsoft YaHei',[float]([double]$w*48),[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
            }
            $font=$cache[$w]
            $end=$px+$g.MeasureString($s,$font).Width
            if ($end -gt 463 -or $px -lt -0.1) { throw "Text overflow on frame $id $s" }
            if ($i -lt 9) { $g.DrawString($s,$font,$brush,[float]($dx+$px),[float]($dy+$py)) }
            $total++
        }
        $brush.Dispose()
    }
    $bmp.Save((Join-Path (Get-Location) 'build\layout.png'),[Drawing.Imaging.ImageFormat]::Png)
    Write-Host "PASS: $total estimated label widths at 1280x720 (approximate Windows font)"
} finally {
    foreach ($font in $cache.Values) { $font.Dispose() }
    $g.Dispose()
    $bmp.Dispose()
    Pop-Location
}
