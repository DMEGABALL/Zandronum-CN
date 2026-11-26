# gen-cnfont.ps1 - 生成 Zandronum CN 的中文点阵图集
#
# 产物（默认输出到 resources\cnfont）：
#   CNF<size>IDX   索引块
#   CNF<size>P<n>  图集页，PageSize*PageSize 字节，行优先，0 = 透明
#
# 索引块格式（小端）：
#   char[4]  "CNF1"
#   u16      version = 1
#   u16      cell        单字方格边长（像素）
#   u16      pageW
#   u16      pageH
#   u16      pageCount
#   u16      reserved = 0
#   u32      glyphCount
#   每个字形 12 字节：
#     u32 码点
#     u16 页号
#     u16 格子在页内的 x
#     u16 格子在页内的 y
#     u16 保留 = 0
#
# 之所以不用 PNG：引擎把 PNG 转成基色板时需要做最近色匹配，灰度/调色板信息
# 会丢失。原始覆盖度字节由引擎自己读取，再映射到字体的明暗级数。
#
# 用法：
#   powershell -ExecutionPolicy Bypass -File tools\fontgen\gen-cnfont.ps1
#   powershell ... -Sizes 8,12,16,24,32 -AA

param(
    [string]$FontPath = 'C:\Windows\Fonts\NotoSansSC-VF.ttf',
    [string]$Sizes = '8,9,12,15,16,24',
    [int]$PageSize = 1024,
    [string]$OutDir = (Join-Path $PSScriptRoot '..\..\resources\cnfont'),
    [switch]$Ascii,
    [switch]$NoSymbols,
    [switch]$AA,
    # 大字号时字形只占格子的这个比例（留出行间空隙），小字号保持 1.0
    [double]$InkRatio = 0.87,
    # 指定绘制字号（像素字体用，例如 12px 字体放进 15px 格子）；0 = 用 InkRatio
    [int]$InkSize = 0
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

# 用 -File 调用时 "8,16" 是单个字符串，这里统一拆开并校验
$SizeList = @($Sizes -split '[,;\s]+' | Where-Object { $_ -ne '' } | ForEach-Object { [int]$_ })
if ($SizeList.Count -eq 0) { throw '-Sizes 为空' }
foreach ($s in $SizeList) { if ($s -lt 6 -or $s -gt 128) { throw "字号超出范围: $s" } }

if (-not (Test-Path $FontPath)) {
    foreach ($fallback in @('C:\Windows\Fonts\msyh.ttc', 'C:\Windows\Fonts\simhei.ttf')) {
        if (Test-Path $fallback) {
            Write-Warning "字体不存在: $FontPath，回退到 $fallback"
            $FontPath = $fallback
            break
        }
    }
    if (-not (Test-Path $FontPath)) { throw "找不到字体文件: $FontPath" }
}

# ---------------------------------------------------------------------------
# 收集字符集
# ---------------------------------------------------------------------------

function Get-GB2312Chars {
    param([switch]$WithSymbols, [switch]$WithAscii)

    $enc = [System.Text.Encoding]::GetEncoding(936)
    $list = New-Object System.Collections.Generic.List[int]
    $seen = New-Object 'System.Collections.Generic.HashSet[int]'

    $ranges = @()
    if ($WithSymbols) { $ranges += , @(0xA1, 0xA9) }
    $ranges += , @(0xB0, 0xF7)

    foreach ($r in $ranges) {
        for ($hi = $r[0]; $hi -le $r[1]; $hi++) {
            for ($lo = 0xA1; $lo -le 0xFE; $lo++) {
                $s = $enc.GetString([byte[]]@($hi, $lo))
                if ($s.Length -ne 1) { continue }
                $cp = [int][char]$s[0]
                # 解码失败的字节对会变成 '?'，真正的全角问号在 0xA3BF
                if ($cp -eq 0x3F -and -not ($hi -eq 0xA3 -and $lo -eq 0xBF)) { continue }
                if ($cp -eq 0xFFFD) { continue }
                if ($seen.Add($cp)) { $list.Add($cp) }
            }
        }
    }

    if ($WithAscii) {
        for ($cp = 0x20; $cp -le 0x7E; $cp++) {
            if ($seen.Add($cp)) { $list.Add($cp) }
        }
    }

    # 替换字形：图集里没有的码点都会画它
    if ($seen.Add(0xFFFD)) { $list.Add(0xFFFD) }

    $list.Sort()
    return $list
}

$chars = Get-GB2312Chars -WithSymbols:(-not $NoSymbols) -WithAscii:$Ascii
Write-Host "字符集: $($chars.Count) 个（含替换字形 U+FFFD）"

if (-not (Test-Path $OutDir)) { New-Item -ItemType Directory -Path $OutDir -Force | Out-Null }
$OutDir = (Resolve-Path $OutDir).Path

# ---------------------------------------------------------------------------
# 加载字体
# ---------------------------------------------------------------------------

$pfc = New-Object System.Drawing.Text.PrivateFontCollection
$pfc.AddFontFile((Resolve-Path $FontPath).Path)
if ($pfc.Families.Count -eq 0) { throw "GDI+ 无法加载字体: $FontPath" }
$family = $pfc.Families[0]
Write-Host "字体: $($family.Name)  文件: $FontPath"

$hint = if ($AA) {
    [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
} else {
    [System.Drawing.Text.TextRenderingHint]::SingleBitPerPixelGridFit
}
Write-Host "渲染: $hint"

$bmpFormat = [System.Drawing.Imaging.PixelFormat]::Format32bppArgb
$lockMode = [System.Drawing.Imaging.ImageLockMode]::ReadOnly

# ---------------------------------------------------------------------------
# 逐字号生成
# ---------------------------------------------------------------------------

foreach ($size in $SizeList) {
    $cell = $size
    $cols = [math]::Floor($PageSize / $cell)
    $perPage = [int]($cols * $cols)
    $pageCount = [int][math]::Ceiling($chars.Count / $perPage)

    # 大字号（>=12）时用略小的字号绘制，字形在格子里留白，
    # 避免 15px 字形塞满 16px 行距导致行与行“黏连”。
    $drawSize = $cell
    if ($InkSize -gt 0) {
        $drawSize = [math]::Min($cell, $InkSize)
    }
    elseif ($cell -ge 12) {
        $drawSize = [math]::Max(7, [int][math]::Round($cell * $InkRatio))
    }
    Write-Host "`n=== ${cell}px  绘制字号 ${drawSize}px  每页 $perPage 格  共 $pageCount 页 ==="

    $font = New-Object System.Drawing.Font($family, [single]$drawSize, [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Pixel)
    # 注意：GenericTypographic 会让 GDI+ 走不同的排版路径，
    # 逐字绘制小方格时实测输出为空，所以用普通 StringFormat。
    $sf = New-Object System.Drawing.StringFormat
    $sf.Alignment = [System.Drawing.StringAlignment]::Center
    $sf.LineAlignment = [System.Drawing.StringAlignment]::Center
    $brush = [System.Drawing.Brushes]::White

    $records = New-Object System.Collections.Generic.List[object]
    $pageRect = New-Object System.Drawing.Rectangle(0, 0, $PageSize, $PageSize)
    $bufLen = $PageSize * ($PageSize * 4)
    $buf = New-Object byte[] $bufLen

    for ($p = 0; $p -lt $pageCount; $p++) {
        $bmp = New-Object System.Drawing.Bitmap($PageSize, $PageSize, $bmpFormat)
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.Clear([System.Drawing.Color]::Transparent)
        $g.TextRenderingHint = $hint
        $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
        $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half

        $first = $p * $perPage
        $last = [math]::Min($first + $perPage, $chars.Count) - 1

        for ($i = $first; $i -le $last; $i++) {
            $pos = $i - $first
            $col = $pos % $cols
            $row = [math]::Floor($pos / $cols)
            $x = [int]($col * $cell)
            $y = [int]($row * $cell)

            $cp = $chars[$i]
            $text = if ($cp -eq 0xFFFD) { '?' } else { [char]$cp }
            $rect = New-Object System.Drawing.RectangleF([single]$x, [single]$y, [single]$cell, [single]$cell)
            # 逐字裁剪到自己的格子，防止字形溢出到邻格
            $g.SetClip($rect)
            $g.DrawString($text, $font, $brush, $rect, $sf)
            $g.ResetClip()

            $records.Add([pscustomobject]@{
                Code = [int]$cp; Page = [int]$p; X = $x; Y = $y
            })
        }

        $g.Dispose()

        # 取 alpha 通道作为覆盖度
        $data = $bmp.LockBits($pageRect, $lockMode, $bmpFormat)
        [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $buf, 0, $bufLen)
        $stride = $data.Stride
        $bmp.UnlockBits($data)

        $page = New-Object byte[] ($PageSize * $PageSize)
        for ($py = 0; $py -lt $PageSize; $py++) {
            $srcRow = $py * $stride
            $dstRow = $py * $PageSize
            for ($px = 0; $px -lt $PageSize; $px++) {
                $page[$dstRow + $px] = $buf[$srcRow + $px * 4 + 3]
            }
        }

        $pagePath = Join-Path $OutDir ("CNF{0}P{1}" -f $cell, $p)
        [System.IO.File]::WriteAllBytes($pagePath, $page)
        Write-Host ("  {0}  {1:N0} KB" -f (Split-Path $pagePath -Leaf), ($page.Length / 1KB))
        $bmp.Dispose()
    }

    # 索引必须按码点升序，引擎用二分查找
    $records | Sort-Object Code | Out-Null
    $sorted = $records | Sort-Object Code

    $idxPath = Join-Path $OutDir ("CNF{0}IDX" -f $cell)
    $fs = [System.IO.File]::Create($idxPath)
    $bw = New-Object System.IO.BinaryWriter($fs)
    $bw.Write([System.Text.Encoding]::ASCII.GetBytes('CNF1'))
    $bw.Write([uint16]1)
    $bw.Write([uint16]$cell)
    $bw.Write([uint16]$PageSize)
    $bw.Write([uint16]$PageSize)
    $bw.Write([uint16]$pageCount)
    $bw.Write([uint16]0)
    $bw.Write([uint32]$sorted.Count)
    foreach ($r in $sorted) {
        $bw.Write([uint32]$r.Code)
        $bw.Write([uint16]$r.Page)
        $bw.Write([uint16]$r.X)
        $bw.Write([uint16]$r.Y)
        $bw.Write([uint16]0)
    }
    $bw.Dispose(); $fs.Dispose()
    Write-Host ("  {0}  {1:N0} KB" -f (Split-Path $idxPath -Leaf), ((Get-Item $idxPath).Length / 1KB))

    $sf.Dispose()
    $font.Dispose()
}

Write-Host "`n完成。输出目录: $OutDir" -ForegroundColor Green
