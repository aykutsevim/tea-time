# Read-only validator for specs/001-handover-reorg (see quickstart.md).
# Usage: powershell -ExecutionPolicy Bypass -File specs/001-handover-reorg/validate.ps1
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$featureDir = 'specs/001-handover-reorg'
$script:failed = $false

function Write-Result([string]$name, [string[]]$problems) {
    if ($problems.Count -eq 0) { Write-Output "PASS  $name" }
    else {
        $script:failed = $true
        Write-Output "FAIL  $name ($($problems.Count))"
        $problems | Select-Object -First 40 | ForEach-Object { Write-Output "      $_" }
    }
}
function Get-Rel([string]$full) { $full.Substring($root.Length + 1).Replace('\', '/') }
function Test-RepoPath([string]$rel) { Test-Path -LiteralPath (Join-Path $root $rel) }

# Markdown files in scope for link / reference checks
$mdFiles = @()
foreach ($d in 'docs', 'assets') {
    $p = Join-Path $root $d
    if (Test-Path $p) { $mdFiles += Get-ChildItem $p -Recurse -File -Filter *.md }
}
if (Test-RepoPath 'CLAUDE.md') { $mdFiles += Get-Item (Join-Path $root 'CLAUDE.md') }

# 1. NoHandoverDir
$p = @(); if (Test-RepoPath 'handover') { $p += 'handover/ still exists' }
Write-Result 'NoHandoverDir' $p

# 2. NoHandoverText
$p = @()
$binExt = '.png', '.pdf', '.jpg', '.gif', '.zip'
Get-ChildItem $root -Recurse -File -Force | Where-Object {
    $rel = Get-Rel $_.FullName
    # build output and downloaded components are git-ignored and not project text
    -not ($rel.StartsWith('.git/') -or $rel.StartsWith('build/') -or $rel.StartsWith('managed_components/') -or
          $rel -eq 'sdkconfig' -or $rel -eq 'sdkconfig.old' -or
          $rel.StartsWith("$featureDir/") -or $binExt -contains $_.Extension.ToLower())
} | ForEach-Object {
    $hits = Select-String -LiteralPath $_.FullName -Pattern 'handover(?!-reorg)'
    foreach ($h in $hits) { $p += "$(Get-Rel $_.FullName):$($h.LineNumber)" }
}
Write-Result 'NoHandoverText' $p

# 3. Layout
$p = @()
$must = @(
    'CLAUDE.md', '.gitignore', 'assets/README.md',
    'docs/README.md', 'docs/roadmap.md',
    'docs/product/functional-spec.md', 'docs/product/acceptance-criteria.md', 'docs/product/decisions.md',
    'docs/design/technical-spec.md', 'docs/design/ui-spec.md',
    'docs/hardware/hardware.md', 'docs/hardware/datasheets/README.md',
    'docs/legacy/README.md', 'docs/legacy/legacy-analysis.md'
)
foreach ($m in $must) { if (-not (Test-RepoPath $m)) { $p += "missing $m" } }
$counts = @{ 'assets/images' = 6; 'docs/hardware/datasheets' = 7; 'docs/legacy/app' = 2; 'docs/legacy/lvgl8_c_arrays' = 5; 'docs/legacy/board_bringup' = 10 }
foreach ($k in $counts.Keys) {
    $n = if (Test-RepoPath $k) { @(Get-ChildItem (Join-Path $root $k) -File).Count } else { 0 }
    if ($n -ne $counts[$k]) { $p += "$k has $n files, expected $($counts[$k])" }
}
foreach ($m in 'handover', 'docs/decisions.md', 'docs/ui-design-reference.md') { if (Test-RepoPath $m) { $p += "must not exist: $m" } }
Get-ChildItem $root -Recurse -File -Filter 'CLAUDE.md.template' -Force | Where-Object { -not (Get-Rel $_.FullName).StartsWith('.git/') } |
    ForEach-Object { $p += "must not exist: $(Get-Rel $_.FullName)" }
Write-Result 'Layout' $p

# 4. Checksums (29 byte-identical files, contracts/file-mapping.md)
$p = @()
$map = [ordered]@{}
foreach ($f in 'cay_acik.png', 'cay_demle.png', 'cay_standart.png', 'cay_zift.png', 'rdc_partner.png', 'rdc_partner_s.png') { $map["handover/assets/images/$f"] = "assets/images/$f" }
foreach ($f in 'cay_acik.c', 'cay_demle.c', 'cay_standart.c', 'cay_zift.c', 'rdc_partner_s.c') { $map["handover/assets/lvgl8_c_arrays/$f"] = "docs/legacy/lvgl8_c_arrays/$f" }
foreach ($f in 'CH422DS1_EN.pdf', 'ESP32-S3-Touch-LCD-4.3-Sch.pdf', 'Esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf', 'GT911_EN_Datasheet.pdf', 'PCF85063A.pdf', 'ST7262.pdf') { $map["handover/datasheets/$f"] = "docs/hardware/datasheets/$f" }
foreach ($f in 'CMakeLists.txt', 'idf_component.yml', 'Kconfig.projbuild', 'lvgl_port.c', 'lvgl_port.h', 'main.c', 'project_CMakeLists.txt', 'sdkconfig.defaults', 'waveshare_rgb_lcd_port.c', 'waveshare_rgb_lcd_port.h') { $map["handover/reference/board_bringup/$f"] = "docs/legacy/board_bringup/$f" }
foreach ($f in 'lv_tea_timer.c', 'lv_tea_timer.h') { $map["handover/reference/legacy_app/$f"] = "docs/legacy/app/$f" }
$manifest = @{}
Get-Content (Join-Path $root "$featureDir/manifest-before.sha256") | ForEach-Object {
    if ($_ -match '^([0-9a-fA-F]{64})\s+(.+)$') { $manifest[$Matches[2].Trim()] = $Matches[1].ToLower() }
}
foreach ($old in $map.Keys) {
    $new = $map[$old]
    if (-not $manifest.ContainsKey($old)) { $p += "no manifest entry for $old"; continue }
    if (-not (Test-RepoPath $new)) { $p += "missing $new"; continue }
    $h = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $root $new)).Hash.ToLower()
    if ($h -ne $manifest[$old]) { $p += "checksum differs: $new" }
}
if ($map.Count -ne 29) { $p += "internal: map has $($map.Count) entries, expected 29" }
Write-Result 'Checksums' $p

# 5. Links
$p = @()
$skipRoots = 'components/', 'main/', 'tools/', 'build', 'managed_components/'
foreach ($f in $mdFiles) {
    $rel = Get-Rel $f.FullName
    $dir = Split-Path $f.FullName -Parent
    $text = Get-Content -LiteralPath $f.FullName -Raw -Encoding UTF8
    foreach ($m in [regex]::Matches($text, '\]\(([^)\s]+)\)')) {
        $t = $m.Groups[1].Value
        if ($t -match '^(https?:|mailto:|#)') { continue }
        $t = ($t -split '#')[0]
        if ($t -eq '') { continue }
        if (-not (Test-Path -LiteralPath (Join-Path $dir $t))) { $p += "${rel}: link -> $t" }
    }
    foreach ($m in [regex]::Matches($text, '`((?:docs|assets|specs)/[^`\s]*)')) {
        $t = $m.Groups[1].Value.TrimEnd('.', ',', ')', ':')
        if ($t -match '[<>*{]|NNN') { continue }
        if (-not (Test-RepoPath $t)) { $p += "${rel}: path -> $t" }
    }
}
Write-Result 'Links' $p

# 6. ShortRefs
$p = @()
$docMap = @{
    'legacy-analysis' = 'docs/legacy/legacy-analysis.md'; 'functional-spec' = 'docs/product/functional-spec.md'
    'technical-spec' = 'docs/design/technical-spec.md'; 'ui-spec' = 'docs/design/ui-spec.md'
    'hardware' = 'docs/hardware/hardware.md'; 'acceptance-criteria' = 'docs/product/acceptance-criteria.md'
    'decisions' = 'docs/product/decisions.md'
}
$sections = @{}
foreach ($k in $docMap.Keys) {
    $sections[$k] = @()
    if (Test-RepoPath $docMap[$k]) {
        Get-Content -LiteralPath (Join-Path $root $docMap[$k]) -Encoding UTF8 | ForEach-Object {
            if ($_ -match '^#{1,4}\s+(?:§\s*)?(\d+[a-z]?(?:\.\d+)?)[.\s]') { $sections[$k] += $Matches[1] }
        }
    }
}
$refRx = '(?<![\w/-])(legacy-analysis|functional-spec|technical-spec|ui-spec|hardware|acceptance-criteria|decisions)(?:\.md)?`?\s+§\s*(\d+[a-z]?(?:\.\d+)?)'
foreach ($f in $mdFiles) {
    $rel = Get-Rel $f.FullName
    $text = Get-Content -LiteralPath $f.FullName -Raw -Encoding UTF8
    foreach ($m in [regex]::Matches($text, $refRx)) {
        $doc = $m.Groups[1].Value; $sec = $m.Groups[2].Value
        if ($sections[$doc] -notcontains $sec) { $p += "${rel}: $doc sect.$sec has no heading" }
    }
    foreach ($m in [regex]::Matches($text, '(?<![\w.])0[1-7] ?§')) { $p += "${rel}: old short ref '$($m.Value)'" }
}
Write-Result 'ShortRefs' $p

# 7. Ids
$p = @()
function Test-Ids([string]$file, [string]$rx, [int]$expected, [string]$label) {
    $out = @()
    if (-not (Test-RepoPath $file)) { return @("$label`: $file missing") }
    $ids = @(Get-Content -LiteralPath (Join-Path $root $file) -Encoding UTF8 | ForEach-Object {
        $mm = [regex]::Match($_, $rx); if ($mm.Success) { $mm.Groups[1].Value } })
    $dups = $ids | Group-Object | Where-Object Count -gt 1 | ForEach-Object Name
    if ($dups) { $out += "$label duplicates: $($dups -join ',')" }
    $u = @($ids | Sort-Object -Unique).Count
    if ($u -ne $expected) { $out += "$label count $u, expected $expected" }
    return $out
}
$p += Test-Ids 'docs/product/functional-spec.md' '^\s*- \*\*FR-(\d+)' 34 'FR'
$p += Test-Ids 'docs/product/functional-spec.md' '^\s*- \*\*NFR-(\d+)' 5 'NFR'
$p += Test-Ids 'docs/product/acceptance-criteria.md' '\*\*AC-(\d+)\*\*' 36 'AC'
$p += Test-Ids 'docs/legacy/legacy-analysis.md' '^\| B(\d+) \|' 14 'B'
$p += Test-Ids 'docs/product/decisions.md' '^\| Q(\d+) \|' 15 'Q'
$p += Test-Ids 'docs/product/decisions.md' '^\| D(\d+) \|' 13 'D'
$p += Test-Ids 'docs/design/technical-spec.md' '\*\*M(\d) ' 8 'M'
Write-Result 'Ids' $p

if ($script:failed) { exit 1 } else { exit 0 }
