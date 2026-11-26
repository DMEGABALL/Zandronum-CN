# verify-menudef.ps1 - 校验翻译后的 MENUDEF：结构一致、标识符未被误改
param(
    [string]$Orig,
    [string]$New
)
$ErrorActionPreference = 'Stop'

$o = [System.IO.File]::ReadAllText($Orig, [System.Text.Encoding]::UTF8)
$n = [System.IO.File]::ReadAllText($New, [System.Text.Encoding]::UTF8)

# 1) 去掉所有引号内容后必须完全一致
$os = [regex]::Replace($o, '"[^"\r\n]*"', '""')
$ns = [regex]::Replace($n, '"[^"\r\n]*"', '""')
"structure identical: " + ($os -eq $ns)

# 2) 逐行比较：同位置的引号字符串，若原文像标识符（含 _ 或 .，或全 ASCII 且无空格），
#    则译文必须保持不变
$ol = $o -split "`r?`n"
$nl = $n -split "`r?`n"
$bad = @()
for ($i = 0; $i -lt [Math]::Min($ol.Count, $nl.Count); $i++) {
    $om = [regex]::Matches($ol[$i], '"([^"]*)"')
    $nm = [regex]::Matches($nl[$i], '"([^"]*)"')
    if ($om.Count -ne $nm.Count) { $bad += "line $($i+1): quote count"; continue }
    for ($j = 0; $j -lt $om.Count; $j++) {
        $a = $om[$j].Groups[1].Value
        $b = $nm[$j].Groups[1].Value
        if ($a -eq $b) { continue }
        $looksId = ($a -match '^[A-Za-z0-9_.]+$' -and $a -match '[_.]')
        if ($looksId) { $bad += "line $($i+1): identifier changed '$a' -> '$b'" }
    }
}
"identifier changes: $($bad.Count)"
$bad | Select-Object -First 20 | ForEach-Object { $_ }

# 3) 统计
$changed = 0
for ($i = 0; $i -lt [Math]::Min($ol.Count, $nl.Count); $i++) {
    if ($ol[$i] -ne $nl[$i]) { $changed++ }
}
"changed lines: $changed"
