# verify-language.ps1 - 校验 language.enu 翻译：键名、占位符、结构
param(
    [string]$Orig,
    [string]$New
)
$ErrorActionPreference = 'Stop'

function Get-Entries([string]$path) {
    $text = [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8)
    $map = [ordered]@{}
    foreach ($m in [regex]::Matches($text, '(?m)^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*"([^"]*)"\s*;')) {
        $map[$m.Groups[1].Value] = $m.Groups[2].Value
    }
    return $map
}

function Get-Placeholders([string]$s) {
    $set = @()
    foreach ($m in [regex]::Matches($s, '%[0-9]*[sdifuxcX%]')) { $set += $m.Value }
    return ($set | Sort-Object)
}

$o = Get-Entries $Orig
$n = Get-Entries $New

"entries: orig=$($o.Count) new=$($n.Count)"
$missing = @($o.Keys | Where-Object { -not $n.Contains($_) })
$extra = @($n.Keys | Where-Object { -not $o.Contains($_) })
"missing keys: $($missing.Count)"
$missing | Select-Object -First 10 | ForEach-Object { "  MISSING $_" }
"extra keys: $($extra.Count)"
$extra | Select-Object -First 10 | ForEach-Object { "  EXTRA $_" }

$badPh = @()
$untranslated = 0
foreach ($k in $o.Keys) {
    if (-not $n.Contains($k)) { continue }
    $a = Get-Placeholders $o[$k]
    $b = Get-Placeholders $n[$k]
    if (($a -join ',') -ne ($b -join ',')) {
        $badPh += "$k : [$($a -join ',')] -> [$($b -join ',')]"
    }
    if ($o[$k] -eq $n[$k] -and $o[$k] -match '[A-Za-z]{4,}') { $untranslated++ }
}
"placeholder mismatches: $($badPh.Count)"
$badPh | Select-Object -First 15 | ForEach-Object { "  $_" }
"likely untranslated entries: $untranslated"

# 严格 UTF-8
$bytes = [System.IO.File]::ReadAllBytes($New)
$enc = New-Object System.Text.UTF8Encoding($false, $true)
try { [void]$enc.GetString($bytes); "utf8: valid" } catch { "utf8: INVALID" }
"bom: " + ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)
