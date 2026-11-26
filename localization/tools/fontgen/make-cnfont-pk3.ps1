# make-cnfont-pk3.ps1 - 把生成好的 CNF* 字形资源打包成 pk3
#
# 用法：
#   powershell -ExecutionPolicy Bypass -File tools\fontgen\make-cnfont-pk3.ps1
#   powershell ... -InDir resources\cnfont -OutFile resources\cnfont.pk3
#   # 只打包 720p 需要的字号（体积小很多）
#   powershell ... -Sizes 8,9,16,18,24,27,30,45 -OutFile resources\cnfont-720.pk3
#
# 注意：
#   - CNF 文件必须放在 pk3 根目录：引擎只把根目录（或已登记命名空间的子目录）
#     里的文件当作全局 lump。
#   - 文件名不要带扩展名，否则引擎截断到 8 字符时行为不直观。

param(
    [string]$InDir = (Join-Path $PSScriptRoot '..\..\resources\cnfont'),
    [string]$OutFile = (Join-Path $PSScriptRoot '..\..\resources\cnfont.pk3'),
    [string]$ExtraFile = '',
    # 只打包这些字号（逗号分隔，空 = 全部）
    [string]$Sizes = ''
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$InDir = (Resolve-Path $InDir).Path
$files = Get-ChildItem $InDir -File | Where-Object { $_.Name -like 'CNF*' }
if ($Sizes -ne '') {
    $want = @($Sizes -split '[,;\s]+' | Where-Object { $_ -ne '' })
    $files = @($files | Where-Object {
        $name = $_.Name
        $hit = $false
        foreach ($s in $want) {
            if ($name -match ('^CNF' + [regex]::Escape($s) + '(IDX|P\d+)$')) {
                $hit = $true
                break
            }
        }
        $hit
    })
}
if ($files.Count -eq 0) { throw "目录里没有匹配的 CNF* 文件: $InDir" }

$outDir = Split-Path -Parent ([System.IO.Path]::GetFullPath($OutFile))
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }
if (Test-Path $OutFile) { Remove-Item $OutFile -Force }

# 覆盖度图集压缩率很高，用 Optimal 即可
$zip = [System.IO.Compression.ZipFile]::Open($OutFile, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($f in $files) {
        [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip, $f.FullName, $f.Name, [System.IO.Compression.CompressionLevel]::Optimal)
    }
    if ($ExtraFile -and (Test-Path $ExtraFile)) {
        [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip, (Resolve-Path $ExtraFile).Path, (Split-Path $ExtraFile -Leaf),
            [System.IO.Compression.CompressionLevel]::Optimal)
    }
}
finally {
    $zip.Dispose()
}

$info = Get-Item $OutFile
$count = $files.Count
if ($ExtraFile -and (Test-Path $ExtraFile)) { $count++ }
Write-Host ("打包完成: {0}  {1:N0} KB  条目 {2}" -f $info.FullName, ($info.Length / 1KB), $count) -ForegroundColor Green
