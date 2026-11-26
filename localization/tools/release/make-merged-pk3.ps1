# make-merged-pk3.ps1 - 把汉化文本与字库图集合并进 zandronum.pk3
#
# 用法：
#   # 全量字库
#   powershell -ExecutionPolicy Bypass -File tools\release\make-merged-pk3.ps1 `
#       -BasePk3 D:\zandronum-cn-build\zandronum.pk3 `
#       -OutFile  release\game\zandronum.pk3
#
#   # 720p 精简字库
#   powershell ... -Sizes 8,9,16,18,24,27,30,45 -OutFile release\optional\zandronum-720p.pk3
#
# 为什么合并：
#   cn-lang.pk3 通过 -file 加载时会整份替换 menudef，导致游戏自带的菜单定义
#   （以及它自己的配色）被覆盖。把翻译放进基础包 zandronum.pk3 后，游戏/PWAD
#   的 menudef 仍然后加载并优先生效，和上游行为一致。字库也一起放进去，
#   这样双击 exe 就能直接显示中文，不需要启动器。
#
# 参数：
#   -BasePk3   构建产物 zandronum.pk3（由 wadsrc 打包，未汉化）
#   -LangDir   翻译源文件目录（language.enu / menudef.*）
#   -AtlasDir  CNF* 图集目录（resources\cnfont）
#   -Sizes     只合并这些字号（逗号分隔，空 = 全部）
#   -OutFile   输出 pk3

param(
    [Parameter(Mandatory = $true)][string]$BasePk3,
    [string]$LangDir = '',
    [string]$AtlasDir = '',
    [string]$Sizes = '',
    [Parameter(Mandatory = $true)][string]$OutFile
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

if ($LangDir -eq '') { $LangDir = Join-Path $PSScriptRoot '..\..\resources\lang' }
if ($AtlasDir -eq '') { $AtlasDir = Join-Path $PSScriptRoot '..\..\resources\cnfont' }

$BasePk3 = (Resolve-Path $BasePk3).Path
$LangDir = (Resolve-Path $LangDir).Path
$AtlasDir = (Resolve-Path $AtlasDir).Path
$OutFile = [System.IO.Path]::GetFullPath($OutFile)

# 这些文件在基础包里有同名条目，需要整份替换
$replaceNames = @('language.enu', 'menudef.txt', 'menudef.za', 'menudef.z')
$replace = @{}
foreach ($n in $replaceNames) {
    $p = Join-Path $LangDir $n
    if (Test-Path $p) { $replace[$n.ToLower()] = $p }
}
if ($replace.Count -eq 0) { throw "翻译目录里没有可替换的文件: $LangDir" }

$cnf = @(Get-ChildItem $AtlasDir -File | Where-Object { $_.Name -like 'CNF*' })
if ($Sizes -ne '') {
    $want = @($Sizes -split '[,;\s]+' | Where-Object { $_ -ne '' })
    $cnf = @($cnf | Where-Object {
        $name = $_.Name
        $hit = $false
        foreach ($s in $want) {
            if ($name -match ('^CNF' + [regex]::Escape($s) + '(IDX|P\d+)$')) { $hit = $true; break }
        }
        $hit
    })
}
if ($cnf.Count -eq 0) { throw "没有匹配的 CNF 图集: $AtlasDir" }

$outDir = Split-Path -Parent $OutFile
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }
if (Test-Path $OutFile) { Remove-Item $OutFile -Force }

$src = [System.IO.Compression.ZipFile]::OpenRead($BasePk3)
$dst = [System.IO.Compression.ZipFile]::Open($OutFile, [System.IO.Compression.ZipArchiveMode]::Create)
$copied = 0
$replaced = 0
try {
    foreach ($entry in $src.Entries) {
        $name = $entry.FullName
        $key = $name.ToLower()
        if ($replace.ContainsKey($key)) {
            [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
                $dst, $replace[$key], $name, [System.IO.Compression.CompressionLevel]::Optimal)
            $replaced++
        }
        else {
            $new = $dst.CreateEntry($name, [System.IO.Compression.CompressionLevel]::Optimal)
            $in = $entry.Open()
            $out = $new.Open()
            try { $in.CopyTo($out) } finally { $out.Dispose(); $in.Dispose() }
            $copied++
        }
    }
    foreach ($f in $cnf) {
        [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $dst, $f.FullName, $f.Name, [System.IO.Compression.CompressionLevel]::Optimal)
    }
}
finally {
    $dst.Dispose()
    $src.Dispose()
}

$info = Get-Item $OutFile
Write-Host ("合并完成: {0}  {1:N1} MB  (基础条目 {2}，替换 {3}，字库 {4})" -f
    $OutFile, ($info.Length / 1MB), $copied, $replaced, $cnf.Count) -ForegroundColor Green
