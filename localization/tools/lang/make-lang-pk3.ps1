# make-lang-pk3.ps1 - 把中文语言与菜单定义打包成 pk3
#
# 用法：
#   powershell -ExecutionPolicy Bypass -File tools\lang\make-lang-pk3.ps1
#
# 输入（resources\lang）：
#   language.enu    增量翻译（只写已翻译的键）
#   menudef.txt     可选：整份翻译后的菜单定义
#   menudef.za      可选
#   menudef.z       可选
#
# 输出：resources\cn-lang.pk3
#
# 注意：
#   - 语言文件必须放在 pk3 根目录，且扩展名就是语言代码（enu = 英语槽位）。
#     引擎按 `LANGUAGE.<扩展名>` 查找，后加载的 lump 覆盖先加载的同名键。
#   - MENUDEF 是整份替换，不提供则不翻译菜单标题。

param(
    [string]$InDir = (Join-Path $PSScriptRoot '..\..\resources\lang'),
    [string]$OutFile = (Join-Path $PSScriptRoot '..\..\resources\cn-lang.pk3')
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

$InDir = (Resolve-Path $InDir).Path
$names = @('language.enu', 'menudef.txt', 'menudef.za', 'menudef.z')
$files = foreach ($n in $names) {
    $p = Join-Path $InDir $n
    if (Test-Path $p) { Get-Item $p }
}
if (-not $files) { throw "没有可打包的文件: $InDir" }

$outDir = Split-Path -Parent ([IO.Path]::GetFullPath($OutFile))
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }
if (Test-Path $OutFile) { Remove-Item $OutFile -Force }

$zip = [IO.Compression.ZipFile]::Open($OutFile, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($f in $files) {
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip, $f.FullName, $f.Name, [IO.Compression.CompressionLevel]::Optimal)
    }
}
finally { $zip.Dispose() }

Write-Host ("打包完成: {0}  {1:N0} KB  ({2})" -f $OutFile,
    ((Get-Item $OutFile).Length / 1KB), (($files | ForEach-Object Name) -join ', ')) -ForegroundColor Green
